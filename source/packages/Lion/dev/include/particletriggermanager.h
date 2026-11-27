// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleTriggerManager: block allocator of the Lion particle triggers.

#ifndef PARTICLETRIGGERMANAGER_H
#define PARTICLETRIGGERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>  // NULL
#include "lionblockalloc.h"  // cLionBlockAlloc
#include "ext-include/gamestructs/ctime.h"

/// A named trigger the game drives (cLionFX::TriggerUpdate): its value and when it last changed.
/// Not in the Skate 1 PDB (the Lion library shipped without debug information): the members are
/// the ones the binary's code uses (Init clears 16 bytes); their names are reconstructions.
class cParticleTrigger
{
public:
    unsigned int mValue;    ///< Current value; 0 = off.
    cTime mUpdateTime;      ///< Time of the last update with a non-zero value.
    cTime mStartTime;       ///< Earliest time it was switched on.
    cTime mStopTime;        ///< Time it was last switched off.

    // 0x831D43D0
    void Init()
    {
        mValue = 0;
        mUpdateTime.BuildZero();
        mStartTime.BuildZero();
        mStopTime.BuildZero();
    }

    /**
      \brief Sets the trigger's value at time aTime: switching on (or any time earlier than the
             recorded start) records the start, every non-zero update the update time, switching off
             the stop time.
      \param aValue  New value; 0 switches the trigger off.
      \param aTime   Current time.
    */
    // 0x83A44330
    void Update(const unsigned int aValue, const cTime &aTime)
    {
        if (aValue != 0)
        {
            if (mValue == 0 || aTime < mStartTime)
            {
                mStartTime = aTime;
            }
            mUpdateTime = aTime;
        }
        else if (mValue != 0)
        {
            mStopTime = aTime;
        }
        mValue = aValue;
    }

    /// GetStatus results (names are reconstructions).
    enum
    {
        eSTATUS_OFF = 0,
        eSTATUS_FADE_IN = 1,
        eSTATUS_ON = 2,
        eSTATUS_FADE_OUT = 3
    };

    /**
      \brief Where a timed part of an effect (pause, fade in, duration, fade out, optionally looping)
             stands at time aTime, counted from the trigger's start; once the trigger is off, the part
             fades out over aFadeOutTime from the stop.
      \param aTime         Current time.
      \param aFadeInTime   Fade in, after the pause.
      \param aDuration     Time fully on, after the fade in.
      \param aFadeOutTime  Fade out, after the duration (and after the trigger's stop).
      \param aPauseTime    Delay from the trigger's start.
      \param aLoopTime     Period the local time wraps at; 0 does not loop.
      \param aInfinite     Non-zero: stays on after the fade in.
      \param aWeight       Receives the weight, 0 to 1.
      \param aLocalTime    Receives the local time: since the start minus the pause, wrapped by the loop.
      \return              eSTATUS_*.
    */
    // 0x831E96F0 (emitted in LionGeomDescriptor.obj)
    unsigned int GetStatus(const cTime &aTime, float aFadeInTime, float aDuration, float aFadeOutTime,
                           float aPauseTime, float aLoopTime, unsigned int aInfinite, float &aWeight,
                           float &aLocalTime)
    {
        unsigned int status = eSTATUS_OFF;

        aWeight = 0.0f;
        aLocalTime = aTime.GetTimeDiffSeconds(mStartTime) - aPauseTime;

        if (aLocalTime >= 0.0f)
        {
            if (aLoopTime != 0.0f)
            {
                aLocalTime -= (int)(aLocalTime / aLoopTime) * aLoopTime;
            }

            if (aLocalTime < aFadeInTime)
            {
                aWeight = aLocalTime / aFadeInTime;
                status = eSTATUS_FADE_IN;
            }
            else
            {
                const float onTime = aLocalTime - aFadeInTime;

                if (onTime < aDuration || aInfinite)
                {
                    aWeight = 1.0f;
                    status = eSTATUS_ON;
                }
                else if (onTime - aDuration < aFadeOutTime)
                {
                    aWeight = 1.0f - (onTime - aDuration) / aFadeOutTime;
                    status = eSTATUS_FADE_OUT;
                }
            }
        }

        if (mValue == 0)
        {
            const float stopTime = aTime.GetTimeDiffSeconds(mStopTime);

            if (stopTime >= 0.0f)
            {
                if (stopTime < aFadeOutTime)
                {
                    switch (status)
                    {
                    case eSTATUS_FADE_IN:
                    case eSTATUS_ON:
                    case eSTATUS_FADE_OUT:
                    {
                        // Fade out from the stop, never above the weight the part had.
                        const float fadeWeight = 1.0f - stopTime / aFadeOutTime;
                        aWeight = aWeight < fadeWeight ? aWeight : fadeWeight;
                        return eSTATUS_FADE_OUT;
                    }

                    case eSTATUS_OFF:
                        break;

                    default:
                        return status;
                    }
                }

                aWeight = 0.0f;
                return eSTATUS_OFF;
            }
        }

        return status;
    }
};

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

/// Singleton that hands out the named particle triggers from a cLionBlockAlloc (AppInit 0x831D43E8:
/// 16-byte items).
class cParticleTriggerManager
{
    static cParticleTriggerManager mSingleton;
    cLionBlockAlloc mAllocator;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *, const unsigned int);

    void AppDeInit();

    void GameInit();

    void GameDeInit();

    cParticleTrigger *RegisterTrigger(const char *);

    void UnRegisterTrigger(cParticleTrigger *);

    int GetTriggerLimit() const;

    int GetTriggerCount() const;

    // 0x82A3CAC8
    static cParticleTriggerManager *GetMe()
    {
        return &cParticleTriggerManager::mSingleton;
    }
};

#endif // PARTICLETRIGGERMANAGER_H
