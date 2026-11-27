// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The SND9 servers: the variable timer service, the critical section, and the 100 Hz server that steps every
/// playing channel's LFOs, fade and volume envelope.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// SNDSYSI_variabletimerservice and SNDSYSI_100hzserver are in the Skate 2 sserver.cpp; SNDSYS_entercritical and
/// SNDSYS_leavecritical were placed here by the bulk unit's emission order (UNPROVEN).

#include "snd/sndo.h"
#include "sndcmn.h"

/// Duration of an envelope segment that never ends.
#define SND_ENVELOPE_HOLD_FOREVER 0x7FFFFFFF

/**
  \brief Calls every client of the variable timer (Snd9::Util::AddVariableTimerClient).
*/
// 0x8312D450
void SNDSYSI_variabletimerservice()
{
    CListDNode *pNode = Snd9::gVariableTimerList.GetHead();
    while (pNode)
    {
        // A client may remove itself: take the next node first.
        CListDNode *pNext = pNode->GetNext();
        Snd9::VariableTimerClient *pClient = reinterpret_cast<Snd9::VariableTimerClient *>(pNode);
        pClient->pClientFunc(pClient->pClientData);
        pNode = pNext;
    }
}

/**
  \brief Enters the sound system's critical section (the audio core system's lock).
*/
// 0x83167490
void SNDSYS_entercritical()
{
    rw::audio::core::System::GetInstance()->Lock();
}

/**
  \brief Leaves the sound system's critical section.
*/
// 0x831674C0
void SNDSYS_leavecritical()
{
    rw::audio::core::System::GetInstance()->Unlock();
}

/**
  \brief The 100 Hz server: counts the audio tick, calls the 100 Hz clients, then for every playing channel steps
         the pitch and volume LFOs, the fade (stopping the sound when it fades below silence) and the volume
         envelope (stopping the sound after its last segment), and pushes changed pitch and volume to the voices.
*/
// 0x83187C08
void SNDSYSI_100hzserver()
{
    ++sndgs.audiotick;

    for (int client = 0; client < sndgs.numserverclients100hz; ++client)
    {
        sndgs.serverclient100hz[client]();
    }

    for (int chan = 0; chan < sndgs.voicestotal; ++chan)
    {
        CHANPUB *pChan = &sndgs.chan[chan];
        if (pChan->status != kChanStatusPlaying)
        {
            continue;
        }

        if (pChan->handle >= 0 && pChan->ppitchlfo != NULL)
        {
            if (++pChan->curpitchlfoentry >= pChan->pitchlfolength)
            {
                pChan->curpitchlfoentry = 0;
            }
            pChan->detunepitch = 0;
            iSNDcalcpitch(chan);
            SNDPLATFORM_setpitch(chan);
        }

        int volChanged = 0;
        if (pChan->pvollfo != NULL)
        {
            volChanged = 1;
            if (++pChan->curvollfoentry >= pChan->vollfolength)
            {
                pChan->curvollfoentry = 0;
            }
        }

        if (pChan->fadePer100Hz != 0.0f)
        {
            pChan->programmedVol += pChan->fadePer100Hz;
            volChanged = 1;

            // The fade ends once it reaches its target from either side.
            if (pChan->fadePer100Hz < 0.0f)
            {
                if (pChan->programmedVol <= pChan->fadeTargetVol)
                {
                    pChan->programmedVol = pChan->fadeTargetVol;
                    pChan->fadePer100Hz = 0.0f;
                }
            }
            else if (pChan->programmedVol >= pChan->fadeTargetVol)
            {
                pChan->programmedVol = pChan->fadeTargetVol;
                pChan->fadePer100Hz = 0.0f;
            }

            if (pChan->programmedVol < 0.0f)
            {
                SNDstop(pChan->handle);
                continue;
            }
        }

        int envStep = pChan->envpertick;
        --pChan->envduration;
        if (envStep != 0)
        {
            volChanged = 1;
            pChan->envvol += envStep;
        }

        if (pChan->envduration == 0)
        {
            // The segment is over: start the next one, or stop the sound after the last.
            if (++pChan->curenvelope >= pChan->numenvelopes)
            {
                SNDstop(pChan->handle);
                continue;
            }

            ENVELOPE *pEnvelope = &pChan->paenvelope[pChan->curenvelope];
            pChan->envduration = pEnvelope->duration;
            if (pChan->envduration < 0)
            {
                pChan->envduration = SND_ENVELOPE_HOLD_FOREVER;
            }
            // envvol has 16 fraction bits.
            pChan->envpertick = ((pEnvelope->targetvol << 16) - pChan->envvol) / pChan->envduration;
        }

        if (volChanged)
        {
            iSNDcalcvol(chan);
            Snd9::Hal::SetVol(chan);
        }
    }
}

namespace Snd9 {

// The variable timer's period and clients (SNDSERVER's variable timer; set up by SNDSYS_init). Storage not placed by
// the reconstruction (UNPROVEN that it is this file's).
float gVariableTimerPeriod;
CListDStack gVariableTimerList;

} // namespace Snd9
