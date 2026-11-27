// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::IMediaSaveBackEnd: common back-end state of the media (photo, replay, online footage) save screens.

#ifndef BE_BESTATES_SIDEKICK_MEDIASAVE_IMEDIASAVEBACKEND_H
#define BE_BESTATES_SIDEKICK_MEDIASAVE_IMEDIASAVEBACKEND_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/bestates/bestate.h"
#include "xcore/containers/xfixed_string.h"

namespace Sk8 {

/// Base of the media save states (photo, replay, online photo and online footage save): opens the
/// save slot selection screen (eSk8FEScreenState_MediaSaveSlotSelection), loads the saved media pictures
/// and saves to the chosen slot, at most mMaxSaveOps saves per visit. The public state hooks forward to
/// the protected *Impl hooks the derived states override.
class IMediaSaveBackEnd : public BackEndState
{
    typedef xcore::xfixed_string<char,32,20,1,0> MediaSaveFileName;
    xcore::xfixed_string<char,32,20,1,0> mGeneratedFilename;
    static const int kDefaultMaxSaveOps = 1;
    int mMaxSaveOps;
    int mCurrentSaveCount;

public:
    // 0x838EB4E8
    IMediaSaveBackEnd()
    : mCurrentSaveCount(0)
    {
    }

    // 0x838EB720
    virtual ~IMediaSaveBackEnd()
    {
    }

    // 0x838EB540
    virtual void OnEnter()
    {
        ResetSaveCountLimiter();
        OnEnterImpl();
    }

    // 0x838EB580
    virtual void OnUpdate(unsigned int dT)
    {
        OnUpdateImpl(dT);
    }

    virtual void OnLeave();

    // 0x838EB5C0
    virtual bool ReceiveInput(int ScreenId, int keycode, int controller)
    {
        return ReceiveInputImpl(ScreenId, keycode, controller);
    }

    // 0x838EB610
    virtual void ExecuteCancel()
    {
        ResetSaveCountLimiter();
        ExecuteCancelImpl();
    }

protected:
    virtual void OnEnterImpl();

    // 0x838EB650
    virtual void OnLeaveImpl()
    {
    }

    // 0x838EB658
    virtual void ExecuteCancelImpl()
    {
    }

    // 0x838EB660
    virtual void OnUpdateImpl(unsigned int dT)
    {
    }

    virtual bool ReceiveInputImpl(int ScreenId, int keycode, int controller);

    virtual void LoadMediaPictures() = 0;

    virtual void LoadMediaPictures(BE::ProfileBackEnd::eBrowserMode mode);

    virtual void SaveToSlot(int) = 0;

    virtual void SaveToSlot(int index, EA::Memcard::MemcardEntryState entryState);

    // 0x838EB6A8
    void SetMaxSaveCount(int maxSaveOps)
    {
        mMaxSaveOps = maxSaveOps;
    }

private:
    // 0x838EB6C0
    void ClearSaveCount()
    {
        mCurrentSaveCount = 0;
    }

    // 0x838EB670
    void ResetSaveCountLimiter()
    {
        SetMaxSaveCount(kDefaultMaxSaveOps);
        ClearSaveCount();
    }
};

} // namespace Sk8

#endif // BE_BESTATES_SIDEKICK_MEDIASAVE_IMEDIASAVEBACKEND_H
