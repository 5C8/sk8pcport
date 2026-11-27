// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MapCmdTranslator: Apt command translator of the city map overlay: cursor, districts, markers, the
/// progression and challenge icons, challenge/spot popups and the teleport confirmation dialogs.

#include "mapcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/main/bestate_loading.h"
#include "be/bestates/scrapbook/bestate_mapscreen.h"
#include "be/map/be_logbook.h"
#include "be/map/be_map.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressiondata.h"
#include "challenge/progressionmanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/components/minimap.h"
#include "generated/attribsys/classes/challenges.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;
/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;
/// The challenge progression manager singleton.
typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > TheProgressionManager;

AptNativeFunction *MapCmdTranslator::psMethod_SetViewDistrict;
AptNativeFunction *MapCmdTranslator::psMethod_GetViewDistrict;
AptNativeFunction *MapCmdTranslator::psMethod_SetCursorPosition;
AptNativeFunction *MapCmdTranslator::psMethod_GetCursorPositionX;
AptNativeFunction *MapCmdTranslator::psMethod_GetCursorPositionY;
AptNativeFunction *MapCmdTranslator::psMethod_SetMarker;
AptNativeFunction *MapCmdTranslator::psMethod_RemoveMarker;
AptNativeFunction *MapCmdTranslator::psMethod_GetMarkerPosition;
AptNativeFunction *MapCmdTranslator::psMethod_SetScreenState;
AptNativeFunction *MapCmdTranslator::psMethod_GetProgressionDetails;
AptNativeFunction *MapCmdTranslator::psMethod_GetLegendIcons;
AptNativeFunction *MapCmdTranslator::psMethod_GetChallengeIcons;
AptNativeFunction *MapCmdTranslator::psMethod_SetIconHilighted;
AptNativeFunction *MapCmdTranslator::psMethod_GetIconHilighted;
AptNativeFunction *MapCmdTranslator::psMethod_GetPopupFile;
AptNativeFunction *MapCmdTranslator::psMethod_DoChallengeDialog;
AptNativeFunction *MapCmdTranslator::psMethod_DoTrainStationDialog;
AptNativeFunction *MapCmdTranslator::psMethod_GetSkaterLocationOnMainMap;
AptNativeFunction *MapCmdTranslator::psMethod_GetChallengePopupDetail;
AptNativeFunction *MapCmdTranslator::psMethod_GetSpotPopupDetail;
AptNativeFunction *MapCmdTranslator::psMethod_GetMiniMapDistrict;
AptNativeFunction *MapCmdTranslator::psMethod_GetHUDFilmState;
AptNativeFunction *MapCmdTranslator::psMethod_GetIconName;
AptNativeFunction *MapCmdTranslator::psMethod_GetLocationUnlocked;
AptNativeFunction *MapCmdTranslator::psMethod_GetUnlockableLocationDistrict;
AptNativeFunction *MapCmdTranslator::psMethod_GetCoverageState;
AptNativeFunction *MapCmdTranslator::psMethod_GetAnalogueInputX;
AptNativeFunction *MapCmdTranslator::psMethod_GetAnalogueInputY;
AptNativeFunction *MapCmdTranslator::psMethod_GetYAHOrientationInDegree;
// 0x841FDBE8: dynamic initializer
eastl::basic_string<char,eastl::allocator> MapCmdTranslator::mTeleportLocation("");

