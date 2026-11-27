// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 bank patches: parsing a patch's timbres (SNDI_parsetimbre) and playing them (SNDBANKI_playpatch,
/// SNDBANKI_playtimbre), with the patch key that ties the sounds of one patch together.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name comes from the Skate 2 rwaudiocore module file list (4.04.00 lists stpparse.cpp; UNPROVEN for
/// 3.02.00), its position checked against the bulk unit's alphabetical emission order (.data: snddefaultenvelope
/// follows sst.cpp's gEndChunkId). Names of parameters and locals are reconstructions.

#include <string.h>
#include "snd/sndo.h"
#include "sndcmn.h"

/// ENVELOPE::duration of a segment that holds forever.
#define SND_ENVELOPE_HOLD_FOREVER 0x7FFFFFFF

/// Most timbres of one patch that can play at once (the size of SNDBANKI_playpatch's handle list in the binary).
enum
{
    kMaxPatchTimbres = 12
};

/// Envelope of a timbre without one: full volume, held forever.
ENVELOPE snddefaultenvelope = {SND_ENVELOPE_HOLD_FOREVER, 127};

/**
  \brief A new patch key: the next value (1 to 255, wrapping) that no playing sound uses.
  \return  The key.
*/
// 0x8312E2C8
int SNDBANKI_findfreekey()
{
    static unsigned char lastkey;
    // A restart, not a flag: the binary jumps straight back to the next key (_tests/strip97_v1.py).
nextkey:
    if (++lastkey == 0)
    {
        lastkey = 1;
    }
    for (int chan = 0; chan < sndgs.voicestotal; ++chan)
    {
        if (sndgs.chan[chan].status != kChanStatusFree && sndgs.chan[chan].patchkey == lastkey)
        {
            goto nextkey;
        }
    }
    return lastkey;
}

