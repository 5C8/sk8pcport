// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AI::IPerception and Sk8::AI::Perception: what an AI entity last heard and saw, plus the AI
/// decision enums and sensor ranges.

#ifndef AI_PERCEPTION_H
#define AI_PERCEPTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/UCOM.h"
#include "rw/math/vpu/vector3.h"

#include <xobjbase.h>

namespace Sk8 {

class Entity;

namespace AI {

/// How an AI skater's ObstacleAvoider gets past the obstacles ahead: not at all, by passing in
/// front of them, behind them, or around them.
enum EAvoidDecision
{
    eAvoidDecisionNoAvoid = 0,
    eAvoidDecisionGoAhead = 1,
    eAvoidDecisionGoBehind = 2,
    eAvoidDecisionGoAround = 3,
    eAvoidDecisionMax = 4,
};

/// Kind of gesture an AI character makes: none, positive or negative.
enum EGestureType
{
    eGestureTypeNone = 0,
    eGestureTypePositive = 1,
    eGestureTypeNegative = 2,
};

/// UCOM interface of an entity's perception: the last thing it heard (an audible at a position)
/// and the last trick it watched (a spectate event: position, score, whether it ended in a
/// wipeout), each with an active flag.
struct IPerception : public UCOM::IUnknown
{
    /// A sound heard at a position.
    struct tAudible
    {
        rw::math::vpu::Vector3 mPosition;
        bool bIsActive;

        // 0x82AD4BB8
        tAudible(rw::math::vpu::Vector3 position)
            : mPosition(position)
            , bIsActive(false)
        {
        }

        // 0x827FDBF8
        tAudible()
            : mPosition(0.0f, 0.0f, 0.0f)
            , bIsActive(false)
        {
        }

        // 0x827FE178
        const IPerception::tAudible &operator=(const IPerception::tAudible &rhs)
        {
            if (&rhs != this)
            {
                // The binary copies the flag first.
                bIsActive = rhs.bIsActive;
                mPosition = rhs.mPosition;
            }
            return *this;
        }
    };

    /// A trick watched at a position, with its score and whether it ended in a wipeout.
    struct tSpectateEvent
    {
        bool bisActive;
        rw::math::vpu::Vector3 mPosition;
        int mScore;
        bool mWipedOut;

        // 0x82AD4BD8
        tSpectateEvent(rw::math::vpu::Vector3 position, int score, bool wipedout)
            : bisActive(false)
            , mPosition(position)
            , mScore(score)
            , mWipedOut(wipedout)
        {
        }

        // 0x827FDC40
        tSpectateEvent()
            : bisActive(false)
            , mPosition(0.0f, 0.0f, 0.0f)
            , mScore(0)
            , mWipedOut(false)
        {
        }

        // 0x827FE1A0
        const IPerception::tSpectateEvent &operator=(const IPerception::tSpectateEvent &rhs)
        {
            if (&rhs != this)
            {
                bisActive = rhs.bisActive;
                mPosition = rhs.mPosition;
                mScore = rhs.mScore;
                mWipedOut = rhs.mWipedOut;
            }
            return *this;
        }
    };

    // The UCOM interface members below sit on one line (204) of the original header.

    // 0x827EC188
    static const char *_IName()
    {
        return "IPerception";
    }

    // 0x827EC198
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x827FDC90
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IPerception()
    {
    }

private:
    IPerception(const IPerception &);

protected:
    // 0x827FDCB0
    // Registers the interface with owner under _IName.
    IPerception(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IPerception &operator=(const IPerception &);

public:
    virtual void RecordAudible(IPerception::tAudible audible) = 0;

    virtual const IPerception::tAudible &GetLastAudible() const = 0;

    virtual void ClearLastAudible() = 0;

    virtual bool HasAudible() const = 0;

    virtual void RecordSpectateEvent(IPerception::tSpectateEvent specEvent) = 0;

    virtual const IPerception::tSpectateEvent &GetLastSpectateEvent() const = 0;

    virtual void ClearLastSpectateEvent() = 0;

    virtual bool HasSpectateEvent() const = 0;
};

/// Cache of line-of-sight results for up to MAX entities: per entry the entity, whether the line
/// was clear and an age counter (no code of it in the binary).
class LineOfSightCache
{
public:
    enum
    {
        MAX = 32,
    };

    /// One cached line-of-sight result.
    struct ENTRY
    {
        int counter;
        Sk8::Entity *pEntity;
        bool clear;

        ENTRY();

        void Reset();
    };

private:
    LineOfSightCache::ENTRY mEntry[32];

public:
    LineOfSightCache();

    void Update();

    void Store(Sk8::Entity *, bool, int);

    int Find(Sk8::Entity *);

    int FindEmpty();

    int FindOldest();

    bool &GetByIndex(int);
};

/// The IPerception an entity owns: keeps the last audible and the last spectate event recorded.
class Perception : public IPerception
{
    Sk8::Entity *mpEntity;
    IPerception::tAudible mLastAudible;
    IPerception::tSpectateEvent mLastSpectateEvent;

public:
    Perception(Sk8::Entity *pEntity);

    virtual ~Perception();

    // 0x827FE1E0
    virtual void RecordAudible(IPerception::tAudible audible)
    {
        mLastAudible = audible;
    }

    // 0x827FE118
    virtual const IPerception::tAudible &GetLastAudible() const
    {
        return mLastAudible;
    }

    // 0x827FE128
    virtual void ClearLastAudible()
    {
        mLastAudible.bIsActive = false;
    }

    // 0x827FE138
    virtual bool HasAudible() const
    {
        return mLastAudible.bIsActive;
    }

    // 0x827FE208
    virtual void RecordSpectateEvent(IPerception::tSpectateEvent specEvent)
    {
        mLastSpectateEvent = specEvent;
    }

    // 0x827FE148
    virtual const IPerception::tSpectateEvent &GetLastSpectateEvent() const
    {
        return mLastSpectateEvent;
    }

    // 0x827FE158
    virtual void ClearLastSpectateEvent()
    {
        mLastSpectateEvent.bisActive = false;
    }

    // 0x827FE168
    virtual bool HasSpectateEvent() const
    {
        return mLastSpectateEvent.bisActive;
    }
};

/// Ranges of an AI's senses: sight range and field of view, hearing, touch and smell ranges
/// (defaults 100, pi/2, 100, 1, 5).
struct SensorParams
{
    float sightRange;
    float sightFieldOfView;
    float hearingRange;
    float touchRange;
    float smellRange;

    SensorParams();
};

} // namespace AI
} // namespace Sk8

#endif // AI_PERCEPTION_H