// 0x837EA120
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void MapCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(SetViewDistrict);
    APT_REGISTER_METHOD(GetViewDistrict);
    APT_REGISTER_METHOD(SetCursorPosition);
    APT_REGISTER_METHOD(GetCursorPositionX);
    APT_REGISTER_METHOD(GetCursorPositionY);

    APT_REGISTER_METHOD(SetMarker);
    APT_REGISTER_METHOD(RemoveMarker);
    APT_REGISTER_METHOD(GetMarkerPosition);

    APT_REGISTER_METHOD(SetScreenState);
    APT_REGISTER_METHOD(GetProgressionDetails);
    APT_REGISTER_METHOD(GetLegendIcons);
    APT_REGISTER_METHOD(GetChallengeIcons);
    APT_REGISTER_METHOD(SetIconHilighted);
    APT_REGISTER_METHOD(GetIconHilighted);
    APT_REGISTER_METHOD(GetPopupFile);
    APT_REGISTER_METHOD(DoChallengeDialog);
    APT_REGISTER_METHOD(DoTrainStationDialog);
    APT_REGISTER_METHOD(GetSkaterLocationOnMainMap);
    APT_REGISTER_METHOD(GetChallengePopupDetail);
    APT_REGISTER_METHOD(GetLocationUnlocked);
    APT_REGISTER_METHOD(GetUnlockableLocationDistrict);

    APT_REGISTER_METHOD(GetSpotPopupDetail);
    APT_REGISTER_METHOD(GetMiniMapDistrict);
    APT_REGISTER_METHOD(GetHUDFilmState);
    APT_REGISTER_METHOD(GetIconName);

    APT_REGISTER_METHOD(GetCoverageState);

    APT_REGISTER_METHOD(GetAnalogueInputX);
    APT_REGISTER_METHOD(GetAnalogueInputY);

    APT_REGISTER_METHOD(GetYAHOrientationInDegree);
}

// 0x837EA728
/**
  \brief Highlights a district on the map.
  \param pThis    Unused.
  \param nParams  One: the district (parameter 0).
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_SetViewDistrict(AptValue *pThis, int nParams)
{
    int id = GetIntParam(0);

    Sk8::BE::MapBackend::SetHighlightedDistrict(static_cast<Sk8::BE::eMapDistrict>(id));

    return AptValueFactory::CreateUndefined();
}

// 0x837EA768
/**
  \brief The highlighted district.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The district as an integer.
*/
AptValue *MapCmdTranslator::sMethod_GetViewDistrict(AptValue *pThis, int nParams)
{
    int id = 0;

    id = Sk8::BE::MapBackend::GetHighlightedDistrict();

    return AptValueFactory::CreateInteger(id);
}

// 0x837EA7A8
/**
  \brief Moves the map cursor.
  \param pThis    Unused.
  \param nParams  Two: x and y (parameters 0 and 1).
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_SetCursorPosition(AptValue *pThis, int nParams)
{
    float posX = GetFloatParam(0);
    float posY = GetFloatParam(1);
    Sk8::BE::MapBackend::FrontEndPosition pos;
    pos.x = posX;
    pos.y = posY;
    Sk8::BE::MapBackend::SetCursorPosition(pos);

    return AptValueFactory::CreateUndefined();
}

// 0x837EA800
/**
  \brief The map cursor's x position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position as a float.
*/
AptValue *MapCmdTranslator::sMethod_GetCursorPositionX(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateFloat(Sk8::BE::MapBackend::GetCursorPosition().x);
}

// 0x837EA838
/**
  \brief The map cursor's y position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The position as a float.
*/
AptValue *MapCmdTranslator::sMethod_GetCursorPositionY(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateFloat(Sk8::BE::MapBackend::GetCursorPosition().y);
}

// 0x837EA870
/**
  \brief Places the player's marker on the map.
  \param pThis    Unused.
  \param nParams  Two: x and y (parameters 0 and 1).
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_SetMarker(AptValue *pThis, int nParams)
{
    rw::math::vpu::Vector2 pos;
    pos.SetX(GetFloatParam(0));
    pos.SetY(GetFloatParam(1));

    Sk8::BE::MapBackend::SetMarkerPosition(pos);

    return AptValueFactory::CreateUndefined();
}

// 0x837EA8C8
/**
  \brief Removes the player's marker from the map.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_RemoveMarker(AptValue *pThis, int nParams)
{
    Sk8::BE::MapBackend::SetMarkerPlaced(false);
    return AptValueFactory::CreateUndefined();
}

// 0x837EA8F8
/**
  \brief The player's marker position.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object with x and y; undefined when no marker is placed.
*/
AptValue *MapCmdTranslator::sMethod_GetMarkerPosition(AptValue *pThis, int nParams)
{
    if (Sk8::BE::MapBackend::GetMarkerPlaced() == true)
    {
        rw::math::vpu::Vector2 pos = Sk8::BE::MapBackend::GetMarkerPosition();
        AptValue *pRetVal = AptExtObject::CreateNewAptObject(2);
        AddReturnParam(pRetVal, "x", pos.GetX());
        AddReturnParam(pRetVal, "y", pos.GetY());

        return pRetVal;
    }
    else
    {
        return AptValueFactory::CreateUndefined();
    }
}