/**
  \brief Reads one timbre of a patch: its tags, from *ppData on, until the end of the timbre or of the data, into a
         patch header (tags not given take their defaults).
  \param ppData   The read position; moved past the timbre.
  \param pTimbre  Receives the timbre.
  \return         1 when another timbre follows, 0 after the last.
*/
// 0x8312E348
int SNDI_parsetimbre(void **ppData, SNDIPATCHHEADER *pTimbre)
{
    SNDTAGINFO info;
    int tagval[kSndNumBasicTags];
    int azimuthoffset[6] = {0};
    int exttagval[kSndNumExtendedTags];
    void *tagptr[kSndNumBasicTags];
    void *exttagptr[kSndNumExtendedTags];
    int moretimbres = 0;

    info.ptag = static_cast<unsigned char *>(*ppData);
    pTimbre->ptimbre = *ppData;
    for (int tag = 0; tag < kSndNumBasicTags; ++tag)
    {
        tagptr[tag] = 0;
    }
    for (int chan = 0; chan < 6; ++chan)
    {
        pTimbre->ptimestretchdata[chan] = 0;
        pTimbre->timestretchsize[chan] = 0;
    }

    // Defaults.
    tagval[kSndTagVelMin] = 0;
    tagval[kSndTagVelMax] = 127;
    tagval[kSndTagKeyMin] = 0;
    tagval[kSndTagKeyMax] = 127;
    tagval[kSndTagPriority] = 0;
    tagval[kSndTagBaseKey] = 60;
    tagval[kSndTagReleaseEnvelope] = -1;
    tagval[kSndTagNumEnvelopes] = 1;
    tagval[kSndTagPan] = 64;
    tagval[kSndTagRandPan] = 0;
    tagval[kSndTagVol] = 127;
    tagval[kSndTagRandVol] = 0;
    tagval[kSndTagDetune] = 0;
    tagval[kSndTagRandDetune] = 0;
    tagval[kSndTagVolTable] = 0;
    tagval[kSndTagFxLevel0] = 0;
    tagval[kSndTagEnvelope] = 0;
    tagval[kSndTagLoopOffset0] = 0;
    tagval[kSndTagInitialEnvVol] = 127;
    tagval[kSndTagLfoVol] = 0;
    tagval[kSndTagLfoVolLength] = 0;
    tagval[kSndTagLfoVolRand] = 0;
    tagval[kSndTagLfoPitch] = 0;
    tagval[kSndTagLfoPitchLength] = 0;
    tagval[kSndTagLfoPitchDepth] = 0;
    tagval[kSndTagLfoPitchRand] = 0;
    tagval[kSndTagMasterRandDetune] = 0;
    tagval[kSndTagPanMult] = 1;
    tagval[kSndTagLoopOffset1] = 0;
    tagval[kSndTagLoopOffset2] = 0;
    tagval[kSndTagLoopOffset3] = 0;
    tagval[kSndTagLoopOffset4] = 0;
    tagval[kSndTagLoopOffset5] = 0;
    exttagval[kSndTagPlatformVer - kSndTagFirstExtended] = 0;
    exttagval[kSndTagNumChan - kSndTagFirstExtended] = 1;
    exttagval[kSndTagSampleRate - kSndTagFirstExtended] = 44100;
    exttagval[kSndTagTotalFrames - kSndTagFirstExtended] = 0;
    exttagval[kSndTagSustainStart - kSndTagFirstExtended] = -1;
    exttagval[kSndTagSustainEnd - kSndTagFirstExtended] = -1;
    exttagval[kSndTagSampleOffset0 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagAzimuth0 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagSampleOffset1 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagAzimuth1 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagSampleOffset2 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagAzimuth2 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagSampleOffset3 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagAzimuth3 - kSndTagFirstExtended] = 0;
    pTimbre->numuserdata = 0;
    exttagval[kSndTagSampleOffset4 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagAzimuth4 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagSampleOffset5 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagAzimuth5 - kSndTagFirstExtended] = 0;
    exttagval[kSndTagSampleRep - kSndTagFirstExtended] = 10;

    while (SNDI_gettag(&info))
    {
        int tag = info.tagtype;
        if (tag < kSndNumBasicTags)
        {
            tagval[tag] = info.tagval;
            tagptr[tag] = info.tagptr;
            if (tag == kSndTagUserData)
            {
                pTimbre->puserdata[pTimbre->numuserdata] = info.tagptr;
                pTimbre->userdatasize[pTimbre->numuserdata] = info.tagsize;
                ++pTimbre->numuserdata;
            }
        }
        else if (static_cast<unsigned int>(tag - kSndTagFirstExtended) <= kSndNumExtendedTags - 1)
        {
            unsigned int ext = tag - kSndTagFirstExtended;
            exttagval[ext] = info.tagval;
            exttagptr[ext] = info.tagptr;
            // Time-stretch data stays in the patch.
            if (tag == kSndTagTimeStretch0)
            {
                pTimbre->ptimestretchdata[0] = info.tagptr;
                pTimbre->timestretchsize[0] = static_cast<unsigned short>(info.tagsize);
            }
            else if (tag == kSndTagTimeStretch1)
            {
                pTimbre->ptimestretchdata[1] = info.tagptr;
                pTimbre->timestretchsize[1] = static_cast<unsigned short>(info.tagsize);
            }
            else if (tag == kSndTagTimeStretch2)
            {
                pTimbre->ptimestretchdata[2] = info.tagptr;
                pTimbre->timestretchsize[2] = static_cast<unsigned short>(info.tagsize);
            }
            else if (tag == kSndTagTimeStretch3)
            {
                pTimbre->ptimestretchdata[3] = info.tagptr;
                pTimbre->timestretchsize[3] = static_cast<unsigned short>(info.tagsize);
            }
            else if (tag == kSndTagTimeStretch4)
            {
                pTimbre->ptimestretchdata[4] = info.tagptr;
                pTimbre->timestretchsize[4] = static_cast<unsigned short>(info.tagsize);
            }
            else if (tag == kSndTagTimeStretch5)
            {
                pTimbre->ptimestretchdata[5] = info.tagptr;
                pTimbre->timestretchsize[5] = static_cast<unsigned short>(info.tagsize);
            }
        }
        else if (tag == kSndTagEndOfTimbre)
        {
            moretimbres = 1;
            break;
        }
    }

    pTimbre->velmin = static_cast<signed char>(tagval[kSndTagVelMin]);
    pTimbre->velmax = static_cast<signed char>(tagval[kSndTagVelMax]);
    pTimbre->keymin = static_cast<signed char>(tagval[kSndTagKeyMin]);
    pTimbre->keymax = static_cast<signed char>(tagval[kSndTagKeyMax]);
    pTimbre->priority = static_cast<signed char>(tagval[kSndTagPriority]);
    pTimbre->basekey = static_cast<signed char>(tagval[kSndTagBaseKey]);
    pTimbre->releaseenvelope = static_cast<signed char>(tagval[kSndTagReleaseEnvelope]);
    pTimbre->numenvelopes = static_cast<signed char>(tagval[kSndTagNumEnvelopes]);
    pTimbre->pan = static_cast<signed char>(tagval[kSndTagPan]);
    pTimbre->randpan = static_cast<signed char>(tagval[kSndTagRandPan]);
    pTimbre->vol = static_cast<signed char>(tagval[kSndTagVol]);
    pTimbre->randvol = static_cast<signed char>(tagval[kSndTagRandVol]);
    pTimbre->detune = static_cast<short>(tagval[kSndTagDetune]);
    pTimbre->randdetune = static_cast<short>(tagval[kSndTagRandDetune]);
    // Table, envelope and LFO tags: the data's address plus the tag's value.
    pTimbre->pvoltable = static_cast<char *>(tagptr[kSndTagVolTable]) + tagval[kSndTagVolTable];
    pTimbre->fxlevel0 = static_cast<signed char>(tagval[kSndTagFxLevel0]);
    if (tagptr[kSndTagEnvelope])
        pTimbre->penvelope = static_cast<char *>(tagptr[kSndTagEnvelope]) + tagval[kSndTagEnvelope];
    else
        pTimbre->penvelope = &snddefaultenvelope;
    pTimbre->loopoffset[0] = tagval[kSndTagLoopOffset0];
    pTimbre->initialenvvol = static_cast<signed char>(tagval[kSndTagInitialEnvVol]);
    pTimbre->loopoffset[1] = tagval[kSndTagLoopOffset1];
    pTimbre->lfovollength = static_cast<unsigned char>(tagval[kSndTagLfoVolLength]);
    pTimbre->lfovolrand = static_cast<signed char>(tagval[kSndTagLfoVolRand]);
    pTimbre->lfopitchdepth = static_cast<short>(tagval[kSndTagLfoPitchDepth]);
    pTimbre->loopoffset[2] = tagval[kSndTagLoopOffset2];
    pTimbre->plfovol = static_cast<char *>(tagptr[kSndTagLfoVol]) + tagval[kSndTagLfoVol];
    pTimbre->loopoffset[3] = tagval[kSndTagLoopOffset3];
    pTimbre->lfopitchrand = static_cast<unsigned char>(tagval[kSndTagLfoPitchRand]);
    pTimbre->masterranddetune = static_cast<short>(tagval[kSndTagMasterRandDetune]);
    pTimbre->panmult = static_cast<signed char>(tagval[kSndTagPanMult]);
    pTimbre->samplerate = static_cast<unsigned short>(exttagval[kSndTagSampleRate - kSndTagFirstExtended]);
    pTimbre->loopoffset[4] = tagval[kSndTagLoopOffset4];
    pTimbre->numchan = static_cast<signed char>(exttagval[kSndTagNumChan - kSndTagFirstExtended]);
    pTimbre->plfopitch = static_cast<char *>(tagptr[kSndTagLfoPitch]) + tagval[kSndTagLfoPitch];
    pTimbre->loopoffset[5] = tagval[kSndTagLoopOffset5];
    pTimbre->platformver = static_cast<signed char>(exttagval[kSndTagPlatformVer - kSndTagFirstExtended]);
    pTimbre->lfopitchlength = static_cast<unsigned char>(tagval[kSndTagLfoPitchLength]);
    pTimbre->totalframes = exttagval[kSndTagTotalFrames - kSndTagFirstExtended];
    pTimbre->samplerep = static_cast<unsigned char>(exttagval[kSndTagSampleRep - kSndTagFirstExtended]);
    pTimbre->sustainstart = exttagval[kSndTagSustainStart - kSndTagFirstExtended];
    pTimbre->sustainend = exttagval[kSndTagSustainEnd - kSndTagFirstExtended];
    pTimbre->sampleoffset[0] = exttagval[kSndTagSampleOffset0 - kSndTagFirstExtended];
    azimuthoffset[0] = exttagval[kSndTagAzimuth0 - kSndTagFirstExtended];
    pTimbre->sampleoffset[1] = exttagval[kSndTagSampleOffset1 - kSndTagFirstExtended];
    azimuthoffset[1] = exttagval[kSndTagAzimuth1 - kSndTagFirstExtended];
    pTimbre->sampleoffset[2] = exttagval[kSndTagSampleOffset2 - kSndTagFirstExtended];
    azimuthoffset[2] = exttagval[kSndTagAzimuth2 - kSndTagFirstExtended];
    pTimbre->sampleoffset[3] = exttagval[kSndTagSampleOffset3 - kSndTagFirstExtended];
    azimuthoffset[3] = exttagval[kSndTagAzimuth3 - kSndTagFirstExtended];
    pTimbre->sampleoffset[4] = exttagval[kSndTagSampleOffset4 - kSndTagFirstExtended];
    azimuthoffset[4] = exttagval[kSndTagAzimuth4 - kSndTagFirstExtended];
    pTimbre->sampleoffset[5] = exttagval[kSndTagSampleOffset5 - kSndTagFirstExtended];
    azimuthoffset[5] = exttagval[kSndTagAzimuth5 - kSndTagFirstExtended];

    // Each channel's azimuth: the default source azimuth of the channel count plus the timbre's offset.
    for (int chan = 0; chan < pTimbre->numchan; ++chan)
    {
        pTimbre->azimuth[chan] =
            static_cast<unsigned short>(sndgs.srcchancfg3d[pTimbre->numchan - 1][chan] + azimuthoffset[chan]);
    }

    *ppData = info.ptag;
    return moretimbres;
}

