// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The map screen back end: challenge and spot icons, district highlighting, the cursor and the
/// player's marker, and the popups and legend of the front end map.

#ifndef BE_MAP_BE_MAP_H
#define BE_MAP_BE_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be_mapmanager.h"

namespace Attrib {
namespace Gen {

class challenges;

} // namespace Gen
} // namespace Attrib

namespace Sk8 {
namespace BE {

/// Back end of the front end map (all static): loads the map icons of the challenges, converts
/// between world and map coordinates, keeps the map screen state (highlighted district, cursor,
/// marker) and fills the icon, legend, progression and popup details the map screen shows.
class MapBackend
{
public:
    /// What the map shows for one challenge icon: index, progression category, challenge and icon
    /// types, name, description and title, whether it is completed or a pinch point, and its map
    /// and world positions.
    struct sChallengeIconDetail
    {
        int mChallengeIndex;
        eMapProgCategory mProgession;
        Sk8::Challenge::eChallengeTypes mType;
        eMapIconType mIconType;
        eastl::basic_string<char,eastl::allocator> mName;
        eastl::basic_string<char,eastl::allocator> mDesc;
        bool mbCompleted;
        bool mbPinchPoint;
        rw::math::vpu::Vector2 mPosition;
        eastl::basic_string<char,eastl::allocator> mChallengeTitle;
        rw::math::vpu::Vector2 locationInWorld;
    };

    /// Progress of one challenge type in a progression category: completed, most completed and total.
    struct sProgressionDetails
    {
        Sk8::Challenge::eChallengeTypes mChallengeType;
        eMapIconType mIconType;
        eMapProgCategory mProgressionCategory;
        int mCompleted;
        int mMaxCompleted;
        int mTotal;
    };

    /// Text of a challenge popup: name, type, description and up to three objectives.
    struct sChallengePopupDetail
    {
        eastl::basic_string<char,eastl::allocator> mName;
        eastl::basic_string<char,eastl::allocator> mType;
        eastl::basic_string<char,eastl::allocator> mDesc;
        eastl::basic_string<char,eastl::allocator> mObjectives[3];
    };

    /// Text of a spot popup: name, description, the spot index and whether it is owned.
    struct sSpotPopupDetail
    {
        eastl::basic_string<char,eastl::allocator> mName;
        eastl::basic_string<char,eastl::allocator> mDesc;
        int mAbd;
        bool mIsOwned;
        int mSpotIndex;
    };

    /// A position on the front end map.
    struct FrontEndPosition
    {
        float x;
        float y;
    };

    /// The map screen state kept between visits: highlighted district, screen state, cursor
    /// position, and the marked district and marker.
    struct MapStateInformation
    {
        eMapDistrict mHighlight;
        eMapScreenState mScreenState;
        MapBackend::FrontEndPosition mCursorPosition;
        eMapDistrict mMarkedDistrict;
        bool mIsMarkerSet;
        MapBackend::FrontEndPosition mMarkerPosition;

        MapStateInformation(eMapDistrict, eMapScreenState);

        // 0x8390F770
        MapStateInformation()
        : mHighlight(eMapDistrict_Financial),
              mScreenState(eMapScreenState_None),
              mIsMarkerSet(false)
        {
        }
    };

private:
    static MapBackend::MapStateInformation mMapState;
    static rw::math::vpu::Vector2 mMarkerPosition;
    static bool mMarkerPlaced;
    static MapIconData mMapIconList[200];
    static eastl::vector<MapIconData *,eastl::allocator> mBadIconList;
    static int mNumMapIconTracked;
    static eastl::vector<unsigned __int64,eastl::allocator> mChallengeIds;
    static const MapIconData *mHilightedIcon;

public:
    MapBackend();

    virtual ~MapBackend();

    static rw::math::vpu::Vector3 GetWorldMinExtent();

    static rw::math::vpu::Vector3 GetWorldMaxExtent();

    static rw::math::vpu::Vector3 GetDistrictMinExtent(eMapDistrict districtID);

    static rw::math::vpu::Vector3 GetDistrictMaxExtent(eMapDistrict districtID);

    static rw::math::vpu::Vector2 WorldCoordToMapCoord(const rw::math::vpu::Vector3 &worldCoord);

    static rw::math::vpu::Vector3 MapCoordToWorldCoord(const rw::math::vpu::Vector2 &mapCoord);

    static eMapDistrict GetHighlightedDistrict();

    static void SetHighlightedDistrict(eMapDistrict dist);

    static eMapScreenState GetScreenState();

    static void SetScreenState(eMapScreenState scrState);

    static MapBackend::FrontEndPosition GetCursorPosition();

    static void SetCursorPosition(MapBackend::FrontEndPosition pos);

    static rw::math::vpu::Vector3 GetMarkerWorldPosition();

    static rw::math::vpu::Vector2 GetMarkerPosition();

    static void SetMarkerPosition(rw::math::vpu::Vector2 &pos);

    static bool GetMarkerPlaced();

    static void SetMarkerPlaced(bool flag);

    static void LoadMapIcons();

    static void GetFEIconDetails(eastl::vector<MapBackend::sChallengeIconDetail,eastl::allocator> &details);

    static void GetChallengeIconDetailsByProgression(eMapProgCategory prog, eastl::vector<MapBackend::sChallengeIconDetail,eastl::allocator> &details);

    static void GetLegendIconDetails(eastl::vector<MapBackend::sChallengeIconDetail,eastl::allocator> &details);

    static void GetProgressionDetails(eMapProgCategory prog, eastl::vector<MapBackend::sProgressionDetails,eastl::allocator> &details);

    static eMapDistrict GetUnlockableLocationDistrict(eUnlockableLocations location);

    static bool GetLocationLocked(eUnlockableLocations location);

    static void SetIconHilighted(int index);

    static const MapIconData *GetIconHilighted();

    static eastl::basic_string<char,eastl::allocator> GetPopupFileName();

    static MapBackend::sChallengePopupDetail GetChallengePopupDetail();

    static MapBackend::sSpotPopupDetail GetSpotPopupDetail();

    static rw::math::vpu::Vector2 GetSkaterLocationOnMainMap();

    static void ClearChallengeIds();

    static const char *GetMapIconName(eMapProgCategory path, eMapIconType type);

    static const Sk8::Net::PresenceDistrict WorldCoordToDistrict(rw::math::vpu::Vector3 worldCoord);

    static bool IsInHilightedDistrict(rw::math::vpu::Vector3 worldCoord);

    static const char *GetMapIconLocationName(const Attrib::Gen::challenges &activity);

    static eMapDistrict GetCurrentDistrict();

private:
    static MapBackend::sChallengeIconDetail CreateIconDetail(const MapIconData &mapIconData);

    static void QueryChallengesFromProgression(eMapProgCategory path);

    static void PrintChallengeInfo(const Attrib::Gen::challenges &activity, const MapIconData &data);
};

extern sUnlockableLocationTemplates gUnlockableLocationTemplates[7];
extern const float World_Extents[4];
extern const rw::math::vpu::Vector2 kOriginPosOnMap;

} // namespace BE
} // namespace Sk8

#endif // BE_MAP_BE_MAP_H