// 0x837EA990
/**
  \brief Sets the map screen state.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BE::eMapScreenState (parameter 0).
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_SetScreenState(AptValue *pThis, int nParams)
{
    Sk8::BE::eMapScreenState state = static_cast<Sk8::BE::eMapScreenState>(GetIntParam(0));
    Sk8::BE::MapBackend::SetScreenState(state);

    return AptValueFactory::CreateUndefined();
}

// 0x837EA9D0
/**
  \brief The progression of each challenge type in a progression category.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BE::eMapProgCategory (parameter 0).
  \return         An array of objects (completed, total, progression, iconType, challengeType, name, max); undefined
                  when there are none.
*/
#line 194
AptValue *MapCmdTranslator::sMethod_GetProgressionDetails(AptValue *pThis, int nParams)
{
    int progcat = GetIntParam(0);

    AptValue **progDetails = NULL;
    AptValue *retval = NULL;


    Sk8::BE::eMapProgCategory cat = static_cast<Sk8::BE::eMapProgCategory>(progcat);

    eastl::vector<Sk8::BE::MapBackend::sProgressionDetails,eastl::allocator> result;
    result.clear();

    Sk8::BE::MapBackend::GetProgressionDetails(cat, result);

    int count = result.size();

    if (count > 0)
    {

        progDetails = new (kMemCategory_FE, "Progression-Details", EA::Allocator::MEM_PERM) AptValue *[count];

        for (int i = 0; i < count; ++i)
        {
            Sk8::BE::MapBackend::sProgressionDetails detail = result[i];
            progDetails[i] = AptExtObject::CreateNewAptObject(7);

            XCORE_PRINT("FE", "Challenge details going to FE:\n");
            XCORE_PRINT("FE", "\tChallenge type: %d\n", detail.mChallengeType);
            XCORE_PRINT("FE", "\tName: '%s'\n", Sk8::Challenge::gChallengeTemplate[detail.mChallengeType].mTitle);
            // The binary sends mMaxCompleted as "total", mTotal as "max" and the icon type as "challengeType" too.
            AddReturnParam(progDetails[i], "completed", detail.mCompleted);
            AddReturnParam(progDetails[i], "total", detail.mMaxCompleted);
            AddReturnParam(progDetails[i], "progression", detail.mProgressionCategory);
            AddReturnParam(progDetails[i], "iconType", detail.mIconType);
            AddReturnParam(progDetails[i], "challengeType", detail.mIconType);
            AddReturnParam(progDetails[i], "name", Sk8::Challenge::gChallengeTemplate[detail.mChallengeType].mTitle);
            AddReturnParam(progDetails[i], "max", detail.mTotal);
        }
        result.clear();
    }


    if (progDetails == NULL)
    {
        retval = AptValueFactory::CreateUndefined();
    }
    else
    {
        retval = AptValueFactory::CreateArray(count, progDetails);
        delete[] progDetails;
    }


    return retval;
}

