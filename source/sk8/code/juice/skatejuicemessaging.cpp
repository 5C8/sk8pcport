// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Juice::JuiceMessaging::SkateJuiceMessaging: the Juice tool's requests to the game. The Juice thread
/// sends each request (with an ID) to the simulation, presentation or front-end thread and waits for
/// the cMsgJuiceReply; the handlers on those threads read the game state and answer.

#include "skatejuicemessaging.h"

#include "juicehookmanager.h"
#include "juiceskatefemanager.h"
#include "juiceskatesimmanager.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/skater/aiskatermanager.h"
#include "be/be.h"
#include "be/be_fe.h"
#include "be/be_game.h"
#include "be/be_players.h"
#include "be/be_tricks.h"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/cac/bestate_cac.h"
#include "be/bestates/main/bestate_freeskateoption.h"
#include "be/bestates/main/bestate_partyplay.h"
#include "be/cac/be_cac.h"
#include "be/cac/cacpart.h"
#include "be/cac/cacpartdb.h"
#include "be/missions/be_basemission.h"
#include "be/missions/be_missionmanager.h"
#include "challenge/progressionmanager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "fe/cac/cacmanager.h"
#include "fe/fe.h"
// 10/10 only (HUD2, absent from sk8_na_zd 10/11): #include "fe/hud2/components/minimap.h"
#include "fe/localize/languagemanager.h"
#include "generated/eventsys/messages/cmsgjuicereply.h"
#include "generated/eventsys/messages/cmsgjuicetofe.h"
#include "generated/eventsys/messages/cmsgjuicetopres.h"
#include "generated/eventsys/messages/cmsgjuicetosim.h"
#include "generated/eventsys/messages/cmsgsetmanualcamstate.h"
#include "juicecore/juicecore.h"
#include "livingworld/entity/ilivingentity.h"
#include "livingworld/livingworldmanager.h"
#include "Localizer/localizer.hpp"
#include "main/pauseman.h"
#include "net/NetUtil.h"
#include "physics/collision/grinddata.h"
#include "physics/iphysical.h"
#include "physics/output/data/physout_animation.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "physics/physicsworld.h"
#include "presentation/presentation.h"
#include "rw/collision/volumelinequery.h"
#include "rw/core/stdc/string.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "scaffold/util/singletonholder.h"
#include "scaffold/util/UCOM.h"
#include "score/trickdatabase.h"
#include "sim/sim.h"
#include "xcore/impl/print.h"
#include "interfaces/irenderobject.h"
#include "physics/physdata.h"
#include "scaffold/core/math/angle.h"
#line 67

#include <string.h>

typedef SingletonHolder<Juice::JuiceMessaging::SkateJuiceMessaging, DynamicMemorySingletonTypeTraits<Juice::JuiceMessaging::SkateJuiceMessaging> > SkateJuiceMessagingSingleton;
typedef SingletonHolder<Juice::HookManager::JuiceHookManager, DynamicMemorySingletonTypeTraits<Juice::HookManager::JuiceHookManager> > JuiceHookManagerSingleton;
typedef SingletonHolder<Juice::SkateSimManager::JuiceSkateSimManager, DynamicMemorySingletonTypeTraits<Juice::SkateSimManager::JuiceSkateSimManager> > JuiceSkateSimManagerSingleton;
typedef SingletonHolder<Juice::SkateFEManager::JuiceSkateFEManager, DynamicMemorySingletonTypeTraits<Juice::SkateFEManager::JuiceSkateFEManager> > JuiceSkateFEManagerSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;
typedef SingletonHolder<Sk8::FE::CaCManager, DynamicMemorySingletonTypeTraits<Sk8::FE::CaCManager> > CaCManagerSingleton;
typedef SingletonHolder<Sk8::BE::CACPartDB, DynamicMemorySingletonTypeTraits<Sk8::BE::CACPartDB> > CACPartDBSingleton;
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerBackEndSingleton;

namespace Juice {
namespace JuiceMessaging {

/// An empty string.
// 0x82A98B10
JuiceString::JuiceString()
{
    mStringData[0] = '\0';
}

/// A copy of pJuiceString.
// 0x82A9BE98
JuiceString::JuiceString(const JuiceString &pJuiceString)
{
    rw::core::stdc::Snprintf(mStringData, sizeof(mStringData), "%s", pJuiceString.mStringData);
}

/// A copy of pString (cut to 254 characters).
// 0x82A98B20
JuiceString::JuiceString(const char *pString)
{
    rw::core::stdc::Snprintf(mStringData, sizeof(mStringData), "%s", pString);
}

// 0x82A98B70
JuiceString::~JuiceString()
{
}

// 0x82A98B78
const char *JuiceString::GetString() const
{
    return mStringData;
}

/// Registers for the replies on the Juice thread's broadcaster and clears the reply string.
// 0x82ABD620
SkateJuiceMessaging::SkateJuiceMessaging()
    : mReturnInteger(0)
    , mReturnFloat(0.0f)
    , mMsgId(0)
    , mMessageReplyReceived(false)
{
    mJuiceReplyHandle = mBroadcaster.AddHandler(this, &SkateJuiceMessaging::ReceiveJuiceReplyMsg, 0);
    rw::core::stdc::MemFill8(mReturnString, 0, sizeof(mReturnString));
}

/// Stops listening for replies.
// 0x82A9BEE8
SkateJuiceMessaging::~SkateJuiceMessaging()
{
    mJuiceReplyHandle.Release();
}

/**
  \brief Asks the thread that handles messageType for a string and waits for the reply.
  \param messageType  The request.
  \param matrix       The request's matrix argument.
  \return             The string, or "ERROR_RECEIVING_MESSAGE" when no reply came in time.
*/
// 0x82AB7930
const char *SkateJuiceMessaging::GetStringMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix)
{
    switch (messageType)
    {
    case kGET_CAMERA_POSITION:
        SendPresMessage(messageType, matrix, "", 0);
        break;
    case kGET_HIP_POSITION:
        SendPresMessage(messageType, matrix, "", 0);
        break;
    case kGET_SCREEN_NAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_PLAYER_LOCATION:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_LOCATION_NAME:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_WORLD_NAME:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_GAME_MODE:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_PLAYER_TYPE:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_CHARACTER_MODEL:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_PHYSICS_STATE:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_CHALLENGE_NAME:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_SKATEBOARD_DIRECTION:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_HEAD_LOOK:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_TRICK_NAME:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_MENU_NAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SKATER_NAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_LANGUAGE_ID:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_DISTRICT_NAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_ONLINE_GAMETYPE:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_ASSET_INFO:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SELECTED_PARTID:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SELECTED_BRAND:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_FS_SKATERNAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_FS_LOCATIONNAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_PP_SKATERNAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_PP_GAMENAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_PP_LOCATIONNAME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    default:
        break;
    }

    if (IsReturnMessageSet(messageType))
    {
        return mReturnString;
    }

    return "ERROR_RECEIVING_MESSAGE";
}

/**
  \brief Asks the thread that handles messageType for an integer and waits for the reply.
  \return  The integer, or -1 when no reply came in time.
*/
// 0x82AB7F00
const int SkateJuiceMessaging::GetIntegerMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix)
{
    switch (messageType)
    {
    case kENABLE_FREE_CAMERA:
        SendPresMessage(messageType, matrix, "", 0);
        break;
    case kDISABLE_FREE_CAMERA:
        SendPresMessage(messageType, matrix, "", 0);
        break;
    case kGET_PLAYER_ID:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kIS_RIDING_SWITCH:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kPAUSE_GAMEPLAY:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kUNPAUSE_GAMEPLAY:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kUNLOAD_AI_PATH:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kSET_INSTANT_WIN:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kIS_IN_BACKEND:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_CURSOR_POSITION:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_CHALLENGE_SCORE:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_HUD:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SUBTITLES:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_MINI_MAP:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_AUTO_SAVE:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_UNITS:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SILENTSIGNIN:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kIS_FREE_SKATING:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kIS_POPUP_DISPLAYING:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kENABLE_TRICK_BONUS:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kDISABLE_TRICK_BONUS:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kENABLE_T_POSE:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kDISABLE_T_POSE:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kENABLE_HUD_POPUP:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kDISABLE_HUD_POPUP:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kIS_MESSENGER_OPEN:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kIS_USER_ONLINE:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_AUDIO_MODE:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_NUM_MESSAGES:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_RUMBLE:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SLOT_FROM_PARTID:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SELECTED_CACMENU:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SELECTED_CACSUBMENU:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kSET_UNLOCK_ALL:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kENABLE_INGAME_INSTANT_WIN:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kDISABLE_INGAME_INSTANT_WIN:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_FS_SECURITYSETTING:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_FS_UNLOCKSECURITYSETTING:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_PP_NUMSKATER:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kENABLE_CACASSETINFO:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_NUM_HOLES:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    default:
        break;
    }

    if (IsReturnMessageSet(messageType))
    {
        return mReturnInteger;
    }

    return -1;
}

/**
  \brief Asks the thread that handles messageType for a float and waits for the reply.
  \return  The float, or -1 when no reply came in time.
*/
// 0x82AB8668
const float SkateJuiceMessaging::GetFloatMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix)
{
    switch (messageType)
    {
    case kGET_SKATER_SPEED:
        SendSimMessage(messageType, matrix, "", 0);
        break;
    case kGET_SFX_VOLUME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_DIALOGUE_VOLUME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_MUSIC_VOLUME:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_SCREEN_BRIGHTNESS:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_FS_PEDSETTING:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    case kGET_FS_TRAFFICSETTING:
        SendFEMessage(messageType, matrix, "", 0);
        break;
    default:
        break;
    }

    if (IsReturnMessageSet(messageType))
    {
        return mReturnFloat;
    }

    return -1.0f;
}

/**
  \brief Sends a request to the simulation thread (when the simulation exists) under the next
         message ID; the reply is expected for messageType.
  \param messageType  The request.
  \param matrix       Its matrix argument.
  \param stringValue  Its string argument.
  \param intValue     Its integer argument.
*/
// 0x82AA66A0
void SkateJuiceMessaging::SendSimMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix, const char *stringValue, const int intValue)
{
    mExpectedMessageType = messageType;
    if (Sk8::TheSimulation::IsValid())
    {
        // The IDs run from 0 to UINT_MAX - 1, then start over.
        if (mMsgId == UINT_MAX_LESS_ONE)
        {
            mMsgId = 0;
        }
        else
        {
            ++mMsgId;
        }

        char stringArgument[256];
        rw::core::stdc::Snprintf(stringArgument, sizeof(stringArgument) - 1, "%s", stringValue);
        cMsgJuiceToSim msg(mMsgId, messageType, matrix, JuiceString(stringArgument), intValue);
        Sk8::TheSimulation::Get().GetBroadcaster().SendMsg(msg);
    }
}

/// Sends a request to the presentation thread (when the presentation exists); see SendSimMessage.
// 0x82AA6818
void SkateJuiceMessaging::SendPresMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix, const char *stringValue, const int intValue)
{
    mExpectedMessageType = messageType;
    if (Sk8::Presentation::Get() != NULL)
    {
        if (mMsgId == UINT_MAX_LESS_ONE)
        {
            mMsgId = 0;
        }
        else
        {
            ++mMsgId;
        }

        char stringArgument[256];
        rw::core::stdc::Snprintf(stringArgument, sizeof(stringArgument) - 1, "%s", stringValue);
        cMsgJuiceToPres msg(mMsgId, messageType, matrix, JuiceString(stringArgument), intValue);
        Sk8::Presentation::Get()->GetBroadcaster().SendMsg(msg);
    }
}

/// Sends a request to the front end (when it exists); see SendSimMessage.
// 0x82AA6960
void SkateJuiceMessaging::SendFEMessage(eJuiceMessageType messageType, const rw::math::vpu::Matrix44Affine &matrix, const char *stringValue, const int intValue)
{
    mExpectedMessageType = messageType;
    if (FrontEndManagerSingleton::IsValid())
    {
        if (mMsgId == UINT_MAX_LESS_ONE)
        {
            mMsgId = 0;
        }
        else
        {
            ++mMsgId;
        }

        char stringArgument[256];
        rw::core::stdc::Snprintf(stringArgument, sizeof(stringArgument) - 1, "%s", stringValue);
        cMsgJuiceToFE msg(mMsgId, messageType, matrix, JuiceString(stringArgument), intValue);
        FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
    }
}

/**
  \brief Waits for the reply to the request just sent: dispatches the Juice thread's messages
         every millisecond (keeping the Juice connection alive every 100 tries) for up to
         MAX_RETURN_WAIT_DURATION tries.
  \return  Whether the reply came.
*/
// 0x82AA4170
bool SkateJuiceMessaging::IsReturnMessageSet(eJuiceMessageType messageType)
{
    unsigned int waitTime = 1;
    bool replyReceived = false;

    while (!replyReceived && waitTime < MAX_RETURN_WAIT_DURATION)
    {
        if (waitTime % 100 == 0)
        {
            JuiceHook::Instance()->FrameUpdate();
        }

        SkateJuiceMessagingSingleton::Get().GetBroadcaster().Dispatch();

        if (mMessageReplyReceived)
        {
            replyReceived = true;
        }
        else
        {
            EA::Thread::ThreadSleep(1);
            ++waitTime;
        }
    }

    mBroadcaster.Dispatch();
    mMessageReplyReceived = false;
    return replyReceived;
}

// 0x82A98B80
void SkateJuiceMessaging::SetExpectedMsgType(eJuiceMessageType messageType)
{
    mExpectedMessageType = messageType;
}

// 0x82A98B90
const eJuiceMessageType SkateJuiceMessaging::GetExpectedMsgType()
{
    return mExpectedMessageType;
}

// 0x82A98BA0
void SkateJuiceMessaging::SetExpectedMsgId(unsigned int msgId)
{
    mMsgId = msgId;
}

// 0x82A98BB0
const unsigned int SkateJuiceMessaging::GetExpectedMsgId()
{
    return mMsgId;
}

// 0x82A98BC0
void SkateJuiceMessaging::SetIsMsgReplyReceived(bool isReplyReceived)
{
    mMessageReplyReceived = isReplyReceived;
}

