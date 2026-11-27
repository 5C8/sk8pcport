// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 packet player: plays sample data a client submits packet by packet (the generic players' AIFF, WAVE
/// and MP3 drivers, movie audio), releasing each packet through the client's callback once every channel has
/// played it.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt from the binary: the file name, the
/// function order and the parameter names come from the Skate 2 PDB (rwaudiocore 4.04.00, source\9\cmn\
/// spktplay.cpp); SNDPKTPLAY_submitspace and SNDPKTPLAY_framesoutstanding are placed by address run (their Skate 2
/// lines are unknown). Names of statics and locals are reconstructions.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Priority of a packet player's voices (SNDVOICEI_alloc).
enum
{
    kPacketPlayPriority = 101
};

/// Volume and level scale: 127 is full.
#define SND_LEVEL_TO_FLOAT (1.0f / 127.0f)

/// Volume envelope of a voice without one: a single segment held at full volume forever.
#define SND_ENVELOPE_FULL_VOLUME  (127 << 16)
#define SND_ENVELOPE_HOLD_FOREVER 0x7FFFFFFF

/// The packet players' state.
SNDPACKETSTATE sndpps;

/**
  \brief Creates a packet player in client memory.
  \param preleasefunc  Called with a packet's first sample pointer and pclientdata when the packet is played.
  \param pframesfunc   Called with the handle, a frame count and pclientdata as the platform plays frames.
  \param pclientdata   Passed to the callbacks.
  \param pmem          Memory of the player (SNDPKTPLAY_overhead bytes for the packets wanted).
  \param memsize       Its size; decides how many packets the player can hold.
  \return              The packet player handle, or kSndErrorNoMemory when every slot is in use.
*/
// 0x8317A940
int SNDPKTPLAY_create(void (*preleasefunc)(void *, void *), void (*pframesfunc)(int, int, void *), void *pclientdata,
                      void *pmem, int memsize)
{
    SNDSYS_entercritical();

    for (int packetinstancehandle = 0; packetinstancehandle < sndgs.sso.set.maxstreams; ++packetinstancehandle)
    {
        if (sndpps.ppc[packetinstancehandle] == NULL)
        {
            SNDPACKETCHAN *ppc = static_cast<SNDPACKETCHAN *>(pmem);

            ppc->preleasefunc = preleasefunc;
            ppc->pframesfunc = pframesfunc;
            ppc->pclientdata = pclientdata;
            // The struct holds the first entry; the rest of the memory holds the others.
            ppc->maxpackets = static_cast<short>((memsize - sizeof(SNDPACKETCHAN)) / sizeof(SNDPACKETENTRY));
            ppc->shandle = -1;
            sndpps.ppc[packetinstancehandle] = ppc;

            SNDSYS_leavecritical();
            return packetinstancehandle;
        }
    }

    SNDSYS_leavecritical();
    return kSndErrorNoMemory;
}