// 0x837EAD58
/**
  \brief The map legend's icons.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array of objects (index, name, progression, iconType, x, y, pinchpoint); undefined when there
                  are none.
*/
#line 251
AptValue *MapCmdTranslator::sMethod_GetLegendIcons(AptValue *pThis, int nParams)
{
    AptValue **allIcons = NULL;
    AptValue *retval = NULL;

    eastl::vector<Sk8::BE::MapBackend::sChallengeIconDetail,eastl::allocator> details;
    details.clear();
    Sk8::BE::MapBackend::GetLegendIconDetails(details);

    int numIcons = details.size();

    if (numIcons > 0)
    {
        allIcons = new (kMemCategory_FE, "Legend Icons", EA::Allocator::MEM_PERM) AptValue *[numIcons];

        for (int i = 0; i < numIcons; ++i)
        {
            Sk8::BE::MapBackend::sChallengeIconDetail &icon = details[i];

            XCORE_PRINT("FE", "Legend details going to FE:\n");
            XCORE_PRINT("FE", "\tIcon Name: '%s'\n", icon.mName.c_str());
            XCORE_PRINT("FE", "\tIcon Progression Category: %d\n", icon.mProgession);
            XCORE_PRINT("FE", "\tIcon Type: %d\n", icon.mIconType);

            allIcons[i] = AptExtObject::CreateNewAptObject(5);
            AddReturnParam(allIcons[i], "index", icon.mChallengeIndex);
            AddReturnParam(allIcons[i], "name", icon.mName.c_str());
            AddReturnParam(allIcons[i], "progression", icon.mProgession);
            AddReturnParam(allIcons[i], "iconType", icon.mIconType);
            AddReturnParam(allIcons[i], "x", icon.mPosition.GetX());
            AddReturnParam(allIcons[i], "y", icon.mPosition.GetY());
            AddReturnParam(allIcons[i], "pinchpoint", icon.mbPinchPoint);
        }
        details.clear();
    }


    if (allIcons == NULL)
    {
        retval = AptValueFactory::CreateUndefined();
    }
    else
    {
        retval = AptValueFactory::CreateArray(numIcons, allIcons);
        delete[] allIcons;
    }

    return retval;
}

// 0x837EB0E0
/**
  \brief The challenge icons of a progression category.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BE::eMapProgCategory (parameter 0).
  \return         An array of objects (index, name, progression, iconType, x, y, worldX, worldY, completed,
                  pinchpoint); undefined when there are none.
*/
#line 301
AptValue *MapCmdTranslator::sMethod_GetChallengeIcons(AptValue *pThis, int nParams)
{
    AptValue **locationDetail = NULL;
    AptValue *retval = NULL;

    Sk8::BE::eMapProgCategory category = static_cast<Sk8::BE::eMapProgCategory>(GetIntParam(0));

    eastl::vector<Sk8::BE::MapBackend::sChallengeIconDetail,eastl::allocator> details;
    details.clear();
    Sk8::BE::MapBackend::GetChallengeIconDetailsByProgression(category, details);
    int count = details.size();

    if (count > 0)
    {
        locationDetail = new (kMemCategory_FE, "Coverage-Icon-Locations", EA::Allocator::MEM_PERM) AptValue *[count];
        XCORE_ASSERT(locationDetail);


        for (int i = 0; i < count; ++i)
        {
            Sk8::BE::MapBackend::sChallengeIconDetail &pIcon = details[i];

            locationDetail[i] = AptExtObject::CreateNewAptObject(9);
            AddReturnParam(locationDetail[i], "index", pIcon.mChallengeIndex);
            AddReturnParam(locationDetail[i], "name", pIcon.mName.c_str());
            AddReturnParam(locationDetail[i], "progression", pIcon.mProgession);
            AddReturnParam(locationDetail[i], "iconType", pIcon.mIconType);
            AddReturnParam(locationDetail[i], "x", pIcon.mPosition.GetX());
            AddReturnParam(locationDetail[i], "y", pIcon.mPosition.GetY());
            AddReturnParam(locationDetail[i], "worldX", pIcon.locationInWorld.GetX());
            AddReturnParam(locationDetail[i], "worldY", pIcon.locationInWorld.GetY());
            AddReturnParam(locationDetail[i], "completed", pIcon.mbCompleted);
            AddReturnParam(locationDetail[i], "pinchpoint", pIcon.mbPinchPoint);
        }
        details.clear();
    }


    if (locationDetail == NULL)
    {
        retval = AptValueFactory::CreateUndefined();
    }
    else
    {
        retval = AptValueFactory::CreateArray(count, locationDetail);
        delete[] locationDetail;
    }

    return retval;
}