/**
  \brief Plays one timbre of a patch: allocates its voices, sets the sound's pan, detune, volume, envelope, LFOs,
         pitch and azimuths and each voice's volume and effect levels, then starts it on the platform. When the
         platform cannot play it, the voices are freed and the timbre is tried again on new ones.
  \param bhandle       The bank.
  \param patnum        The patch number in the bank.
  \param pSampleData   Base of the timbre's sample offsets (the bank).
  \param pOpts         The play options.
  \param pTimbre       The timbre (SNDI_parsetimbre).
  \param keynum        The key played (detunes by 100 cents per key from the timbre's base key).
  \param velocity      The velocity (scales the volume, 127 = full).
  \param masterdetune  The patch's random detune, in cents.
  \return              The sound handle, kSndErrorNoMemory when no voices are left.
*/
// 0x83189030
int SNDBANKI_playtimbre(int bhandle, int patnum, void *pSampleData, SNDPLAYOPTS *pOpts, SNDIPATCHHEADER *pTimbre,
                        int keynum, int velocity, int masterdetune)
{
    int shandle = kSndErrorNoMemory;
    int fxlevel = pOpts->fxlevel0;
    for (;;)
    {
        int chan = SNDVOICEI_alloc(pTimbre->numchan, pTimbre->priority, &shandle, 0, sndgs.sso.set.voicesmaincpu);
        if (chan < 0)
        {
            break;
        }

        CHANPUB *pChan = &sndgs.chan[chan];
        int pan = pTimbre->pan;
        if (pTimbre->randpan)
        {
            pan += randrange(pTimbre->randpan);
            if (pan < 0)
                pan = 0;
            else if (pan > 127)
                pan = 127;
        }
        pChan->builtinazimuth = sndpantoazimuthtab[pan];

        // Detune in cents: the timbre's, the key's distance from the base key, the patch's random detune and the
        // timbre's random detune.
        pChan->initialdetune = pTimbre->detune;
        pChan->initialdetune = static_cast<short>(100 * (keynum - pTimbre->basekey) + pChan->initialdetune);
        if (masterdetune)
        {
            pChan->initialdetune = static_cast<short>(pChan->initialdetune + masterdetune);
        }
        if (pTimbre->randdetune)
        {
            pChan->initialdetune = static_cast<short>(pChan->initialdetune + randrange(pTimbre->randdetune));
        }

        int vol = pTimbre->vol;
        if (pTimbre->randvol)
        {
            vol += randrange(pTimbre->randvol);
        }
        if (vol > 127)
            vol = 127;
        else if (vol < 0)
            vol = 0;

        pChan->paenvelope = static_cast<ENVELOPE *>(pTimbre->penvelope);
        pChan->envvol = pTimbre->initialenvvol << 16;
        vol = vol * velocity / 127;
        pChan->envduration = pChan->paenvelope[0].duration;
        if (pChan->envduration < 0)
        {
            pChan->envduration = SND_ENVELOPE_HOLD_FOREVER;
        }
        // envvol has 16 fraction bits.
        pChan->envpertick = ((pChan->paenvelope[0].targetvol << 16) - pChan->envvol) / pChan->envduration;

        pChan->ppitchlfo = static_cast<SCALINGTABLE *>(pTimbre->plfopitch);
        pChan->pitchlfolength = pTimbre->lfopitchlength;
        pChan->pitchlfodepth = pTimbre->lfopitchdepth;
        // Random start positions of the LFOs (binary: the volume LFO's is taken modulo lfovolrand, the pitch LFO's
        // modulo lfopitchlength).
        if (pTimbre->lfovolrand)
            pChan->curvollfoentry = static_cast<unsigned char>(iSNDrandom() % pTimbre->lfovolrand);
        else
            pChan->curvollfoentry = 0;
        if (pTimbre->lfopitchrand)
            pChan->curpitchlfoentry = static_cast<unsigned char>(iSNDrandom() % pTimbre->lfopitchlength);
        else
            pChan->curpitchlfoentry = 0;

        pChan->timemult = pOpts->timemult;
        pChan->detunepitch = 0;
        pChan->progpitch = pOpts->pitchmult;
        iSNDcalcpitch(chan);

        pChan->bhandle = static_cast<short>(bhandle);
        pChan->patnum = static_cast<unsigned short>(patnum);
        pChan->sustainend = pTimbre->sustainend;
        pChan->frames = pTimbre->totalframes;
        pChan->samplerate = pTimbre->samplerate;
        pChan->samplerep = pTimbre->samplerep;
        pChan->numchan = pTimbre->numchan;

        float programmedVol = pOpts->vol * (1.0f / 127.0f);
        for (int channel = 0; channel < pTimbre->numchan; ++channel)
        {
            pChan->azimuthOffsets[channel] = static_cast<unsigned short>(
                pTimbre->azimuth[channel] - sndgs.srcchancfg3d[pTimbre->numchan - 1][channel]);
            int voice = pChan->voices[channel];
            CHANPUB *pVoice = &sndgs.chan[voice];
            pVoice->builtinvol = static_cast<signed char>(vol);
            pVoice->programmedVol = programmedVol;
            pVoice->drylevel = pOpts->drylevel;
            pVoice->fadePer100Hz = 0.0f;
            pVoice->pvoltable = static_cast<SCALINGTABLE *>(pTimbre->pvoltable);
            pVoice->numenvelopes = pTimbre->numenvelopes;
            pVoice->curenvelope = 0;
            pVoice->releaseenvelope = pTimbre->releaseenvelope;
            pVoice->envvol = pChan->envvol;
            pVoice->envduration = pChan->envduration;
            pVoice->envpertick = pChan->envpertick;
            pVoice->paenvelope = pChan->paenvelope;
            pVoice->vollfolength = pTimbre->lfovollength;
            pVoice->curvollfoentry = pChan->curvollfoentry;
            pVoice->pvollfo = static_cast<SCALINGTABLE *>(pTimbre->plfovol);
            iSNDcalcvol(voice);
            if (channel == kOutputLfe)
                pVoice->isLfe = 1;
            else
                pVoice->isLfe = 0;
        }

        if (pTimbre->numchan == 1)
        {
            pChan->azimuth =
                static_cast<unsigned short>(pChan->azimuthOffsets[0] + pOpts->azimuth + pChan->builtinazimuth);
        }
        else
        {
            // Several channels: the default spacing of the channel count plus each channel's offset.
            const unsigned char *pSpacings = Snd9::gAzimuthSpacingsLut[pTimbre->numchan - 1];
            for (int channel = 0; channel < pTimbre->numchan; ++channel)
            {
                CHANPUB *pVoice = &sndgs.chan[pChan->voices[channel]];
                pVoice->azimuth = static_cast<unsigned short>(pSpacings[channel] << 8);
                pVoice->azimuth = static_cast<unsigned short>(pVoice->azimuth + pChan->azimuthOffsets[channel]);
            }
        }

        float fxLevel = fxlevel * (1.0f / 127.0f);
        for (int channel = 0; channel < pTimbre->numchan; ++channel)
        {
            CHANPUB *pVoice = &sndgs.chan[pChan->voices[channel]];
            pVoice->progfxlevel = static_cast<signed char>(fxlevel);
            for (int bus = 0; bus < Snd9::gMaxFxBuses; ++bus)
            {
                pVoice->pFxVolume[bus].fxLevel = fxLevel;
            }
        }

        if (SNDPLATFORM_playtimbre(pTimbre, pSampleData, chan, pOpts->lowpasscutoff, pOpts->highpasscutoff) >= 0)
        {
            break;
        }

        for (int channel = 0; channel < pTimbre->numchan; ++channel)
        {
            SNDVOICEI_free(sndgs.chan[chan].voices[channel]);
        }
        shandle = kSndErrorNoMemory;
    }
    return shandle;
}