/**
  \brief Starts a packet player: resets its ring, allocates and sets up its voices and starts the platform voice.
         Retries with new voices while the platform fails to play.
  \param packetinstancehandle  The packet player.
  \param pssf                  Format of the packets to come.
  \param pssa                  Sample attributes (detune, volume, channel azimuths, per-channel side data).
  \param pspo                  Play options; the time multiplier is clamped to 0x800-0x2000 in place.
  \return                      The sound handle, or kSndErrorNoMemory when no voices are free.
*/
// 0x83187730
int SNDPKTPLAY_start(int packetinstancehandle, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa, SNDPLAYOPTS *pspo)
{
    // Time stretch works between half and double speed.
    if (pspo->timemult > 0x2000)
        pspo->timemult = 0x2000;
    else if (pspo->timemult < 0x800)
        pspo->timemult = 0x800;

    int numchannels = pssf->channels;
    SNDPACKETCHAN *ppc = sndpps.ppc[packetinstancehandle];

    ppc->sampleformat = *pssf;
    ppc->lastpackethandle = 0;
    ppc->outstandingframes = 0;
    ppc->outstandingplatformframes = 0;
    ppc->masterCurrentPacket = 0;
    ppc->masterReleasePacket = 0;
    ppc->submitpacket = 0;
    ppc->releasepacket = 0;
    for (int chan = 0; chan < ppc->sampleformat.channels; ++chan)
    {
        ppc->numPacketsProcessed[chan] = 0;
        ppc->outstandingpackets[chan] = 0;
        ppc->playpacket[chan] = 0;
        ppc->ptsdata[chan] = pssa->ptsdata[chan];
    }

    for (;;)
    {
        int shandle;
        int voice = SNDVOICEI_alloc(numchannels, kPacketPlayPriority, &shandle, 0, sndgs.sso.set.voicesmaincpu);
        if (voice < 0)
            break;

        ppc->shandle = shandle;

        // The master channel (whose played packets release the ring entries) is the one on the highest voice.
        int highestvoice = -1;
        int masterchan = -1;
        for (int chan = 0; chan < pssf->channels; ++chan)
        {
            if (sndgs.chan[voice].voices[chan] > highestvoice)
            {
                highestvoice = sndgs.chan[voice].voices[chan];
                masterchan = chan;
            }
        }
        ppc->masterpacketchan = static_cast<signed char>(masterchan);

        CHANPUB *pChan = &sndgs.chan[voice];
        pChan->sustainend = -1;
        pChan->frames = 0;
        pChan->samplerate = pssf->samplerate;
        pChan->samplerep = pssf->samplerep;
        pChan->numchan = pssf->channels;
        if (pssf->channels == 1)
            pChan->azimuth = pspo->azimuth;
        else
            Snd9::Util::SetDefaultAzimuths(pChan);
        pChan->builtinazimuth = 0;
        pChan->bhandle = -1;
        pChan->initialdetune = pssa->detune;
        pChan->progpitch = pspo->pitchmult;
        pChan->progfxlevel = pspo->fxlevel0;
        pChan->pFxVolume[0].fxLevel = pspo->fxlevel0 * SND_LEVEL_TO_FLOAT;
        pChan->patchkey = 0;
        pChan->ismaster = 0;
        pChan->ppitchlfo = NULL;
        pChan->programmedVol = pspo->vol * SND_LEVEL_TO_FLOAT;

        for (int chan = 0; chan < pssf->channels; ++chan)
        {
            // Each channel's azimuth relative to its default position for this channel count.
            pChan->azimuthOffsets[chan] =
                static_cast<unsigned short>(pssa->azimuth[chan] - sndgs.srcchancfg3d[pssf->channels - 1][chan]);

            CHANPUB *pVoice = &sndgs.chan[pChan->voices[chan]];
            pVoice->drylevel = pspo->drylevel;
            pVoice->builtinvol = pssa->vol;
            pVoice->fadePer100Hz = 0.0f;
            pVoice->pvoltable = NULL;
            pVoice->programmedVol = pChan->programmedVol;
            pVoice->numenvelopes = 1;
            pVoice->finalvol = pVoice->programmedVol;
            pVoice->releaseenvelope = 0;
            pVoice->curenvelope = 0;
            pVoice->envvol = SND_ENVELOPE_FULL_VOLUME;
            pVoice->envduration = SND_ENVELOPE_HOLD_FOREVER;
            pVoice->envpertick = 0;
            pVoice->paenvelope = NULL;
            pVoice->pvollfo = NULL;
            if (chan == kOutputLfe)
                pVoice->isLfe = 1;
            else
                pVoice->isLfe = 0;
        }

        for (int chan = 0; chan < pssf->channels; ++chan)
            sndgs.chan[pChan->voices[chan]].azimuth += pChan->azimuthOffsets[chan];

        pChan->detunepitch = 0;
        iSNDcalcpitch(voice);

        int result = SNDPLATFORM_packetplay(voice, pspo->timemult, pspo->lowpasscutoff, pspo->highpasscutoff, pssa);
        if (result >= 0)
            return ppc->shandle;

        for (int i = 0; i < numchannels; ++i)
            SNDVOICEI_free(sndgs.chan[voice].voices[i]);
        ppc->shandle = result;
    }

    ppc->shandle = kSndErrorNoMemory;
    return ppc->shandle;
}