// 0x837EB438
/**
  \brief Highlights a map icon.
  \param pThis    Unused.
  \param nParams  One: the icon index (parameter 0).
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_SetIconHilighted(AptValue *pThis, int nParams)
{
    int index = GetIntParam(0);
    Sk8::BE::MapBackend::SetIconHilighted(index);

    return AptValueFactory::CreateUndefined();
}

// 0x837EB478
/**
  \brief Whether a map icon is highlighted.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *MapCmdTranslator::sMethod_GetIconHilighted(AptValue *pThis, int nParams)
{
    bool highlighted = Sk8::BE::MapBackend::GetIconHilighted() != NULL;
    return AptValueFactory::CreateBoolean(highlighted);
}

// 0x837EB4C0
/**
  \brief The Apt file of the popup to show for the highlighted icon.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The file name as a string.
*/
AptValue *MapCmdTranslator::sMethod_GetPopupFile(AptValue *pThis, int nParams)
{
    eastl::basic_string<char,eastl::allocator> fileName = Sk8::BE::MapBackend::GetPopupFileName();

    return AptValueFactory::CreateString(fileName.c_str());
}

// 0x837EB508
/**
  \brief Asks whether to teleport to the highlighted challenge: remembers the challenge's map start location (else its
         location) and opens the confirmation popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_DoChallengeDialog(AptValue *pThis, int nParams)
{
    unsigned __int64 key = Sk8::BE::MapBackend::GetIconHilighted()->GetChallengeID();
    Attrib::Gen::challenges activity(key, 0);

    Sk8::Challenge::tLocationID result;

    // Teleport to the challenge's map start location when it has one.
    bool validAttrib = activity.MapStartLocation(result);
    if (validAttrib && result.LocationName != NULL && rw::core::stdc::StringLength(result.LocationName) != 0)
    {
        mTeleportLocation = result.LocationName;
    }
    else
    {
        mTeleportLocation = activity.Location().LocationName;
    }

    Sk8::BackEndState_MapScreen *pMap = static_cast<Sk8::BackEndState_MapScreen *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MapScreenMain));
    pMap->AllowInput(false);

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.OpenPopup(eSk8FEPopup_Transit_ConfirmChallengeTeleport, PopupCallback, NULL);

    return AptValueFactory::CreateUndefined();
}

// 0x837EB600
/**
  \brief Asks whether to travel to the highlighted train station: remembers its teleport location and opens the
         confirmation popup with the station's name in the message.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MapCmdTranslator::sMethod_DoTrainStationDialog(AptValue *pThis, int nParams)
{
    unsigned __int64 key = Sk8::BE::MapBackend::GetIconHilighted()->GetChallengeID();
    Attrib::Gen::challenges activity(key, 0);
    const char *name = activity.Title();

    char descBuffer[512];
    unsigned int hash = EA::Localizer::LocalizerManager::StringHash("ID_TRANSITMAP_POPUP_MESSAGE");
    EA::Localizer::LocalizerManager::FormatString(descBuffer, hash, name);

    mTeleportLocation = activity.TrainStationTeleportLocation().LocationName;

    Sk8::BackEndState_MapScreen *pMap = static_cast<Sk8::BackEndState_MapScreen *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MapScreenMain));
    pMap->AllowInput(false);

    FrontEndManager &fe = TheFrontEndManager::Instance();
    fe.OpenPopup(eSk8FEPopup_Transit_ConfirmNewTrainStation, descBuffer, PopupCallback, NULL);

    return AptValueFactory::CreateUndefined();
}

// 0x837EB6E0
/**
  \brief The skater's position on the main map.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object with x and y.
*/
AptValue *MapCmdTranslator::sMethod_GetSkaterLocationOnMainMap(AptValue *pThis, int nParams)
{
    rw::math::vpu::Vector2 location = Sk8::BE::MapBackend::GetSkaterLocationOnMainMap();

    AptValue *pRetVal = AptExtObject::CreateNewAptObject(2);
    AddReturnParam(pRetVal, "x", location.GetX());
    AddReturnParam(pRetVal, "y", location.GetY());

    return pRetVal;
}