// 0x82A98BD0
void SkateJuiceMessaging::SetStringReturnValue(const char *pString)
{
    rw::core::stdc::Snprintf(mReturnString, sizeof(mReturnString), "%s", pString);
}

// 0x82A98BF0
void SkateJuiceMessaging::SetIntegerReturnValue(const int intValue)
{
    mReturnInteger = intValue;
}

// 0x82A98C00
void SkateJuiceMessaging::SetFloatReturnValue(const float floatValue)
{
    mReturnFloat = floatValue;
}

// 0x82A98C10
void SkateJuiceMessaging::SetMatrixReturnValue(const rw::math::vpu::Matrix44Affine matrix)
{
    mReplyMsgMatrix = matrix;
}

/// Takes the reply to the request being waited for (same type and ID); other replies are reported.
// 0x82AA42E0
void SkateJuiceMessaging::ReceiveJuiceReplyMsg(const cMsgJuiceReply &msg)
{
    const eJuiceMessageType expectedMessageType = SkateJuiceMessagingSingleton::Get().GetExpectedMsgType();

    if (expectedMessageType != kNO_EXPECTED_MESSAGE)
    {
        if (expectedMessageType == msg.GetMsgType() && SkateJuiceMessagingSingleton::Get().GetExpectedMsgId() == msg.GetMsgId())
        {
            SkateJuiceMessagingSingleton::Get().SetIntegerReturnValue(msg.GetIntegerValue());
            SkateJuiceMessagingSingleton::Get().SetFloatReturnValue(msg.GetFloatValue());
            SkateJuiceMessagingSingleton::Get().SetStringReturnValue(msg.GetStringValue().GetString());
            SkateJuiceMessagingSingleton::Get().SetMatrixReturnValue(msg.GetMatrix44AffineValue());
            SkateJuiceMessagingSingleton::Get().SetIsMsgReplyReceived(true);
            SkateJuiceMessagingSingleton::Get().SetExpectedMsgType(kNO_EXPECTED_MESSAGE);
        }
        else
        {
#line 653
            XCORE_PRINT("Juice", "SkateJuiceMessaging::ReceiveJuiceReplyMsg -- Unexpected message received\n");
        }
    }
}

/// Switches the simulation- or presentation-thread frame-time metrics of the hook manager.
// 0x82AA44C8
void SkateJuiceMessaging::SetEnableFpsEvents(unsigned int msgID, eJuiceMessageType messageType, int enable, JuiceString description)
{
    switch (messageType)
    {
    case kSET_SIM_FPS_EVENTS:
        JuiceHookManagerSingleton::Get().SetEnableTimeLogging_Sim(enable, description.GetString());
        break;
    case kSET_PRES_FPS_EVENTS:
        JuiceHookManagerSingleton::Get().SetEnableTimeLogging_Pres(enable, description.GetString());
        break;
    }
}

