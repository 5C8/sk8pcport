// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::UserMusicArbiter: the user music arbiter plug-in's processing: silences its voice while the user
/// plays their own music from the guide, with a one-frame fade when the control changes.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj).
/// The file name and SourceScaling's place come from the Skate 2 PDB (rwaudiocore 4.04.00,
/// usermusicarbiterprocess.cpp:38).

#include <xtl.h>
#include "rw/audio/core/plugins/usermusicarbiter.h"
#include "rw/audio/core/mixer.h"
#include "rw/audio/core/samplebuffer.h"
#include "../cmn/ibase.h"

namespace rw {
namespace audio {
namespace core {

/**
  \brief Ramps the volume of every channel of the mixer's source buffer from startVolume to endVolume over one mixer frame
  (nothing to do at unity volume).
  \param startVolume  Volume at the start of the frame.
  \param endVolume    Volume at the end of the frame.
  \param pMixer     The mixer running the voice.
*/
// 0x83163100
void UserMusicArbiter::SourceScaling(float startVolume, float endVolume, Mixer *pMixer)
{
    if (startVolume != 1.0f || endVolume != 1.0f)
    {
        SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
        float gainIncrement = (endVolume - startVolume) * (1.0f / MIXER_FRAME_SIZE);

        for (unsigned int i = 0; i < static_cast<unsigned int>(GetOutputChannels()); i++)
        {
            float gain = startVolume;
            float *pSamples = pSrcSampleBuffer->LockChannel(i);

            for (int j = 0; j < MIXER_FRAME_SIZE; j++)
            {
                gain += gainIncrement;
                pSamples[j] *= gain;
            }
        }
    }
}

/**
  \brief Polls the guide for a change of the playback controller: fades the voice out when the user's music takes
  over and back in when the title regains control; while the user has control the voice is silent.
  \param pPlugIn  The user music arbiter.
  \param pMixer   The mixer running the voice.
  \return         BUFFERSTATUS_AVAILABLE.
*/
// 0x83163228
BufferStatus UserMusicArbiter::Process(PlugIn *pPlugIn, Mixer *pMixer, bool)
{
    UserMusicArbiter *pThis = static_cast<UserMusicArbiter *>(pPlugIn);
    SampleBuffer *pSrcSampleBuffer = pMixer->GetSrcSampleBuffer();
    unsigned char titleHasControl = mPreviousTitleHasControl;

    DWORD notificationId;
    ULONG_PTR notificationParam;
    if (XNotifyGetNext(mNotificationListener, XN_XMP_PLAYBACKCONTROLLERCHANGED, &notificationId, &notificationParam)
        && notificationId == XN_XMP_PLAYBACKCONTROLLERCHANGED)
    {
        titleHasControl = static_cast<unsigned char>(notificationParam);
    }

    if (titleHasControl != mPreviousTitleHasControl)
    {
        // The controller changed: fade in (title regained control) or out (user music started).
        if (titleHasControl)
            pThis->SourceScaling(0.0f, 1.0f, pMixer);
        else
            pThis->SourceScaling(1.0f, 0.0f, pMixer);

        mPreviousTitleHasControl = titleHasControl;
    }
    else if (!mPreviousTitleHasControl)
    {
        // The user's music is playing: silence this voice.
        for (unsigned int i = 0; i < static_cast<unsigned int>(pThis->GetOutputChannels()); i++)
            MemSet(pSrcSampleBuffer->LockChannel(i), 0, MIXER_FRAME_SIZE * sizeof(float));
    }

    return BUFFERSTATUS_AVAILABLE;
}

} // namespace core
} // namespace audio
} // namespace rw