// 0x837EB760
/**
  \brief The text of the challenge popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object with name, desc, type and objective0..2.
*/
AptValue *MapCmdTranslator::sMethod_GetChallengePopupDetail(AptValue *pThis, int nParams)
{
    Sk8::BE::MapBackend::sChallengePopupDetail popup = Sk8::BE::MapBackend::GetChallengePopupDetail();

    AptValue *pRetVal = AptExtObject::CreateNewAptObject(6);
    AddReturnParam(pRetVal, "name", popup.mName.c_str());
    AddReturnParam(pRetVal, "desc", popup.mDesc.c_str());
    AddReturnParam(pRetVal, "type", popup.mType.c_str());
    AddReturnParam(pRetVal, "objective0", popup.mObjectives[0].c_str());
    AddReturnParam(pRetVal, "objective1", popup.mObjectives[1].c_str());
    AddReturnParam(pRetVal, "objective2", popup.mObjectives[2].c_str());

    return pRetVal;
}

// 0x837EB860
/**
  \brief The text of the spot popup.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object with name, desc, abd, isOwned and spotIndex.
*/
AptValue *MapCmdTranslator::sMethod_GetSpotPopupDetail(AptValue *pThis, int nParams)
{
    Sk8::BE::MapBackend::sSpotPopupDetail popup = Sk8::BE::MapBackend::GetSpotPopupDetail();

    AptValue *pRetVal = AptExtObject::CreateNewAptObject(3);
    AddReturnParam(pRetVal, "name", popup.mName.c_str());
    AddReturnParam(pRetVal, "desc", popup.mDesc.c_str());
    AddReturnParam(pRetVal, "abd", popup.mAbd);
    AddReturnParam(pRetVal, "isOwned", popup.mIsOwned);
    AddReturnParam(pRetVal, "spotIndex", popup.mSpotIndex);

    return pRetVal;
}

// 0x837EB920
/**
  \brief The district the mini map shows.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The district's name as a string ("unknown" for any other value).
*/
AptValue *MapCmdTranslator::sMethod_GetMiniMapDistrict(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Instance();
    FrontEndMiniMap &miniMap = *fe.GetMiniMap();   // 10/10 (HUD2): Sk8::HUD::MiniMap &miniMap = static_cast<Sk8::HUD::MiniMap &>(fe.GetHUDManager2().GetHUD(Sk8::HUD::eHUDComponent_MiniMap));

    Sk8::BE::eMapDistrict district = miniMap.GetMiniMapDistrict();

    const char *pDistrictString = "unknown";

    switch (district)
    {
        case Sk8::BE::eMapDistrict_Suburbs:
        {
            pDistrictString = "suburbs";
            break;
        }
        case Sk8::BE::eMapDistrict_UrbanResidential:
        {
            pDistrictString = "urbanres";
            break;
        }
        case Sk8::BE::eMapDistrict_Financial:
        {
            pDistrictString = "financial";
            break;
        }
        case Sk8::BE::eMapDistrict_OldTown:
        {
            pDistrictString = "oldTown";
            break;
        }
        case Sk8::BE::eMapDistrict_Industry:
        {
            pDistrictString = "industry";
            break;
        }
        case Sk8::BE::eMapDistrict_Outskirts:
        {
            pDistrictString = "outskirts";
            break;
        }
    }

    return AptValueFactory::CreateString(pDistrictString);
}

