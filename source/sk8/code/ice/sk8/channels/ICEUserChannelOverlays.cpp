// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICEUserChannelOverlays: the ICE channel whose intervals bring up the game's front-end overlays (spot found/owned,
/// pro bios, sponsor logos, tutorials, photo shot ...) during a scene.

#include "iceuserchanneloverlays.h"

#include "fe/fe.h"
#include "generated/eventsys/messages/cmsgnisfeevent.h"
#include "ICE/runtime/common/icedata.h"
#include "ICE/runtime/common/iceelement.h"
#include "ICE/runtime/common/icemath.h"
#include "ICE/runtime/common/interfaces/iicescene.h"
#include "ICE/runtime/common/interfaces/iicescenemanager.h"
#include "ICE/runtime/common/ui/widgets/icewidgetinfolist.h"
#include "ICE/runtime/common/ui/widgets/icewidgettimebar.h"

typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;

enum
{
    /// Number of overlays (entries of gICEOverlayNames); an overlay value is its cMsgNISFEEvent id.
    kNumICEOverlays = 81,
    /// mCurrentOverlayState before the take has shown an overlay (outside the overlay range, so the first one is sent).
    kICEOverlayStateNone = 82,
};

/// Editor names of the overlays, indexed by overlay value.
const char *gICEOverlayNames[81] = {
    "Clear",
    "Test1",
    "SpotFound_BottomLeft",
    "SpotFound_BottomRight",
    "SpotFound_TopLeft",
    "SpotFound_TopRight",
    "SpotOwned_BottomLeft",
    "SpotOwned_BottomRight",
    "SpotOwned_TopLeft",
    "SpotOwned_TopRight",
    "ProBioInfoOverlay_Left",
    "ProBioInfoOverlay_Right",
    "ProChallengeIntro_Left",
    "ProChallengeIntro_Right",
    "SkateAcceptDeclineOverlay",
    "Imagesize_DoublePage_Large",
    "Imagesize_FullPage_Tall",
    "Imagesize_HalfPage_Med",
    "Imagesize_QuarterPage_Small",
    "Imagesize_SBMCover",
    "Imagesize_ThrasherCover",
    "SponsorLogo_adidas",
    "SponsorLogo_alien",
    "SponsorLogo_almost",
    "SponsorLogo_autobahn",
    "SponsorLogo_baker",
    "SponsorLogo_circa",
    "SponsorLogo_dcshoes",
    "SponsorLogo_destrocuto",
    "SponsorLogo_emerica",
    "SponsorLogo_enjoi",
    "SponsorLogo_es",
    "SponsorLogo_etnies",
    "SponsorLogo_fallen",
    "SponsorLogo_flip",
    "SponsorLogo_girl",
    "SponsorLogo_globe",
    "SponsorLogo_gold",
    "SponsorLogo_hubba",
    "SponsorLogo_independent",
    "SponsorLogo_ipath",
    "SponsorLogo_lakai",
    "SponsorLogo_momentum",
    "SponsorLogo_mystery",
    "SponsorLogo_nike",
    "SponsorLogo_osiris",
    "SponsorLogo_planb",
    "SponsorLogo_real",
    "SponsorLogo_royal",
    "SponsorLogo_silver",
    "SponsorLogo_spitfire",
    "SponsorLogo_thunder",
    "SponsorLogo_zero",
    "XGames_MegaRamp_Intro",
    "XGames_StreetSkating_Intro",
    "Tutorial_Grind",
    "Tutorial_AdvancedFlips",
    "Tutorial_Airs",
    "Tutorial_Basics",
    "Tutorial_Prod",
    "Tutorial_Timing",
    "Tutorial_JDill",
    "Tutorial_DWay",
    "Take_Photo",
    "SponsorLogo_bakerwheels",
    "SponsorLogo_flipwheels",
    "SponsorLogo_mysterywheels",
    "SponsorLogo_planbwheels",
    "SponsorLogo_zerowheels",
    "Tutorial_MCarroll",
    "Tutorial_CHaslam",
    "SponsorLogo_venture",
    "SponsorLogo_alienwheels",
    "SponsorLogo_icecream",
    "SponsorLogo_fillmore_wheels",
    "SponsorLogo_blacklabel",
    "SponsorLogo_chocolate",
    "SponsorLogo_krooked",
    "SponsorLogo_supra",
    "NisOverlay_Left",
    "NisOverlay_Right"
};

/**
  \brief Creates the overlay channel handler (hidden) with its info list line format and its editor info list.
*/
// 0x82A72008
ICEUserChannelOverlays::ICEUserChannelOverlays()
: mTypeID(eICE_CHANNEL_OVERLAY),
  mFormat("Overlay  %s"),
  mIconTexture(ICE::eIconNoTexture),
  mIconLabel("Overlay"),
  mInfoList(NULL),
  mVisible(false)
{
    mInfoList = new ICEWidgetInfoList;
}

/**
  \brief Releases the editor info list.
*/
// 0x82A72118
ICEUserChannelOverlays::~ICEUserChannelOverlays()
{
    if (mInfoList != NULL)
        delete mInfoList;
}

