// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Front-end types: dynamic textures (FEDynamicTexture and its JPEG variants), the minimap,
/// picture views, and the enumerations of the front end's states, screens, popups and sounds.

#ifndef FE_FE_THUMBNAIL_H
#define FE_FE_THUMBNAIL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe_audio.h"   // eFEMusicState, eFESoundMessage (defined there)
#include "fe_indicator.h"
#include "NetPtr.h"
#include "apt.h"  // AptInputState
#include "aptinputkeycode.h"  // AptInputType, AptInputType_Down, AptInputType_Left, AptInputType_PadCircle, AptInputType_PadCross, AptInputType_PadL2, ...
#include "AptStd/aptmatrix.h"
#include "assets/processtexturemanager.h"
#include "assman/assetloader.h"
#include "audio/music/musictasks.h"
#include "be/be_online.h"
#include "EASTL/hash_map.h"
#include "input/inputsk8.h"
#include "net/netinterfaces.h"
#include "render/imageoperateman.h"
#include "render/renderman.h"
#include "rw/math/vpu/detail/vector2_type_inline.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/colour.h"

namespace JPEG {

struct tImageData;

} // namespace JPEG

namespace Sk8 {
namespace Net {

class OutputEvent;

} // namespace Net
} // namespace Sk8

class cInstanceScope;
namespace eastl {

struct intrusive_list_node;

} // namespace eastl

namespace renderengine {

class VertexDescriptor;

} // namespace renderengine

struct tGameTextureAsset;

namespace Sk8 {
namespace FE {

/// Type of an Apt (ActionScript) value passed to a command translator
/// (AptBaseCmdTranslator::GetParamType).
enum AptValueType
{
    AptTypeInt = 0,
    AptTypeFloat = 1,
    AptTypeBool = 2,
    AptTypeString = 3,
    AptTypeUndefined = 4,
};

/// The back-end states: front-end screens and HUD states, one BackEndState each in
/// StateManagerBackEnd.
enum eSk8HUDState : int
{
    eSk8HUDState_Idle = 0,
    eSk8HUDState_FreeSkate = 1,
    eSk8HUDState_NIS = 2,
    eSk8HUDState_MapScreenMain = 3,
    eSk8HUDState_LogBookFront = 4,
    eSk8HUDState_SpotBibleFront = 5,
    eSk8HUDState_SkateShopClerk = 6,
    eSk8HUDState_SkateShopLounge = 7,
    eSk8HUDState_SkateShopStore = 8,
    eSk8HUDState_SkateShopCoffeeTable = 9,
    eSk8HUDState_SkateShopSponsers = 10,
    eSk8HUDState_SkateShopMagazines = 11,
    eSk8HUDState_Sidekick = 12,
    eSk8HUDState_SidekickVideo = 13,
    eSk8HUDState_ReadMessage = 14,
    eSk8HUDState_MissionFilmChallenge = 15,
    eSk8HUDState_MissionSpotChallenge = 16,
    eSk8HUDState_MissionPhotoChallenge = 17,
    eSk8HUDState_MissionSkateChallenge = 18,
    eSk8HUDState_MissionTutorialChallenge = 19,
    eSk8HUDState_Backpack = 20,
    eSk8HUDState_TermsOfService = 21,
    eSk8HUDState_Options = 22,
    eSk8HUDState_EndChallengeOptions = 23,
    eSk8HUDState_MedicalBill = 24,
    eSk8HUDState_UnlockOverlay = 25,
    eSk8HUDState_Replay = 26,
    eSk8HUDState_PhotoSave = 27,
    eSk8HUDState_ReplaySave = 28,
    eSk8HUDState_OnlinePhotoSave = 29,
    eSk8HUDState_OnlineFootageSave = 30,
    eSk8HUDState_RatingMenu = 31,
    eSk8HUDState_Cheats = 32,
    eSk8HUDState_TrickTutorial = 33,
    eSk8HUDState_MissionDeathRaceChallenge = 34,
    eSk8HUDState_MissionSpotRaceChallenge = 35,
    eSk8HUDState_MissionBestTrickChallenge = 36,
    eSk8HUDState_MissionProChallenge = 37,
    eSk8HUDState_MissionJamChallenge = 38,
    eSk8HUDState_MissionDemoChallenge = 39,
    eSk8HUDState_MissionXGamesMegarampChallenge = 40,
    eSk8HUDState_MissionXGamesStreetSkatingChallenge = 41,
    eSk8HUDState_CaC = 42,
    eSk8HUDState_CaCDetails = 43,
    eSk8HUDState_ExtrasMenu = 44,
    eSk8HUDState_BonusVideo = 45,
    eSk8HUDState_Credits = 46,
    eSk8HUDState_MainMenu = 47,
    eSk8HUDState_BootFlow = 48,
    eSk8HUDState_LeaderBoard = 49,
    eSk8HUDState_XGamesLeaderBoard = 50,
    eSk8HUDState_MoviePlayer = 51,
    eSk8HUDState_MoviePlayerROP = 52,
    eSk8HUDState_MoviePlayerNoTransition = 53,
    eSk8HUDState_LoadingTips = 54,
    eSk8HUDState_LoadingController = 55,
    eSk8HUDState_LoadingQuick = 56,
    eSk8HUDState_LoadingBlank = 57,
    eSk8HUDState_LoadingWelcome = 58,
    eSk8HUDState_Intro = 59,
    eSk8HUDState_HowToPlaySubscreen = 60,
    eSk8HUDState_HowToPlay = 61,
    eSk8HUDState_AdidasPromotion = 62,
    eSk8HUDState_TransitMap = 63,
    eSk8HUDState_Profile = 64,
    eSk8HUDState_SignUpPoster = 65,
    eSk8HUDState_Popup = 66,
    eSk8HUDState_MissionFollowMeChallenge = 67,
    eSk8HUDState_VirtualKeyboard = 68,
    eSk8HUDState_ComingSoon = 69,
    eSk8HUDState_PartyPlay = 70,
    eSk8HUDState_Challenge101 = 71,
    eSk8HUDState_ChallengeInfo = 72,
    eSk8HUDState_TutorialComplete = 73,
    eSk8HUDState_PressA = 74,
    eSk8HUDState_FreeSkateOption = 75,
    eSk8HUDState_Teleporter = 76,
    eSk8HUDState_JackedOverlay = 77,
    eSk8HUDState_UnlockCoverageOverlay = 78,
    eSk8HUDState_MainMenuOptions = 79,
    eSk8HUDState_ESRB = 80,
    eSk8HUDState_Max = 81,
    eSk8HUDState_Unknown = 82,
};

/// A back-end state as debug output lists it: state, sub-state, on the HUD stack or not.
struct BEStateDebug
{
    eSk8HUDState mState;
    int mSubState;
    bool mIsHUD;
};

/// A texture the front end draws (screenshots, photos, online pictures): an asset ID with the
/// size and the four corner UVs it is drawn with. Subclasses load and unload the texture data
/// (Load/Unload); UnloadAsset hands the asset to the process texture manager for removal, after
/// which mUnloadCallback frees its image resource.
class FEDynamicTexture
{
public:
    /// Callback of the texture removals UnloadAsset requests: frees the removed texture's image
    /// resource (cImageOperateMan::FreeTexResource, FE memory category).
    class FEDynamicTextureUnloadCallback : public assman::cAssetRequestPollCallback
    {
    public:
        // 0x8385CA80
        FEDynamicTextureUnloadCallback()
        {
            // Builds and destroys a temporary base object (the base is already constructed by
            // then); the binary does the same.
            assman::cAssetRequestPollCallback();
        }

        // 0x8385CB80
        virtual ~FEDynamicTextureUnloadCallback()
        {
        }

    protected:
        // 0x8385CAD0
        virtual void OnComplete(assman::cAssetID assetID)
        {
            xcore::MemCategoryID memcategoryID;
            memcategoryID = kMemCategory_FE;
            Sk8::Render::RenderMan::Get()->GetImageOperateMan()->FreeTexResource(assetID, memcategoryID);
        }
    };

protected:
    volatile unsigned __int64 mAssetID;
    volatile float mWidth;
    volatile float mHeight;
    static FEDynamicTexture::FEDynamicTextureUnloadCallback mUnloadCallback;
    rw::math::vpu::Vector2 mUV[4];

public:
    // 0x83836DC0
    FEDynamicTexture(float width, float height)
    : mAssetID(assman::kNullAssetID),
      mWidth(width),
      mHeight(height)
    {
        mUV[0] = STANDARD_UV[0];
        mUV[1] = STANDARD_UV[1];
        mUV[2] = STANDARD_UV[2];
        mUV[3] = STANDARD_UV[3];
    }

    // 0x83837018
    FEDynamicTexture(assman::cAssetID assetId, float width, float height)
    : mAssetID(assetId),
      mWidth(width),
      mHeight(height)
    {
        mUV[0] = STANDARD_UV[0];
        mUV[1] = STANDARD_UV[1];
        mUV[2] = STANDARD_UV[2];
        mUV[3] = STANDARD_UV[3];
    }

    // 0x83837140
    FEDynamicTexture(assman::cAssetID assetId, float width, float height, rw::math::vpu::Vector2 uv0, rw::math::vpu::Vector2 uv1, rw::math::vpu::Vector2 uv2, rw::math::vpu::Vector2 uv3)
    : mAssetID(assetId),
      mWidth(width),
      mHeight(height)
    {
        mUV[0] = uv0;
        mUV[1] = uv1;
        mUV[2] = uv2;
        mUV[3] = uv3;
    }

    // 0x83836EE8
    virtual ~FEDynamicTexture()
    {
        UnloadAsset();
    }

    // 0x83837370
    volatile unsigned __int64 GetAssetID()
    {
        return mAssetID;
    }

    virtual void Load() = 0;

    virtual void Unload() = 0;

    void SetSize(float width, float height);

    // 0x83837380
    volatile float GetWidth()
    {
        return mWidth;
    }

    // 0x83837390
    volatile float GetHeight()
    {
        return mHeight;
    }

    // 0x838373A0
    const rw::math::vpu::Vector2 *GetUV() const
    {
        return mUV;
    }

protected:
    // 0x83836F20
    /// Has the process texture manager remove the texture (mUnloadCallback then frees its image
    /// resource) and clears mAssetID; nothing when no asset is set.
    void UnloadAsset()
    {
        if (mAssetID != assman::kNullAssetID)
        {
            SingletonHolder<cProcessTextureManager,DynamicMemorySingletonTypeTraits<cProcessTextureManager> >::Get()
                .RemTexture(mAssetID, &mUnloadCallback);
            mAssetID = assman::kNullAssetID;
        }
    }
};

/// Media browser JPEG textures, loaded from an asset, a file or decoded image data.
class FEMediaBrowserJPEGTextureFromAsset : public FEDynamicTexture
{
public:
    FEMediaBrowserJPEGTextureFromAsset(assman::cAssetID assetId, float width, float height, rw::math::vpu::Vector2 uv0, rw::math::vpu::Vector2 uv1, rw::math::vpu::Vector2 uv2, rw::math::vpu::Vector2 uv3);

    FEMediaBrowserJPEGTextureFromAsset(assman::cAssetID assetId, float width, float height);

    virtual ~FEMediaBrowserJPEGTextureFromAsset();

    virtual void Load();

    virtual void Unload();
};

class FEMediaBrowserJPEGTextureFromFile : public FEDynamicTexture
{
    char mFilename[128];

public:
    FEMediaBrowserJPEGTextureFromFile(const char *filename, float width, float height);

    virtual ~FEMediaBrowserJPEGTextureFromFile();

    virtual void Load();

    virtual void Unload();
};

class FEMediaBrowserJPEGTextureFromImage : public FEDynamicTexture
{
    JPEG::tImageData *mImageData;

public:
    FEMediaBrowserJPEGTextureFromImage(JPEG::tImageData *image, float width, float height);

    virtual ~FEMediaBrowserJPEGTextureFromImage();

    virtual void Load();