// 0x837EBA28
/**
  \brief Which film challenges the HUD should show: open hero/anti-hero film challenges and whether they are
         pinch points.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         0 none (or an online/party/active mission), 1 hero, 2 hero pinch point, 3 anti-hero, 4 anti-hero
                  pinch point, 5 both, 6 hero pinch point + anti-hero, 7 hero + anti-hero pinch point, 8 both pinch
                  points.
*/
AptValue *MapCmdTranslator::sMethod_GetHUDFilmState(AptValue *pThis, int nParams)
{
    int state = 0;

    if (Sk8::BE::MissionBackEndManager::IsOnlineMission() || Sk8::BE::MissionBackEndManager::IsPartyPlayMission())
        return AptValueFactory::CreateInteger(0);

    if (!Sk8::BE::MissionBackEndManager::IsMissionInactive())
        return AptValueFactory::CreateInteger(0);

    eastl::vector<cImportedChallengeWrapper *,eastl::allocator> heroFilmChallenges;
    eastl::vector<cImportedChallengeWrapper *,eastl::allocator> antiheroFilmChallenges;
    TheProgressionManager::Get().GetOpenChallenges(Sk8::Challenge::eChallengeTypes_Film, Sk8::BE::eMapProgCategory_Hero, &heroFilmChallenges);
    TheProgressionManager::Get().GetOpenChallenges(Sk8::Challenge::eChallengeTypes_Film, Sk8::BE::eMapProgCategory_AntiHero, &antiheroFilmChallenges);

    unsigned int numHeroFilmChallenges = heroFilmChallenges.size();
    unsigned int numAntiHeroFilmChallenges = antiheroFilmChallenges.size();

    // A single open film challenge of a path can be that path's pinch point.
    bool heroFilmPinchPoint = false;
    if (numHeroFilmChallenges == 1)
    {
        cImportedChallengeWrapper *challengeInfo = heroFilmChallenges[0];
        heroFilmPinchPoint = TheProgressionManager::Get().IsChallengePinchPoint(challengeInfo->mKey);
    }

    bool antiHeroFilmPinchPoint = false;
    if (numAntiHeroFilmChallenges == 1)
    {
        cImportedChallengeWrapper *challengeInfo = antiheroFilmChallenges[0];
        antiHeroFilmPinchPoint = TheProgressionManager::Get().IsChallengePinchPoint(challengeInfo->mKey);
    }

    if (heroFilmPinchPoint == true && antiHeroFilmPinchPoint == true)
    {
        state = 8;
    }
    else if (numHeroFilmChallenges >= 1 && antiHeroFilmPinchPoint == true)
    {
        state = 7;
    }
    else if (heroFilmPinchPoint == true && numAntiHeroFilmChallenges >= 1)
    {
        state = 6;
    }
    else if (numHeroFilmChallenges >= 1 && numAntiHeroFilmChallenges >= 1)
    {
        state = 5;
    }
    else if (antiHeroFilmPinchPoint == true)
    {
        state = 4;
    }
    else if (numAntiHeroFilmChallenges >= 1)
    {
        state = 3;
    }
    else if (heroFilmPinchPoint == true)
    {
        state = 2;
    }
    else if (numHeroFilmChallenges >= 1)
    {
        state = 1;
    }

    return AptValueFactory::CreateInteger(state);
}

// 0x837EBCC0
/**
  \brief The name of a map icon.
  \param pThis    Unused.
  \param nParams  Two: the Sk8::BE::eMapProgCategory (parameter 0, passed as a number) and the
                  Sk8::BE::eMapIconType (parameter 1).
  \return         The name as a string; undefined when there is none.
*/
AptValue *MapCmdTranslator::sMethod_GetIconName(AptValue *pThis, int nParams)
{
    int intVal = static_cast<int>(GetFloatParam(0));
    Sk8::BE::eMapProgCategory prog = static_cast<Sk8::BE::eMapProgCategory>(intVal);
    Sk8::BE::eMapIconType iconType = static_cast<Sk8::BE::eMapIconType>(GetIntParam(1));

    const char *name = Sk8::BE::MapBackend::GetMapIconName(prog, iconType);
    if (name != NULL)
        return AptValueFactory::CreateString(name);
    else
        return AptValueFactory::CreateUndefined();
}

// 0x837EBD48
/**
  \brief Whether an unlockable location is locked.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BE::eUnlockableLocations (parameter 0).
  \return         A boolean (true while locked).
*/
AptValue *MapCmdTranslator::sMethod_GetLocationUnlocked(AptValue *pThis, int nParams)
{
    Sk8::BE::eUnlockableLocations loc = static_cast<Sk8::BE::eUnlockableLocations>(GetIntParam(0));

    return AptValueFactory::CreateBoolean(Sk8::BE::MapBackend::GetLocationLocked(loc));
}

