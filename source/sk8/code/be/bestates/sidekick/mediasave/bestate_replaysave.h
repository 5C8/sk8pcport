// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ReplaySave: back-end state of the replay save screen.

#ifndef BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_REPLAYSAVE_H
#define BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_REPLAYSAVE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "imediasavebackend.h"

namespace Sk8 {

/// Media save state for replays: saves the current replay to a memory card slot.
class BackEndState_ReplaySave : public IMediaSaveBackEnd
{
public:
    // 0x838EB838
    BackEndState_ReplaySave()
    {
    }

    // 0x838EB8C0
    virtual ~BackEndState_ReplaySave()
    {
    }

    virtual void OnEnterImpl();

    // 0x83835470
    bool IsReadyToOpen()
    {
        return GetScreenState() == FE::eScreenState_None;
    }

protected:
    virtual void LoadMediaPictures();

    virtual void SaveToSlot(int slot);
};

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_MEDIASAVE_BESTATE_REPLAYSAVE_H