/**
  \brief Queues a packet on a packet player.
  \param packetinstancehandle  The packet player.
  \param psp                   The packet; its sample memory stays the client's until the release callback.
  \return                      The packet's handle, or kSndErrorFull when a channel's ring is full.
*/
// 0x8312CC90
int SNDPKTPLAY_submit(int packetinstancehandle, SNDPACKET *psp)
{
    SNDPACKETCHAN *ppc = sndpps.ppc[packetinstancehandle];

    for (int chan = 0; chan < ppc->sampleformat.channels; ++chan)
    {
        if (ppc->outstandingpackets[chan] >= ppc->maxpackets - 1)
            return kSndErrorFull;
    }

    SNDPACKETENTRY *pe = &ppc->pe[ppc->submitpacket];
    pe->numframes = psp->numframes;
    pe->continuation = psp->continuation;
    pe->handle = ppc->lastpackethandle;
    for (int chan = 0; chan < ppc->sampleformat.channels; ++chan)
    {
        pe->psamples[chan] = psp->psamples[chan];
        ++ppc->outstandingpackets[chan];
    }

    ppc->outstandingframes += psp->numframes;
    int packethandle = ppc->lastpackethandle++;
    ++ppc->submitpacket;
    if (ppc->submitpacket >= ppc->maxpackets)
        ppc->submitpacket = 0;
    return packethandle;
}

/**
  \brief Returns how many more packets a packet player can take.
  \param packetinstancehandle  The packet player.
  \return                      Free ring entries of its fullest channel.
*/
// 0x8312CDC8
int SNDPKTPLAY_submitspace(int packetinstancehandle)
{
    int maxoutstanding = 0;
    SNDPACKETCHAN *ppc = sndpps.ppc[packetinstancehandle];

    for (int chan = 0; chan < ppc->sampleformat.channels; ++chan)
    {
        if (ppc->outstandingpackets[chan] >= maxoutstanding)
            maxoutstanding = ppc->outstandingpackets[chan];
    }

    return ppc->maxpackets - maxoutstanding - 1;
}

/**
  \brief Returns the frames a packet player has not played yet: queued in packets plus handed to the platform.
  \param packetinstancehandle  The packet player.
  \return                      The frame count.
*/
// 0x8312CE30
int SNDPKTPLAY_framesoutstanding(int packetinstancehandle)
{
    return sndpps.ppc[packetinstancehandle]->outstandingplatformframes + sndpps.ppc[packetinstancehandle]->outstandingframes;
}

/**
  \brief Stops a packet player's sound, makes its pending callbacks and frees its per-channel side data.
  \param packetinstancehandle  The packet player.
  \return                      0.
*/
// 0x83187B70
int SNDPKTPLAY_stop(int packetinstancehandle)
{
    SNDPACKETCHAN *ppc = sndpps.ppc[packetinstancehandle];

    SNDstop(ppc->shandle);
    SNDPKTPLAYI_flushcallbackdata();
    ppc->shandle = -1;

    for (int chan = 0; chan < ppc->sampleformat.channels; ++chan)
    {
        if (ppc->ptsdata[chan] != NULL)
            SNDMEMI_free(ppc->ptsdata[chan]);
    }

    return 0;
}

/**
  \brief Destroys a packet player (frees its slot; the memory stays the client's).
  \param packetinstancehandle  The packet player.
  \return                      0.
*/
// 0x8317AA70
int SNDPKTPLAY_destroy(int packetinstancehandle)
{
    SNDSYS_entercritical();
    sndpps.ppc[packetinstancehandle] = NULL;
    SNDSYS_leavecritical();
    return 0;
}