/**
  \brief Plays a bank patch: every timbre whose key and velocity range holds the play options' key and velocity.
         The sounds of a patch with several timbres share a new patch key (the last one started is the master);
         when a timbre fails, the sounds already started are stopped.
  \param pBank    Base of the timbres' sample offsets; NULL for the patch itself.
  \param pPatch   The patch.
  \param bhandle  The bank.
  \param patnum   The patch number in the bank.
  \param pOpts    The play options.
  \return         The handle of the last sound started, kSndErrorParam without a patch, kSndErrorNoMemory when no
                  timbre plays, or the failing timbre's error.
*/
// 0x83189670
int SNDBANKI_playpatch(void *pBank, TAGGEDPATCH *pPatch, int bhandle, int patnum, SNDPLAYOPTS *pOpts)
{
    CHANPUB *pMaster = 0;
    int numplayed = 0;
    int detuneset = 0;
    int masterdetune = 0;
    int result = kSndErrorNoMemory;
    if (!pPatch)
    {
        return kSndErrorParam;
    }
    if (!pBank)
    {
        pBank = pPatch;
    }

    int keynum = pOpts->keynum;
    // The timbres follow the patch's "PT" tag; pPatch becomes the read position.
    pPatch = reinterpret_cast<TAGGEDPATCH *>(reinterpret_cast<char *>(pPatch) + 4);
    int velocity = pOpts->velocity;
    int patchkey = SNDBANKI_findfreekey();
    int handles[kMaxPatchTimbres];
    SNDIPATCHHEADER timbre;
    int failed = 0;
    int moretimbres;
    do
    {
        moretimbres = SNDI_parsetimbre(reinterpret_cast<void **>(&pPatch), &timbre);
        // The patch's random detune is taken from its first timbre.
        if (!detuneset)
        {
            if (timbre.masterranddetune)
            {
                masterdetune = randrange(timbre.masterranddetune);
            }
            detuneset = 1;
        }

        if (velocity >= timbre.velmin && velocity <= timbre.velmax && keynum >= timbre.keymin &&
            keynum <= timbre.keymax)
        {
            result = SNDBANKI_playtimbre(bhandle, patnum, pBank, pOpts, &timbre, keynum, velocity, masterdetune);
            if (result < 0)
            {
                failed = 1;
                break;
            }
            handles[numplayed++] = result;
            SNDBANKI_userdatacallback(&timbre, result, kUserDataPlay);
        }
    } while (moretimbres);

    if (!failed)
    {
        // Keep the sounds that still play (a short one may be over already).
        int started = numplayed;
        numplayed = 0;
        for (int i = 0; i < started; ++i)
        {
            if (SNDVOICEI_get(handles[i]) >= 0)
            {
                handles[numplayed++] = handles[i];
            }
        }

        if (numplayed != 0)
        {
            if (numplayed == 1)
            {
                // One sound: no patch key.
                int chan = SNDVOICEI_get(handles[0]);
                if (chan >= 0)
                {
                    CHANPUB *pChan = &sndgs.chan[chan];
                    pChan->patchkey = 0;
                    pChan->ismaster = 0;
                }
            }
            else
            {
                for (int i = 0; i < numplayed; ++i)
                {
                    int chan = SNDVOICEI_get(handles[i]);
                    if (chan >= 0)
                    {
                        pMaster = &sndgs.chan[chan];
                        pMaster->patchkey = static_cast<unsigned char>(patchkey);
                        pMaster->ismaster = 0;
                    }
                }
                pMaster->ismaster = 1;
            }
            return result;
        }
    }

    // No sound plays, or a timbre failed: stop the sounds started.
    for (int i = 0; i < numplayed; ++i)
    {
        SNDstop(handles[i]);
    }
    return result;
}
