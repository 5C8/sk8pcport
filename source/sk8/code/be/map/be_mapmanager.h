// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The map back end: the icons shown on the front-end map and the HUD minimap.

#ifndef BE_MAP_BE_MAPMANAGER_H
#define BE_MAP_BE_MAPMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be.h"
#include "be/be_online.h"
#include "challenge/challengestatus.h"
#include "rw/math/vpu/detail/vector3_type_inline.h"
#include "challenge/locationparser.h"
namespace Attrib {
namespace Gen {

class challenges;

} // namespace Gen
} // namespace Attrib

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {
namespace BE {
const int kNoIcon = -1; ///< Icon index meaning "no icon".
/// One map icon: the challenge (and its object number) or pedestrian it marks, icon type, path,
/// position, rotation, scale, animation frame and the maps it shows on.
class MapIconData
{
public:
    static unsigned __int64 mChallengeID_Default;
    static unsigned __int64 mPedestrianID_Default;
    static int mChallengeItemNumber_Default;
    static eMapIconType mIconType_Default;
    static eMapProgCategory mPathType_Default;
private:
    unsigned __int64 mChallengeID;
    unsigned __int64 mPedestrianID;
    int mChallengeItemNumber;
    eMapIconType mIconType;
    rw::math::vpu::Vector3 mPos;
    float mRot;
    float mScale;
    eMapProgCategory mPathType;
    int mAnimFrame;
    bool mMiniMapOnly;
    bool mFEMapOnly;
    bool mIsPinchPoint;
    int mSpotIndex;

public:
    MapIconData();

    ~MapIconData();

    /**
      \brief Clears the icon: no challenge or pedestrian, no icon type, at the origin, unscaled,
             on both maps, no spot.
    */
    // 0x838E63B8
    void ResetIconData()
    {
        mChallengeID = 0;
        mPedestrianID = 0;
        mChallengeItemNumber = 0;
        mIconType = eMapIconType_None;
        mPathType = eMapProgCategory_Hero;
        mPos = rw::math::vpu::Vector3(0.0f, 0.0f, 0.0f);
        mRot = 0.0f;
        mScale = 1.0f;
        mAnimFrame = 0;
        mMiniMapOnly = false;
        mFEMapOnly = false;
        mIsPinchPoint = false;
        mSpotIndex = -1;
    }

    // 0x829B2A98
    unsigned __int64 GetChallengeID() const
    {
        return mChallengeID;
    }

    // 0x838E64B8
    void SetChallengeID(unsigned __int64 newID)
    {
        mChallengeID = newID;
    }

    // 0x838E6B68
    unsigned __int64 GetPedestrianID() const
    {
        return mPedestrianID;
    }

    // 0x838E6B78
    void SetPedestrianID(unsigned __int64 newID)
    {
        mPedestrianID = newID;
    }

    // 0x829B2AA8
    int GetChallengeItemNumber() const
    {
        return mChallengeItemNumber;
    }

    // 0x838E6B90
    void SetChallengeItemNumber(int newID)
    {
        mChallengeItemNumber = newID;
    }

    /**
      \brief Whether this is the icon of the given challenge object or pedestrian.
      \param intChallengeID          The challenge ID.
      \param intPedestrianID         The pedestrian ID.
      \param intChallengeItemNumber  The object number within the challenge.
    */
    // 0x838E6C30
    bool CompareID(unsigned __int64 intChallengeID, unsigned __int64 intPedestrianID, int intChallengeItemNumber) const
    {
        return intChallengeID == mChallengeID && intPedestrianID == mPedestrianID &&
               intChallengeItemNumber == mChallengeItemNumber;
    }

    // 0x829B2AB8
    eMapIconType GetIconType() const
    {
        return mIconType;
    }

    bool IsRaceIcon() const;

    // 0x838E64D0
    void SetIconType(eMapIconType newIconType)
    {
        mIconType = newIconType;
    }

    void SetIconType(Attrib::Gen::challenges *activity);

    // 0x8383C0E8
    eMapProgCategory GetPathType() const
    {
        return mPathType;
    }

    // 0x838E64E8
    void SetPathType(eMapProgCategory newPathType)
    {
        mPathType = newPathType;
    }

    // 0x829B2AC8
    rw::math::vpu::Vector3 GetPosition() const
    {
        return mPos;
    }

    // 0x838E6500
    void SetPosition(rw::math::vpu::Vector3 newPosition)
    {
        mPos = rw::math::vpu::Vector3(newPosition.GetX(), newPosition.GetY(), newPosition.GetZ());
    }

    // 0x8383C0F8
    float GetRotation() const
    {
        return mRot;
    }

    // 0x838E6BA8
    void SetRotation(float newRot)
    {
        mRot = newRot;
    }

    // 0x8383C108
    float GetScale() const
    {
        return mScale;
    }

    // 0x838E6BC0
    void SetScale(float newScale)
    {
        mScale = newScale;
    }

    // 0x8383C118
    int GetAnimationFrame() const
    {
        return mAnimFrame;
    }

    // 0x838E6BD8
    void SetAnimationFrame(int newFrame)
    {
        mAnimFrame = newFrame;
    }

    // 0x838E65D0
    bool GetIsMiniMapOnly() const
    {
        return mMiniMapOnly;
    }

    // 0x838E6BF0
    void SetIsMiniMapOnly(bool newIsMiniMapOnly)
    {
        mMiniMapOnly = newIsMiniMapOnly;
    }

    // 0x838E6C08
    bool GetIsFEMapOnly() const
    {
        return mFEMapOnly;
    }

    // 0x838E6C18
    void SetIsFEMapOnly(bool newIsFEMapOnly)
    {
        mFEMapOnly = newIsFEMapOnly;
    }

    // 0x8383C128
    bool GetIsPinchPoint() const
    {
        return mIsPinchPoint;
    }

    // 0x838E65A0
    void SetIsPinchPoint(bool newIsPinchPoint)
    {
        mIsPinchPoint = newIsPinchPoint;
    }

    // 0x838E65B8
    void SetSpotIndex(int index)
    {
        mSpotIndex = index;
    }

    // 0x838E6948
    int GetSpotIndex() const
    {
        return mSpotIndex;
    }

    void copyMapIconData(MapIconData &copyData);
};
const int kMaxMapIconsTracked = 100; ///< Map icon slots (MapBackEndManager::mIconData, the log book's challenge log).
/// Back-end module that owns the map icons (100 slots): adds, updates and removes the icons of
/// challenges, challenge objects and pedestrians, and iterates them for the front-end map and the
/// HUD minimap.
class MapBackEndManager : public IBackEndModule
{
    bool boolInit;
    MapIconData mIconData[100];
    int intFEIndex;
    int intHUDIndex;
    MapIconData *FECursor;
    MapIconData *HUDCursor;

public:
    // 0x838E52E8
    MapBackEndManager()
    : IBackEndModule(BE_MODULE_MAP)
    {
    }

    // 0x838E5390
    virtual ~MapBackEndManager()
    {
    }

    virtual void Init();

    virtual void Purge();

    void AddChallengeIcon(unsigned __int64 intChallengeID, Sk8::Challenge::eChallengeTypes challengeType, eMapProgCategory pathType, rw::math::vpu::Vector3 newPosition, eMapIconType iconType, bool pinchPoint);

    void AddChallengeIcon(ChallengeRuntime::cActivity *activity, bool pinchPoint);

    void AddChallengeObjectIcon(unsigned __int64 intChallengeID, int intObjectIndex, eMapIconType iconType, rw::math::vpu::Vector3 newPosition, float rotAngle);

    void AddChallengeObjectIcon(ChallengeRuntime::cActivity *activity, int intObjectIndex, eMapIconType iconType, Sk8::Challenge::tLocationID placeLocation);

    void AddPedestrianIcon(unsigned __int64 intPedestrianID, eMapIconType iconType, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale);

    void UpdateChallengeObjectIcon(unsigned __int64 intChallengeID, int intObjectIndex, rw::math::vpu::Vector3 newPosition, float rotAngle);

    void UpdateChallengeObjectIcon(ChallengeRuntime::cActivity *activity, int intObjectIndex, eMapIconType iconType, Sk8::Challenge::tLocationID placeLocation);

    void UpdateSecurityGuardIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle);

    void UpdateCompetitorIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale);

    void UpdateOnlineCompetitorIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale);

    void UpdateGenericIcon(unsigned __int64 intPedestrianID, eMapIconType iconType, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale);

    void UpdateFollowLeaderIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale);

    void UpdateSessionMarkerIcon(unsigned __int64 intPedestrianID, rw::math::vpu::Vector3 newPosition, float rotAngle, float scale);

    void UpdateChallengeObjectIconType(unsigned __int64 intChallengeID, int intObjectIndex, eMapIconType newIconType);

    void UpdateChallengeObjectIconType(ChallengeRuntime::cActivity *activity, int intObjectIndex, eMapIconType newIconType);

    void RefreshCompetitorIcons();

    void UpdateChallengeObjectIconFrame(unsigned __int64 intChallengeID, int intObjectIndex, int newFrame);

    void UpdatePedestrianIconFrame(unsigned __int64 intPedestrianID, int newFrame);

    void UpdatePedestrianIconChaseStarted(unsigned __int64 intPedestrianID);

    void SetChallengeIconFEOnly(unsigned __int64 intChallengeID, bool isFEOnly);

    void SetChallengeIconFEOnly(ChallengeRuntime::cActivity *activity, bool isFEOnly);

    void RemoveAllIcons();

    void RemoveChallengeIcon(unsigned __int64 intChallengeID);

    void RemoveChallengeIcon(ChallengeRuntime::cActivity *activity);

    void RemovePedestrianIcon(unsigned __int64 intPedestrianID);

    void RemoveChallengeObjectIcon(unsigned __int64 intChallengeID, int intObjectIndex);

    void RemoveChallengeObjectIcon(ChallengeRuntime::cActivity *activity, int intObjectIndex);

    void RemoveAllChallengeIcon(unsigned __int64 intChallengeID);

    void RemoveAllChallengeIcon(ChallengeRuntime::cActivity *activity);

    void ResetFEIconIterator();

    void ResetHUDIconIterator();

    MapIconData *GetNextFEIcon();

    MapIconData *GetNextHUDIcon();

    eMapIconType GetIconType(Attrib::Gen::challenges *activity);

    Sk8::Challenge::eChallengeTypes GetChallengeType(eMapIconType mapIconType);

    bool notFEEnd();

    bool notHUDEnd();

private:
    int GetNextEmptyIconIndex();

    void OverwriteIcons(int intSourceIndex, int intTargetIndex);

    float GetRotationAngle(rw::math::vpu::Matrix44Affine matrixOrientation);

    int GetIconIndex(unsigned __int64 intChallengeID, unsigned __int64 intPedestrianID, int intChallengeItemNumber);

    eMapProgCategory GetIconPath(ChallengeRuntime::cActivity *activity) const;
};

} // namespace BE
} // namespace Sk8

#endif // BE_MAP_BE_MAPMANAGER_H