/**
  \brief Initialises the channel: no overlay shown yet.
*/
// 0x82A6B720
#line 54
void ICEUserChannelOverlays::Init()
{
    XCORE_PRINT("Scene", "[Scene] Overlays::OnTakeSetup\n");
    mCurrentOverlayState = kICEOverlayStateNone;
}

/**
  \brief A take is set up: no overlay shown yet.
*/
// 0x82A6B790
void ICEUserChannelOverlays::OnTakeSetup()
{
    mCurrentOverlayState = kICEOverlayStateNone;
}

/**
  \brief A take starts: no overlay shown yet.
*/
// 0x82A6B7A0
void ICEUserChannelOverlays::OnTakeStart()
{
    mCurrentOverlayState = kICEOverlayStateNone;
}

/**
  \brief The take changed: nothing to do.
*/
// 0x82A6B7B0
void ICEUserChannelOverlays::OnTakeChange()
{
}

/**
  \brief Start of a frame: while the active scene plays, sends the front end a cMsgNISFEEvent when the take's current
         overlay interval asks for another overlay than the one last sent.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A790F8
#line 76
void ICEUserChannelOverlays::UpdateFrameBegin(ICETake *t, float dT)
{
    ICEScene *scene = TheICESceneManager->GetActiveScene();
    if (scene != NULL && scene->IsPlaying() && t != NULL)
    {
        unsigned short currentInterval = t->GetCurrentInterval(eICE_CHANNEL_OVERLAY);
        if (currentInterval != 0xFFFF)
        {
            int overlay = t->GetValueInt(eICE_INTERVAL_OVERLAY, currentInterval);
            if (overlay != mCurrentOverlayState && overlay < kNumICEOverlays)
            {
                XCORE_PRINT("Scene", "[Scene] cMsgNISFEEvent %d\n", overlay);
                cMsgNISFEEvent msg(overlay);
                FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
                mCurrentOverlayState = overlay;
            }
        }
    }
}

/**
  \brief End of a frame: nothing to do.
  \param t   The take being played.
  \param dT  Frame time in seconds.
*/
// 0x82A6B7B8
void ICEUserChannelOverlays::UpdateFrameEnd(ICETake *t, float dT)
{
}

/**
  \brief Display label of an overlay value.
  \param sceneHash      Hash of the scene (unused).
  \param elementIndex   Interval element (unused: the channel has one).
  \param intervalValue  Overlay value.
  \return               The overlay's name, NULL for a value out of range.
*/
// 0x82A6B7C0
const char *ICEUserChannelOverlays::GetLabel(unsigned int sceneHash, int elementIndex, unsigned int intervalValue)
{
    if (intervalValue < kNumICEOverlays)
        return gICEOverlayNames[intervalValue];
    return NULL;
}

/**
  \brief Timeline fill colour of an interval: orange for an interval showing an overlay other than "Clear".
  \param t            The take.
  \param interval     Interval index.
  \param highlighted  Whether the interval is highlighted.
  \return             OrangeBright or OrangeDark, NULL for no take, no interval or overlay 0.
*/
// 0x82A6B7F0
const ICE::Vector4 *ICEUserChannelOverlays::GetFillColor(ICETake *t, unsigned short interval, bool highlighted)
{
    if (t == NULL || interval == 0xFFFF || (unsigned int)t->GetValueInt(eICE_INTERVAL_OVERLAY, interval) == 0)
        return NULL;
    if (highlighted)
        return &OrangeBright;
    return &OrangeDark;
}

/**
  \brief Steps an overlay value by inc, wrapping around the overlay list.
  \param sceneHash     Hash of the scene (unused).
  \param elementIndex  Interval element (unused).
  \param currentValue  Current overlay value.
  \param inc           Step.
  \return              The new overlay value.
*/
// 0x82A6B8B0
unsigned int ICEUserChannelOverlays::GetRelativeValue(unsigned int sceneHash, int elementIndex, unsigned int currentValue, int inc)
{
    unsigned int value = ICE::SignedMod(currentValue + inc, kNumICEOverlays);
    if (value > kNumICEOverlays - 1)
        value = 0;
    return value;
}

/**
  \brief Sets the channel's icon on its timeline bar.
  \param timebar  The channel's timeline bar.
*/
// 0x82A6B8F8
void ICEUserChannelOverlays::SetIcon(ICEWidgetTimeBar *timebar)
{
    timebar->SetIcon(mIconTexture, mIconLabel);
}

/**
  \brief Draws the editor info list: the name of the take's current overlay.
  \param t  The take.
*/
// 0x82A6B918
void ICEUserChannelOverlays::RenderUI(ICETake *t)
{
    mInfoList->Clear();
    unsigned int overlay = t->GetValueInt(eICE_INTERVAL_OVERLAY);
    const char *label = GetLabel(0, eICE_INTERVAL_OVERLAY, overlay);
    mInfoList->AddFormattedItem(mFormat, label);
    mInfoList->Render();
}