    virtual void Unload();
};

/// JPEG texture downloaded from the online service by blob ID (answers come as network
/// events and messages).
class FEOnlineJPEGTexture : public FEDynamicTexture, protected Sk8::Net::IEventListener
{
    __int64 mBlobID;
    int mTransactionID;
    bool mAttached;

public:
    FEOnlineJPEGTexture(__int64 id, float width, float height);

    FEOnlineJPEGTexture(__int64 id);

    virtual ~FEOnlineJPEGTexture();

    virtual void Load();

    virtual void Unload();

    virtual void OnEvent(const Sk8::Net::OutputEvent &event);

    virtual void OnMessage(const Sk8::Net::Ptr<Sk8::Net::Message> &message, __int64 srcId);
};

/// JPEG texture made from a picture buffer in memory.
class FEOnlineViewJPEGTexture : public FEDynamicTexture
{
    void *mpBuffer;
    unsigned int mSize;

public:
    FEOnlineViewJPEGTexture(void *pictureBuffer, unsigned int size, float width, float height);

    virtual ~FEOnlineViewJPEGTexture();

    virtual void Load();

    virtual void Unload();
};

/// Front-end mode: default, or the film mission's.
enum FEState
{
    FE_State_Default = 0,
    FE_State_FilmMission = 1,
};

/// Front-end minimap: an icon (type, position, rotation, scale, state, path), a set of 50
/// icons, the icon manager (sim, copy and render sets, exchanged under a mutex) and the map
/// (tile textures per location and district, zoom, marker and north arrows).
struct MiniMapIcon
{
    unsigned int mType;
    bool mPinchPoint;
    rw::math::vpu::Vector2 mPos;
    float mRot;
    float mScale;
    int mState;
    int mPath;

    MiniMapIcon(unsigned int, bool, rw::math::vpu::Vector2, float, int, int);

    MiniMapIcon();

    bool IsValid() const;

    void Reset();

    assman::cAssetID GetAssetID() const;
};

class FrontEndMiniMapIcons
{
    MiniMapIcon mIcons[50];

public:
    FrontEndMiniMapIcons();

    const MiniMapIcon &GetMinimapIcon(int) const;

    bool AddIcon(unsigned int, const rw::math::vpu::Vector2 &, float, float, int, int, bool);

    void Clear();
};

class FrontEndMiniMapIconManager
{
    static const int ONLINE_PLAYER_ICON_FILTER_INDEX = 31;
    unsigned int mVisibleIconTypes;
    unsigned int mVisibleIconZones;
    unsigned int mCurrentDestination;
    FrontEndMiniMapIcons mSimIcons;
    FrontEndMiniMapIcons mCopyIcons;
    FrontEndMiniMapIcons mRenderIcons;
    EA::Thread::Mutex mIconsMutex;

public:
    FrontEndMiniMapIconManager();

    ~FrontEndMiniMapIconManager();

    void Initialize();

    void Shutdown();

    void Update(unsigned int, float, float);

    void Render(unsigned int, float, float, float, float, float, float, float);

    const FrontEndMiniMapIcons &GetMiniMapIcons() const;

private:
    xcore::tRGBA GetIconColorTreatment(const MiniMapIcon &, float, float);

    void RenderIconOnScreen(const MiniMapIcon &, float, float, int, float, float, float, float, float);

    void WriteMiniMapIcons();

    void ReadMiniMapIcons();
};

class FrontEndMiniMap
{
    typedef eastl::hash_map<unsigned int,assman::cAssetID,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> TileAssetMap;
    assman::cAssetID mTextureID;
    FrontEndMiniMapIconManager mIconManager;
    float mCurrentZoom;
    int mCurrentLocationId;
    char *mCurrentLocationName;
    int mBoarderRingAsset;
    int mChallengeType;
    float mBaseZoom;
    eastl::hash_map<unsigned int,assman::cAssetID,eastl::hash<unsigned int>,eastl::equal_to<unsigned int>,eastl::allocator,0> mTileAssetMap;
    rw::math::vpu::Vector3 mMiniMapDirection;
    Sk8::BE::eMapDistrict mCurrentMiniMapDistrict;
    cInstanceScope *mMinimapScope;
    renderengine::VertexDescriptor *mVertexDescriptor;
    const renderengine::VertexProgramState *mVertexProgramState;
    rw::Resource mVertexDescriptorRes;
    bool mInitialized;
    unsigned int mMapTileHash[128][128];

public:
    FrontEndMiniMap();

    ~FrontEndMiniMap();

    void Initialize();

    void Shutdown();

    void Render(unsigned int, const rw::math::vpu::Matrix44 &);

    void Update(unsigned int);

    void SetupForChallenge(int);

    const FrontEndMiniMapIcons &GetMiniMapIcons() const;

    void AddTileAsset(assman::cAssetID, int, int);

    void RemoveTileAsset(int, int);

    void SetMiniMapDistrict(Sk8::BE::eMapDistrict);

    Sk8::BE::eMapDistrict GetMiniMapDistrict();

    void UpdateMiniMapLook(unsigned __int64);

    void InitializeMiniMapDistrict(Sk8::BE::eMapDistrict);

private:
    void GenerateAssetHashTable();

    int GetMapTileDim();

    tGameTextureAsset *GetTileAsset(int, int);

    void GrabVerts(rw::math::vpu::Vector4 *, float, float, float, float);

    void PositionVertsOnScreen(rw::math::vpu::Vector4 *, float, float, float, float, float, float);

    void RenderMap(const rw::math::vpu::Vector3 &, float, float, const rw::math::vpu::Vector2 &);

    void RenderIcons(unsigned int, const rw::math::vpu::Vector3 &, float, float, const rw::math::vpu::Vector2 &);

    void RenderMarkerArrow(unsigned int, const rw::math::vpu::Vector3 &, float, float, const rw::math::vpu::Vector2 &);

    void RenderNorthArrow(unsigned int, const rw::math::vpu::Vector3 &, float, float, const rw::math::vpu::Vector2 &);

    xcore::tRGBA GetMarkerArrowColorTreatment(float);

    void SetBaseZoom(float);

    float GetMiniMapZoom();

    void UpdateZoom(float, float);

    void Debug_RenderMap_Outline(int, const rw::math::vpu::Vector4 *);

    void Debug_MinimapViewPort(const rw::math::vpu::Vector2 &);

    unsigned int GetTileAssetHash(int, int);
};

/// A row of pictures (FEDynamicTexture) shown mViewSize at a time from mCurViewStartIndex.
class FrontEndPicture
{
    eastl::vector<FEDynamicTexture *,eastl::allocator> mTextures;
    int mViewSize;
    int mCurViewStartIndex;

public:
    FrontEndPicture();

    virtual ~FrontEndPicture();

    void Initialize();

    void Shutdown();

    void HandleOverlayReady();

    void Render(unsigned int dT, const rw::math::vpu::Matrix44 &view_matrix, char *target);

    void Update(unsigned int dT);

    void Reset();

    // 0x82C7B1D0
    void AddPicture(FEDynamicTexture *texture)
    {
        mTextures.push_back(texture);
    }

    void Setup(int viewSize);

    // 0x83834B40
    int GetNumPictures()
    {
        return mTextures.size();
    }

    void MoveView(int offset);

    // 0x83834B70
    int GetViewStartIndex()
    {
        return mCurViewStartIndex;
    }

private:
    void RenderAsset(rw::math::vpu::Vector2 center, const rw::math::vpu::Matrix44 &view_matrix, float width, float height, tGameTextureAsset *asset, const rw::math::vpu::Vector2 *pUV);

    tGameTextureAsset *GetAsset(assman::cAssetID assetId);

    void GrabVerts(rw::math::vpu::Vector4 *verts, float left, float top, float width, float heigh);

    void PositionVertsOnScreen(rw::math::vpu::Vector4 *verts, float screen_x, float screen_y, float rot, float rot_offset_x, float rot_offset_y, float zoom);

    int GetParseIndex(char *str);

    bool IsNumeric(char c);