// 0x837EBD88
/**
  \brief The district of an unlockable location.
  \param pThis    Unused.
  \param nParams  One: the Sk8::BE::eUnlockableLocations (parameter 0).
  \return         The district as an integer.
*/
AptValue *MapCmdTranslator::sMethod_GetUnlockableLocationDistrict(AptValue *pThis, int nParams)
{
    Sk8::BE::eUnlockableLocations loc = static_cast<Sk8::BE::eUnlockableLocations>(GetIntParam(0));

    return AptValueFactory::CreateInteger(Sk8::BE::MapBackend::GetUnlockableLocationDistrict(loc));
}

// 0x837EBDC8
/**
  \brief The map coverage status from the logbook.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The Sk8::BE::eCoverageStatus as an integer.
*/
AptValue *MapCmdTranslator::sMethod_GetCoverageState(AptValue *pThis, int nParams)
{

    Sk8::BE::LogBookBackend *pLogBookBE = static_cast<Sk8::BE::LogBookBackend *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_LOGBOOK));

    return AptValueFactory::CreateInteger(pLogBookBE->GetCoverageStatus());
}

// 0x837EBE08
/**
  \brief The map screen's analogue input, x axis.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The input as a float.
*/
AptValue *MapCmdTranslator::sMethod_GetAnalogueInputX(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_MapScreen *pMap = static_cast<Sk8::BackEndState_MapScreen *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MapScreenMain));
    return AptValueFactory::CreateFloat(pMap->GetInputX());
}

// 0x837EBE48
/**
  \brief The map screen's analogue input, y axis.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The input as a float.
*/
AptValue *MapCmdTranslator::sMethod_GetAnalogueInputY(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_MapScreen *pMap = static_cast<Sk8::BackEndState_MapScreen *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MapScreenMain));
    return AptValueFactory::CreateFloat(pMap->GetInputY());
}

// 0x837EBE88
/**
  \brief Answer of the teleport confirmation popups: yes teleports to mTeleportLocation by train, no returns to
         the map's detail view.
  \param popupid  Unused.
  \param index    The chosen button (1 = yes).
  \param pObject  Unused.
*/
void MapCmdTranslator::PopupCallback(int popupid, int index, void *pObject)
{
    if (index == 1)
    {
        Sk8::BackEndState_LoadingQuick *loadQuick = static_cast<Sk8::BackEndState_LoadingQuick *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_LoadingQuick));
        loadQuick->SetTeleportAudioType(Sk8::BackEndState_LoadingQuick::eTeleportAudio_Train);

        SK8App->GetFlowMan().SendMessage(new (kMemCategory_System, "Flow::Teleport", 0) Flow::StateMessage_TeleportToLocation(mTeleportLocation.c_str()));

        Sk8::BE::StatsBackEnd *statsBackEnd = static_cast<Sk8::BE::StatsBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_STATS));
        statsBackEnd->UpdateStats(Sk8::BE::StatsBackEnd::eStatistic_Public_Transport_Number_of_times_used, 1.0f, false);

        Sk8::StateManagerBackEnd &beState = TheStateManagerBackEnd::Instance();
        beState.PopToState(eSk8HUDState_Idle);
    }
    else
    {
        Sk8::BE::MapBackend::SetScreenState(Sk8::BE::eMapScreenState_Detail);

        Sk8::BackEndState_MapScreen *pMap = static_cast<Sk8::BackEndState_MapScreen *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MapScreenMain));
        pMap->AllowInput(true);
    }
}

// 0x837EBFD0
/**
  \brief The skater's heading for the "you are here" marker.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The angle in degrees as a float.
*/
AptValue *MapCmdTranslator::sMethod_GetYAHOrientationInDegree(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_MapScreen *pMap = static_cast<Sk8::BackEndState_MapScreen *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MapScreenMain));
    return AptValueFactory::CreateFloat(pMap->GetSkaterOrientation());
}

} // namespace FE
} // namespace Sk8