/**
  \brief Mixer side: takes the next packet of one channel. When every channel has gone past the oldest packet,
         that packet's release callback is queued; when every channel has started the current master packet, its
         frames move from queued to platform.
  \param packetinstancehandle  The packet player.
  \param chan                  The channel.
  \param pframes               Receives the packet's frame count.
  \param pcontinuation         Receives its continuation flag (-1 or 0).
  \return                      The channel's samples, (void *)-1 for a packet without samples on this channel, or
                               NULL when the channel has no packet.
*/
// 0x8312CE58
void *SNDPKTPLAYI_get(int packetinstancehandle, int chan, int *pframes, int *pcontinuation)
{
    int newcurrent = 1;
    int release = 1;
    SNDPACKETCHAN *ppc = sndpps.ppc[packetinstancehandle];

    for (int i = 0; i < ppc->sampleformat.channels; ++i)
    {
        if (ppc->numPacketsProcessed[i] <= ppc->masterReleasePacket)
            release = 0;
    }

    if (release)
    {
        SNDPACKETENTRY *pReleased = &ppc->pe[ppc->releasepacket];
        if (ppc->preleasefunc != NULL)
        {
            SNDIPACKETCALLBACK *pCallback = &sndpps.spcb[sndpps.callbackindex];
            pCallback->type = kPacketCallbackRelease;
            pCallback->chan = static_cast<unsigned short>(packetinstancehandle);
            pCallback->u.psamples = pReleased->psamples[0];
            ++sndpps.callbackindex;
        }
        ++ppc->releasepacket;
        ++ppc->masterReleasePacket;
        if (ppc->releasepacket >= ppc->maxpackets)
            ppc->releasepacket = 0;
    }

    if (ppc->outstandingpackets[chan] == 0)
        return NULL;

    SNDPACKETENTRY *pe = &ppc->pe[ppc->playpacket[chan]];
    *pframes = pe->numframes;
    *pcontinuation = pe->continuation;
    ++ppc->playpacket[chan];
    ++ppc->numPacketsProcessed[chan];

    int i = 0;
    do
    {
        if (ppc->numPacketsProcessed[i] <= ppc->masterCurrentPacket)
            newcurrent = 0;
        ++i;
    } while (newcurrent == 1 && i < ppc->sampleformat.channels);

    if (newcurrent)
    {
        ++ppc->masterCurrentPacket;
        ppc->outstandingframes -= pe->numframes;
        ppc->outstandingplatformframes += pe->numframes;
    }

    if (ppc->playpacket[chan] >= ppc->maxpackets)
        ppc->playpacket[chan] = 0;
    --ppc->outstandingpackets[chan];

    void *psamples = pe->psamples[chan];
    if (psamples == NULL)
        return reinterpret_cast<void *>(-1);
    return psamples;
}

/**
  \brief Platform side: counts frames the platform played; on the master channel queues the frames callback.
  \param packetinstancehandle  The packet player.
  \param chan                  The channel that played them.
  \param frames                How many frames.
*/
// 0x8312D070
void SNDPKTPLAYI_freeframes(int packetinstancehandle, int chan, int frames)
{
    SNDPACKETCHAN *ppc = sndpps.ppc[packetinstancehandle];

    if (chan == ppc->masterpacketchan)
    {
        ppc->outstandingplatformframes -= frames;
        if (ppc->pframesfunc != NULL)
        {
            SNDIPACKETCALLBACK *pCallback = &sndpps.spcb[sndpps.callbackindex];
            pCallback->type = kPacketCallbackFrames;
            pCallback->chan = static_cast<unsigned short>(packetinstancehandle);
            pCallback->u.frames = frames;
            ++sndpps.callbackindex;
        }
    }
}

/**
  \brief Makes the callbacks queued by SNDPKTPLAYI_get and SNDPKTPLAYI_freeframes, then empties the queue.
*/
// 0x8312D0E0
void SNDPKTPLAYI_flushcallbackdata()
{
    for (int i = 0; i < sndpps.callbackindex; ++i)
    {
        SNDIPACKETCALLBACK *pCallback = &sndpps.spcb[i];
        SNDPACKETCHAN *ppc = sndpps.ppc[pCallback->chan];

        if (pCallback->type == kPacketCallbackFrames)
            ppc->pframesfunc(pCallback->chan, pCallback->u.frames, ppc->pclientdata);
        else
            ppc->preleasefunc(pCallback->u.psamples, ppc->pclientdata);
    }

    sndpps.callbackindex = 0;
}