/// Replies with the local player's index (-1 without a local skater).
// 0x82AA6AA8
void SkateJuiceMessaging::GetPlayerID(unsigned int msgId)
{
    int playerId;
    if (IsActorValid())
    {
        playerId = Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex();
    }
    else
    {
        playerId = -1;
    }

    cMsgJuiceReply msg(msgId, kGET_PLAYER_ID, playerId, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the local skater's position ("x;y;z;").
// 0x82AA6C50
void SkateJuiceMessaging::GetLocalPlayerLocation(unsigned int msgId)
{
    char location[255] = "";

    if (IsActorValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const int localIndex = skaterManager.GetLocalIndex();
        const Sk8::Actor *localSkater = skaterManager.GetActor(localIndex);

        const rw::math::vpu::Vector3 pos = localSkater->GetPosition();
        rw::core::stdc::Snprintf(location, sizeof(location), "%0.3f;%0.3f;%0.3f;", static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ()));
    }
    else
    {
        rw::core::stdc::Snprintf(location, sizeof(location), "ERROR! Couldn't get actor.");
    }

    cMsgJuiceReply msg(msgId, kGET_PLAYER_LOCATION, 0, 0.0f, JuiceString(location), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the location (map area) name of the current game.
// 0x82AA6EC0
void SkateJuiceMessaging::GetLocationName(unsigned int msgId)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    cMsgJuiceReply msg(msgId, kGET_LOCATION_NAME, 0, 0.0f, JuiceString(gameBackEnd->GetLocationName()), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the world file of the current game.
// 0x82AA6FF8
void SkateJuiceMessaging::GetWorldName(unsigned int msgId)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    cMsgJuiceReply msg(msgId, kGET_WORLD_NAME, 0, 0.0f, JuiceString(gameBackEnd->GetGameInfo().worldFile), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the game mode.
// 0x82AA7130
void SkateJuiceMessaging::GetGameMode(unsigned int msgId)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));

    const char *gameMode = "Unknown";
    switch (gameBackEnd->GetGameMode())
    {
    case Sk8::BE::CommonBackEnd::GM_NoProfileFreeSkate:
        gameMode = "GM_NoProfileFreeSkate";
        break;
    case Sk8::BE::CommonBackEnd::GM_SinglePlayer:
        gameMode = "GM_SinglePlayer";
        break;
    case Sk8::BE::CommonBackEnd::GM_PartyPlay:
        gameMode = "GM_PartyPlay";
        break;
    case Sk8::BE::CommonBackEnd::GM_ProfileFreeSkate:
        gameMode = "GM_ProfileFreeSkate";
        break;
    case Sk8::BE::CommonBackEnd::GM_OnlineFreeSkate:
        gameMode = "GM_OnlineFreeSkate";
        break;
    case Sk8::BE::CommonBackEnd::GM_OnlineChallenge:
        gameMode = "GM_OnlineChallenge";
        break;
    case Sk8::BE::CommonBackEnd::GM_Tutorial:
        gameMode = "GM_Tutorial";
        break;
    case Sk8::BE::CommonBackEnd::GM_TotalModes:
        gameMode = "GM_Error";
        break;
    }

    cMsgJuiceReply msg(msgId, kGET_GAME_MODE, 0, 0.0f, JuiceString(gameMode), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the local player's type (human or AI).
// 0x82AA7300
void SkateJuiceMessaging::GetPlayerType(unsigned int msgId)
{
    const char *playerType;

    if (IsActorValid())
    {
        const int localIndex = Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex();
        Sk8::BE::PlayersBackEnd *playersBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));

        switch (playersBackEnd->GetPlayerType(localIndex))
        {
        case Sk8::BE::PT_None:
            playerType = "PT_None";
            break;
        case Sk8::BE::PT_Human:
            playerType = "PT_Human";
            break;
        case Sk8::BE::PT_AI_Ambient:
        case Sk8::BE::PT_AI_Challenge:
        case Sk8::BE::PT_AI_Test:
            playerType = "PT_AI";
            break;
        default:
            playerType = "ERROR! SkateJucieMessaging:GetPlayerType Invalid!";
            break;
        }
    }
    else
    {
        playerType = "ERROR! Couldn't get actor";
    }

    cMsgJuiceReply msg(msgId, kGET_PLAYER_TYPE, 0, 0.0f, JuiceString(playerType), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the character file of the local skater.
// 0x82AA7540
void SkateJuiceMessaging::GetCharacterModel(unsigned int msgId)
{
    Sk8::BE::GameBackEnd *gameBackEnd = static_cast<Sk8::BE::GameBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_GAME));
    cMsgJuiceReply msg(msgId, kGET_CHARACTER_MODEL, 0, 0.0f, JuiceString(gameBackEnd->GetCharacterFile()), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the local skater's physics state.
// 0x82AA7670
void SkateJuiceMessaging::GetPhysicsState(unsigned int msgId)
{
    const char *physicsState;

    if (IsActorValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const int localIndex = skaterManager.GetLocalIndex();
        const Sk8::Actor *localSkater = skaterManager.GetActor(localIndex);

        switch (localSkater->GetPhysOut()->GetState()->GetPhysicsState())
        {
        case Sk8::Physics::PHYSICS_STATE_PHYSICS_GROUND:
            physicsState = "PHYSICS_STATE_PHYSICS_GROUND";
            break;
        case Sk8::Physics::PHYSICS_STATE_SLIDE_GROUND:
            physicsState = "PHYSICS_STATE_SLIDE_GROUND";
            break;
        case Sk8::Physics::PHYSICS_STATE_GROUND_ANIMATION:
            physicsState = "PHYSICS_STATE_GROUND_ANIMATION";
            break;
        case Sk8::Physics::PHYSICS_STATE_PHYSICS_AIR:
            physicsState = "PHYSICS_STATE_PHYSICS_AIR";
            break;
        case Sk8::Physics::PHYSICS_STATE_KNOWN_AIR:
            physicsState = "PHYSICS_STATE_KNOWN_AIR";
            break;
        case Sk8::Physics::PHYSICS_STATE_GRIND_BOARDSLIDE:
            physicsState = "PHYSICS_STATE_GRIND_BOARDSLIDE";
            break;
        case Sk8::Physics::PHYSICS_STATE_GRIND_5050:
            physicsState = "PHYSICS_STATE_GRIND_5050";
            break;
        case Sk8::Physics::PHYSICS_STATE_GRIND_TIPSLIDE:
            physicsState = "PHYSICS_STATE_GRIND_TIPSLIDE";
            break;
        case Sk8::Physics::PHYSICS_STATE_GRIND_5_O:
            physicsState = "PHYSICS_STATE_GRIND_5_O";
            break;
        case Sk8::Physics::PHYSICS_STATE_GRIND_BACKSLASH:
            physicsState = "PHYSICS_STATE_GRIND_BACKSLASH";
            break;
        case Sk8::Physics::PHYSICS_STATE_WIPEOUT_GROUND:
            physicsState = "PHYSICS_STATE_WIPEOUT_GROUND";
            break;
        case Sk8::Physics::PHYSICS_STATE_SLEEPING:
            physicsState = "PHYSICS_STATE_SLEEPING";
            break;
        case Sk8::Physics::PHYSICS_STATE_NONSPECIFIC:
            physicsState = "PHYSICS_STATE_NONSPECIFIC";
            break;
        default:
            physicsState = "Null";
            break;
        }
    }
    else
    {
        physicsState = "ERROR! Couldn't get actor";
    }

    cMsgJuiceReply msg(msgId, kGET_PHYSICS_STATE, 0, 0.0f, JuiceString(physicsState), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the local skater's board speed over the surface (-1 without a skater).
// 0x82AA7F98
void SkateJuiceMessaging::GetSkaterSpeed(unsigned int msgId)
{
    float speed;

    if (IsActorValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const int localIndex = skaterManager.GetLocalIndex();
        Sk8::Actor *localSkater = skaterManager.GetActor(localIndex);
        Sk8::Physics::IPhysical *physical = UCOM::QueryInterface<Sk8::Physics::IPhysical>(localSkater);
        const Sk8::Physics::PhysOut *physOut = physical->GetPhysOut();

        speed = physOut->GetSkateboardMotion()->GetSkateboardSurfaceSpeed();
    }
    else
    {
        speed = -1.0f;
    }

    cMsgJuiceReply msg(msgId, kGET_SKATER_SPEED, 0, speed, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the main challenge in progress.
// 0x82AA81A0
void SkateJuiceMessaging::GetChallengeName(unsigned int msgId)
{
    const ChallengeRuntime::cActivity *mainChallenge = Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();

    const char *challengeName;
    if (mainChallenge != NULL)
    {
        challengeName = mainChallenge->Name();
    }
    else
    {
        challengeName = "ERROR! No main activity available";
    }

    cMsgJuiceReply msg(msgId, kGET_CHALLENGE_NAME, 0, 0.0f, JuiceString(challengeName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the local skater rides switch, 0 when not, -1 without a skater.
// 0x82AA8390
void SkateJuiceMessaging::IsRidingSwitch(unsigned int msgId)
{
    int ridingSwitch = -1;

    if (IsActorValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const int localIndex = skaterManager.GetLocalIndex();
        Sk8::Actor *localSkater = skaterManager.GetActor(localIndex);
        Sk8::Physics::IPhysical *physical = UCOM::QueryInterface<Sk8::Physics::IPhysical>(localSkater);
        const Sk8::Physics::PhysOut *physOut = physical->GetPhysOut();

        const Sk8::Physics::PhysOut_Animation *animation = physOut->GetAnimation();

        ridingSwitch = animation->GetIsRidingSwitch();
    }

    cMsgJuiceReply msg(msgId, kIS_RIDING_SWITCH, ridingSwitch, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the direction of the local skater's board nose ("x;y;z;").
// 0x82AA8598
void SkateJuiceMessaging::GetSkateboardNoseDirection(unsigned int msgId)
{
    char direction[255] = "";

    if (IsActorValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const int localIndex = skaterManager.GetLocalIndex();
        Sk8::Actor *localSkater = skaterManager.GetActor(localIndex);
        Sk8::Physics::IPhysical *physical = UCOM::QueryInterface<Sk8::Physics::IPhysical>(localSkater);
        const Sk8::Physics::PhysOut *physOut = physical->GetPhysOut();

        const rw::math::vpu::Vector3 noseDirection = physOut->GetSkateboardReckoning()->GetDeckNoseDir();

        rw::core::stdc::Snprintf(direction, sizeof(direction), "%0.3f;%0.3f;%0.3f;", static_cast<float>(noseDirection.GetX()), static_cast<float>(noseDirection.GetY()), static_cast<float>(noseDirection.GetZ()));
    }
    else
    {
        rw::core::stdc::Snprintf(direction, sizeof(direction), "ERROR! Couldn't get entity");
    }

    cMsgJuiceReply msg(msgId, kGET_SKATEBOARD_DIRECTION, 0, 0.0f, JuiceString(direction), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the direction the local skater's head looks in ("x;y;z;").
// 0x82AA8840
void SkateJuiceMessaging::GetHeadDirection(unsigned int msgId)
{
    char direction[255] = "";

    if (IsActorValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const int localIndex = skaterManager.GetLocalIndex();
        Sk8::Actor *localSkater = skaterManager.GetActor(localIndex);
        Sk8::Physics::IPhysical *physical = UCOM::QueryInterface<Sk8::Physics::IPhysical>(localSkater);
        const Sk8::Physics::PhysOut *physOut = physical->GetPhysOut();

        const rw::math::vpu::Vector3 &headLook = physOut->GetSkeleton()->GetSkeletonHeadLook();

        rw::core::stdc::Snprintf(direction, sizeof(direction), "%0.3f;%0.3f;%0.3f;", static_cast<float>(headLook.GetX()), static_cast<float>(headLook.GetY()), static_cast<float>(headLook.GetZ()));
    }
    else
    {
        rw::core::stdc::Snprintf(direction, sizeof(direction), "ERROR! Couldn't get entity");
    }

    cMsgJuiceReply msg(msgId, kGET_HEAD_LOOK, 0, 0.0f, JuiceString(direction), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/**
  \brief Spawns a pedestrian of type npcName 5 units in front of the local skater.
  \param msgId    The request's ID.
  \param npcName  The pedestrian type (an attribute collection name).
*/
// 0x82AA8AE0
void SkateJuiceMessaging::SetSpawnNPC(unsigned int msgId, JuiceString npcName)
{
    int npcId = -1;

    if (IsActorValid())
    {
        Sk8::Random::Unlock();
        Sk8::Actor *localSkater = Sk8::TheSimulation::Get().GetSkaterManager().FindByIndex(Sk8::TheSimulation::Get().GetSkaterManager().GetLocalIndex());
        if (localSkater != NULL)
        {
            rw::math::vpu::Matrix44Affine transform = localSkater->GetTransform();

            // The skater faces down its z axis.
            transform.wAxis = rw::math::vpu::Normalize(transform.zAxis) * 5.0f + transform.wAxis;

            Sk8::ILivingEntity *pedestrian = Sk8::TheSimulation::Get().GetLivingWorldManager().GetCensusMan().SpawnByType(Sk8::LivingWorld::eBaseEntityType_PEDESTRIANTYPE, Attrib::StringToKey(npcName.GetString()), transform, false, true, true, true);
            if (pedestrian != NULL)
            {
                npcId = pedestrian->GetID().ID;
            }
            else
            {
                npcId = 0;
            }
        }
    }

    cMsgJuiceReply msg(msgId, kSET_SPAWN_NPC, npcId, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the position of the pedestrian Juice spawned as pedId ("x; y; z;").
// 0x82AA8E60
void SkateJuiceMessaging::SetPedestrianLocation(unsigned int msgId, int pedId)
{
    char location[255] = "";

    Sk8::Pedestrian *pedestrian = Sk8::TheSimulation::Get().GetLivingWorldManager().GetJuicePedestrian(pedId);
    if (pedestrian != NULL)
    {
        const rw::math::vpu::Vector3 position = pedestrian->GetTargetTransform().wAxis;
        rw::core::stdc::Snprintf(location, sizeof(location), "%0.3f; %0.3f; %0.3f;", static_cast<float>(position.GetX()), static_cast<float>(position.GetY()), static_cast<float>(position.GetZ()));
    }
    else
    {
        rw::core::stdc::Snprintf(location, sizeof(location), "ERROR! Couldn't get pedestrian entity");
    }

    cMsgJuiceReply msg(msgId, kGET_PED_LOCATION, 0, 0.0f, JuiceString(location), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to let pedestrian pedId be culled; 1 when done, -1 otherwise.
// 0x82AA9098
const int SkateJuiceMessaging::GetPedestrianCull(int pedId)
{
    SendSimMessage(kSET_CULL_PED, rw::math::vpu::GetMatrix44Affine_Zero(), "", pedId);

    if (IsReturnMessageSet(kSET_CULL_PED))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Lets the pedestrian Juice spawned as pedId be culled.
// 0x82AA9158
void SkateJuiceMessaging::SetPedestrianCull(unsigned int msgId, int pedId)
{
    int result = -1;

    Sk8::Pedestrian *pedestrian = Sk8::TheSimulation::Get().GetLivingWorldManager().GetJuicePedestrian(pedId);
    if (pedestrian != NULL)
    {
        pedestrian->SetAllowCull(true);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kSET_CULL_PED, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Unloads the static AI paths.
// 0x82AA9318
void SkateJuiceMessaging::UnloadAIPath(unsigned int msgId)
{
    SingletonHolder<Sk8::AIPath::PathManager, DynamicMemorySingletonTypeTraits<Sk8::AIPath::PathManager> >::Get().UnloadStaticPaths();

    cMsgJuiceReply msg(msgId, kUNLOAD_AI_PATH, 0, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Pauses the game in the manual-camera pause state; replies 1, or -1 without a pause manager.
// 0x82AA9468
void SkateJuiceMessaging::PauseGameplay(unsigned int msgId)
{
    typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;

    int result = -1;
    if (PauseManSingleton::IsValid())
    {
        PauseManSingleton::Get().Push(Sk8::kPAUSE_STATE_MANUALCAM);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kPAUSE_GAMEPLAY, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Leaves the manual-camera pause state; replies 1, or -1 without a pause manager.
// 0x82AA95A0
void SkateJuiceMessaging::UnPauseGameplay(unsigned int msgId)
{
    typedef SingletonHolder<Sk8::PauseMan, DynamicMemorySingletonTypeTraits<Sk8::PauseMan> > PauseManSingleton;

    int result = -1;
    if (PauseManSingleton::IsValid())
    {
        PauseManSingleton::Get().Pull(Sk8::kPAUSE_STATE_MANUALCAM);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kUNPAUSE_GAMEPLAY, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Switches the skater's T-pose on; replies 1 when it is on.
// 0x82AA96D8
void SkateJuiceMessaging::EnableTPose(unsigned int msgId)
{
    int result = -1;
    JuiceSkateSimManagerSingleton::Get().SetEnableTPose(true);
    if (JuiceSkateSimManagerSingleton::Get().GetEnableTPose())
    {
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kENABLE_T_POSE, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Switches the skater's T-pose off; replies 1 when it is off.
// 0x82AA9850
void SkateJuiceMessaging::DisableTPose(unsigned int msgId)
{
    int result = -1;
    JuiceSkateSimManagerSingleton::Get().SetEnableTPose(false);
    if (!JuiceSkateSimManagerSingleton::Get().GetEnableTPose())
    {
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kDISABLE_T_POSE, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Wins the main challenge in progress (progression, activity manager, prerequisites).
// 0x82AA99C8
void SkateJuiceMessaging::InstantWin(unsigned int msgId)
{
    typedef SingletonHolder<cProgressionManager, DynamicMemorySingletonTypeTraits<cProgressionManager> > ProgressionManagerSingleton;

    int result = -1;
    if (Sk8::TheSimulation::IsValid() && ProgressionManagerSingleton::IsValid())
    {
        ChallengeRuntime::cActivity *mainChallenge = Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().GetMainChallenge();
        if (mainChallenge != NULL)
        {
            ProgressionManagerSingleton::Get().WinChallenge(mainChallenge->Name());
            Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().CompleteChallenge(mainChallenge);
            ProgressionManagerSingleton::Get().CloseChallenge();
            Sk8::TheSimulation::Get().GetChallengeSys().GetActivityManager().ReevaluatePrereqActivities();
            result = 1;
        }
    }

    cMsgJuiceReply msg(msgId, kSET_INSTANT_WIN, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to load the pro skater model assetID.
// 0x82AA9BB0
void SkateJuiceMessaging::SetLoadProSkaterData(int assetID)
{
    SendSimMessage(kLOAD_PRO_SKATER, rw::math::vpu::GetMatrix44Affine_Zero(), "", assetID);
}

/// Changes the AI skater's model to the pro skater recipe assetID.
// 0x82AA9C20
void SkateJuiceMessaging::LoadProSkaterData(unsigned int msgId, int assetID)
{
    SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> >::Get().JuiceChangeSkaterModel(static_cast<Schema::eMarqueeRecipe>(assetID));

    cMsgJuiceReply msg(msgId, kLOAD_PRO_SKATER, 1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to free the pro skater recipe assetID.
// 0x82AA9D80
void SkateJuiceMessaging::SetFreeProSkaterData(int assetID)
{
    SendSimMessage(kFREE_PRO_SKATER, rw::math::vpu::GetMatrix44Affine_Zero(), "", assetID);
}

/// Frees the pro skater recipe assetID of the AI skaters.
// 0x82AA9DF0
void SkateJuiceMessaging::FreeProSkaterData(unsigned int msgId, int assetID)
{
    SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> >::Get().JuiceFreeSkaterRecipe(static_cast<Schema::eMarqueeRecipe>(assetID));

    cMsgJuiceReply msg(msgId, kFREE_PRO_SKATER, 1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Makes the local player follow the AI path pathName; replies 1 when it does.
// 0x82AA9F50
void SkateJuiceMessaging::SetAiPathFollow(unsigned int msgId, JuiceString pathName)
{
    typedef SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> > AISkaterManagerSingleton;

    bool following = false;
    if (Sk8::TheSimulation::IsValid() && AISkaterManagerSingleton::IsValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        Sk8::AI::AISkaterManager &aiSkaterManager = AISkaterManagerSingleton::Get();
        if (skaterManager.GetCount() != 0)
        {
            const int localIndex = skaterManager.GetLocalIndex();
            Sk8::AIPath::AIPathID aiPath(pathName.GetString());

            aiSkaterManager.SetPlayerToFollowPath(localIndex, true, aiPath);
            following = true;
        }
    }

    cMsgJuiceReply msg(msgId, kSET_FOLLOW_AI_PATH, following, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Makes the local player stop following its AI path; replies 1 when done.
// 0x82AAA130
void SkateJuiceMessaging::SetAiPathUnFollow(unsigned int msgId)
{
    typedef SingletonHolder<Sk8::AI::AISkaterManager, DynamicMemorySingletonTypeTraits<Sk8::AI::AISkaterManager> > AISkaterManagerSingleton;

    bool unfollowed = false;
    if (Sk8::TheSimulation::IsValid() && AISkaterManagerSingleton::IsValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        Sk8::AI::AISkaterManager &aiSkaterManager = AISkaterManagerSingleton::Get();
        if (skaterManager.GetCount() != 0)
        {
            aiSkaterManager.SetPlayerToIgnorePath(skaterManager.GetLocalIndex());
            unfollowed = true;
        }
    }

    cMsgJuiceReply msg(msgId, kSET_UNFOLLOW_AI_PATH, unfollowed, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to switch the new progression on (1) or off.
// 0x82AAA2E8
void SkateJuiceMessaging::SetUseProgressionData(int enabled)
{
    SendSimMessage(kSET_USE_PROGRESSION, rw::math::vpu::GetMatrix44Affine_Zero(), "", enabled);
}

/// Switches the new progression on (1) or off.
// 0x82AAA358
void SkateJuiceMessaging::SetUseProgression(unsigned int msgId, int enabled)
{
    Sk8::Challenge::ActivityUtils::JuiceSetUseNewProgression(enabled == 1);

    cMsgJuiceReply msg(msgId, kSET_USE_PROGRESSION, 1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to show (1) or hide the debug overlay.
// 0x82AAA4A0
void SkateJuiceMessaging::SetRenderDebugInfoData(int enabled)
{
    SendSimMessage(kSET_RENDER_DEBUG_INFO, rw::math::vpu::GetMatrix44Affine_Zero(), "", enabled);
}

/// Shows (1) or hides the debug overlay.
// 0x82AAA510
void SkateJuiceMessaging::SetRenderDebugInfo(unsigned int msgId, int enabled)
{
    SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> >::Get().JuiceEnableDebugOverlay(enabled == 1);

    cMsgJuiceReply msg(msgId, kSET_RENDER_DEBUG_INFO, 1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the last landed trick (empty when none).
// 0x82AAA678
void SkateJuiceMessaging::GetTrickName(unsigned int msgId)
{
    typedef SingletonHolder<Sk8::Score::TrickDatabase, DynamicMemorySingletonTypeTraits<Sk8::Score::TrickDatabase> > TrickDatabaseSingleton;

    char trickName[255] = "";

    Sk8::BE::TricksBackEnd *tricksBackEnd = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
    if (tricksBackEnd != NULL && TrickDatabaseSingleton::IsValid())
    {
        const int trickIndex = tricksBackEnd->GetTrickLandedIndex();
        if (trickIndex > -1)
        {
            // As shipped, the trick's name is the format string.
            rw::core::stdc::Snprintf(trickName, sizeof(trickName), TrickDatabaseSingleton::Get().GetTrickHALName(trickIndex));
        }
    }
    else
    {
        rw::core::stdc::Snprintf(trickName, sizeof(trickName), "ERROR! Can't display trick name - BackEndManager not initialized");
    }

    cMsgJuiceReply msg(msgId, kGET_TRICK_NAME, 0, 0.0f, JuiceString(trickName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Switches the in-game instant-win cheat on; replies 1, or -1 without a simulation.
// 0x82AAA818
void SkateJuiceMessaging::EnableChallengeCheat(unsigned int msgId)
{
    int result = -1;
    if (Sk8::TheSimulation::IsValid())
    {
        Sk8::Challenge::ActivityUtils::JuiceSetChallengeCheat(true);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kENABLE_INGAME_INSTANT_WIN, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Switches the in-game instant-win cheat off; replies 1, or -1 without a simulation.
// 0x82AAA950
void SkateJuiceMessaging::DisableChallengeCheat(unsigned int msgId)
{
    int result = -1;
    if (Sk8::TheSimulation::IsValid())
    {
        Sk8::Challenge::ActivityUtils::JuiceSetChallengeCheat(false);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kDISABLE_INGAME_INSTANT_WIN, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to make the local player follow the AI path pathName; 1 when it does, -1 when no reply came.
// 0x82AAAA88
int SkateJuiceMessaging::JuiceSetAiPathFollow(const char *pathName)
{
    SendSimMessage(kSET_FOLLOW_AI_PATH, rw::math::vpu::GetMatrix44Affine_Zero(), pathName, 0);

    if (IsReturnMessageSet(kSET_FOLLOW_AI_PATH))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Asks the simulation to make the local player stop following its AI path.
// 0x82AAAB48
void SkateJuiceMessaging::JuiceSetAiPathUnFollow()
{
    SendSimMessage(kSET_UNFOLLOW_AI_PATH, rw::math::vpu::GetMatrix44Affine_Zero(), "", 0);
}

/// Asks the simulation to move the local skater to (posX, posY, posZ) (the matrix's x axis).
// 0x82AAABB8
void SkateJuiceMessaging::SetLocalPlayerLocation(float posX, float posY, float posZ)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = rw::math::vpu::Vector3(posX, posY, posZ);

    SendSimMessage(kSET_PLAYER_LOCATION, tempMatrix, "", 0);
}

/// Asks the simulation to spawn a pedestrian of type npcName; its ID, or -1 when no reply came.
// 0x82AAAC78
const int SkateJuiceMessaging::GetSpawnNPC(char *npcName)
{
    SendSimMessage(kSET_SPAWN_NPC, rw::math::vpu::GetMatrix44Affine_Zero(), npcName, 0);

    if (IsReturnMessageSet(kSET_SPAWN_NPC))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Asks the simulation for the position of pedestrian pedId.
// 0x82AAAD38
const char *SkateJuiceMessaging::GetPedestrianLocation(int pedId)
{
    SendSimMessage(kGET_PED_LOCATION, rw::math::vpu::GetMatrix44Affine_Zero(), "", pedId);

    if (IsReturnMessageSet(kGET_PED_LOCATION))
    {
        return mReturnString;
    }

    return "ERROR_RECEIVING_MESSAGE";
}

/// Switches the trick score bonus on; replies 1 when it is on.
// 0x82AAAE00
void SkateJuiceMessaging::EnableTrickBonus(unsigned int msgId)
{
    int result = -1;
    JuiceSkateSimManagerSingleton::Get().SetEnableTrickBonus(true);
    if (JuiceSkateSimManagerSingleton::Get().GetEnableTrickBonus())
    {
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kENABLE_TRICK_BONUS, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Switches the trick score bonus off; replies 1 when it is off.
// 0x82AAAF78
void SkateJuiceMessaging::DisableTrickBonus(unsigned int msgId)
{
    int result = -1;
    JuiceSkateSimManagerSingleton::Get().SetEnableTrickBonus(false);
    if (!JuiceSkateSimManagerSingleton::Get().GetEnableTrickBonus())
    {
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kDISABLE_TRICK_BONUS, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to set the trick score bonus.
// 0x82AAB0F0
void SkateJuiceMessaging::SetTrickBonus(int bonusAmount)
{
    SendSimMessage(kSET_TRICK_BONUS, rw::math::vpu::GetMatrix44Affine_Zero(), "", bonusAmount);
}

/// Asks the simulation to make the skater perform trickName.
// 0x82AAB160
void SkateJuiceMessaging::SetTrickToPerform(char *trickName)
{
    SendSimMessage(kSET_TRICK_PERFORM, rw::math::vpu::GetMatrix44Affine_Zero(), trickName, 0);
}

/// Asks the simulation to set the height of the forced trick (the matrix's x axis x).
// 0x82AAB1D0
void SkateJuiceMessaging::SetTrickHeight(float height)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = rw::math::vpu::Vector3(height, 0.0f, 0.0f);

    SendSimMessage(kSET_TRICK_HEIGHT, tempMatrix, "", 0);
}

/// Replies with the camera's position, view direction and vertical field of view ("x; y; z; dx; dy; dz; fov;").
// 0x82AAB280
void SkateJuiceMessaging::GetCameraPosition(unsigned int msgId)
{
    char cameraInfo[255] = "";

    Sk8::CameraPresentation &cameraPresentation = Sk8::Presentation::Get()->GetCameraPresentation();

    const rw::math::vpu::Vector3 position = cameraPresentation.GetMatrix().wAxis;
    const rw::math::vpu::Vector3 direction = cameraPresentation.GetMatrix().zAxis;
    const float fieldOfView = cameraPresentation.GetFOVY();

    rw::core::stdc::Snprintf(cameraInfo, sizeof(cameraInfo), "%0.3f; %0.3f; %0.3f; %0.3f; %0.3f; %0.3f; %0.2f;",
        static_cast<float>(position.GetX()), static_cast<float>(position.GetY()), static_cast<float>(position.GetZ()),
        static_cast<float>(direction.GetX()), static_cast<float>(direction.GetY()), static_cast<float>(direction.GetZ()),
        fieldOfView);

    cMsgJuiceReply msg(msgId, kGET_CAMERA_POSITION, 0, 0.0f, JuiceString(cameraInfo), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the position of the local skater's hips ("x; y; z;").
// 0x82AAB4F8
void SkateJuiceMessaging::GetHipPosition(unsigned int msgId)
{
    char hipsInfo[255] = "";

    Sk8::SkaterPresentation &skaterPresentation = Sk8::Presentation::Get()->GetSkaterPresentation();
    const unsigned int localPlayerIndex = skaterPresentation.GetLocalPlayerIndex();
    const rw::math::vpu::Vector3 pos = skaterPresentation.GetHipsPos(localPlayerIndex);

    rw::core::stdc::Snprintf(hipsInfo, sizeof(hipsInfo), "%0.3f; %0.3f; %0.3f;", static_cast<float>(pos.GetX()), static_cast<float>(pos.GetY()), static_cast<float>(pos.GetZ()));

    cMsgJuiceReply msg(msgId, kGET_HIP_POSITION, 0, 0.0f, JuiceString(hipsInfo), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Points the manual camera from where it is at pedPos (keeping its field of view).
// 0x82AAB6E8
void SkateJuiceMessaging::SetCameraOnPed(unsigned int msgId, rw::math::vpu::Vector3 pedPos)
{
    Sk8::CameraPresentation &cameraPresentation = Sk8::Presentation::Get()->GetCameraPresentation();
    const float fieldOfView = cameraPresentation.GetFOVY();
    const rw::math::vpu::Matrix44Affine mat = cameraPresentation.GetMatrix();
    const rw::math::vpu::Vector3 cameraPosition(mat.wAxis.GetX(), mat.wAxis.GetY(), mat.wAxis.GetZ());

    // The camera frame looking at the pedestrian: heading, the side axis and the up axis.
    const rw::math::vpu::Vector3 heading = rw::math::vpu::Normalize(pedPos - cameraPosition);
    const rw::math::vpu::Vector3 side = rw::math::vpu::Normalize(rw::math::vpu::Cross(rw::math::vpu::GetVector3_YAxis(), heading));
    const rw::math::vpu::Vector3 up = rw::math::vpu::Cross(heading, side);
    cameraPresentation.JuiceSetManualCameraData(cameraPosition, side, up, heading, fieldOfView);

    cMsgJuiceReply msg(msgId, kSET_CAMERA_ON_PED, 0, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to load the AI path pathID.
// 0x82AAB988
void SkateJuiceMessaging::LoadAIPath(int pathID)
{
    SendSimMessage(kLOAD_AI_PATH, rw::math::vpu::GetMatrix44Affine_Zero(), "", pathID);
}

/// Asks the presentation to draw (1) or hide the camera's debug position.
// 0x82AAB9F8
void SkateJuiceMessaging::SetDebugCameraInfoData(int enabled)
{
    SendPresMessage(kSET_DEBUG_CAMERA_INFO, rw::math::vpu::GetMatrix44Affine_Zero(), "", enabled);
}

/// Draws (1) or hides the camera's debug position.
// 0x82AABA68
void SkateJuiceMessaging::SetDebugCameraInfo(unsigned int msgId, int enabled)
{
    Sk8::Presentation::Get()->GetCameraPresentation().JuiceSetCameraDrawDebugPosition(enabled == 1);

    cMsgJuiceReply msg(msgId, kSET_DEBUG_CAMERA_INFO, 1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the presentation to move the camera to matrixValue.
// 0x82AABBC0
void SkateJuiceMessaging::SetCameraPosition(rw::math::vpu::Matrix44Affine matrixValue)
{
    SendPresMessage(kSET_CAMERA_POSITION, matrixValue, "", 0);
}

/// Switches the manual (free) camera on; replies 1, or -1 without a presentation.
// 0x82AABBE0
void SkateJuiceMessaging::EnableFreeCamera(unsigned int msgId)
{
    int result = -1;
    if (Sk8::Presentation::Get() != NULL)
    {
        cMsgSetManualCamState camMsg(2);
        Sk8::Presentation::Get()->GetBroadcaster().SendMsg(camMsg);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kENABLE_FREE_CAMERA, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Switches the manual (free) camera off; replies 1, or -1 without a presentation.
// 0x82AABD70
void SkateJuiceMessaging::DisableFreeCamera(unsigned int msgId)
{
    int result = -1;
    if (Sk8::Presentation::Get() != NULL)
    {
        cMsgSetManualCamState camMsg(0);
        Sk8::Presentation::Get()->GetBroadcaster().SendMsg(camMsg);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kDISABLE_FREE_CAMERA, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the presentation to put the camera behind the skater at offset (the matrix's x axis x).
// 0x82AABF00
void SkateJuiceMessaging::SetCameraOnSkater(float offset)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis.SetX(offset);

    SendPresMessage(kSET_CAMERA_ON_SKATER, tempMatrix, "", 0);
}

/// Asks the presentation to point the camera at pedPos (the matrix's x axis); -1 when no reply came.
// 0x82AABFA0
const int SkateJuiceMessaging::SetCameraOnPedData(rw::math::vpu::Vector3 pedPos)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = pedPos;

    SendPresMessage(kSET_CAMERA_ON_PED, tempMatrix, "", 0);

    if (IsReturnMessageSet(kSET_CAMERA_ON_PED))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Replies with the name of the front-end screen shown (recorded by the FE command translators).
// 0x82AAC050
void SkateJuiceMessaging::GetScreenName(unsigned int msgId)
{
    if (FrontEndManagerSingleton::IsValid())
    {
        cMsgJuiceReply msg(msgId, kGET_SCREEN_NAME, 0, 0.0f, JuiceString(JuiceSkateFEManagerSingleton::Get().GetScreenName()), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        cMsgJuiceReply msg(msgId, kGET_SCREEN_NAME, 0, 0.0f, JuiceString("ERROR! Can't display screen name - FrontEndManager not initialized"), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
}

/// Replies 1 when the front end is in its back-end state, 0 when not, -1 without a front end.
// 0x82AAC288
void SkateJuiceMessaging::IsInBackend(unsigned int msgId)
{
    int inBackEnd = -1;
    if (FrontEndManagerSingleton::IsValid())
    {
        Sk8::BE::FEBackEnd *feBackEnd = static_cast<Sk8::BE::FEBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_FE));
        // As shipped, "in the back end" is the in-game front-end state.
        inBackEnd = feBackEnd->GetFEState() == Sk8::BE::FEBackEnd::eFE_STATE_IN_GAME;
    }

    cMsgJuiceReply msg(msgId, kIS_IN_BACKEND, inBackEnd, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Meant to reply with the active challenge's score; as shipped the score is read and dropped and the reply is 0.
// 0x82AAC3D0
void SkateJuiceMessaging::GetChallengeScore(unsigned int msgId)
{
    if (Sk8::BE::MissionBackEndManager::GetActiveMission() != NULL)
    {
        Sk8::BE::MissionBackEndManager::GetActiveMission()->GetCurrentScore();
    }

    cMsgJuiceReply msg(msgId, kGET_CHALLENGE_SCORE, 0, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Sets the active challenge's score.
// 0x82AAC518
void SkateJuiceMessaging::SetChallengeScore(unsigned int msgId, int score)
{
    if (Sk8::BE::MissionBackEndManager::GetActiveMission() != NULL)
    {
        Sk8::BE::MissionBackEndManager::GetActiveMission()->SetCurrentScore(score);
    }

    cMsgJuiceReply msg(msgId, kSET_CHALLENGE_SCORE, 0, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation to set the active challenge's score.
// 0x82AAC668
void SkateJuiceMessaging::SetChallengeScoreData(int score)
{
    SendSimMessage(kSET_CHALLENGE_SCORE, rw::math::vpu::GetMatrix44Affine_Zero(), "", score);
}

/// Replies with the profile's sound effects volume.
// 0x82AAC6D8
void SkateJuiceMessaging::GetSFXVolume(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_SFX_VOLUME, 0, profileBackEnd->GetSFXVolume(), JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the profile's dialogue volume.
// 0x82AAC820
void SkateJuiceMessaging::GetDialougeVolume(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_DIALOGUE_VOLUME, 0, profileBackEnd->GetDialogueVolume(), JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the profile's music volume.
// 0x82AAC968
void SkateJuiceMessaging::GetMusicVolume(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_MUSIC_VOLUME, 0, profileBackEnd->GetMusicVolume(), JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the profile's screen brightness.
// 0x82AACAB0
void SkateJuiceMessaging::GetScreenBrightness(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_SCREEN_BRIGHTNESS, 0, profileBackEnd->GetScreenBrightness(), JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile shows the HUD.
// 0x82AACBF8
void SkateJuiceMessaging::GetHudOption(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_HUD, profileBackEnd->GetHUD() == true, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile shows subtitles.
// 0x82AACD30
void SkateJuiceMessaging::GetSubtitleOption(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_SUBTITLES, profileBackEnd->GetSubtitles() == true, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile shows the mini map.
// 0x82AACE68
void SkateJuiceMessaging::GetMiniMapOption(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_MINI_MAP, profileBackEnd->GetMiniMap() == true, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile saves automatically.
// 0x82AACFA0
void SkateJuiceMessaging::GetAutoSaveOption(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_AUTO_SAVE, profileBackEnd->GetAutoSave(), 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile uses metric units.
// 0x82AAD0E0
void SkateJuiceMessaging::GetUnitsOption(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_UNITS, profileBackEnd->GetUnits() == Sk8::BE::eUnitsType_Metric, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile signs in silently.
// 0x82AAD218
void SkateJuiceMessaging::GetSilentSignIn(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_SILENTSIGNIN, profileBackEnd->GetSilentSignIn() == true, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 in free skate (back-end state 0), 0 otherwise, -1 without a state manager.
// 0x82AAD350
void SkateJuiceMessaging::IsFreeSkating(unsigned int msgId)
{
    typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerSingleton;

    int freeSkating = -1;
    if (StateManagerSingleton::IsValid())
    {
        freeSkating = StateManagerSingleton::Instance().GetState() == 0;
    }

    cMsgJuiceReply msg(msgId, kIS_FREE_SKATING, freeSkating, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the online name of the local player.
// 0x82AAD490
void SkateJuiceMessaging::GetSkaterName(unsigned int msgId)
{
    const unsigned int localPlayerIndex = Sk8::Presentation::Get()->GetSkaterPresentation().GetLocalPlayerIndex();
    Sk8::BE::PlayersBackEnd *playersBackEnd = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    const char *skaterName = Sk8::Net::GetPeerName(playersBackEnd->GetPlayerPeerID(localPlayerIndex));

    cMsgJuiceReply msg(msgId, kGET_SKATER_NAME, 0, 0.0f, JuiceString(skaterName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when a pop-up is open (or the challenge 101 screen is up), 0 when not, -1 without a state manager.
// 0x82AAD5F0
void SkateJuiceMessaging::IsPopUpDisplaying(unsigned int msgId)
{
    typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerSingleton;

    int popUpDisplaying = -1;
    if (StateManagerSingleton::IsValid())
    {
        const Sk8::FE::eSk8HUDState hudState = StateManagerSingleton::Instance().GetState();
        if (JuiceSkateFEManagerSingleton::Get().GetIsPopUpOpen() == true || hudState == Sk8::FE::eSk8HUDState_Challenge101)
        {
            popUpDisplaying = 1;
        }
        else
        {
            popUpDisplaying = 0;
        }
    }

    cMsgJuiceReply msg(msgId, kIS_POPUP_DISPLAYING, popUpDisplaying, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the district the mini map shows.
// 0x82AAD788
void SkateJuiceMessaging::GetDistrictName(unsigned int msgId)
{
    const char *districtName = "Unknown";

    Sk8::FE::FrontEndMiniMap &miniMap = *FrontEndManagerSingleton::Instance().GetMiniMap();   // 10/10 (HUD2): Sk8::HUD::MiniMap &miniMap = static_cast<Sk8::HUD::MiniMap &>(FrontEndManagerSingleton::Instance().GetHUDManager2().GetHUD(Sk8::HUD::eHUDComponent_MiniMap));
    switch (miniMap.GetMiniMapDistrict())
    {
    case Sk8::BE::eMapDistrict_Suburbs:
        districtName = "Suburbs";
        break;
    case Sk8::BE::eMapDistrict_UrbanResidential:
        districtName = "UrbanRes";
        break;
    case Sk8::BE::eMapDistrict_Financial:
        districtName = "Financial";
        break;
    case Sk8::BE::eMapDistrict_OldTown:
        districtName = "OldTown";
        break;
    case Sk8::BE::eMapDistrict_Industry:
        districtName = "Industry";
        break;
    }

    cMsgJuiceReply msg(msgId, kGET_DISTRICT_NAME, 0, 0.0f, JuiceString(districtName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the index of the selected menu item.
// 0x82AAD920
void SkateJuiceMessaging::GetCursorPostion(unsigned int msgId)
{
    const int menuIndex = JuiceSkateFEManagerSingleton::Get().GetMenuIndex();

    cMsgJuiceReply msg(msgId, kGET_CURSOR_POSITION, menuIndex, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the selected menu item.
// 0x82AADA70
void SkateJuiceMessaging::GetSelectedMenuName(unsigned int msgId)
{
    cMsgJuiceReply msg(msgId, kGET_MENU_NAME, 0, 0.0f, JuiceString(JuiceSkateFEManagerSingleton::Get().GetMenuName()), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the sidekick's messenger is open, 0 when not, -1 without the sidekick state.
// 0x82AADBB8
void SkateJuiceMessaging::IsMessengerOpen(unsigned int msgId)
{
    typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > StateManagerSingleton;

    int messengerOpen = -1;
    Sk8::BackEndState *sidekickState = StateManagerSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_Sidekick);
    if (sidekickState != NULL)
    {
        messengerOpen = static_cast<Sk8::BackEndState_Sidekick *>(sidekickState)->IsMessengerOn() == true;
    }

    cMsgJuiceReply msg(msgId, kIS_MESSENGER_OPEN, messengerOpen, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the Plasma connection is ready.
// 0x82AADCF8
void SkateJuiceMessaging::IsUserOnline(unsigned int msgId)
{
    int online = 0;
    if (Fesl::HubSingle::ConnInstance()->GetStatus() == Fesl::CONNECTION_READY)
    {
        online = 1;
    }

    cMsgJuiceReply msg(msgId, kIS_USER_ONLINE, online, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile's volume mode is "midnight".
// 0x82AADE38
void SkateJuiceMessaging::GetAudioMode(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_AUDIO_MODE, profileBackEnd->GetVolumeMode() == Sk8::BE::eVolumeMode_Midnight, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the number of messenger messages.
// 0x82AADF70
void SkateJuiceMessaging::GetNumMessages(unsigned int msgId)
{
    const int messageCount = FrontEndManagerSingleton::Instance().GetMessengerManager().GetNumMessages();

    cMsgJuiceReply msg(msgId, kGET_NUM_MESSAGES, messageCount, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when the profile has rumble on.
// 0x82AAE0A8
void SkateJuiceMessaging::GetRumble(unsigned int msgId)
{
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    cMsgJuiceReply msg(msgId, kGET_RUMBLE, profileBackEnd->GetRumble() == true, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the online game type.
// 0x82AAE1E0
void SkateJuiceMessaging::GetOnlineGameType(unsigned int msgId)
{
    Sk8::BE::OnlineBackEnd *onlineBackEnd = static_cast<Sk8::BE::OnlineBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_ONLINE));

    const Sk8::BE::eOnlineGameType onlineGameType = onlineBackEnd->GetOnlineGameType();

    const char *gameType;
    if (onlineGameType == Sk8::BE::eONLINE_RANKED)
    {
        gameType = "eONLINE_RANKED";
    }
    else if (onlineGameType == Sk8::BE::eONLINE_UNRANKED)
    {
        gameType = "eONLINE_UNRANKED";
    }
    else if (static_cast<unsigned int>(onlineGameType) < Sk8::BE::MAX_ONLINE_GAME_TYPES)
    {
        // The one valid type left.
        gameType = "eONLINE_FREESKATE";
    }
    else
    {
        gameType = "ERROR";
    }

    cMsgJuiceReply msg(msgId, kGET_ONLINE_GAMETYPE, 0, 0.0f, JuiceString(gameType), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the front end for the number of create-a-character parts in partSlot.
// 0x82AAE360
void SkateJuiceMessaging::SetCaCSlotPart(int partSlot)
{
    SendFEMessage(kGET_NUM_SLOTPART, rw::math::vpu::GetMatrix44Affine_Zero(), "", partSlot);
}

/// Replies with the number of parts (male, locked included) for partSlot, or -1 while the part database is not loaded.
// 0x82AAE3D0
void SkateJuiceMessaging::GetNumCaCPartsForSlot(unsigned int msgId, int partSlot)
{
    eastl::vector<Sk8::BE::_CACPartID> listOfParts;
    int partCount;

    Sk8::BE::CACPartDB &partDB = CACPartDBSingleton::Get();
    if (partDB.IsLoaded())
    {
        partDB.GetParts(listOfParts, static_cast<Sk8::BE::PARTSLOT>(partSlot), true, true);
        partCount = listOfParts.size();
    }
    else
    {
        partCount = -1;
    }

    cMsgJuiceReply msg(msgId, kGET_NUM_SLOTPART, partCount, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the front end for the asset ID of part index of partSlot (the matrix's x axis x and y).
// 0x82AAE598
void SkateJuiceMessaging::SetCaCAssetIDIndex(int partSlot, int index)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = rw::math::vpu::Vector3(static_cast<float>(partSlot), static_cast<float>(index), 0.0f);

    SendFEMessage(kGET_SLOT_PARTID, tempMatrix, "", 0);
}

/// Replies with the asset ID ("model;material") of part index of partSlot.
// 0x82AAE660
void SkateJuiceMessaging::GetCaCAssetID(unsigned int msgId, int partSlot, int index)
{
    eastl::vector<Sk8::BE::_CACPartID> listOfParts;
    char assetID[255] = "";

    Sk8::BE::CACPartDB &partDB = CACPartDBSingleton::Get();
    if (partDB.IsLoaded())
    {
        partDB.GetParts(listOfParts, static_cast<Sk8::BE::PARTSLOT>(partSlot), true, true);

        rw::core::stdc::Snprintf(assetID, sizeof(assetID), "%#I64u;%#I64u", listOfParts[index]._model, listOfParts[index]._material);
    }
    else
    {
        rw::core::stdc::Snprintf(assetID, sizeof(assetID), "ERROR...Unable to return assetID back from index passed in");
    }

    cMsgJuiceReply msg(msgId, kGET_SLOT_PARTID, 0, 0.0f, JuiceString(assetID), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the front end to load the part set with SetModelID/SetMaterialID into partSlot.
// 0x82AAE888
void SkateJuiceMessaging::SetCaCAssetToLoad(int partSlot)
{
    SendFEMessage(kSET_ASSET_TO_LOAD, rw::math::vpu::GetMatrix44Affine_Zero(), "", partSlot);
}

/**
  \brief Puts the part whose model and material IDs Juice set on the player and replies 1, or -1
         when neither ID is set.
  \param msgId     The request's ID.
  \param partSlot  The slot to put the part in.
*/
// 0x82AC0720
void SkateJuiceMessaging::LoadCaCAsset(unsigned int msgId, int partSlot)
{
    int result;

    xcore::xfixed_string<char,64,9,1,0> modelID = JuiceSkateFEManagerSingleton::Get().GetModelID();
    xcore::xfixed_string<char,100,9,1,0> materialID = JuiceSkateFEManagerSingleton::Get().GetMaterialID();

    if (!(modelID == "" && materialID == ""))
    {
        const unsigned __int64 modelAssetID = rw::core::stdc::ConvertAToI64(modelID.c_str());
        const unsigned __int64 materialAssetID = rw::core::stdc::ConvertAToI64(materialID.c_str());

        const Sk8::BE::_CACPartID partID(modelAssetID, materialAssetID);

        // As shipped: a loaded part database installs the part, otherwise it is exchanged into partSlot.
        if (CACPartDBSingleton::Get().IsLoaded())
        {
            Sk8::BE::CACBackEnd::InstallPart(partID, false, Sk8::BE::PLAYER1, NULL);
        }
        else
        {
            Sk8::BE::CACBackEnd::ExchangeInstalledPart(partID, static_cast<Sk8::BE::PARTSLOT>(partSlot), false, Sk8::BE::PLAYER1);
        }

        result = 1;
    }
    else
    {
        result = -1;
    }

    cMsgJuiceReply msg(msgId, kSET_ASSET_TO_LOAD, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the attributes of the part whose model and material IDs Juice set, each followed by ';'.
// 0x82AC0A20
void SkateJuiceMessaging::GetCaCAssetInfo(unsigned int msgId)
{
    char assetInfo[255] = "";

    const Sk8::BE::CACPartDB &partDB = CACPartDBSingleton::Get();

    xcore::xfixed_string<char,64,9,1,0> modelID = JuiceSkateFEManagerSingleton::Get().GetModelID();
    xcore::xfixed_string<char,100,9,1,0> materialID = JuiceSkateFEManagerSingleton::Get().GetMaterialID();

    if (!(modelID == "" && materialID == ""))
    {
        const unsigned __int64 modelAssetID = rw::core::stdc::ConvertAToI64(modelID.c_str());
        const unsigned __int64 materialAssetID = rw::core::stdc::ConvertAToI64(materialID.c_str());

        const Sk8::BE::_CACPartID partID(modelAssetID, materialAssetID);
        const Sk8::BE::CACPart *part = partDB.GetPart(partID);

        xcore::xfixed_string<char,128,9,0,0> lockGroup;
        xcore::xfixed_string<char,128,9,0,0> sourceModel;
        xcore::xfixed_string<char,128,9,0,0> variantModel;
        xcore::xfixed_string<char,128,9,0,0> assetCost;
        xcore::xfixed_string<char,128,9,0,0> innerModel;
        xcore::xfixed_string<char,128,9,0,0> isInnerModel;
        xcore::xfixed_string<char,128,9,0,0> styleGroup;
        xcore::xfixed_string<char,128,9,0,0> manufacture;
        xcore::xfixed_string<char,128,9,0,0> isFemale;
        xcore::xfixed_string<char,128,9,0,0> skinModel;
        xcore::xfixed_string<char,128,9,0,0> colorIndex;
        xcore::xfixed_string<char,128,9,0,0> defaultGroup;

        partDB.GetStringAttrib(lockGroup, Sk8::BE::eCACPartAttribute_LockGroup, part);
        partDB.GetStringAttrib(sourceModel, Sk8::BE::eCACPartAttribute_SourceModel, part);
        partDB.GetStringAttrib(variantModel, Sk8::BE::eCACPartAttribute_VariantModel, part);
        partDB.GetStringAttrib(assetCost, Sk8::BE::eCACPartAttribute_AssetCost, part);
        partDB.GetStringAttrib(innerModel, Sk8::BE::eCACPartAttribute_InnerModel, part);
        partDB.GetStringAttrib(isInnerModel, Sk8::BE::eCACPartAttribute_IsInnerModel, part);
        partDB.GetStringAttrib(styleGroup, Sk8::BE::eCACPartAttribute_StyleGroup, part);
        partDB.GetStringAttrib(manufacture, Sk8::BE::eCACPartAttribute_Manufacturer, part);
        partDB.GetStringAttrib(isFemale, Sk8::BE::eCACPartAttribute_IsFemale, part);
        partDB.GetStringAttrib(skinModel, Sk8::BE::eCACPartAttribute_SkinModel1, part);
        partDB.GetStringAttrib(colorIndex, Sk8::BE::eCACPartAttribute_ColourIndex, part);
        partDB.GetStringAttrib(defaultGroup, Sk8::BE::eCACPartAttribute_DefaultGroup, part);

        // Every attribute but the last ends with a separator.
        lockGroup += ";";
        sourceModel += ";";
        variantModel += ";";
        assetCost += ";";
        innerModel += ";";
        isInnerModel += ";";
        styleGroup += ";";
        manufacture += ";";
        isFemale += ";";
        skinModel += ";";
        colorIndex += ";";

        rw::core::stdc::StringnCat(assetInfo, lockGroup.c_str(), lockGroup.length());
        rw::core::stdc::StringnCat(assetInfo, sourceModel.c_str(), sourceModel.length());
        rw::core::stdc::StringnCat(assetInfo, variantModel.c_str(), variantModel.length());
        rw::core::stdc::StringnCat(assetInfo, assetCost.c_str(), assetCost.length());
        rw::core::stdc::StringnCat(assetInfo, innerModel.c_str(), innerModel.length());
        rw::core::stdc::StringnCat(assetInfo, isInnerModel.c_str(), isInnerModel.length());
        rw::core::stdc::StringnCat(assetInfo, styleGroup.c_str(), styleGroup.length());
        rw::core::stdc::StringnCat(assetInfo, manufacture.c_str(), manufacture.length());
        rw::core::stdc::StringnCat(assetInfo, isFemale.c_str(), isFemale.length());
        rw::core::stdc::StringnCat(assetInfo, skinModel.c_str(), skinModel.length());
        rw::core::stdc::StringnCat(assetInfo, colorIndex.c_str(), colorIndex.length());
        rw::core::stdc::StringnCat(assetInfo, defaultGroup.c_str(), defaultGroup.length());
    }
    else
    {
        rw::core::stdc::Snprintf(assetInfo, sizeof(assetInfo), "ERROR...ModelID and MaterialID not set");
    }

    cMsgJuiceReply msg(msgId, kGET_ASSET_INFO, 0, 0.0f, JuiceString(assetInfo), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the front end for the value of morph zone.
// 0x82AAE8F8
void SkateJuiceMessaging::SetCaCMorphZone(int zone)
{
    SendFEMessage(kGET_MORPH_ZONE, rw::math::vpu::GetMatrix44Affine_Zero(), "", zone);
}

/// Replies with the create-a-character state's morph target value of zone (in the reply's float).
// 0x82AAE968
void SkateJuiceMessaging::GetCaCMorphZoneValue(unsigned int msgId, int zone)
{
    const Sk8::BackEndState_CaC *cacState = static_cast<const Sk8::BackEndState_CaC *>(StateManagerBackEndSingleton::Get().GetBackEndState(Sk8::FE::eSk8HUDState_CaC));
    const float morphValue = cacState->GetMorphTargetValue(static_cast<Sk8::BE::MORPH_ZONES>(zone));

    cMsgJuiceReply msg(msgId, kGET_MORPH_ZONE, 0, morphValue, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Sends the front end the model ID of the part to load or describe.
// 0x82AAEAD8
void SkateJuiceMessaging::SetModelID(char *modelID)
{
    SendFEMessage(kSET_MODEL_ID, rw::math::vpu::GetMatrix44Affine_Zero(), modelID, 0);
}

/// Sends the front end the material ID of the part to load or describe.
// 0x82AAEB48
void SkateJuiceMessaging::SetMaterialID(char *materialID)
{
    SendFEMessage(kSET_MATERIAL_ID, rw::math::vpu::GetMatrix44Affine_Zero(), materialID, 0);
}

/// Replies with the slot of the part whose model and material IDs Juice set, or -1 when neither ID is set.
// 0x82AC12D8
void SkateJuiceMessaging::GetSlotFromAssetID(unsigned int msgId)
{
    int slot;

    xcore::xfixed_string<char,64,9,1,0> modelID = JuiceSkateFEManagerSingleton::Get().GetModelID();
    xcore::xfixed_string<char,100,9,1,0> materialID = JuiceSkateFEManagerSingleton::Get().GetMaterialID();

    if (!(modelID == "" && materialID == ""))
    {
        const unsigned __int64 modelAssetID = rw::core::stdc::ConvertAToI64(modelID.c_str());
        const unsigned __int64 materialAssetID = rw::core::stdc::ConvertAToI64(materialID.c_str());

        const Sk8::BE::CACPartDB &partDB = CACPartDBSingleton::Get();

        const Sk8::BE::_CACPartID partID(modelAssetID, materialAssetID);
        Sk8::BE::CACPart cacpart;

        partDB.GetPart(cacpart, partID);
        slot = cacpart.GetSlot();
    }
    else
    {
        slot = -1;
    }

    cMsgJuiceReply msg(msgId, kGET_SLOT_FROM_PARTID, slot, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the asset ID ("model;material") of the part selected on the create-a-character ring.
// 0x82AAEBB8
void SkateJuiceMessaging::GetSelectedPartID(unsigned int msgId)
{
    char assetID[255] = "";

    Sk8::FE::CaCManager &cacManager = CaCManagerSingleton::Instance();
    if (cacManager.IsActive())
    {
        const Sk8::BE::_CACPartID partID = cacManager.GetCurrentRingItem();
        if (partID != Sk8::BE::kInvalidPartID)
        {
            rw::core::stdc::Snprintf(assetID, sizeof(assetID), "%#I64u;%#I64u", partID._model, partID._material);
        }
        else
        {
            rw::core::stdc::Snprintf(assetID, sizeof(assetID), "ERROR...Unable to get selected partID");
        }
    }
    else
    {
        rw::core::stdc::Snprintf(assetID, sizeof(assetID), "ERROR...CACManager is not active");
    }

    cMsgJuiceReply msg(msgId, kGET_SELECTED_PARTID, 0, 0.0f, JuiceString(assetID), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the create-a-character category (menu) of the pending state, or -1 outside create-a-character.
// 0x82AAEDB0
void SkateJuiceMessaging::GetSelectedCACMenu(unsigned int msgId)
{
    int category;

    Sk8::FE::CaCManager &cacManager = CaCManagerSingleton::Instance();
    if (cacManager.IsActive())
    {
        category = cacManager.GetPendingCategory();
    }
    else
    {
        category = -1;
    }

    cMsgJuiceReply msg(msgId, kGET_SELECTED_CACMENU, category, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the pending create-a-character state (sub menu), or -1 outside create-a-character.
// 0x82AAEF08
void SkateJuiceMessaging::GetSelectedCACSubMenu(unsigned int msgId)
{
    int state;

    Sk8::FE::CaCManager &cacManager = CaCManagerSingleton::Instance();
    if (cacManager.IsActive())
    {
        state = cacManager.GetPendingState();
    }
    else
    {
        state = -1;
    }

    cMsgJuiceReply msg(msgId, kGET_SELECTED_CACSUBMENU, state, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the localized name of the brand selected in create-a-character.
// 0x82AAF040
void SkateJuiceMessaging::GetSelectedBrand(unsigned int msgId)
{
    char localizedString[128];

    const Sk8::BackEndState_CaC *cacState = static_cast<const Sk8::BackEndState_CaC *>(StateManagerBackEndSingleton::Get().GetBackEndState(Sk8::FE::eSk8HUDState_CaC));
    EA::Localizer::LocalizerManager::FormatString(localizedString, "{0:h}", cacState->GetCurrentBrandNameHALIDSelected());

    cMsgJuiceReply msg(msgId, kGET_SELECTED_BRAND, 0, 0.0f, JuiceString(localizedString), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the front end to set the profile's cash.
// 0x82AAF1A8
void SkateJuiceMessaging::SetProfileCash(int cashAmount)
{
    SendFEMessage(kSET_PROFILE_CASH, rw::math::vpu::GetMatrix44Affine_Zero(), "", cashAmount);
}

/// Enables the memory card (and with it the save pop-ups); replies 1, or -1 without a memory card manager.
// 0x82AAF218
void SkateJuiceMessaging::EnableHUDPopUp(unsigned int msgId)
{
    int result = -1;
    if (EA::Memcard::MemcardManager::Get() != NULL)
    {
        EA::Memcard::MemcardManager::SetMemcardEnabled(true);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kENABLE_HUD_POPUP, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Disables the memory card (and with it the save pop-ups); replies 1, or -1 without a memory card manager.
// 0x82AAF358
void SkateJuiceMessaging::DisableHUDPopUp(unsigned int msgId)
{
    int result = -1;
    if (EA::Memcard::MemcardManager::Get() != NULL)
    {
        EA::Memcard::MemcardManager::SetMemcardEnabled(false);
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kDISABLE_HUD_POPUP, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the front end to switch to language languageID.
// 0x82AAF498
void SkateJuiceMessaging::SetLanguageID(int languageID)
{
    SendFEMessage(kSET_LANGUAGE_ID, rw::math::vpu::GetMatrix44Affine_Zero(), "", languageID);
}

/// Replies with the name of the current language.
// 0x82AAF508
void SkateJuiceMessaging::GetLanguage(unsigned int msgId)
{
    cMsgJuiceReply msg(msgId, kGET_LANGUAGE_ID, 0, 0.0f, JuiceString(Sk8::FE::LanguageManager::GetCurrentLanguageName()), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Unlocks everything in the front end for Juice; replies 1.
// 0x82AAF638
void SkateJuiceMessaging::EnableUnlockAll(unsigned int msgId)
{
    JuiceSkateFEManagerSingleton::Get().EnableUnlockAll(true);

    cMsgJuiceReply msg(msgId, kSET_UNLOCK_ALL, 1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the front end to open pop-up index.
// 0x82AAF790
void SkateJuiceMessaging::GetPopupIndex(int index)
{
    SendFEMessage(kOPEN_POPUP, rw::math::vpu::GetMatrix44Affine_Zero(), "", index);
}

/// Opens pop-up index; replies 1, or 0 without a front end.
// 0x82AAF800
void SkateJuiceMessaging::OpenPopup(unsigned int msgId, int index)
{
    int result = 0;
    if (FrontEndManagerSingleton::IsValid())
    {
        FrontEndManagerSingleton::Get().OpenPopup(static_cast<Sk8::FE::eSk8FEPopup>(index));
        result = 1;
    }

    cMsgJuiceReply msg(msgId, kOPEN_POPUP, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the skater chosen in the free skate options.
// 0x82AAF938
void SkateJuiceMessaging::SetFreeSkateSkaterName(unsigned int msgId)
{
    char skaterName[255] = "";

    Sk8::BackEndState_FreeSkateOption *freeSkateState = static_cast<Sk8::BackEndState_FreeSkateOption *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_FreeSkateOption));
    if (freeSkateState != NULL)
    {
        // As shipped, the name is the format string.
        rw::core::stdc::Snprintf(skaterName, sizeof(skaterName), freeSkateState->GetCharacterName());
    }
    else
    {
        rw::core::stdc::Snprintf(skaterName, sizeof(skaterName), "ERROR...The BackEndStateManager is not valid!");
    }

    cMsgJuiceReply msg(msgId, kGET_FS_SKATERNAME, 0, 0.0f, JuiceString(skaterName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the location chosen in the free skate options.
// 0x82AAFAC0
void SkateJuiceMessaging::SetFreeSkateLocationName(unsigned int msgId)
{
    char locationName[255] = "";

    Sk8::BackEndState_FreeSkateOption *freeSkateState = static_cast<Sk8::BackEndState_FreeSkateOption *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_FreeSkateOption));
    if (freeSkateState != NULL)
    {
        // As shipped, the name is the format string.
        rw::core::stdc::Snprintf(locationName, sizeof(locationName), freeSkateState->GetLocationName());
    }
    else
    {
        rw::core::stdc::Snprintf(locationName, sizeof(locationName), "ERROR...The BackEndStateManager is not valid!");
    }

    cMsgJuiceReply msg(msgId, kGET_FS_LOCATIONNAME, 0, 0.0f, JuiceString(locationName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the free skate pedestrian setting (in the reply's float), or -1 without the free skate options.
// 0x82AAFC48
void SkateJuiceMessaging::SetFreeSkatePedestrianSetting(unsigned int msgId)
{
    float pedestrianSetting = -1.0f;

    Sk8::BackEndState_FreeSkateOption *freeSkateState = static_cast<Sk8::BackEndState_FreeSkateOption *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_FreeSkateOption));
    if (freeSkateState != NULL)
    {
        pedestrianSetting = freeSkateState->GetPedestrianSetting();
    }

    cMsgJuiceReply msg(msgId, kGET_FS_PEDSETTING, 0, pedestrianSetting, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the free skate traffic setting (in the reply's float), or -1 without the free skate options.
// 0x82AAFDA8
void SkateJuiceMessaging::SetFreeSkateTrafficSetting(unsigned int msgId)
{
    float trafficSetting = -1.0f;

    Sk8::BackEndState_FreeSkateOption *freeSkateState = static_cast<Sk8::BackEndState_FreeSkateOption *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_FreeSkateOption));
    if (freeSkateState != NULL)
    {
        trafficSetting = freeSkateState->GetTrafficSetting();
    }

    cMsgJuiceReply msg(msgId, kGET_FS_TRAFFICSETTING, 0, trafficSetting, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies 1 when free skate security is on, 0 when off, -1 without the free skate options.
// 0x82AAFF08
void SkateJuiceMessaging::SetFreeSkateSecuritySetting(unsigned int msgId)
{
    int securitySetting = -1;

    Sk8::BackEndState_FreeSkateOption *freeSkateState = static_cast<Sk8::BackEndState_FreeSkateOption *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_FreeSkateOption));
    if (freeSkateState != NULL)
    {
        securitySetting = freeSkateState->GetSecuritySetting() != false;
    }

    cMsgJuiceReply msg(msgId, kGET_FS_SECURITYSETTING, securitySetting, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Unlocks the free skate security option; replies 1, or 0 without the free skate options.
// 0x82AB0050
void SkateJuiceMessaging::UnlockFreeSkateSecuritySetting(unsigned int msgId)
{
    int result;

    Sk8::BackEndState_FreeSkateOption *freeSkateState = static_cast<Sk8::BackEndState_FreeSkateOption *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_FreeSkateOption));
    if (freeSkateState != NULL)
    {
        freeSkateState->JuiceUnlockSecuritySetting();
        result = 1;
    }
    else
    {
        result = 0;
    }

    cMsgJuiceReply msg(msgId, kGET_FS_UNLOCKSECURITYSETTING, result, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the number of party play players, or 0 without the party play state.
// 0x82AB0190
void SkateJuiceMessaging::SetPartyPlayPlayerCount(unsigned int msgId)
{
    int playerCount;

    Sk8::BackEndState_PartyPlay *partyPlayState = static_cast<Sk8::BackEndState_PartyPlay *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_PartyPlay));
    if (partyPlayState != NULL)
    {
        playerCount = partyPlayState->GetPlayerCount();
    }
    else
    {
        playerCount = 0;
    }

    cMsgJuiceReply msg(msgId, kGET_PP_NUMSKATER, playerCount, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the current party play skater.
// 0x82AB02C8
void SkateJuiceMessaging::SetPartyPlaySkaterName(unsigned int msgId)
{
    char skaterName[255] = "";

    const Sk8::BackEndState_PartyPlay *partyPlayState = static_cast<const Sk8::BackEndState_PartyPlay *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_PartyPlay));
    if (partyPlayState != NULL)
    {
        // As shipped, the name is the format string.
        rw::core::stdc::Snprintf(skaterName, sizeof(skaterName), partyPlayState->GetSkaterName());
    }
    else
    {
        rw::core::stdc::Snprintf(skaterName, sizeof(skaterName), "ERROR...The BackEndStateManager is not valid!");
    }

    cMsgJuiceReply msg(msgId, kGET_PP_SKATERNAME, 0, 0.0f, JuiceString(skaterName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name ID of the party play game.
// 0x82AB0450
void SkateJuiceMessaging::SetPartyPlayGameName(unsigned int msgId)
{
    char gameName[255] = "";

    const Sk8::BackEndState_PartyPlay *partyPlayState = static_cast<const Sk8::BackEndState_PartyPlay *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_PartyPlay));
    if (partyPlayState != NULL)
    {
        // As shipped, the name is the format string.
        rw::core::stdc::Snprintf(gameName, sizeof(gameName), partyPlayState->GetGameName());
    }
    else
    {
        rw::core::stdc::Snprintf(gameName, sizeof(gameName), "ERROR...The BackEndStateManager is not valid!");
    }

    cMsgJuiceReply msg(msgId, kGET_PP_GAMENAME, 0, 0.0f, JuiceString(gameName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Replies with the name of the party play location.
// 0x82AB05E0
void SkateJuiceMessaging::SetPartyPlayLocationName(unsigned int msgId)
{
    char locationName[255] = "";

    Sk8::BackEndState_PartyPlay *partyPlayState = static_cast<Sk8::BackEndState_PartyPlay *>(StateManagerBackEndSingleton::Instance().GetBackEndState(Sk8::FE::eSk8HUDState_PartyPlay));
    if (partyPlayState != NULL)
    {
        // As shipped, the name is the format string.
        rw::core::stdc::Snprintf(locationName, sizeof(locationName), partyPlayState->GetLocationName());
    }
    else
    {
        rw::core::stdc::Snprintf(locationName, sizeof(locationName), "ERROR...The BackEndStateManager is not valid!");
    }

    cMsgJuiceReply msg(msgId, kGET_PP_LOCATIONNAME, 0, 0.0f, JuiceString(locationName), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Turns on the create-a-character asset info display; replies 1.
// 0x82AB0768
void SkateJuiceMessaging::EnableCaCAssetInfo(unsigned int msgId)
{
    JuiceSkateFEManagerSingleton::Get().EnableCaCAssetInfo(true);

    cMsgJuiceReply msg(msgId, kENABLE_CACASSETINFO, 1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// True when the simulation has skaters and a local one.
// 0x82AA4628
bool SkateJuiceMessaging::IsActorValid()
{
    const Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
    if (skaterManager.GetCount() > 0 && skaterManager.GetLocalIndex() > -1)
    {
        return true;
    }

    return false;
}

/// Asks the presentation to turn the Juice debug drawing on or off.
// 0x82AB08C0
void SkateJuiceMessaging::SetEnableDebugDrawing(eJuiceMessageType messageType, int enable)
{
    SendPresMessage(messageType, rw::math::vpu::GetMatrix44Affine_Zero(), "", enable);
}

/// Asks the presentation to draw a debug line from headPos (the matrix's x axis) to tailPos (its y axis) in colour fill.
// 0x82AB0930
void SkateJuiceMessaging::AddDebugLine(eJuiceMessageType messageType, rw::math::vpu::Vector3 headPos, rw::math::vpu::Vector3 tailPos, int fill)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = headPos;
    tempMatrix.yAxis = tailPos;

    SendPresMessage(messageType, tempMatrix, "", fill);
}

/// Asks the presentation to remove the debug lines.
// 0x82AB09B0
void SkateJuiceMessaging::ClearDebugLines(eJuiceMessageType messageType)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();

    SendPresMessage(messageType, tempMatrix, "", 0);
}

/// Asks the presentation to draw text at screen position (x, y) (the matrix's x axis) in colour fill.
// 0x82AB0A20
void SkateJuiceMessaging::AddDebugText(eJuiceMessageType messageType, int x, int y, char *text, int fill)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = rw::math::vpu::Vector3(static_cast<float>(x), static_cast<float>(y), 0.0f);

    SendPresMessage(messageType, tempMatrix, text, fill);
}

/// Asks the presentation to remove the debug texts.
// 0x82AB0AF0
void SkateJuiceMessaging::ClearDebugTexts(eJuiceMessageType messageType)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();

    SendPresMessage(messageType, tempMatrix, "", 0);
}

/**
  \brief Marks the start of every grind rail within radius of the local skater with a 5 m debug line
         (sent through the singleton's AddDebugLine). Sends no reply.
  \param msgId   The request's ID (unused).
  \param radius  Half the size of the box searched around the skater.
*/
// 0x82AB0B60
void SkateJuiceMessaging::ShowSomeRails(unsigned int msgId, float radius)
{
    if (IsActorValid())
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const Sk8::Actor *localSkater = skaterManager.GetActor(skaterManager.GetLocalIndex());
        if (localSkater != NULL)
        {
            const rw::math::vpu::Vector3 pos = localSkater->GetPosition();

            const rw::math::vpu::Vector3 boxMin = pos - radius;
            const rw::math::vpu::Vector3 boxMax = pos + radius;

            Sk8::Physics::GrindDataQueryResult res;
            Sk8::Physics::GrindData::BoxTest(boxMin, boxMax, &res);

            for (int i = 0; i < res.mNumResults; ++i)
            {
                const rw::math::vpu::Vector3 &startPoint = res.mPrimitives[i].mStartPoint;
                SkateJuiceMessagingSingleton::Get().AddDebugLine(kADD_DEBUG_LINE, startPoint, startPoint + 5.0f, 0);
            }
        }
    }
}

/// Asks the simulation for the number of grind rails within radius (the matrix's x axis x) of the local skater; -1 when no reply came.
// 0x82AB0EB8
int SkateJuiceMessaging::ReturnNumRailsLocal(eJuiceMessageType messageType, float radius)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = rw::math::vpu::Vector3(radius, 0.0f, 0.0f);

    SendSimMessage(messageType, tempMatrix, "", 0);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Replies with the number of grind rails within radius of the local skater (stored for GetRailFromIndex).
// 0x82AB8940
void SkateJuiceMessaging::GetNumRailsLocal(unsigned int msgId, float radius)
{
    if (!IsActorValid())
    {
        cMsgJuiceReply msg(msgId, kGET_NUM_RAILS_LOCAL, 0, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const Sk8::Actor *localSkater = skaterManager.GetActor(skaterManager.GetLocalIndex());
        if (localSkater != NULL)
        {
            const rw::math::vpu::Vector3 pos = localSkater->GetPosition();
            GetNumRailsHelper(msgId, pos, radius, kGET_NUM_RAILS_LOCAL);
        }
    }
}

/// Asks the simulation for the number of grind rails within radius (the matrix's x axis x) of coord (its y axis); -1 when no reply came.
// 0x82AB0FA0
int SkateJuiceMessaging::ReturnNumRails(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float radius)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = rw::math::vpu::Vector3(radius, 0.0f, 0.0f);
    tempMatrix.yAxis = coord;

    SendSimMessage(messageType, tempMatrix, "", 0);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Replies with the number of grind rails within radius of coord (stored for GetRailFromIndex).
// 0x82AB8B60
void SkateJuiceMessaging::GetNumRails(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius)
{
    GetNumRailsHelper(msgId, coord, radius, kGET_NUM_RAILS);
}

/**
  \brief Finds the grind rails in the box of half size radius around coord, stores them in the Juice
         simulation manager's rail list (GetRailFromIndex) and replies with their number. Without a
         local skater the reply is 0; with an invalid one there is no reply.
  \param msgId        The request's ID.
  \param coord        The centre of the search box.
  \param radius       Half the size of the search box.
  \param messageType  The request (kGET_NUM_RAILS or kGET_NUM_RAILS_LOCAL).
*/
// 0x82AB1088
void SkateJuiceMessaging::GetNumRailsHelper(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius, eJuiceMessageType messageType)
{
    if (!IsActorValid())
    {
        cMsgJuiceReply msg(msgId, messageType, 0, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        int railCount = 0;

        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        if (skaterManager.GetActor(skaterManager.GetLocalIndex()) != NULL)
        {
            const rw::math::vpu::Vector3 boxMin = coord - radius;
            const rw::math::vpu::Vector3 boxMax = coord + radius;

            Sk8::Physics::GrindDataQueryResult res;
            Sk8::Physics::GrindData::BoxTest(boxMin, boxMax, &res);

            JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceRails()->Clear();
            for (int i = 0; i < res.mNumResults; ++i)
            {
                JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceRails()->Add(res.mPrimitives[i].mStartPoint, res.mPrimitives[i].mEndPoint);
            }

            railCount = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceRails()->Count();
        }

        cMsgJuiceReply msg(msgId, messageType, railCount, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
}

/// Asks the simulation for rail index of the last rail search ("x;y;z;x;y;z" of its head and tail).
// 0x82AB1588
const char *SkateJuiceMessaging::ReturnRailFromIndex(eJuiceMessageType messageType, int index)
{
    SendSimMessage(messageType, rw::math::vpu::GetMatrix44Affine_Zero(), "", index);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnString;
    }

    return "ERROR_RECEIVING_MESSAGE - ReturnRailFromIndex";
}

/// Replies with the head and tail positions of stored rail index ("x;y;z;x;y;z"), or "" for an index out of range.
// 0x82AB1648
void SkateJuiceMessaging::GetRailFromIndex(unsigned int msgId, int index)
{
    char locInfo[255] = "";

    const int railCount = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceRails()->Count();
    if (railCount > 0 && index >= 0 && index < railCount)
    {
        const Juice::Scripting::JuiceRails::JuiceRail *rail = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceRails()->Get(index);
        if (rail != NULL)
        {
            rw::core::stdc::Snprintf(locInfo, sizeof(locInfo), "%0.3f;%0.3f;%0.3f;%0.1f;%0.1f;%0.1f",
                static_cast<float>(rail->mHeadPos.GetX()), static_cast<float>(rail->mHeadPos.GetY()), static_cast<float>(rail->mHeadPos.GetZ()),
                static_cast<float>(rail->mTailPos.GetX()), static_cast<float>(rail->mTailPos.GetY()), static_cast<float>(rail->mTailPos.GetZ()));
        }
    }

    cMsgJuiceReply msg(msgId, kGET_RAIL_FROM_INDEX, 0, 0.0f, JuiceString(locInfo), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation for the surface hit by the line from the local skater to coord (the matrix's x axis).
// 0x82AB18C0
const char *SkateJuiceMessaging::ReturnSurfaceNormalLocal(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = coord;

    SendSimMessage(messageType, tempMatrix, "", 0);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnString;
    }

    return "ERROR_RECEIVING_MESSAGE - ReturnSurfaceNormal";
}

/// Replies with the surface hit by the line from the local skater to coord (SurfaceDetectionHelper).
// 0x82AB8BA8
void SkateJuiceMessaging::GetSurfaceNormalLocal(unsigned int msgId, rw::math::vpu::Vector3 coord)
{
    if (!IsActorValid())
    {
        cMsgJuiceReply msg(msgId, kGET_SURFACE_NORMAL_LOCAL, 0, 0.0f, JuiceString("ERROR! GetSurfaceNormal - no actor"), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const Sk8::Actor *localSkater = skaterManager.GetActor(skaterManager.GetLocalIndex());
        if (localSkater != NULL)
        {
            SurfaceDetectionHelper(msgId, localSkater->GetPosition(), coord, kGET_SURFACE_NORMAL_LOCAL, true);
        }
    }
}

/// Asks the simulation for the surface hit by the line from pos (the matrix's x axis) to coord (its y axis).
// 0x82AB1960
const char *SkateJuiceMessaging::ReturnSurfaceNormal(eJuiceMessageType messageType, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = pos;
    tempMatrix.yAxis = coord;

    SendSimMessage(messageType, tempMatrix, "", 0);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnString;
    }

    return "ERROR_RECEIVING_MESSAGE - ReturnSurfaceNormal";
}

/// Replies with the surface hit by the line from pos to coord (SurfaceDetectionHelper).
// 0x82AB8DB8
void SkateJuiceMessaging::GetSurfaceNormal(unsigned int msgId, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord)
{
    SurfaceDetectionHelper(msgId, pos, coord, kGET_SURFACE_NORMAL, true);
}

/**
  \brief Tests the line from pos to coord against the physics world and replies 1 when it hits
         something (with the hit's position and normal, "x;y;z;x;y;z", when returnLocation is set),
         otherwise 0.
  \param msgId           The request's ID.
  \param pos             The start of the line.
  \param coord           The end of the line.
  \param messageType     The request.
  \param returnLocation  Whether the reply carries the hit's position and normal.
*/
// 0x82AB1A10
void SkateJuiceMessaging::SurfaceDetectionHelper(unsigned int msgId, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord, eJuiceMessageType messageType, bool returnLocation)
{
    if (!IsActorValid())
    {
        cMsgJuiceReply msg(msgId, messageType, 0, 0.0f, JuiceString("ERROR! GetSurfaceNormal - no actor"), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        int surfaceHit = 0;
        char locInfo[255] = "";

        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        if (skaterManager.GetActor(skaterManager.GetLocalIndex()) != NULL)
        {
            const rw::collision::VolumeLineSegIntersectResult *intersection = Sk8::TheSimulation::Get().GetPhysicsWorld().LineCollisionTest(pos, coord, 0.0f);
            if (intersection != NULL)
            {
                surfaceHit = 1;
                if (returnLocation)
                {
                    rw::core::stdc::Snprintf(locInfo, sizeof(locInfo), "%0.3f;%0.3f;%0.3f;%0.1f;%0.1f;%0.1f",
                        static_cast<float>(intersection->position.GetX()), static_cast<float>(intersection->position.GetY()), static_cast<float>(intersection->position.GetZ()),
                        static_cast<float>(intersection->normal.GetX()), static_cast<float>(intersection->normal.GetY()), static_cast<float>(intersection->normal.GetZ()));
                }
            }
        }

        cMsgJuiceReply msg(msgId, messageType, surfaceHit, 0.0f, JuiceString(locInfo), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
}

/// Asks the simulation whether the line from pos (the matrix's x axis) to coord (its y axis) hits a surface; -1 when no reply came.
// 0x82AB1DF8
const int SkateJuiceMessaging::ReturnSurfaceDetection(eJuiceMessageType messageType, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = pos;
    tempMatrix.yAxis = coord;

    SendSimMessage(messageType, tempMatrix, "", 0);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Replies 1 when the line from pos to coord hits a surface (SurfaceDetectionHelper, no location).
// 0x82AB1EA8
void SkateJuiceMessaging::GetSurfaceDetection(unsigned int msgId, rw::math::vpu::Vector3 pos, rw::math::vpu::Vector3 coord)
{
    SurfaceDetectionHelper(msgId, pos, coord, kGET_SURFACE_DETECTION, false);
}

/// Asks the simulation whether the line from height above the local skater to coord (the matrix's x axis; height in its y axis x) hits a surface; -1 when no reply came.
// 0x82AB1F08
const int SkateJuiceMessaging::ReturnSurfaceDetectionLocal(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float height)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = coord;
    tempMatrix.yAxis = rw::math::vpu::Vector3(height, 0.0f, 0.0f);

    SendSimMessage(messageType, tempMatrix, "", 0);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnInteger;
    }

    return -1;
}

/// Replies 1 when the line from height above the local skater to coord hits a surface (SurfaceDetectionHelper, no location).
// 0x82AB1FF0
void SkateJuiceMessaging::GetSurfaceDetectionLocal(unsigned int msgId, rw::math::vpu::Vector3 coord, float height)
{
    if (!IsActorValid())
    {
        cMsgJuiceReply msg(msgId, kGET_SURFACE_DETECTION_LOCAL, 0, 0.0f, JuiceString("ERROR! GetSurfaceDetection - no actor"), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
    }
    else
    {
        Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
        const Sk8::Actor *localSkater = skaterManager.GetActor(skaterManager.GetLocalIndex());
        if (localSkater != NULL)
        {
            rw::math::vpu::Vector3 pos = localSkater->GetPosition();
            pos.SetY(static_cast<float>(pos.GetY()) + height);

            SurfaceDetectionHelper(msgId, pos, coord, kGET_SURFACE_DETECTION_LOCAL, false);
        }
    }
}

/// Asks the simulation for the number of entities of entityType within radius (the matrix's y axis x) of coord (its x axis); -1 when no reply came.
// 0x82AB2258
const int SkateJuiceMessaging::ReturnNumEntities(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float radius, int entityType)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = coord;
    tempMatrix.yAxis = rw::math::vpu::Vector3(radius, 0.0f, 0.0f);

    SendSimMessage(messageType, tempMatrix, "", entityType);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnInteger;
    }

    return -1;
}

/**
  \brief Finds the living world entities of entityType (Juice::Scripting::eJuiceEntityType) within
         radius of coord on the ground plane, stores them in the Juice simulation manager's entity
         list (GetEntityFromIndex) and replies with their number. No reply with an invalid local skater.
  \param msgId       The request's ID.
  \param coord       The centre of the search.
  \param radius      The search radius.
  \param entityType  Pedestrians, vehicles or props.
*/
// 0x82AB2348
void SkateJuiceMessaging::GetNumEntities(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius, int entityType)
{
    enum { kMaxEntities = 30 };

    if (!IsActorValid())
    {
        // As shipped, this reply is the surface detection one.
        cMsgJuiceReply msg(msgId, kGET_SURFACE_DETECTION_LOCAL, 0, 0.0f, JuiceString("ERROR! GetSurfaceDetection - no actor"), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
        return;
    }

    Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
    if (skaterManager.GetActor(skaterManager.GetLocalIndex()) == NULL)
    {
        return;
    }

    Sk8::LivingWorld::Manager &livingWorldManager = Sk8::TheSimulation::Get().GetLivingWorldManager();

    int entityCount = 0;
    unsigned int numEntitiesAround = 0;
    Sk8::ILivingEntity *entityList[kMaxEntities];
    float entityDistanceList[kMaxEntities];

    const rw::math::vpu::Vector3 pos = coord;
    const rw::math::vpu::Vector2 currPos2D(pos.GetX(), pos.GetZ());

    bool searched = true;
    switch (entityType)
    {
    case Juice::Scripting::eJuiceEntityType_Pedestrian:
        livingWorldManager.GetPedestriansWithinRange(currPos2D, radius, kMaxEntities, entityList, entityDistanceList, numEntitiesAround);
        break;
    case Juice::Scripting::eJuiceEntityType_Vehicle:
        livingWorldManager.GetVehiclesWithinRange(currPos2D, radius, kMaxEntities, entityList, entityDistanceList, numEntitiesAround);
        break;
    case Juice::Scripting::eJuiceEntityType_Prop:
        livingWorldManager.GetPropsWithinRange(currPos2D, radius, kMaxEntities, entityList, entityDistanceList, numEntitiesAround);
        break;
    default:
        searched = false;
        break;
    }

    if (searched && numEntitiesAround != 0 && entityList[0] != NULL)
    {
        JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceEntities()->Clear();
        for (unsigned int i = 0; i < numEntitiesAround; ++i)
        {
            const Sk8::ILivingEntity *entity = entityList[i];
            if (entity != NULL)
            {
                const rw::math::vpu::Vector3 entityPos = entity->GetPosition();
                const int id = entity->GetID().ID;
                const int type = static_cast<int>(entity->GetType());
                JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceEntities()->Add(entityPos, entity->GetTargetHeading(), id, type);
            }
        }

        entityCount = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceEntities()->Count();
    }

    // As shipped, the reply always carries this error text.
    cMsgJuiceReply msg(msgId, kGET_NUM_ENTITIES, entityCount, 0.0f, JuiceString("ERROR! GetNumEntities - no actor"), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation for entity index of the last entity search ("x;y;z" of its position).
// 0x82AB2830
const char *SkateJuiceMessaging::ReturnEntityFromIndex(eJuiceMessageType messageType, int index)
{
    SendSimMessage(messageType, rw::math::vpu::GetMatrix44Affine_Zero(), "", index);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnString;
    }

    return "ERROR_RECEIVING_MESSAGE - ReturnEntityFromIndex";
}

/// Replies with the position of stored entity index ("x;y;z"), or "" for an index out of range.
// 0x82AB28F0
void SkateJuiceMessaging::GetEntityFromIndex(unsigned int msgId, int index)
{
    char locInfo[255] = "";

    const int entityCount = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceEntities()->Count();
    // As shipped, the index is compared with a float zero.
    if (entityCount > 0 && index >= 0.0f && index < entityCount)
    {
        const Juice::Scripting::JuiceEntities::JuiceEntity *entity = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceEntities()->Get(index);
        if (entity != NULL)
        {
            rw::core::stdc::Snprintf(locInfo, sizeof(locInfo), "%0.1f;%0.1f;%0.1f",
                static_cast<float>(entity->mPos.GetX()), static_cast<float>(entity->mPos.GetY()), static_cast<float>(entity->mPos.GetZ()));
        }
    }

    cMsgJuiceReply msg(msgId, kGET_ENTITY_FROM_INDEX, 0, 0.0f, JuiceString(locInfo), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation for the number of holes around coord (the matrix's x axis; radius, increment and length in its y axis); -1 when no reply came.
// 0x82AB2B48
const int SkateJuiceMessaging::ReturnNumHoles(eJuiceMessageType messageType, rw::math::vpu::Vector3 coord, float radius, float increment, float length)
{
    rw::math::vpu::Matrix44Affine tempMatrix;
    tempMatrix.SetIdentity();
    tempMatrix.xAxis = coord;
    tempMatrix.yAxis = rw::math::vpu::Vector3(radius, increment, length);

    SendSimMessage(messageType, tempMatrix, "", 0);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnInteger;
    }

    return -1;
}

/**
  \brief Counts the holes in the geometry on a grid around coord and replies with the count (-1 without
         a valid local skater). Each grid point (steps of increment from -radius to radius in x and z)
         is a hole when the vertical line through it (length above and below coord) hits nothing, or
         when one of the four slanted lines from just above the ground there (length out along +x, -x,
         +z or -z, length down) hits nothing. The first hole is stored for GetGeometryHoleFromIndex.
  \param msgId      The request's ID.
  \param coord      The centre of the grid.
  \param radius     Half the size of the grid.
  \param increment  The grid step, also the height of the slanted lines' start above the ground.
  \param length     The half length of the vertical line and the reach of the slanted ones.
*/
// 0x82AB2C50
void SkateJuiceMessaging::GetNumHoles(unsigned int msgId, rw::math::vpu::Vector3 coord, float radius, float increment, float length)
{
    if (!IsActorValid())
    {
        cMsgJuiceReply msg(msgId, kGET_NUM_HOLES, -1, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
        SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
        return;
    }

    int holeCount = 0;
    bool holeStored = false;

    Sk8::SkaterManager &skaterManager = Sk8::TheSimulation::Get().GetSkaterManager();
    if (skaterManager.GetActor(skaterManager.GetLocalIndex()) != NULL)
    {
        JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceGeometryHoles()->Clear();

        for (float offsetX = -radius; offsetX <= radius; offsetX += increment)
        {
            for (float offsetZ = -radius; offsetZ <= radius; offsetZ += increment)
            {
                const float posX = coord.GetX() + offsetX;
                const float posZ = coord.GetZ() + offsetZ;
                float posY = coord.GetY();

                const rw::math::vpu::Vector3 lineTop(posX, posY + length, posZ);
                const rw::math::vpu::Vector3 lineBottom(posX, posY - length, posZ);

                bool isHole;
                const rw::collision::VolumeLineSegIntersectResult *ground = Sk8::TheSimulation::Get().GetPhysicsWorld().LineCollisionTest(lineTop, lineBottom, 0.0f);
                if (ground == NULL)
                {
                    isHole = true;
                }
                else
                {
                    const rw::math::vpu::Vector3 position = ground->position;
                    posY = position.GetY();

                    // Slanted lines from just above the ground, out and down in each direction.
                    const rw::math::vpu::Vector3 angleLineTop(posX, posY + increment, posZ);
                    const float angleBottomY = static_cast<float>(angleLineTop.GetY()) - length;

                    const rw::math::vpu::Vector3 angleLineBottom1(posX + length, angleBottomY, posZ);
                    isHole = Sk8::TheSimulation::Get().GetPhysicsWorld().LineCollisionTest(angleLineTop, angleLineBottom1, 0.0f) == NULL;
                    if (!isHole)
                    {
                        const rw::math::vpu::Vector3 angleLineBottom2(posX - length, angleBottomY, posZ);
                        isHole = Sk8::TheSimulation::Get().GetPhysicsWorld().LineCollisionTest(angleLineTop, angleLineBottom2, 0.0f) == NULL;
                    }
                    if (!isHole)
                    {
                        const rw::math::vpu::Vector3 angleLineBottom3(posX, angleBottomY, posZ + length);
                        isHole = Sk8::TheSimulation::Get().GetPhysicsWorld().LineCollisionTest(angleLineTop, angleLineBottom3, 0.0f) == NULL;
                    }
                    if (!isHole)
                    {
                        const rw::math::vpu::Vector3 angleLineBottom4(posX, angleBottomY, posZ - length);
                        isHole = Sk8::TheSimulation::Get().GetPhysicsWorld().LineCollisionTest(angleLineTop, angleLineBottom4, 0.0f) == NULL;
                    }
                }

                if (isHole)
                {
                    if (!holeStored)
                    {
                        JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceGeometryHoles()->Add(rw::math::vpu::Vector3(posX, posY, posZ));
                        holeStored = true;
                    }
                    ++holeCount;
                }
            }
        }
    }

    cMsgJuiceReply msg(msgId, kGET_NUM_HOLES, holeCount, 0.0f, JuiceString(""), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

/// Asks the simulation for the stored geometry hole index ("x;y;z").
// 0x82AB3658
const char *SkateJuiceMessaging::ReturnGeometryHoleFromIndex(eJuiceMessageType messageType, int index)
{
    SendSimMessage(messageType, rw::math::vpu::GetMatrix44Affine_Zero(), "", index);

    if (IsReturnMessageSet(messageType))
    {
        return mReturnString;
    }

    return "ERROR_RECEIVING_MESSAGE - ReturnGeometryHoleFromIndex";
}

/// Replies with the position of stored geometry hole index ("x;y;z"), or "" for an index out of range.
// 0x82AB3718
void SkateJuiceMessaging::GetGeometryHoleFromIndex(unsigned int msgId, int index)
{
    char locInfo[255] = "";

    const int holeCount = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceGeometryHoles()->Count();
    // As shipped, the index is compared with a float zero.
    if (holeCount > 0 && index >= 0.0f && index < holeCount)
    {
        const Juice::Scripting::JuiceGeometryHoles::JuiceGeometryHole *hole = JuiceSkateSimManagerSingleton::Get().GetJuiceObjects()->GetJuiceGeometryHoles()->Get(index);
        if (hole != NULL)
        {
            rw::core::stdc::Snprintf(locInfo, sizeof(locInfo), "%0.3f;%0.3f;%0.3f",
                static_cast<float>(hole->mPos.GetX()), static_cast<float>(hole->mPos.GetY()), static_cast<float>(hole->mPos.GetZ()));
        }
    }

    cMsgJuiceReply msg(msgId, kGET_GEOMETRYHOLE_FROM_INDEX, 0, 0.0f, JuiceString(locInfo), rw::math::vpu::GetMatrix44Affine_Zero());
    SkateJuiceMessagingSingleton::Get().GetBroadcaster().SendMsg(msg);
}

} // namespace JuiceMessaging
} // namespace Juice