    void ReloadViewableTextures();
};

/// Subtitle file layout: header, one start time and string hash per subtitle, and the
/// lookup table from name hash to position.
struct SubtitleFileHeader_t
{
    unsigned int fileIDA;
    unsigned int fileIDB;
    unsigned int numSubtitles;
    unsigned int numBytesData;
};

struct SubtitleInfo_t
{
    unsigned short startTime;
    unsigned int stringHash;
};

struct SubtitleLookupInfo_t
{
    unsigned int mNameHash;
    unsigned int mPosition;
};

/// When a screen's transition plays: not at all, at the end, or at once.
enum TransitionType
{
    eTransitionType_None = 0,
    eTransitionType_TransitionAtEnd = 1,
    eTransitionType_TransitionNow = 2,
};

/// Calls the front end's ActionScript makes into the game.
enum eASCall
{
    eASCall_DumpScreen = 0,
    eASCall_Complete = 1,
    eASCall_Cancel = 2,
    eASCall_CardChange = 3,
    eASCall_OpenDialog = 4,
    eASCall_OpenDialogDebounce = 5,
    eASCall_CloseDialog = 6,
    eASCall_StopProcessingInput = 7,
    eASCall_AutosaveWarnDialog = 8,
    eASCall_ShowIcon = 9,
    eASCall_HideIcon = 10,
    eASCall_MovieComplete = 11,
    eASCall_LanguageChange = 12,
    eASCall_OpenPauseMenu = 13,
    eASCall_OpenReplayMenu = 14,
    eASCall_Shutdown = 15,
    eASCall_UpdatePersonalBests = 16,
    eASCall_RefreshTrickDisplay = 17,
    eASCall_CloseTrickDisplay = 18,
    eASCall_ResetTrickDisplay = 19,
    eASCall_UpdateStance = 20,
    eASCall_ActivateTrickScoring = 21,
    eASCall_SetTrickDisplayMode = 22,
    eASCall_OpenScreen = 23,
    eASCall_TransitionToScreen = 24,
    eASCall_MultiTransitionToScreen = 25,
    eASCall_RefreshSubtitle = 26,
    eASCall_RefreshTopSubtitle = 27,
    eASCall_CloseScreen = 28,
    eASCall_DestroyScreen = 29,
    eASCall_RegisterTemplate = 30,
    eASCall_SetScreenState = 31,
    eASCall_UpdateInput = 32,
    eASCall_ShowScreen = 33,
    eASCall_EnableBackground = 34,
    eASCall_StoreAndHideBackground = 35,
    eASCall_RestoreBackground = 36,
    eASCall_SetPopupData = 37,
    eASCall_SetVirtualKeyboardData = 38,
    eASCall_SwapDepths = 39,
    eASCall_ShowStreamStall = 40,
    eASCall_UpdateMessenger = 41,
    eASCall_CloseMessengerMenu = 42,
    eASCall_CloseMessenger = 43,
    eASCall_OpenProfile = 44,
    eASCall_CloseProfile = 45,
    eASCall_SwitchProfileScreen = 46,
    eASCall_UpdateOnlinePlayers = 47,
    eASCall_UpdateSidekickMessengerBar = 48,
    eASCall_SwitchSidekickSubScreen = 49,
    eASCall_PlaySidekickOutro = 50,
    eASCall_HighlightSidekickLT = 51,
    eASCall_HighlightSidekickRT = 52,
    eASCall_ShowOnlineLoadingIcon = 53,
    eASCall_NotifyHomepageLoadingIcon = 54,
    eASCall_RemoveOnlineLoadingIcon = 55,
    eASCall_UpdateOnlineEventLog = 56,
    eASCall_UpdateOnlineTimer = 57,
    eASCall_DisplayChyron = 58,
    eASCall_PlayChyronOutro = 59,
    eASCall_SetChyronVisible = 60,
    eASCall_SetPlatform = 61,
    eASCall_GetPlatform = 62,
    eASCall_SetScreenSize = 63,
    eASCall_SetScreenEdgeOffset = 64,
    eASCall_RegisterAptInputEnum = 65,
    eASCall_RegisterEnum = 66,
    eASCall_ReadyToProceede = 67,
    eASCall_UpdateOnlineStatus = 68,
    eASCall_ShowCentralMessage = 69,
    eASCall_LoadMessageDetails = 70,
    eASCall_FocusHomepageMenu = 71,
    eASCall_FocusHomepageNews = 72,
    eASCall_ResetCommunityMenu = 73,
    eASCall_RefreshPlaylist = 74,
    eASCall_SavePlaylist = 75,
    eASCall_UpdatePS3Button = 76,
    eASCall_UpdateDEMOMode = 77,
    eASCall_UpdatePALMode = 78,
    eASCall_PhotoSlotSelectionMode = 79,
    eASCall_RenderToWebDone = 80,
    eASCall_CloseRTWSlotSelector = 81,
    eASCall_ReplayPhotoUploadSelected = 82,
    eASCall_TransitionFromSlots = 83,
    eASCall_OpenBrowseCommunitySubscreen = 84,
    eASCall_OpenBrowseCommunityMedia = 85,
    eASCall_OpenSharedMediaSelection = 86,
    eASCall_CloseSidekickSubscreens = 87,
    eASCall_UpdateSidekickTimer = 88,
    eASCall_DisableOnlineHUDComponents = 89,
    eASCall_StartVideoLoad = 90,
    eASCall_VideoReady = 91,
    eASCall_SetVideoPlayStopText = 92,
    eASCall_ShowPS3InviteChyron = 93,
    eASCall_ClosePS3InviteChyron = 94,
    eASCall_IncomingCallStarted = 95,
    eASCall_IncomingCallEnded = 96,
    eASCall_SetSidekickCategoryText = 97,
    eASCall_Count = 98,
};

/// Inputs passed to Apt (start, select, navigation, ...).
enum eAptInput
{
    eAptInput_AptStart = 0,
    eAptInput_AptSelect = 1,
    eAptInput_AptNext = 2,
    eAptInput_AptPrevious = 3,
    eAptInput_AptOption = 4,
    eAptInput_AptMisc = 5,
    eAptInput_AptRShift1 = 6,
    eAptInput_AptRShift2 = 7,
    eAptInput_AptRShift3 = 8,
    eAptInput_AptLShift1 = 9,
    eAptInput_AptLShift2 = 10,
    eAptInput_AptLShift3 = 11,
    eAptInput_AptUp = 12,
    eAptInput_AptDown = 13,
    eAptInput_AptLeft = 14,
    eAptInput_AptRight = 15,
    eAptInput_AptDUp = 16,
    eAptInput_AptDDown = 17,
    eAptInput_AptDLeft = 18,
    eAptInput_AptDRight = 19,
    eAptInput_AptRStickUp = 20,
    eAptInput_AptRStickDown = 21,
    eAptInput_AptRStickLeft = 22,
    eAptInput_AptRStickRight = 23,
    eAptInput_AptLStickUp = 24,
    eAptInput_AptLStickDown = 25,
    eAptInput_AptLStickLeft = 26,
    eAptInput_AptLStickRight = 27,
    eAptInput_AptUpReleased = 28,
    eAptInput_AptDownReleased = 29,
    eAptInput_AptLeftReleased = 30,
    eAptInput_AptRightReleased = 31,
    eAptInput_AptDUpReleased = 32,
    eAptInput_AptDDownReleased = 33,
    eAptInput_AptDLeftReleased = 34,
    eAptInput_AptDRightReleased = 35,
    eAptInput_AptLStickUReleased = 36,
    eAptInput_AptLStickDReleased = 37,
    eAptInput_AptLStickLReleased = 38,
    eAptInput_AptLStickRReleased = 39,
    eAptInput_AptRStickUReleased = 40,
    eAptInput_AptRStickDReleased = 41,
    eAptInput_AptRStickLReleased = 42,
    eAptInput_AptRStickRReleased = 43,
    eAptInput_AptStartReleased = 44,
    eAptInput_AptSelectReleased = 45,
    eAptInput_AptNextReleased = 46,
    eAptInput_AptPreviousReleased = 47,
    eAptInput_AptOptionReleased = 48,
    eAptInput_AptMiscReleased = 49,
    eAptInput_AptRShift1Released = 50,
    eAptInput_AptRShift2Released = 51,
    eAptInput_AptRShift3Released = 52,
    eAptInput_AptLShift1Released = 53,
    eAptInput_AptLShift2Released = 54,
    eAptInput_AptLShift3Released = 55,
    eAptInput_Count = 56,
};

/// Apt cast geometry: render and shape types; a geometry info holds shapes, a shape its
/// rendering elements (line, solid or textured primitives).
enum eAptRenderType
{
    APTRENDERTYPE_LINE = 0,
    APTRENDERTYPE_SOLID = 1,
    APTRENDERTYPE_TEXTURECLAMPED = 2,
    APTRENDERTYPE_TEXTUREWRAPPED = 3,
};

enum eAptShapeType
{
    eAptShapeType_None = 0,
    eAptShapeType_Geometry = 1,
    eAptShapeType_Texture = 2,
};

/// Create-a-Character front end: colour palette items, flow commands (where it was
/// entered from), animations, categories, events, morph axes and states.
enum eCACColourPaletteItem
{
    eCACColourPaletteItem_FacialHair = 0,
    eCACColourPaletteItem_HeadHair = 1,
    eCACColourPaletteItem_SkinColour = 2,
    eCACColourPaletteItem_MAX = 3,
};

enum eCACFlowCommands
{
    eCACFlowCommands_InitialCAC = 0,
    eCACFlowCommands_FromSkateshop = 1,
    eCACFlowCommands_FromBackpackAccessories = 2,
    eCACFlowCommands_FromBackpackOutfit = 3,
    eCACFlowCommands_FromBackpackSkateboard = 4,
    eCACFlowCommands_ExitSave = 5,
    eCACFlowCommands_ExitDoNotSave = 6,
    eCACFlowCommands_MAX = 7,
};

enum eCaCAnimation
{
    eCaCAnimation_None = 0,
    eCaCAnimation_Idle = 1,
    eCaCAnimation_ShoesPositive = 2,
    eCaCAnimation_ShoesNegative = 3,
    eCaCAnimation_ShirtPositive = 4,
    eCaCAnimation_ShirtNegative = 5,
    eCaCAnimation_PantsPositive = 6,
    eCaCAnimation_PantsNegative = 7,
    eCaCAnimation_HatGlassesPositive = 8,
    eCaCAnimation_HatGlassesNegative = 9,
    eCaCAnimation_BoardPositive = 10,
    eCaCAnimation_BoardNegative = 11,
    eCaCAnimation_HeadIdle = 12,
    eCaCAnimation_MAX = 13,
};

enum eCaCCategory
{
    eCaCCategory_None = 0,
    eCaCCategory_Menu = 1,
    eCaCCategory_Body = 2,
    eCaCCategory_Head = 3,
    eCaCCategory_Outfit = 4,
    eCaCCategory_Accessory = 5,
    eCaCCategory_Board = 6,
    eCaCCategory_MAX = 7,
};

enum eCaCEvent
{
    eCaCEvent_None = 100,
    eCaCEvent_RefreshScreen = 101,
    eCaCEvent_AcceptSelection = 102,
    eCaCEvent_BlendBackward = 103,
    eCaCEvent_BlendForward = 104,
    eCaCEvent_ChangeValue = 105,
    eCaCEvent_ColourEdit = 106,
    eCaCEvent_NextColour = 107,
    eCaCEvent_PreviousColour = 108,
    eCaCEvent_CursorDown = 109,
    eCaCEvent_CursorLeft = 110,
    eCaCEvent_CursorRight = 111,
    eCaCEvent_CursorUp = 112,
    eCaCEvent_DecrementFat = 113,
    eCaCEvent_DecrementHeight = 114,
    eCaCEvent_DecrementMuscle = 115,
    eCaCEvent_DecrementSlider = 116,
    eCaCEvent_DecrementValue = 117,
    eCaCEvent_DetailEdit = 118,
    eCaCEvent_IncrementFat = 119,
    eCaCEvent_IncrementHeight = 120,
    eCaCEvent_IncrementMuscle = 121,
    eCaCEvent_IncrementSlider = 122,
    eCaCEvent_IncrementValue = 123,
    eCaCEvent_NextParameter = 124,
    eCaCEvent_NextStep = 125,
    eCaCEvent_PreviousParameter = 126,
    eCaCEvent_PreviousStep = 127,
    eCaCEvent_RandomCamera = 128,
    eCaCEvent_Randomize = 129,
    eCaCEvent_ResetCamera = 130,
    eCaCEvent_RotateRingBack = 131,
    eCaCEvent_RotateRingForward = 132,
    eCaCEvent_CameraYAxisNegative2 = 133,
    eCaCEvent_CameraYAxisPositive2 = 134,
    eCaCEvent_BlendLeftYPos = 135,
    eCaCEvent_BlendLeftYNeg = 136,
    eCaCEvent_BlendLeftXPos = 137,
    eCaCEvent_BlendLeftXNeg = 138,
    eCaCEvent_MAX = 139,
};

enum eCaCMorphAxis
{
    eCaCMorphAxis_None = 0,
    eCaCMorphAxis_LeftX = 1,
    eCaCMorphAxis_LeftY = 2,
    eCaCMorphAxis_MAX = 3,
};

enum eCaCState
{
    eCaCState_None = 0,
    eCaCState_MenuCategory = 1,
    eCaCState_MenuSubcategory = 2,
    eCaCState_BodyDetailed_Shape = 3,
    eCaCState_BodyDetailed_Colour = 4,
    eCaCState_HeadDetailed_Shape = 5,
    eCaCState_HeadDetailed_EyesBrows = 6,
    eCaCState_HeadDetailed_CheekNose = 7,
    eCaCState_HeadDetailed_LipsChin = 8,
    eCaCState_HeadDetailed_HeadHair = 9,
    eCaCState_HeadDetailed_FaceHair = 10,
    eCaCState_OutfitDetailed_Hat = 11,
    eCaCState_OutfitDetailed_TopOutside = 12,
    eCaCState_OutfitDetailed_Bottom = 13,
    eCaCState_OutfitDetailed_Shoes = 14,
    eCaCState_AccessoryDetailed_Glass = 15,
    eCaCState_AccessoryDetailed_Wrist = 16,
    eCaCState_AccessoryDetailed_Belt = 17,
    eCaCState_BoardDetailed_Deck = 18,
    eCaCState_BoardDetailed_Truck = 19,
    eCaCState_BoardDetailed_Wheel = 20,
    eCaCState_BoardDetailed_Tune = 21,
    eCaCState_MAX = 22,
};

// eDirectionIndicatorMode: moved to fe_indicator.h (included above), its home.

/// Event log display state.
enum eEventLogState
{
    eEventLogState_Intro = 0,
    eEventLogState_Outro = 1,
    eEventLogState_None = 2,
};

/// Input exclusivity: whether controllers are linked, the button and direction groups,
/// and the delay of a group (tExclusivityInfo).
enum eExclusivityController
{
    eExclusivityController_Linked = 0,
    eExclusivityController_Inpedendant = 1,
    eExclusivityController_Count = 2,
};

enum eExclusivityGroups
{
    eExclusivityGroups_Buttons = 0,
    eExclusivityGroups_Directions = 1,
    eExclusivityGroups_Count = 2,
};

/// Incoming phone calls: status, the calls, and their templates (sIncomingCallTemplates).
enum eIncomingCallStatus
{
    eIncomingCallStatus_NotReceived = 0,
    eIncomingCallStatus_Received = 1,
    eIncomingCallStatus_ReceivedBold = 2,
};

enum eIncomingCalls
{
    eIncomingCalls_shingo01 = 0,
    eIncomingCalls_shingo02 = 1,
    eIncomingCalls_joel01 = 2,
    eIncomingCalls_seb01 = 3,
    eIncomingCalls_seb02 = 4,
    eIncomingCalls_joel02 = 5,
    eIncomingCalls_seb03 = 6,
    eIncomingCalls_teamfilm_zero = 7,
    eIncomingCalls_teamfilm_alien = 8,
    eIncomingCalls_teamfilm_girl = 9,
    eIncomingCalls_teamfilm_planb = 10,
    eIncomingCalls_teamfilm_almost = 11,
    eIncomingCalls_teamfilm_mystery = 12,
    eIncomingCalls_teamfilm_baker = 13,
    eIncomingCalls_teamfilm_enjoi = 14,
    eIncomingCalls_teamfilm_flip = 15,
    eIncomingCalls_teamfilm_real = 16,
    eIncomingCalls_procongrats_zero = 17,
    eIncomingCalls_procongrats_alien = 18,
    eIncomingCalls_procongrats_girl = 19,
    eIncomingCalls_procongrats_planb = 20,
    eIncomingCalls_procongrats_almost = 21,
    eIncomingCalls_procongrats_mystery = 22,
    eIncomingCalls_procongrats_baker = 23,
    eIncomingCalls_procongrats_enjoi = 24,
    eIncomingCalls_procongrats_flip = 25,
    eIncomingCalls_procongrats_real = 26,
    eIncomingCalls_promodel2_zero = 27,
    eIncomingCalls_promodel2_alien = 28,
    eIncomingCalls_promodel2_girl = 29,
    eIncomingCalls_promodel2_planb = 30,
    eIncomingCalls_promodel2_almost = 31,
    eIncomingCalls_promodel2_mystery = 32,
    eIncomingCalls_promodel2_baker = 33,
    eIncomingCalls_promodel2_enjoi = 34,
    eIncomingCalls_promodel2_flip = 35,
    eIncomingCalls_promodel2_real = 36,
    eIncomingCalls_switchteam_zero = 37,
    eIncomingCalls_switchteam_alien = 38,
    eIncomingCalls_switchteam_girl = 39,
    eIncomingCalls_switchteam_planb = 40,
    eIncomingCalls_switchteam_almost = 41,
    eIncomingCalls_switchteam_mystery = 42,
    eIncomingCalls_switchteam_baker = 43,
    eIncomingCalls_switchteam_enjoi = 44,
    eIncomingCalls_switchteam_flip = 45,
    eIncomingCalls_switchteam_real = 46,
    eIncomingCalls_seb04 = 47,
    eIncomingCalls_joel03 = 48,
    eIncomingCalls_seb05 = 49,
    eIncomingCalls_joel04 = 50,
    eIncomingCalls_gonz01 = 51,
    eIncomingCalls_teamfilm02_zero = 52,
    eIncomingCalls_teamfilm02_alien = 53,
    eIncomingCalls_teamfilm02_girl = 54,
    eIncomingCalls_teamfilm02_planb = 55,
    eIncomingCalls_teamfilm02_almost = 56,
    eIncomingCalls_teamfilm02_mystery = 57,
    eIncomingCalls_teamfilm02_baker = 58,
    eIncomingCalls_teamfilm02_enjoi = 59,
    eIncomingCalls_teamfilm02_flip = 60,
    eIncomingCalls_teamfilm02_real = 61,
    eIncomingCalls_sal01 = 62,
    eIncomingCalls_way01 = 63,
    eIncomingCalls_mikef01 = 64,
    eIncomingCalls_mikef02 = 65,
    eIncomingCalls_mikef03 = 66,
    eIncomingCalls_mikef04 = 67,
    eIncomingCalls_mikef05 = 68,
    eIncomingCalls_mikef06 = 69,
    eIncomingCalls_mikef07 = 70,
    eIncomingCalls_slappy01 = 71,
    eIncomingCalls_adidascode_gonz = 72,
    eIncomingCalls_adidascode_pro = 73,
    eIncomingCalls_Count = 74,
    eIncomingCalls_Unknown = 75,
};

/// Online leaderboards: filters and types.
enum eLeaderboardFilter
{
    eLBFILTER_TOP50 = 0,
    eLBFILTER_MYSCORE = 1,
    eLBFILTER_FRIENDS = 2,
    eLBFILTER_MAX = 3,
};

enum eLeaderboardType
{
    eLBTYPE_OVERALL = 0,
    eLBTYPE_OVERALL_TRICK = 1,
    eLBTYPE_OVERALL_RACE = 2,
    eLBTYPE_EVENT0 = 3,
    eLBTYPE_EVENT1 = 4,
    eLBTYPE_EVENT2 = 5,
    eLBTYPE_EVENT3 = 6,
    eLBTYPE_EVENT4 = 7,
    eLBTYPE_EVENT5 = 8,
    eLBTYPE_EVENT6 = 9,
    eLBTYPE_EVENT7 = 10,
    eLBTYPE_EVENT8 = 11,
    eLBTYPE_EVENT9 = 12,
    eLBTYPE_EVENT10 = 13,
    eLBTYPE_MAX = 14,
    eLBTYPE_EVENT_START = 3,
};

/// Load progress of an Apt movie.
enum eLoadStatus
{
    eLoadStatus_Queued = 0,
    eLoadStatus_DecompressedApt = 1,
    eLoadStatus_DecompressedConst = 2,
    eLoadStatus_DecompressedGeo = 3,
    eLoadStatus_DecompressedTexture = 4,
    eLoadStatus_LoadComplete = 5,
    eLoadStatus_Resolved = 6,
    eLoadStatus_LoadingApt = 7,
    eLoadStatus_LoadingConst = 8,
    eLoadStatus_LoadingGeo = 9,
    eLoadStatus_WaitingForTexture = 10,
    eLoadStatus_LoadedTexture = 11,
    eLoadStatus_Invalid = 12,
};

/// Online messenger (friends list): menu items, message types, sizes, game types, groups
/// and item types.
enum eMenuItems
{
    eMENU_ITEM_SendMessage = 0,
    eMENU_ITEM_ViewProfile = 1,
    eMENU_ITEM_FriendInvite = 2,
    eMENU_ITEM_MuteToggle = 3,
    eMENU_ITEM_GamerCard = 4,
    eMENU_ITEM_InviteFreeskate = 5,
    eMENU_ITEM_InviteChallenge = 6,
    eMENU_ITEM_Kick = 7,
    eMENU_ITEM_Join = 8,
    eMENU_ITEM_Watch = 9,
    eMENU_ITEM_Read = 10,
    eMENU_ITEM_Delete = 11,
    eMENU_ITEM_Count = 12,
};

enum eMessageType
{
    eMESSAGE_TEXT = 0,
    eMESSAGE_GAME_INVITE = 1,
    eMESSAGE_FRIEND_INVITE = 2,
    eMESSENGER_MAX_MESSAGETYPE = 3,
};

enum eMessengerConstants
{
    MAX_MESSENGER_SKATERS = 6,
    MAX_MENU_ITEMS = 9,
    MAX_MESSENGER_OBSERVERS = 12,
    MAX_MESSENGER_RECENTLY_PLAYED = 50,
    MAX_MESSENGER_FRIENDS = 100,
    MAX_CONFIRMATION_TEXT_LENGTH = 256,
};

enum eMessengerGameType
{
    eMESSENGER_SINGLE_PLAYER = 0,
    eMESSENGER_FREE_SKATE = 1,
    eMESSENGER_UNRANKED_CHALLENGE = 2,
    eMESSENGER_RANKED_CHALLENGE = 3,
    eMESSENGER_MAX_GAMETYPE = 4,
};

enum eMessengerGroupConstants
{
    MAX_MESSENGER_NAME_LENGTH = 32,
    MAX_MESSENGER_PRESENCE_LENGTH = 128,
    MAX_MESSENGER_AS_CallMax = 256,
    MAX_MESSENGER_MESSAGE_LENGTH = 256,
};

enum eMessengerGroups
{
    eNO_GROUP = -1,
    eSKATERS = 0,
    eOBSERVERS = 1,
    eONLINE_FRIENDS = 2,
    eOFFLINE_FRIENDS = 3,
    eRECENTLY_PLAYED = 4,
    eALL_FRIENDS = 5,
    eMESSAGES = 6,
    eMESSENGER_MAX_GROUP = 7,
};

enum eMessengerItemType
{
    eMESSENGER_GROUP = 0,
    eMESSENGER_PROFILE = 1,
    eMESSENGER_MESSAGE = 2,
    eMESSENGER_MAX_BUDDY_TYPE = 3,
};

/// Movies the front end plays (intros, attract videos, ...).
enum eMovie
{
    eMovie_EA_Intro = 0,
    eMovie_Skate_EA_Intro = 1,
    eMovie_Attract_Video = 2,
    eMovie_Attract_DEMO = 3,
    eMovie_Viral_Cole = 4,
    eMovie_Viral_Hsu = 5,
    eMovie_Viral_PJ = 6,
    eMovie_Viral_Dill = 7,
    eMovie_Viral_Busenitz = 8,
    eMovie_Viral_Gonz = 9,
    eMovie_Viral_Carroll = 10,
    eMovie_God_Intro1 = 11,
    eMovie_God_Intro3 = 12,
    eMovie_Sponsor_Board_PlanB = 13,
    eMovie_Sponsor_Board_Mystery = 14,
    eMovie_Sponsor_Board_Zero = 15,
    eMovie_Sponsor_Board_Baker = 16,
    eMovie_Sponsor_Board_Flip = 17,
    eMovie_Sponsor_Board_Alien = 18,
    eMovie_Sponsor_Board_Almost = 19,
    eMovie_Sponsor_Board_Girl = 20,
    eMovie_ROP_2003 = 21,
    eMovie_ROP_2004 = 22,
    eMovie_ROP_2006 = 23,
    eMovie_ROP_2007 = 24,
    eMovie_ROP_2011 = 25,
    eMovie_ROP_2012 = 26,
    eMovie_ROP_2013 = 27,
    eMovie_ROP_2014 = 28,
    eMovie_Demo_Sizzle = 29,
    eMovie_Credits = 30,
    eMovie_Max = 31,
    eMovie_Unknown = 32,
};

/// States of the online game timer.
enum eOnlineTimerState
{
    eOnlineTimerState_WaitingForPlayers = 0,
    eOnlineTimerState_GameLocking = 1,
    eOnlineTimerState_Hurry = 2,
    eOnlineTimerState_LocationChange = 3,
    eOnlineTimerState_None = 4,
};

/// What happens to a preloaded movie: released to Apt, kept in memory or kept compressed.
enum ePreloadState
{
    ePreloadState_NotPreloaded = 0,
    ePreloadState_ReleaseToApt = 1,
    ePreloadState_KeepInMemory = 2,
    ePreloadState_KeepCompressed = 3,
};

/// How a result screen was left (continue, restart, ...).
enum eScreenComplete
{
    eScreenComplete_NotComplete = 0,
    eScreenComplete_Continue = 1,
    eScreenComplete_EventRestart = 2,
    eScreenComplete_HeatRestart = 3,
    eScreenComplete_Exit = 4,
    eScreenComplete_LoadReady = 5,
    eScreenComplete_LoadDisplaying = 6,
};

/// Load state of a front-end screen (BackEndState::mScreenState).
enum eScreenState : int
{
    eScreenState_None = 0,
    eScreenState_RequestLoad = 1,
    eScreenState_Loading = 2,
    eScreenState_Ready = 3,
    eScreenState_Closing = 4,
};

/// Front-end popups; their templates are sPopupTemplates (style, title, description, buttons).
enum eSk8FEPopup : int
{
    eSk8FEPopup_Test = 0,
    eSk8FEPopup_MemoryCard_NoHardDisk = 1,
    eSk8FEPopup_MemoryCard_Removed = 2,
    eSk8FEPopup_MemoryCard_SaveProfile = 3,
    eSk8FEPopup_MemoryCard_LoadProfile = 4,
    eSk8FEPopup_MemoryCard_AutoSave_PS3 = 5,
    eSk8FEPopup_MemoryCard_AutoSave_XBOX360 = 6,
    eSk8FEPopup_MemoryCard_AutoSaveDisable = 7,
    eSk8FEPopup_MemoryCard_Saving = 8,
    eSk8FEPopup_MemoryCard_DestructiveLoad = 9,
    eSk8FEPopup_MemoryCard_NoProfilesFound = 10,
    eSk8FEPopup_MemoryCard_TooManyProfilesFound = 11,
    eSk8FEPopup_MemoryCard_TooManyProfilesWarning = 12,
    eSk8FEPopup_MemoryCard_Loading = 13,
    eSk8FEPopup_MemoryCard_CorruptContinueLoading = 14,
    eSk8FEPopup_MemoryCard_GamerTagSignIn = 15,
    eSk8FEPopup_MemoryCard_ChangingProfile = 16,
    eSk8FEPopup_MemoryCard_ChangingDevice = 17,
    eSk8FEPopup_SideKick_SignIn = 18,
    eSk8FEPopup_SideKick_OnlineError = 19,
    eSk8FEPopup_SideKick_OnlineDisconnect = 20,
    eSk8FEPopup_SideKick_MyProfileVideoOption = 21,
    eSk8FEPopup_SideKick_MyProfilePhotoOption = 22,
    eSk8FEPopup_SideKick_MyProfileNoPhotoOption = 23,
    eSk8FEPopup_SideKick_MyProfileNoVideoOption = 24,
    eSk8FEPopup_SideKick_ExternalVideoOption = 25,
    eSk8FEPopup_SideKick_ExternalPhotoOption = 26,
    eSk8FEPopup_SideKick_ExternalNoMediaOption = 27,
    eSk8FEPopup_SideKick_OneSongPopup = 28,
    eSk8FEPopup_SideKick_SavePlayList = 29,
    eSk8FEPopup_SkateShop_Exit = 30,
    eSk8FEPopup_SkateShop_StreetSponsorPending = 31,
    eSk8FEPopup_SkateShop_PunkSponsorPending = 32,
    eSk8FEPopup_SkateShop_PrimarySponsor = 33,
    eSk8FEPopup_SkateShop_SecondarySponsor = 34,
    eSk8FEPopup_SkateShop_AdidasEmail = 35,
    eSk8FEPopup_Online_TOS_SignIn = 36,
    eSk8FEPopup_Online_SignOut = 37,
    eSk8FEPopup_Online_GameInviteSent = 38,
    eSk8FEPopup_Online_FriendInviteSent = 39,
    eSk8FEPopup_Online_StartChallenge = 40,
    eSk8FEPopup_Online_ConvertPrivateSession = 41,
    eSk8FEPopup_Online_SigningIn = 42,
    eSk8FEPopup_Online_SigningIn_NoCancel = 43,
    eSk8FEPopup_Online_SigningIn_SK = 44,
    eSk8FEPopup_Online_SigningIn_NoCancel_SK = 45,
    eSk8FEPopup_Online_SignInCancelled = 46,
    eSk8FEPopup_Online_MatchingSkaters = 47,
    eSk8FEPopup_Online_ConnectionToRB = 48,
    eSk8FEPopup_Online_CreatingSession = 49,
    eSk8FEPopup_Online_ConfirmDestructiveActionCareer = 50,
    eSk8FEPopup_Online_ConfirmDestructiveAction = 51,
    eSk8FEPopup_Online_SkateTVConfirmLeaveGame = 52,
    eSk8FEPopup_Online_SkateTVLeaveGame = 53,
    eSk8FEPopup_Online_ConfirmSignin = 54,
    eSk8FEPopup_Online_ConfirmGameInviteFromGame = 55,
    eSk8FEPopup_Online_ConfirmGameInviteFromMainMenu = 56,
    eSk8FEPopup_Online_GameInviteNonActiveController = 57,
    eSk8FEPopup_Online_StartFreeskateGame = 58,
    eSk8FEPopup_Online_ChangeUnrankedGame = 59,
    eSk8FEPopup_Online_NeedMorePlayers = 60,
    eSk8FEPopup_Online_Error_KickedByHost = 61,
    eSk8FEPopup_Online_Error_KickedInactivity = 62,
    eSk8FEPopup_Online_Error_KickedDirtyDisc = 63,
    eSk8FEPopup_Online_Error_GameLeft = 64,
    eSk8FEPopup_Online_Error_DisconnectFromEA = 65,
    eSk8FEPopup_Online_Error_DisconnectFromEAOnlineGame = 66,
    eSk8FEPopup_Online_Error_SignInCablePull = 67,
    eSk8FEPopup_Online_Error_DisconnectFromXBL = 68,
    eSk8FEPopup_Online_Error_DisconnectFromXBL_SP = 69,
    eSk8FEPopup_Online_Error_DisconnectFromPS3 = 70,
    eSk8FEPopup_Online_Error_DisconnectFromPS3_SP = 71,
    eSk8FEPopup_Online_Error_DisconnectByUser = 72,
    eSk8FEPopup_Online_Error_DisconnectBanned = 73,
    eSk8FEPopup_Online_Error_DisconnectForced = 74,
    eSk8FEPopup_Online_Error_DisconnectForcedOnlineGame = 75,
    eSk8FEPopup_Online_Error_NoUploadServer = 76,
    eSk8FEPopup_Online_Error_NoUploadServerDemo = 77,
    eSk8FEPopup_Online_Error_LoadProfileFromGuide = 78,
    eSk8FEPopup_Online_Error_LoadVideoFromGuide = 79,
    eSk8FEPopup_Online_Error_LoadSkateTVFromGuide = 80,
    eSk8FEPopup_Online_QuickMatchNoMatch = 81,
    eSk8FEPopup_Online_CannotConnectToGame = 82,
    eSk8FEPopup_Online_SessionFullError = 83,
    eSk8FEPopup_Online_EventStartedError = 84,
    eSk8FEPopup_Online_GenericError = 85,
    eSk8FEPopup_Online_UploadMessage = 86,
    eSk8FEPopup_Online_DownloadMessage = 87,
    eSk8FEPopup_Online_ConnectionErrorXbox360 = 88,
    eSk8FEPopup_Online_ConnectionErrorPS3 = 89,
    eSk8FEPopup_Online_SignInFailedEAServers = 90,
    eSk8FEPopup_Online_SignInFailedXbox360 = 91,
    eSk8FEPopup_Online_SignInFailedPS3 = 92,
    eSk8FEPopup_Online_InvalidGamerTag = 93,
    eSk8FEPopup_Online_InvalidGamerTagDemo = 94,
    eSk8FEPopup_Online_InvalidBirthdate = 95,
    eSk8FEPopup_Online_ErrorCreateAccountGeneric = 96,
    eSk8FEPopup_Online_ErrorPS3Age = 97,
    eSk8FEPopup_Online_ErrorPS3Chat = 98,
    eSk8FEPopup_Online_ErrorPS3AgeContent = 99,
    eSk8FEPopup_Online_CannotPlay = 100,
    eSk8FEPopup_Online_CannotViewGamerCard = 101,
    eSk8FEPopup_Online_CannotSendMessage = 102,
    eSk8FEPopup_Online_CannotViewContent = 103,
    eSk8FEPopup_Online_NoNetworkCable = 104,
    eSk8FEPopup_Online_TOS_Declined = 105,
    eSk8FEPopup_Online_SonyShareAccountInfo = 106,
    eSk8FEPopup_Online_AccountCreationCancelled = 107,
    eSk8FEPopup_Online_EAContactPermission = 108,
    eSk8FEPopup_Online_PartnerShareInfo = 109,
    eSk8FEPopup_Online_DeletingBlob = 110,
    eSk8FEPopup_Online_CannotJoinSpectator = 111,
    eSk8FEPopup_Messenger_Kick_Confirm = 112,
    eSk8FEPopup_Messenger_Join_Confirm = 113,
    eSk8FEPopup_Messenger_Join_ConfirmCareer = 114,
    eSk8FEPopup_Messenger_Watch_Confirm = 115,
    eSk8FEPopup_Messenger_Watch_ConfirmCareer = 116,
    eSk8FEPopup_Transit_ConfirmNewTrainStation = 117,
    eSk8FEPopup_Transit_ConfirmChallengeTeleport = 118,
    eSk8FEPopup_Replay_UploadMessage = 119,
    eSk8FEPopup_Replay_To_Sidekick = 120,
    eSk8FEPopup_XboxProfileChoice = 121,
    eSk8FEPopup_XboxHomepagePhotoChoice = 122,
    eSk8FEPopup_PS3HomepagePhotoChoice = 123,
    eSk8FEPopup_XboxHomepageVideoChoice = 124,
    eSk8FEPopup_PS3HomepageVideoChoice = 125,
    eSk8FEPopup_GameModeLoadProfile = 126,
    eSk8FEPopup_ExitDemoConfirmation = 127,
    eSk8FEPopup_RetryMissionConfirmation = 128,
    eSk8FEPopup_EnableCheatConfirmation = 129,
    eSk8FEPopup_DisableCheatConfirmation = 130,
    eSk8FEPopup_QuitGameConfirmation = 131,
    eSk8FEPopup_QuitGameConfirmationNoDataLoss = 132,
    eSk8FEPopup_RestartEventConfirmation = 133,
    eSk8FEPopup_LeaveEventConfirmation = 134,
    eSk8FEPopup_SkipEventConfirmation = 135,
    eSk8FEPopup_ExitTutorialConfirmation = 136,
    eSk8FEPopup_OnlineGameSignOutConfirmation = 137,
    eSk8FEPopup_LeaveSessionConfirmation = 138,
    eSk8FEPopup_RenderToWeb_Confirmation = 139,
    eSk8FEPopup_RenderToWeb_EmptyConfirmation = 140,
    eSk8FEPopup_Demo_RenderToWeb_Confirmation = 141,
    eSk8FEPopup_PhotoToWeb_Confirmation = 142,
    eSk8FEPopup_PhotoToWeb_EmptyConfirmation = 143,
    eSk8FEPopup_Demo_PhotoToWeb_Confirmation = 144,
    eSk8FEPopup_ChangeSkaterConfirmation = 145,
    eSk8FEPopup_SelectNumberOfPlayers = 146,
    eSk8FEPopup_CACCommitChanges = 147,
    eSk8FEPopup_CACCommitChangesNoSave = 148,
    eSk8FEPopup_CACNoItemsAvailable = 149,
    eSk8FEPopup_CACBeltNotSupported = 150,
    eSk8FEPopup_BrowseCommunityPopup = 151,
    eSk8FEPopup_BrowseCommunityVideosPopup = 152,
    eSk8FEPopup_Replay_NotEnoughMemory = 153,
    eSk8FEPopup_Profile_DeletionConfirmation = 154,
    eSk8FEPopup_Profile_LoggedOut = 155,
    eSk8FEPopup_Profile_LoggedIn = 156,
    eSk8FEPopup_Skateshop_SponsorConfirmation = 157,
    eSk8FEPopup_Game_Paused = 158,
    eSk8FEPopup_Replay_ExitConfirmation = 159,
    eSk8FEPopup_Replay_UploadComplete = 160,
    eSk8FEPopup_Replay_UploadCancelled = 161,
    eSk8FEPopup_Replay_UploadError = 162,
    eSk8FEPopup_Replay_EncodeCancelled = 163,
    eSk8FEPopup_Replay_PhotoUploadSelection = 164,
    eSk8FEPopup_Replay_ViewMediaLoseSave = 165,
    eSk8FEPopup_Replay_ViewMediaLoseSaveCareer = 166,
    eSk8FEPopup_DEMOCompleted = 167,
    eSk8FEPopup_TutorialCompleted = 168,
    eSk8FEPopup_TutorialConfirmation = 169,
    eSk8FEPopup_Media_PhotoMediaAtMax = 170,
    eSk8FEPopup_Media_ReplayMediaAtMax = 171,
    eSk8FEPopup_Media_DLPhotoMediaAtMax = 172,
    eSk8FEPopup_Media_DLVideoMediaAtMax = 173,
    eSk8FEPopup_CoveragePhotoSave = 174,
    eSk8FEPopup_ConfirmPastChallengePlay = 175,
    eSk8FEPopup_ErrorPastChallengePlay = 176,
    eSk8FEPopup_Replay_MaxUploadLengthExceeded = 177,
    eSk8FEPopup_VKB_ProfileEmptyString = 178,
    eSk8FEPopup_VKB_PhotoEmptyString = 179,
    eSk8FEPopup_VKB_ReplayEmptyString = 180,
    eSk8FEPopup_VKB_PS3MessengerEmptyString = 181,
    eSk8FEPopup_MemoryCard_SwitchWarning = 182,
    eSk8FEPopup_Custom = 183,
    eSk8FEPopup_Max = 184,
    eSk8FEPopup_Unknown = 185,
};

enum eSk8FEPopupStyle
{
    eSk8FEPopupStyle_Default = 0,
    eSk8FEPopupStyle_Sidekick = 1,
};

/// Front-end screens; their templates are sScreenTemplates (movie, URL, transition).
enum eSk8FEScreenState : int
{
    eSk8FEScreenState_Ignore = 0,
    eSk8FEScreenState_Main = 1,
    eSk8FEScreenState_Loading_Blank = 2,
    eSk8FEScreenState_Loading_Legal = 3,
    eSk8FEScreenState_Loading_Tips = 4,
    eSk8FEScreenState_Loading_Welcome = 5,
    eSk8FEScreenState_Loading_Controller = 6,
    eSk8FEScreenState_Loading_Quick = 7,
    eSk8FEScreenState_Loading_PressStart = 8,
    eSk8FEScreenState_Sk8Popup = 9,
    eSk8FEScreenState_SidekickPopup = 10,
    eSk8FEScreenState_Background = 11,
    eSk8FEScreenState_LetterBox = 12,
    eSk8FEScreenState_MainMenuIntro = 13,
    eSk8FEScreenState_MainMenu = 14,
    eSk8FEScreenState_SkateShop_Clerk_Adidas = 15,
    eSk8FEScreenState_SkateShop_Clerk_Punk = 16,
    eSk8FEScreenState_SkateShop_Clerk_Street = 17,
    eSk8FEScreenState_SkateShop_Lounge_Punk = 18,
    eSk8FEScreenState_SkateShop_Lounge_Street = 19,
    eSk8FEScreenState_SkateShop_Shopping_Punk = 20,
    eSk8FEScreenState_SkateShop_Shopping_Street = 21,
    eSk8FEScreenState_SkateShop_CoffeeTable_Punk = 22,
    eSk8FEScreenState_SkateShop_CoffeeTable_Street = 23,
    eSk8FEScreenState_SkateShop_Magazine = 24,
    eSk8FEScreenState_SkateShop_PromoVideo = 25,
    eSk8FEScreenState_SkateShop_SponsorshipBrowser = 26,
    eSk8FEScreenState_ActionOverlay = 27,
    eSk8FEScreenState_PauseOverlay = 28,
    eSk8FEScreenState_BackpackOverlay = 29,
    eSk8FEScreenState_ReplayOverlay = 30,
    eSk8FEScreenState_ReplayRatingBarOverlay = 31,
    eSk8FEScreenState_SidekickOverlay = 32,
    eSk8FEScreenState_SidekickVideoPlayer = 33,
    eSk8FEScreenState_ChallengeInfo = 34,
    eSk8FEScreenState_HUD_FilmChallengeOverlay = 35,
    eSk8FEScreenState_HUD_Spot_Challenge_Overlay = 36,
    eSk8FEScreenState_Spot_Challenge_Magazine = 37,
    eSk8FEScreenState_OwnTheSpot_OutroOverlay = 38,
    eSk8FEScreenState_HUD_Base = 39,
    eSk8FEScreenState_Map_Main = 40,
    eSk8FEScreenState_Logbook_Front = 41,
    eSk8FEScreenState_Spotbible_Front = 42,
    eSk8FEScreenState_SignUp_Poster = 43,
    eSk8FEScreenState_MedicalBill = 44,
    eSk8FEScreenState_UnlockOverlay = 45,
    eSk8FEScreenState_HUD_Online_Freeskate_Overlay = 46,
    eSk8FEScreenState_HUD_Photo_Challenge_Overlay = 47,
    eSk8FEScreenState_HUD_Pro_Challenge_Overlay = 48,
    eSk8FEScreenState_HUD_Skate_Challenge_Overlay = 49,
    eSk8FEScreenState_HUD_DeathRace_Challenge_Overlay = 50,
    eSk8FEScreenState_HUD_SpotRace_Challenge_Overlay = 51,
    eSk8FEScreenState_HUD_Tutorial_Challenge_Overlay = 52,
    eSk8FEScreenState_DeathRace_Challenge_LeaderBoard = 53,
    eSk8FEScreenState_XGames_LeaderBoard = 54,
    eSk8FEScreenState_HUD_BestTrick_Challenge_Overlay = 55,
    eSk8FEScreenState_HUD_Jam_Challenge_Overlay = 56,
    eSk8FEScreenState_HUD_Demo_Challenge_Overlay = 57,
    eSk8FEScreenState_HUD_XGamesMegaramp_Challenge_Overlay = 58,
    eSk8FEScreenState_HUD_XGamesStreetSkating_Challenge_Overlay = 59,
    eSk8FEScreenState_MessengerScreen = 60,
    eSk8FEScreenState_ReadMessage = 61,
    eSk8FEScreenState_OnlinePlayersList = 62,
    eSk8FEScreenState_VirtualKeyboard = 63,
    eSk8FEScreenState_LoadSkater = 64,
    eSk8FEScreenState_GameModeSelect = 65,
    eSk8FEScreenState_OnlineEventLog = 66,
    eSk8FEScreenState_OnlineTimer = 67,
    eSk8FEScreenState_OnlineSpectatorOverlay = 68,
    eSk8FEScreenState_ToSScreen = 69,
    eSk8FEScreenState_CheatsScreenOverlay = 70,
    eSk8FEScreenState_TrickTutorial = 71,
    eSk8FEScreenState_CaCBase = 72,
    eSk8FEScreenState_CaCDetails = 73,
    eSk8FEScreenState_ExtrasMenu = 74,
    eSk8FEScreenState_BonusVideo = 75,
    eSk8FEScreenState_Credits = 76,
    eSk8FEScreenState_MoviePlayer = 77,
    eSk8FEScreenState_MoviePlayerROP = 78,
    eSk8FEScreenState_MoviePlayerNoTransition = 79,
    eSk8FEScreenState_NIS = 80,
    eSk8FEScreenState_MatchingUpSkaters = 81,
    eSk8FEScreenState_AdidasPromotion = 82,
    eSk8FEScreenState_DebugFonts = 83,
    eSk8FEScreenState_TransitMap = 84,
    eSk8FEScreenState_TestNIS = 85,
    eSk8FEScreenState_Pro_Bio_Info = 86,
    eSk8FEScreenState_Pro_Challenge = 87,
    eSk8FEScreenState_HUD_FollowMe_Challenge = 88,
    eSk8FEScreenState_EndChallengeOptions = 89,
    eSk8FEScreenState_MainMenuDemo = 90,
    eSk8FEScreenState_HowToPlayMenu = 91,
    eSk8FEScreenState_ComingSoon = 92,
    eSk8FEScreenState_SpotFound = 93,
    eSk8FEScreenState_SpotOwned = 94,
    eSk8FEScreenState_PartyPlay = 95,
    eSk8FEScreenState_Challenge101 = 96,
    eSk8FEScreenState_TutorialEnd = 97,
    eSk8FEScreenState_Imagesize_DoublePage_Large = 98,
    eSk8FEScreenState_Imagesize_FullPage_Tall = 99,
    eSk8FEScreenState_Imagesize_HalfPage_Med = 100,
    eSk8FEScreenState_Imagesize_QuarterPage_Small = 101,
    eSk8FEScreenState_Imagesize_SBMCover = 102,
    eSk8FEScreenState_Imagesize_ThrasherCover = 103,
    eSk8FEScreenState_SponsorLogo_Setup = 104,
    eSk8FEScreenState_Tutorial_Grind = 105,
    eSk8FEScreenState_Tutorial_Grind_PS3 = 106,
    eSk8FEScreenState_Tutorial_JDill = 107,
    eSk8FEScreenState_Tutorial_JDill_PS3 = 108,
    eSk8FEScreenState_Tutorial_DWay = 109,
    eSk8FEScreenState_Tutorial_DWay_PS3 = 110,
    eSk8FEScreenState_Tutorial_AdvancedFlips = 111,
    eSk8FEScreenState_Tutorial_AdvancedFlips_PS3 = 112,
    eSk8FEScreenState_Tutorial_Airs = 113,
    eSk8FEScreenState_Tutorial_Airs_PS3 = 114,
    eSk8FEScreenState_Tutorial_Basics = 115,
    eSk8FEScreenState_Tutorial_Basics_PS3 = 116,
    eSk8FEScreenState_Tutorial_Prod = 117,
    eSk8FEScreenState_Tutorial_Prod_PS3 = 118,
    eSk8FEScreenState_Tutorial_Timing = 119,
    eSk8FEScreenState_Tutorial_Timing_PS3 = 120,
    eSk8FEScreenState_Tutorial_CHaslam = 121,
    eSk8FEScreenState_Tutorial_CHaslam_PS3 = 122,
    eSk8FEScreenState_Tutorial_MCarroll = 123,
    eSk8FEScreenState_Tutorial_MCarroll_PS3 = 124,
    eSk8FEScreenState_PhotoTreatment = 125,
    eSk8FEScreenState_PartyPlayPressA = 126,
    eSk8FEScreenState_FreeSkateOption = 127,
    eSk8FEScreenState_Teleporter = 128,
    eSk8FEScreenState_NIS_Overlay = 129,
    eSk8FEScreenState_JackedOverlay = 130,
    eSk8FEScreenState_UnlockCoverageOverlay = 131,
    eSk8FEScreenState_MainMenuOptions = 132,
    eSk8FEScreenState_MediaSaveSlotSelection = 133,
    eSk8FEScreenState_MediaSaveSlotSelectionFromSidekick = 134,
    eSk8FEScreenState_ESRB = 135,
#if 0 /* 10/10 link only: absent from sk8_na_zd 10/11 and the final PDB (Max = 136, Unknown = 137) */
    eSk8FEScreenState_TestHUD = 136,
    eSk8FEScreenState_MiniMap = 137,
    eSk8FEScreenState_TimerHUD = 138,
    eSk8FEScreenState_ObjectiveHUD = 139,
    eSk8FEScreenState_Max = 140,
    eSk8FEScreenState_Unknown = 141,
#endif
    eSk8FEScreenState_Max = 136,
    eSk8FEScreenState_Unknown = 137,
};

/// HUD sub-states of the game modes and challenge types (best trick, death race, demo,
/// film, follow me, general, jam, megaramp, NIS, photo, pro, skate, spot race, spot,
/// street skating, tutorial) and the skate shops, teleporters and train stations the
/// HUD names.
enum eSk8HUDBestTrickState
{
    eSk8HUDBestTrickState_Introduce = 0,
    eSk8HUDBestTrickState_Active = 1,
    eSk8HUDBestTrickState_RoundLeaderboard = 2,
    eSk8HUDBestTrickState_Hide = 3,
    eSk8HUDBestTrickState_OverallLeaderboard = 4,
    eSk8HUDBestTrickState_FinalLeaderboard = 5,
    eSk8HUDBestTrickState_SignUpPoster = 6,
    eSk8HUDBestTrickState_TrickCallout = 7,
    eSk8HUDBestTrickState_Setup = 8,
    eSk8HUDBestTrickState_LeftArea = 9,
    eSk8HUDBestTrickState_Countdown = 10,
    eSk8HUDBestTrickState_DisplayTimeLeft = 11,
    eSk8HUDBestTrickState_Forfeit = 12,
    eSk8HUDBestTrickState_Load = 13,
    eSk8HUDBestTrickState_MessageChallengeForfeit = 14,
    eSk8HUDBestTrickState_Max = 15,
    eSk8HUDBestTrickState_Unknown = 16,
};

enum eSk8HUDDeathRaceState
{
    eSk8HUDDeathRaceState_Introduce = 0,
    eSk8HUDDeathRaceState_RaceInfoActive = 1,
    eSk8HUDDeathRaceState_Countdown = 2,
    eSk8HUDDeathRaceState_Active = 3,
    eSk8HUDDeathRaceState_RoundSuccessLeaderboard = 4,
    eSk8HUDDeathRaceState_RaceSuccessLeaderboard = 5,
    eSk8HUDDeathRaceState_RaceFailedLeaderboard = 6,
    eSk8HUDDeathRaceState_Hide = 7,
    eSk8HUDDeathRaceState_ActiveAndRaceComplete = 8,
    eSk8HUDDeathRaceState_ActiveAndRaceFailed = 9,
    eSk8HUDDeathRaceState_ActiveAndGateMissed = 10,
    eSk8HUDDeathRaceState_LeftArea = 11,
    eSk8HUDDeathRaceState_ActiveAndHideLeavingArea = 12,
    eSk8HUDDeathRaceState_ActiveAndTimeExpiring = 13,
    eSk8HUDDeathRaceState_Load = 14,
    eSk8HUDDeathRaceState_GateComplete = 15,
    eSk8HUDDeathRaceState_CrossFinishLine = 16,
    eSk8HUDDeathRaceState_Spectator = 17,
    eSk8HUDDeathRaceState_Max = 18,
    eSk8HUDDeathRaceState_Unknown = 19,
};

enum eSk8HUDDemoState
{
    eSk8HUDDemoState_Introduce = 0,
    eSk8HUDDemoState_Active = 1,
    eSk8HUDDemoState_Hide = 2,
    eSk8HUDDemoState_Success = 3,
    eSk8HUDDemoState_Failed = 4,
    eSk8HUDDemoState_Leaderboard = 5,
    eSk8HUDDemoState_Poster = 6,
    eSk8HUDDemoState_Setup = 7,
    eSk8HUDDemoState_Countdown = 8,
    eSk8HUDDemoState_LeftArea = 9,
    eSk8HUDDemoState_DisplayTimeLeft = 10,
    eSk8HUDDemoState_Forfeit = 11,
    eSk8HUDDemoState_Load = 12,
    eSk8HUDDemoState_Max = 13,
    eSk8HUDDemoState_Unknown = 14,
};

enum eSk8HUDFilmState
{
    eSk8HUDFilmState_Load = 0,
    eSk8HUDFilmState_SelectFilm = 1,
    eSk8HUDFilmState_Record = 2,
    eSk8HUDFilmState_Success = 3,
    eSk8HUDFilmState_Failed = 4,
    eSk8HUDFilmState_ShowReplay = 5,
    eSk8HUDFilmState_Options = 6,
    eSk8HUDFilmState_Hide = 7,
    eSk8HUDFilmState_Countdown = 8,
    eSk8HUDFilmState_UpdateObjectives = 9,
    eSk8HUDFilmState_UpdateObjectivesForReal = 10,
    eSk8HUDFilmState_Max = 11,
    eSk8HUDFilmState_Unknown = 12,
};

enum eSk8HUDFollowMeState
{
    eSk8HUDFollowMeState_Load = 0,
    eSk8HUDFollowMeState_ActionOverlay = 1,
    eSk8HUDFollowMeState_Intro = 2,
    eSk8HUDFollowMeState_InProgress = 3,
    eSk8HUDFollowMeState_Success = 4,
    eSk8HUDFollowMeState_Failed = 5,
    eSk8HUDFollowMeState_Outro = 6,
    eSk8HUDFollowMeState_Countdown = 7,
    eSk8HUDFollowMeState_Max = 8,
    eSk8HUDFollowMeState_Unknown = 9,
};

enum eSk8HUDGeneralState
{
    eSk8HUDGeneralState_Clear = 0,
    eSk8HUDGeneralState_SkateShop = 1,
    eSk8HUDGeneralState_TrainStation = 2,
    eSk8HUDGeneralState_IncomingCall = 3,
    eSk8HUDGeneralState_SignupRequest = 4,
    eSk8HUDGeneralState_SignupPoster = 5,
    eSk8HUDGeneralState_Teleporter = 6,
    eSk8HUDGeneralState_Max = 7,
    eSk8HUDGeneralState_Unknown = 8,
};

enum eSk8HUDJamState
{
    eSk8HUDJamState_Introduce = 0,
    eSk8HUDJamState_Active = 1,
    eSk8HUDJamState_Poster = 2,
    eSk8HUDJamState_Hide = 3,
    eSk8HUDJamState_Success = 4,
    eSk8HUDJamState_Failed = 5,
    eSk8HUDJamState_RoundBegin = 6,
    eSk8HUDJamState_RoundComplete = 7,
    eSk8HUDJamState_RoundLeaderboard = 8,
    eSk8HUDJamState_FinalLeaderboard = 9,
    eSk8HUDJamState_OverallLeaderboard = 10,
    eSk8HUDJamState_Setup = 11,
    eSk8HUDJamState_Countdown = 12,
    eSk8HUDJamState_LeftArea = 13,
    eSk8HUDJamState_DisplayTimeLeft = 14,
    eSk8HUDJamState_SignUpPoster = 15,
    eSk8HUDJamState_TrickCallout = 16,
    eSk8HUDJamState_Forfeit = 17,
    eSk8HUDJamState_Load = 18,
    eSk8HUDJamState_MessageChallengeForfeit = 19,
    eSk8HUDJamState_Max = 20,
    eSk8HUDJamState_Unknown = 21,
};

enum eSk8HUDMegarampState
{
    eSk8HUDMegarampState_Introduce = 0,
    eSk8HUDMegarampState_Active = 1,
    eSk8HUDMegarampState_Hide = 2,
    eSk8HUDMegarampState_Standings = 3,
    eSk8HUDMegarampState_IntroCompetitors = 4,
    eSk8HUDMegarampState_RoundLeaderboard = 5,
    eSk8HUDMegarampState_OverallLeaderboard = 6,
    eSk8HUDMegarampState_FinalLeaderboard = 7,
    eSk8HUDMegarampState_SignUpPoster = 8,
    eSk8HUDMegarampState_Setup = 9,
    eSk8HUDMegarampState_Countdown = 10,
    eSk8HUDMegarampState_CurrentPlayerStandings = 11,
    eSk8HUDMegarampState_Load = 12,
    eSk8HUDMegarampState_Max = 13,
    eSk8HUDMegarampState_Unknown = 14,
};

enum eSk8HUDNISState : int
{
    eSk8HUDNISState_Clear = 0,
    eSk8HUDNISState_Test1 = 1,
    eSk8HUDNISState_SpotFound_BottomLeft = 2,
    eSk8HUDNISState_SpotFound_BottomRight = 3,
    eSk8HUDNISState_SpotFound_TopLeft = 4,
    eSk8HUDNISState_SpotFound_TopRight = 5,
    eSk8HUDNISState_SpotOwned_BottomLeft = 6,
    eSk8HUDNISState_SpotOwned_BottomRight = 7,
    eSk8HUDNISState_SpotOwned_TopLeft = 8,
    eSk8HUDNISState_SpotOwned_TopRight = 9,
    eSk8HUDNISState_ProBioInfoOverlay_Left = 10,
    eSk8HUDNISState_ProBioInfoOverlay_Right = 11,
    eSk8HUDNISState_ProChallengeIntro_Left = 12,
    eSk8HUDNISState_ProChallengeIntro_Right = 13,
    eSk8HUDNISState_SkateAcceptDeclineOverlay = 14,
    eSk8HUDNISState_Imagesize_DoublePage_Large = 15,
    eSk8HUDNISState_Imagesize_FullPage_Tall = 16,
    eSk8HUDNISState_Imagesize_HalfPage_Med = 17,
    eSk8HUDNISState_Imagesize_QuarterPage_Small = 18,
    eSk8HUDNISState_Imagesize_SBMCover = 19,
    eSk8HUDNISState_Imagesize_ThrasherCover = 20,
    eSk8HUDNISState_SponsorLogo_adidas = 21,
    eSk8HUDNISState_SponsorLogo_alien = 22,
    eSk8HUDNISState_SponsorLogo_almost = 23,
    eSk8HUDNISState_SponsorLogo_autobahn = 24,
    eSk8HUDNISState_SponsorLogo_baker = 25,
    eSk8HUDNISState_SponsorLogo_circa = 26,
    eSk8HUDNISState_SponsorLogo_dcshoes = 27,
    eSk8HUDNISState_SponsorLogo_destrocuto = 28,
    eSk8HUDNISState_SponsorLogo_emerica = 29,
    eSk8HUDNISState_SponsorLogo_enjoi = 30,
    eSk8HUDNISState_SponsorLogo_es = 31,
    eSk8HUDNISState_SponsorLogo_etnies = 32,
    eSk8HUDNISState_SponsorLogo_fallen = 33,
    eSk8HUDNISState_SponsorLogo_flip = 34,
    eSk8HUDNISState_SponsorLogo_girl = 35,
    eSk8HUDNISState_SponsorLogo_globe = 36,
    eSk8HUDNISState_SponsorLogo_gold = 37,
    eSk8HUDNISState_SponsorLogo_hubba = 38,
    eSk8HUDNISState_SponsorLogo_independent = 39,
    eSk8HUDNISState_SponsorLogo_ipath = 40,
    eSk8HUDNISState_SponsorLogo_lakai = 41,
    eSk8HUDNISState_SponsorLogo_momentum = 42,
    eSk8HUDNISState_SponsorLogo_mystery = 43,
    eSk8HUDNISState_SponsorLogo_nike = 44,
    eSk8HUDNISState_SponsorLogo_osiris = 45,
    eSk8HUDNISState_SponsorLogo_planb = 46,
    eSk8HUDNISState_SponsorLogo_real = 47,
    eSk8HUDNISState_SponsorLogo_royal = 48,
    eSk8HUDNISState_SponsorLogo_silver = 49,
    eSk8HUDNISState_SponsorLogo_spitfire = 50,
    eSk8HUDNISState_SponsorLogo_thunder = 51,
    eSk8HUDNISState_SponsorLogo_zero = 52,
    eSk8HUDNISState_XGames_MegaRamp_Intro = 53,
    eSk8HUDNISState_XGames_StreetSkating_Intro = 54,
    eSk8HUDNISState_Tutorial_Grind = 55,
    eSk8HUDNISState_Tutorial_AdvancedFlips = 56,
    eSk8HUDNISState_Tutorial_Airs = 57,
    eSk8HUDNISState_Tutorial_Basics = 58,
    eSk8HUDNISState_Tutorial_Prod = 59,
    eSk8HUDNISState_Tutorial_Timing = 60,
    eSk8HUDNISState_Tutorial_JDill = 61,
    eSk8HUDNISState_Tutorial_DWay = 62,
    eSk8HUDNISState_Take_Photo = 63,
    eSk8HUDNISState_SponsorLogo_bakerwheels = 64,
    eSk8HUDNISState_SponsorLogo_flipwheels = 65,
    eSk8HUDNISState_SponsorLogo_mysterywheels = 66,
    eSk8HUDNISState_SponsorLogo_planbwheels = 67,
    eSk8HUDNISState_SponsorLogo_zerowheels = 68,
    eSk8HUDNISState_Tutorial_MCarroll = 69,
    eSk8HUDNISState_Tutorial_CHaslam = 70,
    eSk8HUDNISState_SponsorLogo_venture = 71,
    eSk8HUDNISState_SponsorLogo_alienwheels = 72,
    eSk8HUDNISState_SponsorLogo_icecream = 73,
    eSk8HUDNISState_SponsorLogo_fillmore_wheels = 74,
    eSk8HUDNISState_SponsorLogo_blacklabel = 75,
    eSk8HUDNISState_SponsorLogo_chocolate = 76,
    eSk8HUDNISState_SponsorLogo_krooked = 77,
    eSk8HUDNISState_SponsorLogo_supra = 78,
    eSk8HUDNISState_NisOverlay_Left = 79,
    eSk8HUDNISState_NisOverlay_Right = 80,
    eSk8HUDNISState_Max = 81,
    eSk8HUDNISState_Unknown = 82,
};

enum eSk8HUDPhotoState
{
    eSk8HUDPhotoState_Load = 0,
    eSk8HUDPhotoState_SignUpPoster = 1,
    eSk8HUDPhotoState_Active = 2,
    eSk8HUDPhotoState_Success = 3,
    eSk8HUDPhotoState_LeftArea = 4,
    eSk8HUDPhotoState_Failed = 5,
    eSk8HUDPhotoState_TakePicture = 6,
    eSk8HUDPhotoState_ViewPhotos = 7,
    eSk8HUDPhotoState_Options = 8,
    eSk8HUDPhotoState_Hide = 9,
    eSk8HUDPhotoState_MedicalBill = 10,
    eSk8HUDPhotoState_Max = 11,
    eSk8HUDPhotoState_Unknown = 12,
};

enum eSk8HUDProState
{
    eSk8HUDProState_Load = 0,
    eSk8HUDProState_SignUpPoster = 1,
    eSk8HUDProState_Hide = 2,
    eSk8HUDProState_ChallengeInfo = 3,
    eSk8HUDProState_Active = 4,
    eSk8HUDProState_Success = 5,
    eSk8HUDProState_LeftArea = 6,
    eSk8HUDProState_Failed = 7,
    eSk8HUDProState_Options = 8,
    eSk8HUDProState_UpdateObjectives = 9,
    eSk8HUDProState_Max = 10,
    eSk8HUDProState_Unknown = 11,
};

enum eSk8HUDSkateShopType
{
    eSk8HUDSkateShopType_Hero = 0,
    eSk8HUDSkateShopType_AntiHero = 1,
    eSk8HUDSkateShopType_Addidas = 2,
    eSk8HUDSkateShopType_Max = 3,
    eSk8HUDSkateShopType_Unknown = 4,
};

enum eSk8HUDSkateState
{
    eSk8HUDSkateState_Load = 0,
    eSk8HUDSkateState_Setup = 1,
    eSk8HUDSkateState_SignUpPoster = 2,
    eSk8HUDSkateState_StartRound = 3,
    eSk8HUDSkateState_StartLeader = 4,
    eSk8HUDSkateState_LeaderSuccess = 5,
    eSk8HUDSkateState_LeaderFail = 6,
    eSk8HUDSkateState_StartFollower = 7,
    eSk8HUDSkateState_FollowerSuccess = 8,
    eSk8HUDSkateState_FollowerFail = 9,
    eSk8HUDSkateState_Options = 10,
    eSk8HUDSkateState_Leaderboard = 11,
    eSk8HUDSkateState_PressAToContinue = 12,
    eSk8HUDSkateState_RefreshTrickDisplay = 13,
    eSk8HUDSkateState_MessageSetTrick = 14,
    eSk8HUDSkateState_MessageTrickSet = 15,
    eSk8HUDSkateState_MessageCopyTrick = 16,
    eSk8HUDSkateState_MessageTrickCopied = 17,
    eSk8HUDSkateState_MessageTrickWrong = 18,
    eSk8HUDSkateState_MessageTrickABD = 19,
    eSk8HUDSkateState_MessageLeftArea = 20,
    eSk8HUDSkateState_MessageRanOutOfTime = 21,
    eSk8HUDSkateState_MessageBailed = 22,
    eSk8HUDSkateState_MessageTrickNotSet = 23,
    eSk8HUDSkateState_MessageTrickNotCopied = 24,
    eSk8HUDSkateState_Max = 25,
    eSk8HUDSkateState_Unknown = 26,
};

enum eSk8HUDSpotRaceState
{
    eSk8HUDSpotRaceState_Introduce = 0,
    eSk8HUDSpotRaceState_RaceInfoActive = 1,
    eSk8HUDSpotRaceState_Countdown = 2,
    eSk8HUDSpotRaceState_Active = 3,
    eSk8HUDSpotRaceState_RoundSuccessLeaderboard = 4,
    eSk8HUDSpotRaceState_RaceSuccessLeaderboard = 5,
    eSk8HUDSpotRaceState_RaceFailedLeaderboard = 6,
    eSk8HUDSpotRaceState_Hide = 7,
    eSk8HUDSpotRaceState_ActiveAndRaceComplete = 8,
    eSk8HUDSpotRaceState_ActiveAndRaceFailed = 9,
    eSk8HUDSpotRaceState_ActiveAndGateMissed = 10,
    eSk8HUDSpotRaceState_LeftArea = 11,
    eSk8HUDSpotRaceState_ActiveAndSpotComplete = 12,
    eSk8HUDSpotRaceState_ActiveAndTimeExpiring = 13,
    eSk8HUDSpotRaceState_Load = 14,
    eSk8HUDSpotRaceState_CrossFinishLine = 15,
    eSk8HUDSpotRaceState_Spectator = 16,
    eSk8HUDSpotRaceState_Max = 17,
    eSk8HUDSpotRaceState_Unknown = 18,
};

enum eSk8HUDSpotState
{
    eSk8HUDSpotState_NIS = 0,
    eSk8HUDSpotState_Information = 1,
    eSk8HUDSpotState_Active = 2,
    eSk8HUDSpotState_Success = 3,
    eSk8HUDSpotState_LeftArea = 4,
    eSk8HUDSpotState_Failed = 5,
    eSk8HUDSpotState_OwnedIntro = 6,
    eSk8HUDSpotState_OwnedOutro = 7,
    eSk8HUDSpotState_Magazine = 8,
    eSk8HUDSpotState_Cash = 9,
    eSk8HUDSpotState_Leaderboard = 10,
    eSk8HUDSpotState_Countdown = 11,
    eSk8HUDSpotState_Options = 12,
    eSk8HUDSpotState_OnlineBoundaryWarning = 13,
    eSk8HUDSpotState_Setup = 14,
    eSk8HUDSpotState_CountdownBeatABD = 15,
    eSk8HUDSpotState_PressAToContinue = 16,
    eSk8HUDSpotState_Load = 17,
    eSk8HUDSpotState_FirstNewSpotFound = 18,
    eSk8HUDSpotState_Max = 19,
    eSk8HUDSpotState_Unknown = 20,
};

enum eSk8HUDStreetSkatingState
{
    eSk8HUDStreetSkatingState_Introduce = 0,
    eSk8HUDStreetSkatingState_Active = 1,
    eSk8HUDStreetSkatingState_Hide = 2,
    eSk8HUDStreetSkatingState_Standings = 3,
    eSk8HUDStreetSkatingState_IntroCompetitors = 4,
    eSk8HUDStreetSkatingState_RoundLeaderboard = 5,
    eSk8HUDStreetSkatingState_OverallLeaderboard = 6,
    eSk8HUDStreetSkatingState_FinalLeaderboard = 7,
    eSk8HUDStreetSkatingState_SignUpPoster = 8,
    eSk8HUDStreetSkatingState_Setup = 9,
    eSk8HUDStreetSkatingState_Countdown = 10,
    eSk8HUDStreetSkatingState_CurrentPlayerStandings = 11,
    eSk8HUDStreetSkatingState_LeftArea = 12,
    eSk8HUDStreetSkatingState_DisplayTimeLeft = 13,
    eSk8HUDStreetSkatingState_Forfeit = 14,
    eSk8HUDStreetSkatingState_Load = 15,
    eSk8HUDStreetSkatingState_Max = 16,
    eSk8HUDStreetSkatingState_Unknown = 17,
};

enum eSk8HUDTeleporterType
{
    eSk8HUDTeleporterType_ElevatorUp = 0,
    eSk8HUDTeleporterType_ElevatorDown = 1,
    eSk8HUDTeleporterType_XGamesEntry = 2,
    eSk8HUDTeleporterType_XGamesExit = 3,
    eSk8HUDTeleporterType_PlanBEntry = 4,
    eSk8HUDTeleporterType_PlanBExit = 5,
    eSk8HUDTeleporterType_DannyWayTaxi = 6,
    eSk8HUDTeleporterType_Max = 7,
    eSk8HUDTeleporterType_Unknown = 8,
};

enum eSk8HUDTrainStationType
{
    eSk8HUDTrainStationType_Dist_Financial_Upper = 0,
    eSk8HUDTrainStationType_Dist_Financial_Lower = 1,
    eSk8HUDTrainStationType_Dist_Urban_Res_Upper = 2,
    eSk8HUDTrainStationType_Dist_Urban_Res_Lower = 3,
    eSk8HUDTrainStationType_Dist_Suburbs_Upper = 4,
    eSk8HUDTrainStationType_Dist_Suburbs_Middle = 5,
    eSk8HUDTrainStationType_Dist_Suburbs_Lower = 6,
    eSk8HUDTrainStationType_Dist_Oldtown_Upper = 7,
    eSk8HUDTrainStationType_Dist_Oldtown_Middle = 8,
    eSk8HUDTrainStationType_Dist_Oldtown_Lower = 9,
    eSk8HUDTrainStationType_Dist_Industrial = 10,
    eSk8HUDTrainStationType_Max = 11,
    eSk8HUDTrainStationType_Unknown = 12,
};

enum eSk8HUDTutorialState
{
    eSk8HUDTutorialState_Load = 0,
    eSk8HUDTutorialState_SignUpPoster = 1,
    eSk8HUDTutorialState_Active = 2,
    eSk8HUDTutorialState_LeftArea = 3,
    eSk8HUDTutorialState_EnterArea = 4,
    eSk8HUDTutorialState_ShowController = 5,
    eSk8HUDTutorialState_HideController = 6,
    eSk8HUDTutorialState_UpdateController = 7,
    eSk8HUDTutorialState_UpdateObjectives = 8,
    eSk8HUDTutorialState_ShowObjectives = 9,
    eSk8HUDTutorialState_HideObjectives = 10,
    eSk8HUDTutorialState_Congratulations = 11,
    eSk8HUDTutorialState_Failed = 12,
    eSk8HUDTutorialState_TutorialComplete = 13,
    eSk8HUDTutorialState_FailedObjectives = 14,
    eSk8HUDTutorialState_ShowTimer = 15,
    eSk8HUDTutorialState_HideTimer = 16,
    eSk8HUDTutorialState_CompleteOverlay = 17,
    eSk8HUDTutorialState_MarkObjectivesComplete = 18,
    eSk8HUDTutorialState_ShowDistanceMeter = 19,
    eSk8HUDTutorialState_HideDistanceMeter = 20,
    eSk8HUDTutorialState_ShowIndicator = 21,
    eSk8HUDTutorialState_HideIndicator = 22,
    eSk8HUDTutorialState_ShowRetryDialog = 23,
    eSk8HUDTutorialState_MessageGatePassed = 24,
    eSk8HUDTutorialState_Max = 25,
    eSk8HUDTutorialState_Unknown = 26,
};

struct sFESoundMessages
{
    const char *name;
};

struct sIncomingCallTemplates
{
    eIncomingCalls mType;
    Sk8::Audio::eSk8Characters mCaller;
    const char *mShortText;
    const char *mLongText;
    eIncomingCallStatus mStatus;
    int mAudioId;
    const char *mUnlockCategoryText;
    const char *mUnlockText;
};

struct sPopupTemplates
{
    eSk8FEPopupStyle mStyle;
    const char *mTitle;
    const char *mDescription;
    bool mIsCancellable;
    int mNumButtons;
    int mDefaultSelection;
    const char *mButtons[7];
};

struct sScreenTemplates
{
    const char *mScreenTemplate;
    const char *mScreenUrl;
    TransitionType mTransitionType;
};

struct tAptCastShape;

struct tAptCastGeometryInfo
{
    char Header[4];
    int NumShapes;
    tAptCastShape *pShapes[1];
};

struct tAptCastRenderingElement
{
    eAptRenderType Type;
    float r;
    float g;
    float b;
    float a;
    int AptTextureID;
    AptMatrix TextureMatrix;
    int NumPrims;
    float pData[1];
};

struct tAptCastShape
{
    int ID;
    int NumElements;
    tAptCastRenderingElement *ppRenderingElements[1];
};

/// Maps a game input state to an Apt button and state (with its exclusivity group).
struct tAptInputMap
{
    Sk8::Input::eInputStates inputState;
    const char *aptName;
    AptInputType aptButton;
    AptInputState aptState;
    eExclusivityGroups exclusiveGroup;
};

/// Vertex strip for Apt drawing: positions and UVs.
struct tAptVectorStrip
{
    int NumVerts;
    rw::math::vpu::Vector4 *pPositions;
    rw::math::vpu::Vector2 *pDrawUVs;
};

struct tExclusivityInfo
{
    int Delay;
    eExclusivityController Type;
};

/// Apt extension variable: name hash and value text.
struct tExtVariables
{
    unsigned int hashKey;
    char szValue[32];
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_THUMBNAIL_H
