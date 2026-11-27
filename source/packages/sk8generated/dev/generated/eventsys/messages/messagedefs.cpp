// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The generated message registry of the game: Deliver and the Lua bindings of every message, the message lookup.

#include "cmsgabandonchallenge.h"
#include "cmsgadddebugbestatestack.h"
#include "cmsgadddebugfescreenstack.h"
#include "cmsgadvancetime.h"
#include "cmsgaiassetsloaded.h"
#include "cmsgaircompleted.h"
#include "cmsgallowobservercam.h"
#include "cmsgareaenter.h"
#include "cmsgareaexit.h"
#include "cmsgassetdeferpresregarena.h"
#include "cmsgassetprescallback.h"
#include "cmsgassetprescollection.h"
#include "cmsgassetpresdregarena.h"
#include "cmsgassetpresdregcollection.h"
#include "cmsgassetpresdreglwschema.h"
#include "cmsgassetpresdregschema.h"
#include "cmsgassetpresregarena.h"
#include "cmsgassetpresregcollection.h"
#include "cmsgassetpresreglwschema.h"
#include "cmsgassetpresregschema.h"
#include "cmsgassetsimcallback.h"
#include "cmsgassetsimdregarena.h"
#include "cmsgassetsimdregcollection.h"
#include "cmsgassetsimdreglwschema.h"
#include "cmsgassetsimdregschema.h"
#include "cmsgassetsimlwschemaloadcomplete.h"
#include "cmsgassetsimlwschemaunloadcomplete.h"
#include "cmsgassetsimregarena.h"
#include "cmsgassetsimregcollection.h"
#include "cmsgassetsimreglwschema.h"
#include "cmsgassetsimregschema.h"
#include "cmsgautotimecomplete.h"
#include "cmsgbonesbroken.h"
#include "cmsgboundarytriggered.h"
#include "cmsgbrightnessvalue.h"
#include "cmsgcallspeechended.h"
#include "cmsgcallspeechstarted.h"
#include "cmsgcameramanspeaking.h"
#include "cmsgchallengeassetloadcomplete.h"
#include "cmsgchallengeobjectivecomplete.h"
#include "cmsgcheatstate.h"
#include "cmsgcleardebugstatestack.h"
#include "cmsgclearsessionmarker.h"
#include "cmsgcontrollerinserted.h"
#include "cmsgcontrollerremoved.h"
#include "cmsgdatasysresetsystem.h"
#include "cmsgdebugkill.h"
#include "cmsgdebuglose.h"
#include "cmsgdebugwin.h"
#include "cmsgenabledirectionindicator.h"
#include "cmsgentercactime.h"
#include "cmsgenterencodertime.h"
#include "cmsgenterfilmreplay.h"
#include "cmsgentermanualtime.h"
#include "cmsgenterphotoreplay.h"
#include "cmsgenterrealtime.h"
#include "cmsgentersecurityreplay.h"
#include "cmsgfemusicstatechange.h"
#include "cmsgfetimeline.h"
#include "cmsgfilmreplayautoplayfinished.h"
#include "cmsgfilmreplayfinished.h"
#include "cmsgfinalresultsready.h"
#include "cmsgflushdefaultskaterpres.h"
#include "cmsgflushskaterpres.h"
#include "cmsgfreezeframedetected.h"
#include "cmsgfrontendtest.h"
#include "cmsgfunmetertoggle.h"
#include "cmsggrindcompleted.h"
#include "cmsghudcomplete.h"
#include "cmsghudcontinue.h"
#include "cmsghudloaded.h"
#include "cmsghudno.h"
#include "cmsghudoverlay.h"
#include "cmsghudrampselected.h"
#include "cmsghudrequestnis.h"
#include "cmsghudretry.h"
#include "cmsghudstreetselected.h"
#include "cmsghudyes.h"
#include "cmsginputevent.h"
#include "cmsginputpattern.h"
#include "cmsginputpatternheld.h"
#include "cmsgiscameramanspeaking.h"
#include "cmsgjuicereply.h"
#include "cmsgjuicetofe.h"
#include "cmsgjuicetopres.h"
#include "cmsgjuicetosim.h"
#include "cmsglinetimerexpired.h"
#include "cmsglinetimerstarted.h"
#include "cmsgloadingcomplete.h"
#include "cmsglocalskaterchanged.h"
#include "cmsglocationadded.h"
#include "cmsglocationremoved.h"
#include "cmsgmanualcompleted.h"
#include "cmsgmanualtimecontrollerstate.h"
#include "cmsgmanualtimecurrentframe.h"
#include "cmsgmanualtimestartendframes.h"
#include "cmsgmarkerreset.h"
#include "cmsgmissionkeychange.h"
#include "cmsgmorphasset.h"
#include "cmsgmorphassetpres.h"
#include "cmsgnischallengecamerainfo.h"
#include "cmsgnischallengenotify.h"
#include "cmsgniscomplete.h"
#include "cmsgnisenterbasic.h"
#include "cmsgnisenterreplay.h"
#include "cmsgnisfeevent.h"
#include "cmsgnisfego.h"
#include "cmsgnisfenotify.h"
#include "cmsgnisfepopstate.h"
#include "cmsgnisfepreloaded.h"
#include "cmsgnisfepushstate.h"
#include "cmsgnisferequestpreload.h"
#include "cmsgniskill.h"
#include "cmsgnisloadfinish.h"
#include "cmsgnisloadstart.h"
#include "cmsgnismgrcomplete.h"
#include "cmsgnismgricemode.h"
#include "cmsgnisphotoselect.h"
#include "cmsgnissetup.h"
#include "cmsgnisskip.h"
#include "cmsgnissubtitle.h"
#include "cmsgnistimeselect.h"
#include "cmsgnpcskaterknockeddown.h"
#include "cmsgopendemouploadphotopopup.h"
#include "cmsgopenmaxmediapopup.h"
#include "cmsgopenunlockcoverageoverlay.h"
#include "cmsgopenunlockoverlay.h"
#include "cmsgoutofboundaryamount.h"
#include "cmsgpausesim.h"
#include "cmsgphotographerknockeddown.h"
#include "cmsgphotoreplaycomplete.h"
#include "cmsgpinplayer.h"
#include "cmsgplayerdisconnected.h"
#include "cmsgplayerradiusenter.h"
#include "cmsgplayerradiusexit.h"
#include "cmsgplaymenusound.h"
#include "cmsgplaymissionsfx.h"
#include "cmsgplaymissionspeech.h"
#include "cmsgplayshoptalkspeech.h"
#include "cmsgpointsawarded.h"
#include "cmsgpostchallengedisplayexit.h"
#include "cmsgpowerslidecompleted.h"
#include "cmsgpresentationtransitioncomplete.h"
#include "cmsgpresentationtransitionstart.h"
#include "cmsgpresgameload.h"
#include "cmsgpresgameunload.h"
#include "cmsgpresisinreplay.h"
#include "cmsgprogressactiondone.h"
#include "cmsgprogressdoboardsponsor.h"
#include "cmsgproxyupdate.h"
#include "cmsgreceiveencodertimeline.h"
#include "cmsgrecipeloaded.h"
#include "cmsgreevaluateprereqactivities.h"
#include "cmsgremovecharacter.h"
#include "cmsgremovedebugbestatestack.h"
#include "cmsgremovedebugfescreenstack.h"
#include "cmsgrenderandmorphcharacter.h"
#include "cmsgrendercharacter.h"
#include "cmsgrenderingphotostoragecomplete.h"
#include "cmsgreplayinmainguimode.h"
#include "cmsgreplaysetcurrentframe.h"
#include "cmsgreplaysetmanualtcinput.h"
#include "cmsgreplaysetreplayselection.h"
#include "cmsgreplaysetstartendframe.h"
#include "cmsgreplaysetstate.h"
#include "cmsgreplayusereplaycameras.h"
#include "cmsgrequestcull.h"
#include "cmsgrestartchallenge.h"
#include "cmsgrumble.h"
#include "cmsgrumblechannel.h"
#include "cmsgrumblereset.h"
#include "cmsgrumblestate.h"
#include "cmsgscenecharacterassetloaded.h"
#include "cmsgsecuritycaught.h"
#include "cmsgsecurityenternoskate.h"
#include "cmsgsecurityexitnoskate.h"
#include "cmsgsecuritygaveup.h"
#include "cmsgsecurityknockeddown.h"
#include "cmsgsecurityreplaycomplete.h"
#include "cmsgsecurityspotted.h"
#include "cmsgsequencecomplete.h"
#include "cmsgsetdsstwatermarking.h"
#include "cmsgsetmanualcamstate.h"
#include "cmsgsetmarker.h"
#include "cmsgsetplayer.h"
#include "cmsgsetrendermode.h"
#include "cmsgsetscenecharacterviewanim.h"
#include "cmsgsetscenecharacterviewmode.h"
#include "cmsgsetsessionmarker.h"
#include "cmsgsetshoteditorstate.h"
#include "cmsgsetsimrate.h"
#include "cmsgsetspawnstance.h"
#include "cmsgsetsubtitle.h"
#include "cmsgshopspeechended.h"
#include "cmsgshowassetname.h"
#include "cmsgskaterautopumped.h"
#include "cmsgskatercreated.h"
#include "cmsgskaterdestroyed.h"
#include "cmsgskaterpushed.h"
#include "cmsgskaterteleportcomplete.h"
#include "cmsgsnapshotcomplete.h"
#include "cmsgspawnai.h"
#include "cmsgspawnplayer.h"
#include "cmsgspeechended.h"
#include "cmsgspeechstarted.h"
#include "cmsgstateenter.h"
#include "cmsgstateexit.h"
#include "cmsgstopspeechbychannel.h"
#include "cmsgstreamerstalledprestofe.h"
#include "cmsgstreamerstalledprestopres.h"
#include "cmsgswitchasset.h"
#include "cmsgteleport.h"
#include "cmsgterminatechallenge.h"
#include "cmsgtimerexpired.h"
#include "cmsgtransitionbegincomplete.h"
#include "cmsgtransitionendcomplete.h"
#include "cmsgtrickcallout.h"
#include "cmsgtrickcalloutdone.h"
#include "cmsgtrickcomplete.h"
#include "cmsgtriggerentercollision.h"
#include "cmsgtriggerexitcollision.h"
#include "cmsgtriggermissionmusic.h"
#include "cmsgunspawnai.h"
#include "cmsgunspawnplayer.h"
#include "cmsgusecacasskater.h"
#include "cmsgusemarker.h"
#include "cmsgwaypointgroupadded.h"
#include "cmsgwaypointgroupremoved.h"
#include "cmsgwinchallenge.h"
#include "cmsgwipeout.h"
#include "cmsgworldpainter_keychange.h"
#include "challenge/challengesystem.h"
#include "challenge/lua/luabindutil.h"
#include "challenge/lua/luapostoffice.h"
#include "challenge/lua/luamessagedeliveryinfo.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"   // GetVector3_Zero

// Deliver, one per message (its MessageDef::Construct): builds the message from its static data
// (the Hermes::StaticData kind and port, then the message's StaticData fields, which are the
// message's own fields) and posts it on the port through the message's queue (kQueue) or, when not
// posted, sends it to the port at once.
// Each function takes eight lines, as in the original file, so that its XCORE_ASSERT is on the
// line the binary reports (the original also has the port copy and the delivery on one line).

// 0x827CEB88
void cMsgAbandonChallenge::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x85da01e5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAbandonChallenge message(data->fIsQuitting);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CEC50
void cMsgAddDebugBEStateStack::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe43b7d37);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAddDebugBEStateStack message(data->fBEStateDebug);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CED38
void cMsgAddDebugFEScreenStack::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x5ca126c0);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAddDebugFEScreenStack message(data->fScreenName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CEE38
void cMsgAdvanceTime::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x83e972e5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAdvanceTime message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CEEF8
void cMsgAIAssetsLoaded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa09c2c10);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAIAssetsLoaded message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CEFB8
void cMsgAirCompleted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x33b34dcc);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAirCompleted message(data->fPlayerID, data->fWipedout, data->fFirstScorableId);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF098
void cMsgAllowObserverCam::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa616a75d);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAllowObserverCam message(data->fAllow);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF160
void cMsgAreaEnter::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x24e2e0d5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAreaEnter message(data->fAreaName, data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF238
void cMsgAreaExit::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x9fac59f7);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAreaExit message(data->fAreaName, data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF310
void cMsgAssetDeferPresRegArena::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x91772140);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetDeferPresRegArena message(data->fArenaID, data->fCallback);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF3E8
void cMsgAssetPresCallback::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x03058d83);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresCallback message(data->fAssetID, data->fCallback);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF4C0
void cMsgAssetPresCollection::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x753e3fa1);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresCollection message(data->fHighID, data->fLowID, data->fProxyID, data->fHighState, data->fLowState, data->fProxyState, data->fHighCallback, data->fLowCallback, data->fProxyCallback, data->fDeferred);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF5E8
void cMsgAssetPresDRegArena::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xdbeffa66);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresDRegArena message(data->fArenaID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF6B0
void cMsgAssetPresDRegCollection::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4158ee18);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresDRegCollection message(data->fCollectionID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF778
void cMsgAssetPresDRegLWSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xd4f1bdad);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresDRegLWSchema message(data->fRecipeID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF840
void cMsgAssetPresDRegSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x460f4247);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresDRegSchema message(data->fRecipeID, data->fPeerID, data->fCallback);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF920
void cMsgAssetPresRegArena::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4a4e732e);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresRegArena message(data->fArenaID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CF9E8
void cMsgAssetPresRegCollection::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4c5724d2);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresRegCollection message(data->fCollectionID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CFAB0
void cMsgAssetPresRegLWSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf77d73c2);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresRegLWSchema message(data->fRecipeID, data->fModelAttribKey);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CFB88
void cMsgAssetPresRegSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7b7dd8ae);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetPresRegSchema message(data->fRecipeID, data->fPeerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CFC60
void cMsgAssetSimCallback::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x9eb56f8a);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimCallback message(data->fAssetID, data->fCallback);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CFD38
void cMsgAssetSimDRegArena::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xc2e8c04e);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimDRegArena message(data->fArenaID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CFE00
void cMsgAssetSimDRegCollection::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x84403b90);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimDRegCollection message(data->fCollectionID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CFEC8
void cMsgAssetSimDRegLWSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa6cde33c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimDRegLWSchema message(data->fRecipeID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827CFF90
void cMsgAssetSimDRegSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xacc43e74);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimDRegSchema message(data->fRecipeID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0058
void cMsgAssetSimLWSchemaLoadComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x66a3a429);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimLWSchemaLoadComplete message(data->fRecipeID, data->fRecipeHashName, data->fModelKey);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0138
void cMsgAssetSimLWSchemaUnloadComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x0bd7258d);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimLWSchemaUnloadComplete message(data->fRecipeID, data->fRecipeHashName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0210
void cMsgAssetSimRegArena::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x401fb250);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimRegArena message(data->fArenaID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D02D8
void cMsgAssetSimRegCollection::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf8e29b80);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimRegCollection message(data->fCollectionID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D03A0
void cMsgAssetSimRegLWSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x904ce89d);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimRegLWSchema message(data->fRecipeID, data->fModelAttribKey);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0478
void cMsgAssetSimRegSchema::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4aa0c386);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAssetSimRegSchema message(data->fRecipeID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0540
void cMsgAutoTimeComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x8f8368ab);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgAutoTimeComplete message(data->fAutoTimerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0608
void cMsgBonesBroken::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1e32bc46);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgBonesBroken message(data->fPlayerID, data->fBonesCount);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D06E0
void cMsgBoundaryTriggered::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf84e02f8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgBoundaryTriggered message(data->fBoundaryID, data->fPlayerID, data->fInBoundary);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D07C0
void cMsgBrightnessValue::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1ac27549);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgBrightnessValue message(data->fBrightnessValue);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0888
void cMsgCallSpeechEnded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa0ee8c11);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgCallSpeechEnded message(data->fCharacter, data->fid);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0960
void cMsgCallSpeechStarted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3f14984e);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgCallSpeechStarted message(data->fCharacter, data->fid);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0A38
void cMsgCameramanSpeaking::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xcb07b310);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgCameramanSpeaking message(data->fIsPlaying);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0B00
void cMsgChallengeAssetLoadComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x236a2bd8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgChallengeAssetLoadComplete message(data->fActivityKey);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0BC8
void cMsgChallengeObjectiveComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x72a3428b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgChallengeObjectiveComplete message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0C88
void cMsgCheatState::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4c1cc9f8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgCheatState message(data->fCheatState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0D50
void cMsgClearDebugStateStack::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x61de1823);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgClearDebugStateStack message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0E10
void cMsgClearSessionMarker::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x523ed4cc);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgClearSessionMarker message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0ED0
void cMsgControllerInserted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x9c2bd2c5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgControllerInserted message(data->fControllerIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D0F98
void cMsgControllerRemoved::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x80b49fe8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgControllerRemoved message(data->fControllerIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1060
void cMsgDebugKill::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1a64d6df);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgDebugKill message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1120
void cMsgDebugLose::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x26475eeb);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgDebugLose message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D11E8
void cMsgDebugWin::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x244142fa);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgDebugWin message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D12B0
void cMsgEnableDirectionIndicator::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xfe2f11ca);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnableDirectionIndicator message(data->fMode, data->fId);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1388
void cMsgEnterCaCTime::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xecfda0a2);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnterCaCTime message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1448
void cMsgEnterEncoderTime::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x49feece4);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnterEncoderTime message(data->fStartFrameNumber, data->fEndFrameNumber, data->fVideoFrameStride);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1528
void cMsgEnterFilmReplay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3e580fca);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnterFilmReplay message(data->fStartFrameNumber, data->fEndFrameNumber, data->fAutoTimeID, data->fIsSecurityFilm);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1610
void cMsgEnterManualTime::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xdac0875b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnterManualTime message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D16D0
void cMsgEnterPhotoReplay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x184e4681);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnterPhotoReplay message(data->fStartFrameNumber, data->fEndFrameNumber, data->fAutoTimeID, data->fReplayFrames, data->fFreezeFrameDelay);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D17D0
void cMsgEnterRealTime::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7a98f6d1);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnterRealTime message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1890
void cMsgEnterSecurityReplay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x36b0f2ce);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgEnterSecurityReplay message(data->fStartFrameNumber, data->fEndFrameNumber, data->fAutoTimeID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1970
void cMsgFEMusicStateChange::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x19129ff3);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFEMusicStateChange message(data->fFEMusicState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1A38
void cMsgFilmReplayAutoplayFinished::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf5562738);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFilmReplayAutoplayFinished message(data->fFilmReplayFinished);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1B00
void cMsgFilmReplayFinished::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xb63d4790);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFilmReplayFinished message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1BC0
void cMsgFinalResultsReady::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x39ea45fd);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFinalResultsReady message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1C80
void cMsgFlushDefaultSkaterPres::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x47625ff9);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFlushDefaultSkaterPres message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1D40
void cMsgFlushSkaterPres::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3b6c5d61);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFlushSkaterPres message(data->fFlushRecipes);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1E08
void cMsgFreezeFrameDetected::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xd0563944);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFreezeFrameDetected message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1EC8
void cMsgFrontEndTest::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xc10e8f7b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFrontEndTest message(data->fFrontEndTestString);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D1F90
void cMsgFunMeterToggle::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1c71a4b6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgFunMeterToggle message(data->fFunMeterValue);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2058
void cMsgGrindCompleted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xabe4b475);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgGrindCompleted message(data->fPlayerID, data->fWipedout, data->fGrindLength);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2138
void cMsgHUDComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3afb7bb6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDComplete message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D21F8
void cMsgHUDContinue::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1e053b88);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDContinue message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D22B8
void cMsgHUDLoaded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x03561d20);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDLoaded message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2378
void cMsgHUDNo::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4edc56c2);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDNo message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2438
void cMsgHUDOverlay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4116db66);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDOverlay message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D24F8
void cMsgHUDRampSelected::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x016b6b12);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDRampSelected message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D25B8
void cMsgHUDRequestNIS::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x47828941);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDRequestNIS message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2678
void cMsgHUDRetry::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xb17fdd0c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDRetry message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2738
void cMsgHUDStreetSelected::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x5e1ae043);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDStreetSelected message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D27F8
void cMsgHUDYes::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe4a8382f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgHUDYes message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D28B8
void cMsgInputEvent::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7381d2e7);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgInputEvent message(data->fInput, data->fInputEvent, data->fInputIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2998
void cMsgInputPattern::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x6889aa9b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgInputPattern message(data->fInput, data->fMatch, data->fInputIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2AA0
void cMsgInputPatternHeld::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x95d81395);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgInputPatternHeld message(data->fPatternName, data->fInputIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2B78
void cMsgIsCameramanSpeaking::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xc62c7217);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgIsCameramanSpeaking message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2C38
void cMsgJuiceReply::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xdf6c6592);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgJuiceReply message(data->fMsgId, data->fMsgType, data->fIntegerValue, data->fFloatValue, data->fStringValue, data->fMatrix44AffineValue);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2D78
void cMsgJuiceToFE::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x85073e21);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgJuiceToFE message(data->fMsgId, data->fMsgType, data->fMatrix44AffineValue, data->fStringValue, data->fIntValue);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2EB8
void cMsgJuiceToPres::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf7d652e2);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgJuiceToPres message(data->fMsgId, data->fMsgType, data->fMatrix44AffineValue, data->fStringValue, data->fIntValue);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D2FF8
void cMsgJuiceToSim::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x384e65cb);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgJuiceToSim message(data->fMsgId, data->fMsgType, data->fMatrix44AffineValue, data->fStringValue, data->fIntValue);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3138
void cMsgLineTimerExpired::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x87c41bfa);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgLineTimerExpired message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3200
void cMsgLineTimerStarted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x49f84dd6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgLineTimerStarted message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D32C8
void cMsgLoadingComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa677c499);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgLoadingComplete message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3388
void cMsgLocalSkaterChanged::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7d7699b8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgLocalSkaterChanged message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3450
void cMsgLocationAdded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x88a2da98);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgLocationAdded message(data->fPosition, data->fhashname);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3530
void cMsgLocationRemoved::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1a31b406);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgLocationRemoved message(data->fHashName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D35F8
void cMsgManualCompleted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3df1c471);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgManualCompleted message(data->fPlayerID, data->fWipedout, data->fManualLength);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D36D8
void cMsgManualTimeControllerState::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x03fcff70);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgManualTimeControllerState message(data->fState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D37A0
void cMsgManualTimeCurrentFrame::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x331ad2d3);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgManualTimeCurrentFrame message(data->fCurrentFrame);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3868
void cMsgManualTimeStartEndFrames::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xfe5f4951);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgManualTimeStartEndFrames message(data->fStartFrame, data->fEndFrame);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3940
void cMsgMarkerReset::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf8d0df8a);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgMarkerReset message(data->fPlayerID, data->fChallengeType, data->fMarkerState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3A20
void cMsgMissionKeyChange::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x376198b8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgMissionKeyChange message(data->fAttribKey);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3AE8
void cMsgMorphAsset::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3252d251);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgMorphAsset message(data->fRecipeID, data->fvMorphInfo);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3BC8
void cMsgMorphAssetPres::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x0961fe3b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgMorphAssetPres message(data->fRecipeID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3C90
void cMsgNISChallengeCameraInfo::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf4cf0f81);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISChallengeCameraInfo message(data->fPosX, data->fPosY, data->fPosZ, data->fDirX, data->fDirY, data->fDirZ, data->fFOV);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3D98
void cMsgNISChallengeNotify::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x95c091d3);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISChallengeNotify message(data->fNotificationID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3E60
void cMsgNISComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xc2d14440);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISComplete message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3F20
void cMsgNISEnterBasic::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x70779205);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISEnterBasic message(data->fSceneType, data->fSceneName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D3FF8
void cMsgNISEnterReplay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x01ad5d91);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISEnterReplay message(data->fSceneType, data->fSceneName, data->fStartFrameNumber, data->fEndFrameNumber);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D40E0
void cMsgNISFEEvent::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4eb59f71);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISFEEvent message(data->fID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D41A8
void cMsgNISFEGo::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x5e51f32e);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISFEGo message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4268
void cMsgNISFENotify::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf233ecf8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISFENotify message(data->fNotificationID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4330
void cMsgNISFEPopState::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xb0496666);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISFEPopState message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D43F0
void cMsgNISFEPreloaded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe2da931f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISFEPreloaded message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D44B0
void cMsgNISFEPushState::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe93a2220);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISFEPushState message(data->fLoadScreenRequired);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4578
void cMsgNISFERequestPreload::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x77645b8f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISFERequestPreload message(data->fSceneOverlayUsage);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4650
void cMsgNISKill::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf0653c9c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISKill message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4710
void cMsgNISLoadFinish::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe22faff7);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISLoadFinish message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D47D0
void cMsgNISLoadStart::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x163a1d81);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISLoadStart message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4890
void cMsgNISMgrComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x62f1478b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISMgrComplete message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4950
void cMsgNISMgrICEMode::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa3088244);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISMgrICEMode message(data->fState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4A18
void cMsgNISPhotoSelect::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x59aa95d5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISPhotoSelect message(data->fPhotoIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4AE0
void cMsgNISSetup::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa77175c4);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISSetup message(data->fSceneType, data->fSceneName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4BB8
void cMsgNISSkip::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x72dae530);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISSkip message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4C78
void cMsgNISSubtitle::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x92cf84c3);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISSubtitle message(data->fSubtitleHash);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4D40
void cMsgNISTimeSelect::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x74cd526a);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNISTimeSelect message(data->fSeconds);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4E08
void cMsgNPCSkaterKnockedDown::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf0d28c4a);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgNPCSkaterKnockedDown message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4EC8
void cMsgOpenDemoUploadPhotoPopup::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x6327ac6c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgOpenDemoUploadPhotoPopup message(data->fOpenDemoPopup);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D4F90
void cMsgOpenMaxMediaPopup::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf23f0d21);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgOpenMaxMediaPopup message(data->fMediaType);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5058
void cMsgOpenUnlockCoverageOverlay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe3d86340);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgOpenUnlockCoverageOverlay message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5118
void cMsgOpenUnlockOverlay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa0c15d93);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgOpenUnlockOverlay message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D51D8
void cMsgOutOfBoundaryAmount::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa5be2e3b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgOutOfBoundaryAmount message(data->fNormalizedAmount);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D52A0
void cMsgPauseSim::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xddc8c41a);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPauseSim message(data->fPauseOn, data->fPauseState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5378
void cMsgPhotographerKnockedDown::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xfe38c363);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPhotographerKnockedDown message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5438
void cMsgPhotoReplayComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x65e65c20);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPhotoReplayComplete message(data->fPhotoReplayID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5500
void cMsgPinPlayer::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7949dac1);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPinPlayer message(data->fPin);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D55C8
void cMsgPlayerDisconnected::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xae2b908e);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPlayerDisconnected message(data->fPlayerIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5690
void cMsgPlayerRadiusEnter::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe84a37de);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPlayerRadiusEnter message(data->fDistance, data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5768
void cMsgPlayerRadiusExit::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x77d22733);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPlayerRadiusExit message(data->fDistance, data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5840
void cMsgPlayMenuSound::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x34ff4a33);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPlayMenuSound message(data->fID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5908
void cMsgPlayMissionSFX::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe6170a35);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPlayMissionSFX message(data->fSFX, data->fID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D59E0
void cMsgPlayMissionSpeech::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x9703d2a4);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPlayMissionSpeech message(data->fCharacter, data->fID, data->fAdditionalParameter);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5AC0
void cMsgPlayShoptalkSpeech::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf5b4b79e);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPlayShoptalkSpeech message(data->fContext, data->fRank);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5B98
void cMsgPointsAwarded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x071de273);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPointsAwarded message(data->fPlayerID, data->fScore);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5C70
void cMsgPostChallengeDisplayExit::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x6dd2e3c4);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPostChallengeDisplayExit message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5D30
void cMsgPowerslideCompleted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x79ec5b36);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPowerslideCompleted message(data->fPlayerID, data->fWipedout, data->fPowerslideLength);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5E10
void cMsgPresentationTransitionComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4e444d11);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPresentationTransitionComplete message(data->fVisualTransitionType, data->fVisualTransitionDirection);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5EE8
void cMsgPresentationTransitionStart::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x5d08e80a);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPresentationTransitionStart message(data->fVisualTransitionType, data->fVisualTransitionDirection);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D5FC0
void cMsgPresGameLoad::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x6b320d8f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPresGameLoad message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6080
void cMsgPresGameUnload::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4b58eb8f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPresGameUnload message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6140
void cMsgPresIsInReplay::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x99f5b31b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgPresIsInReplay message(data->fPresIsInReplay);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6208
void cMsgProgressActionDone::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x87efa9c6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgProgressActionDone message(data->fType);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D62D0
void cMsgProgressDoBoardSponsor::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xfa74f2f9);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgProgressDoBoardSponsor message(data->fType);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6398
void cMsgProxyUpdate::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x6803a99f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgProxyUpdate message(data->fX1, data->fX2, data->fZ1, data->fZ2);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6480
void cMsgRecipeLoaded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7d6c6abd);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRecipeLoaded message(data->fAssetID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6548
void cMsgReevaluatePrereqActivities::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x60630046);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgReevaluatePrereqActivities message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6608
void cMsgRemoveCharacter::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe489e573);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRemoveCharacter message(data->fRecipeID, data->fCommand);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D66E0
void cMsgRemoveDebugBEStateStack::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x02c84e73);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRemoveDebugBEStateStack message(data->fBEStateDebug);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D67C8
void cMsgRemoveDebugFEScreenStack::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x27fba78d);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRemoveDebugFEScreenStack message(data->fScreenName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D68C8
void cMsgRenderAndMorphCharacter::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x21c424c5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRenderAndMorphCharacter message(data->fRecipeID, data->fvMorphInfoHead, data->fvMorphInfoBody, data->fTransformation, data->fCmd);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6A28
void cMsgRenderCharacter::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x60952cfc);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRenderCharacter message(data->fRecipeID, data->fRecipeType, data->fTransformation, data->fCommand);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6B58
void cMsgRenderingPhotoStorageComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xd442f580);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRenderingPhotoStorageComplete message(data->fPhotoStorageComplete);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6C20
void cMsgReplaySetManualTCInput::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xb132fe30);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgReplaySetManualTCInput message(data->fbTimeControllerEnabled);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6CE8
void cMsgReplaySetReplaySelection::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa1f8dcac);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgReplaySetReplaySelection message(data->fEffect, data->fValue, data->fSelectionModeEnabled);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6DC8
void cMsgRequestCull::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3bdc78bc);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRequestCull message(data->fEntity);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6E90
void cMsgRestartChallenge::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1cfe4364);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRestartChallenge message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D6F58
void cMsgRumble::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x406c8867);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRumble message(data->fLowFrequency, data->fHighFrequency, data->fDecayRate, data->fPlayerId);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7040
void cMsgRumbleChannel::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf59b596f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRumbleChannel message(data->fLowFrequency, data->fHighFrequency, data->fDecayRate, data->fChannel, data->fPlayerId);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7130
void cMsgRumbleReset::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xd82ebcf6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRumbleReset message(data->fReset);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D71F8
void cMsgRumbleState::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xb40f549c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgRumbleState message(data->fEnabledState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D72C0
void cMsgSceneCharacterAssetLoaded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xcb1245db);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSceneCharacterAssetLoaded message(data->fRecipeID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7388
void cMsgSecurityCaught::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe5971816);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSecurityCaught message(data->fID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7450
void cMsgSecurityEnterNoSkate::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xbebf72f8);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSecurityEnterNoSkate message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7518
void cMsgSecurityExitNoSkate::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3b6d3fd6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSecurityExitNoSkate message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D75E0
void cMsgSecurityGaveUp::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x5f1eaa2b);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSecurityGaveUp message(data->fID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D76A8
void cMsgSecurityKnockedDown::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x88c76dfa);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSecurityKnockedDown message(data->fID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7770
void cMsgSecurityReplayComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x195854a5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSecurityReplayComplete message(data->fSecurityReplayID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7838
void cMsgSecuritySpotted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf566ff27);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSecuritySpotted message(data->fID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7900
void cMsgSequenceComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x781c092d);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSequenceComplete message(data->fPlayerID, data->fSequenceScore, data->fStartVisualGameTick, data->fStartTick, data->fTotalTrickCount, data->fStoredTrickCount, data->fWipedout, data->fStartSimGameTick);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7A10
void cMsgSetManualCamState::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xbbe60f48);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetManualCamState message(data->fManualCamState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7AD8
void cMsgSetMarker::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf90e4922);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetMarker message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7BA0
void cMsgSetPlayer::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x48d42c2f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetPlayer message(data->fPlayerIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7C68
void cMsgSetRenderMode::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xde564a22);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetRenderMode message(data->fRenderMode);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7D30
void cMsgSetSceneCharacterViewAnim::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x58b0bd5c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetSceneCharacterViewAnim message(data->fAnimName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7DF8
void cMsgSetSceneCharacterViewMode::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf00f5033);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetSceneCharacterViewMode message(data->fViewMode);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7EC0
void cMsgSetSessionMarker::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x9a96b5f7);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetSessionMarker message(data->fTransform, data->fFootForward);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D7FD8
void cMsgSetShotEditorState::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x485df2a6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetShotEditorState message(data->fShotEditorState);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D80A0
void cMsgSetSimRate::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3fbf5e43);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetSimRate message(data->fSimTime, data->fTicksOfSlowMotion);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8178
void cMsgSetSpawnStance::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x8bac4885);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetSpawnStance message(data->fFootForward);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8240
void cMsgSetSubtitle::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x61363201);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSetSubtitle message(data->fHalID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8308
void cMsgShopSpeechEnded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x134131b0);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgShopSpeechEnded message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D83C8
void cMsgShowAssetName::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7cb1493d);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgShowAssetName message(data->fAttribList);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D84D0
void cMsgSkaterAutoPumped::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xefc8c655);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSkaterAutoPumped message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8598
void cMsgSkaterCreated::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xebbb2403);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSkaterCreated message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8660
void cMsgSkaterDestroyed::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe43ed4d9);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSkaterDestroyed message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8728
void cMsgSkaterPushed::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x11474ffa);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSkaterPushed message(data->fPlayerID, data->fPushAttempts);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8800
void cMsgSkaterTeleportComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1900a023);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSkaterTeleportComplete message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D88C8
void cMsgSnapshotComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf97c8e13);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSnapshotComplete message(data->fSnapshotAssetID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8990
void cMsgSpawnAi::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x3405243e);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSpawnAi message(data->fSpawnMatrix, data->fAiIndex, data->fClientType, data->fRecipeId, data->fSkaterProfileName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8AC8
void cMsgSpawnPlayer::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x4d9828b9);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSpawnPlayer message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8B88
void cMsgSpeechEnded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x157ef735);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSpeechEnded message(data->fCharacter, data->fid);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8C60
void cMsgSpeechStarted::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe1009ec5);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSpeechStarted message(data->fCharacter, data->fid);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8D38
void cMsgStateEnter::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xf0d714b1);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgStateEnter message(data->fStateName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8E00
void cMsgStateExit::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x67d6355c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgStateExit message(data->fStateName);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8EC8
void cMsgStopSpeechByChannel::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x75052452);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgStopSpeechByChannel message(data->fChannel);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D8F90
void cMsgStreamerStalledPresToFE::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xad5a2f76);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgStreamerStalledPresToFE message(data->fStreamerIsStalled);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9058
void cMsgStreamerStalledPresToPres::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xa44d13ce);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgStreamerStalledPresToPres message(data->fStreamerIsStalled);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9120
void cMsgSwitchAsset::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x6e6d20df);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgSwitchAsset message(data->fRecipeID, data->fSwitchInfo);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9220
void cMsgTeleport::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x8fcdc5e2);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTeleport message(data->fTransform);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9330
void cMsgTerminateChallenge::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x112ad959);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTerminateChallenge message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D93F0
void cMsgTimerExpired::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x69572ed6);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTimerExpired message(data->fTimerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D94B8
void cMsgTransitionBeginComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xcabd5c35);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTransitionBeginComplete message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9578
void cMsgTransitionEndComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xb4e53017);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTransitionEndComplete message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9638
void cMsgTrickCallout::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x92c8620f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTrickCallout message(data->fTrickID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9700
void cMsgTrickCalloutDone::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x9aaac548);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTrickCalloutDone message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827E6278
void cMsgTrickComplete::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x92cc9bbd);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTrickComplete message(data->fTrickName, data->fTrickIndex, data->fTrickType, data->fPlayerID, data->fTrickScore, data->fTrickReversed, data->fTrickEntry);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D97C8
void cMsgTriggerEnterCollision::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x5ead1b62);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTriggerEnterCollision message(data->fVolumeID, data->fPathedVolumeID, data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D98A8
void cMsgTriggerExitCollision::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xe961529a);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTriggerExitCollision message(data->fVolumeID, data->fPathedVolumeID, data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9988
void cMsgTriggerMissionMusic::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0xaa868679);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgTriggerMissionMusic message(data->fTrigger, data->fKey);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9A60
void cMsgUnspawnAi::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x00d237b9);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgUnspawnAi message(data->fAiIndex);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9B28
void cMsgUnspawnPlayer::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x9a249e13);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgUnspawnPlayer message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9BE8
void cMsgUseCaCAsSkater::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7637653f);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgUseCaCAsSkater message(data->fRecipeID, data->fPeerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9CC0
void cMsgUseMarker::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x2fa1e82c);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgUseMarker message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9D88
void cMsgWaypointGroupAdded::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x1ca938ec);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgWaypointGroupAdded message(data->fGuid);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9E50
void cMsgWaypointGroupRemoved::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x56914792);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgWaypointGroupRemoved message(data->fGuid);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9F18
void cMsgWinChallenge::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x6514fcc2);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgWinChallenge message;
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827D9FD8
void cMsgWipeout::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x7bc66040);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgWipeout message(data->fPlayerID);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}
// 0x827DA0A0
void cMsgWorldPainter_KeyChange::Deliver(const Hermes::StaticData *staticData, bool posted)
{
    XCORE_ASSERT(staticData->fMessageKind.Value==0x65c43d49);
    const StaticData *data = static_cast<const StaticData *>(staticData);
    cMsgWorldPainter_KeyChange message(data->fLayerID, data->fKey);
    EventSys::Hash32 port = data->fMessagePort; posted ? message.Post(port) : message.Send(port);
}

// The definitions of the messages that have no Deliver (no static data): the binary has them const.
const Hermes::MessageDef cMsgDataSysResetSystem::MessageDefinition = { 0xf83cce1au, "cMsgDataSysResetSystem", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgFETimeline::MessageDefinition = { 0x17c16572u, "cMsgFETimeline", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgReceiveEncoderTimeline::MessageDefinition = { 0x30756fd0u, "cMsgReceiveEncoderTimeline", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgReplayInMainGUIMode::MessageDefinition = { 0x59fda893u, "cMsgReplayInMainGUIMode", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgReplaySetCurrentFrame::MessageDefinition = { 0xce3fcd14u, "cMsgReplaySetCurrentFrame", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgReplaySetStartEndFrame::MessageDefinition = { 0x47998a75u, "cMsgReplaySetStartEndFrame", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgReplaySetState::MessageDefinition = { 0xd4971b6au, "cMsgReplaySetState", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgReplayUseReplayCameras::MessageDefinition = { 0x6a2a4650u, "cMsgReplayUseReplayCameras", 0, NULL, 0, NULL, 0 };
const Hermes::MessageDef cMsgSetDSSTWaterMarking::MessageDefinition = { 0x819ebef3u, "cMsgSetDSSTWaterMarking", 0, NULL, 0, NULL, 0 };

// Each message's Hermes description: Kind (EventSys::Hash32 of the class name), class name,
// properties (persistent: Deliver rebuilds the message from its StaticData; exported: visible to
// tools), Deliver, the public fields and sizeof(StaticData). A FieldDef row is the Hash32 of "Type_"
// and the field's type name ("Type_bool"), the Hash32 of the field's name ("fIsQuitting"), its
// FieldProperties and its size; the comment names the StaticData member it describes. The binary has
// all of them const (.rdata). The messages without static data (no Deliver) are defined above.

const EventSys::FieldDef cMsgAbandonChallenge::PublicFields[1] =
{
    { 0x199f65efu, 0xeb5832d8u, 0, 1 },     // bool fIsQuitting
};
const Hermes::MessageDef cMsgAbandonChallenge::MessageDefinition = { 0x85da01e5u, "cMsgAbandonChallenge", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAbandonChallenge::Deliver, 1, cMsgAbandonChallenge::PublicFields, 12 };

const EventSys::FieldDef cMsgAddDebugBEStateStack::PublicFields[1] =
{
    { 0x72261f69u, 0xeb385264u, 0, 12 },    // Sk8::FE::BEStateDebug fBEStateDebug
};
const Hermes::MessageDef cMsgAddDebugBEStateStack::MessageDefinition = { 0xe43b7d37u, "cMsgAddDebugBEStateStack", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAddDebugBEStateStack::Deliver, 1, cMsgAddDebugBEStateStack::PublicFields, 20 };

const EventSys::FieldDef cMsgAddDebugFEScreenStack::PublicFields[1] =
{
    { 0xc67fff5cu, 0xb98bed0bu, 0, 128 },   // Sk8::FE::FEString fScreenName
};
const Hermes::MessageDef cMsgAddDebugFEScreenStack::MessageDefinition = { 0x5ca126c0u, "cMsgAddDebugFEScreenStack", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAddDebugFEScreenStack::Deliver, 1, cMsgAddDebugFEScreenStack::PublicFields, 136 };

const Hermes::MessageDef cMsgAdvanceTime::MessageDefinition = { 0x83e972e5u, "cMsgAdvanceTime", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAdvanceTime::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgAIAssetsLoaded::MessageDefinition = { 0xa09c2c10u, "cMsgAIAssetsLoaded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAIAssetsLoaded::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgAirCompleted::PublicFields[3] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0xbdc2340eu, 0, 4 },     // int fWipedout
    { 0x1febe3feu, 0x25703daau, 0, 4 },     // int fFirstScorableId
};
const Hermes::MessageDef cMsgAirCompleted::MessageDefinition = { 0x33b34dccu, "cMsgAirCompleted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAirCompleted::Deliver, 3, cMsgAirCompleted::PublicFields, 20 };

const EventSys::FieldDef cMsgAllowObserverCam::PublicFields[1] =
{
    { 0x199f65efu, 0x5935154eu, 0, 1 },     // bool fAllow
};
const Hermes::MessageDef cMsgAllowObserverCam::MessageDefinition = { 0xa616a75du, "cMsgAllowObserverCam", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAllowObserverCam::Deliver, 1, cMsgAllowObserverCam::PublicFields, 12 };

const EventSys::FieldDef cMsgAreaEnter::PublicFields[2] =
{
    { 0x2431b5e7u, 0x29141fe9u, 0, 4 },     // const char *fAreaName
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgAreaEnter::MessageDefinition = { 0x24e2e0d5u, "cMsgAreaEnter", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAreaEnter::Deliver, 2, cMsgAreaEnter::PublicFields, 16 };

const EventSys::FieldDef cMsgAreaExit::PublicFields[2] =
{
    { 0x2431b5e7u, 0x29141fe9u, 0, 4 },     // const char *fAreaName
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgAreaExit::MessageDefinition = { 0x9fac59f7u, "cMsgAreaExit", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAreaExit::Deliver, 2, cMsgAreaExit::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetDeferPresRegArena::PublicFields[2] =
{
    { 0x706a0c82u, 0x5dd934c4u, 0, 8 },     // assman::cAssetID fArenaID
    { 0xc371f01eu, 0x075895d3u, 0, 4 },     // assman::cAssetRequestCallback *fCallback
};
const Hermes::MessageDef cMsgAssetDeferPresRegArena::MessageDefinition = { 0x91772140u, "cMsgAssetDeferPresRegArena", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetDeferPresRegArena::Deliver, 2, cMsgAssetDeferPresRegArena::PublicFields, 24 };

const EventSys::FieldDef cMsgAssetPresCallback::PublicFields[2] =
{
    { 0x706a0c82u, 0x43b5ed53u, 0, 8 },     // assman::cAssetID fAssetID
    { 0xc371f01eu, 0x075895d3u, 0, 4 },     // assman::cAssetRequestCallback *fCallback
};
const Hermes::MessageDef cMsgAssetPresCallback::MessageDefinition = { 0x03058d83u, "cMsgAssetPresCallback", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresCallback::Deliver, 2, cMsgAssetPresCallback::PublicFields, 24 };

const EventSys::FieldDef cMsgAssetPresCollection::PublicFields[10] =
{
    { 0x706a0c82u, 0x8b878f9eu, 0, 8 },     // assman::cAssetID fHighID
    { 0x706a0c82u, 0xb1d46e44u, 0, 8 },     // assman::cAssetID fLowID
    { 0x706a0c82u, 0x154411e7u, 0, 8 },     // assman::cAssetID fProxyID
    { 0x1febe3feu, 0x7dd99f5cu, 0, 4 },     // int fHighState
    { 0x1febe3feu, 0xdd28e3c4u, 0, 4 },     // int fLowState
    { 0x1febe3feu, 0x93b38fceu, 0, 4 },     // int fProxyState
    { 0xc371f01eu, 0x80416118u, 0, 4 },     // assman::cAssetRequestCallback *fHighCallback
    { 0xc371f01eu, 0xe5952c50u, 0, 4 },     // assman::cAssetRequestCallback *fLowCallback
    { 0xc371f01eu, 0xafd51003u, 0, 4 },     // assman::cAssetRequestCallback *fProxyCallback
    { 0x199f65efu, 0x026daa1fu, 0, 1 },     // bool fDeferred
};
const Hermes::MessageDef cMsgAssetPresCollection::MessageDefinition = { 0x753e3fa1u, "cMsgAssetPresCollection", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresCollection::Deliver, 10, cMsgAssetPresCollection::PublicFields, 64 };

const EventSys::FieldDef cMsgAssetPresDRegArena::PublicFields[1] =
{
    { 0x706a0c82u, 0x5dd934c4u, 0, 8 },     // assman::cAssetID fArenaID
};
const Hermes::MessageDef cMsgAssetPresDRegArena::MessageDefinition = { 0xdbeffa66u, "cMsgAssetPresDRegArena", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresDRegArena::Deliver, 1, cMsgAssetPresDRegArena::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetPresDRegCollection::PublicFields[1] =
{
    { 0x5fa22283u, 0x949131cbu, 0, 8 },     // assman::cAssetID fCollectionID
};
const Hermes::MessageDef cMsgAssetPresDRegCollection::MessageDefinition = { 0x4158ee18u, "cMsgAssetPresDRegCollection", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresDRegCollection::Deliver, 1, cMsgAssetPresDRegCollection::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetPresDRegLWSchema::PublicFields[1] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
};
const Hermes::MessageDef cMsgAssetPresDRegLWSchema::MessageDefinition = { 0xd4f1bdadu, "cMsgAssetPresDRegLWSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresDRegLWSchema::Deliver, 1, cMsgAssetPresDRegLWSchema::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetPresDRegSchema::PublicFields[3] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x540fc9d3u, 0x2e10e72cu, 0, 8 },     // __int64 fPeerID
    { 0xc371f01eu, 0x075895d3u, 0, 4 },     // assman::cAssetRequestCallback *fCallback
};
const Hermes::MessageDef cMsgAssetPresDRegSchema::MessageDefinition = { 0x460f4247u, "cMsgAssetPresDRegSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresDRegSchema::Deliver, 3, cMsgAssetPresDRegSchema::PublicFields, 32 };

const EventSys::FieldDef cMsgAssetPresRegArena::PublicFields[1] =
{
    { 0x706a0c82u, 0x5dd934c4u, 0, 8 },     // assman::cAssetID fArenaID
};
const Hermes::MessageDef cMsgAssetPresRegArena::MessageDefinition = { 0x4a4e732eu, "cMsgAssetPresRegArena", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresRegArena::Deliver, 1, cMsgAssetPresRegArena::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetPresRegCollection::PublicFields[1] =
{
    { 0x5fa22283u, 0x949131cbu, 0, 8 },     // assman::cAssetID fCollectionID
};
const Hermes::MessageDef cMsgAssetPresRegCollection::MessageDefinition = { 0x4c5724d2u, "cMsgAssetPresRegCollection", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresRegCollection::Deliver, 1, cMsgAssetPresRegCollection::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetPresRegLWSchema::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x6ce5937cu, 0x0d85b4beu, 0, 8 },     // unsigned __int64 fModelAttribKey
};
const Hermes::MessageDef cMsgAssetPresRegLWSchema::MessageDefinition = { 0xf77d73c2u, "cMsgAssetPresRegLWSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresRegLWSchema::Deliver, 2, cMsgAssetPresRegLWSchema::PublicFields, 24 };

const EventSys::FieldDef cMsgAssetPresRegSchema::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x540fc9d3u, 0x2e10e72cu, 0, 8 },     // __int64 fPeerID
};
const Hermes::MessageDef cMsgAssetPresRegSchema::MessageDefinition = { 0x7b7dd8aeu, "cMsgAssetPresRegSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetPresRegSchema::Deliver, 2, cMsgAssetPresRegSchema::PublicFields, 24 };

const EventSys::FieldDef cMsgAssetSimCallback::PublicFields[2] =
{
    { 0x706a0c82u, 0x43b5ed53u, 0, 8 },     // assman::cAssetID fAssetID
    { 0xc371f01eu, 0x075895d3u, 0, 4 },     // assman::cAssetRequestCallback *fCallback
};
const Hermes::MessageDef cMsgAssetSimCallback::MessageDefinition = { 0x9eb56f8au, "cMsgAssetSimCallback", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimCallback::Deliver, 2, cMsgAssetSimCallback::PublicFields, 24 };

const EventSys::FieldDef cMsgAssetSimDRegArena::PublicFields[1] =
{
    { 0x706a0c82u, 0x5dd934c4u, 0, 8 },     // assman::cAssetID fArenaID
};
const Hermes::MessageDef cMsgAssetSimDRegArena::MessageDefinition = { 0xc2e8c04eu, "cMsgAssetSimDRegArena", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimDRegArena::Deliver, 1, cMsgAssetSimDRegArena::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetSimDRegCollection::PublicFields[1] =
{
    { 0x5fa22283u, 0x949131cbu, 0, 8 },     // assman::cAssetID fCollectionID
};
const Hermes::MessageDef cMsgAssetSimDRegCollection::MessageDefinition = { 0x84403b90u, "cMsgAssetSimDRegCollection", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimDRegCollection::Deliver, 1, cMsgAssetSimDRegCollection::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetSimDRegLWSchema::PublicFields[1] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
};
const Hermes::MessageDef cMsgAssetSimDRegLWSchema::MessageDefinition = { 0xa6cde33cu, "cMsgAssetSimDRegLWSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimDRegLWSchema::Deliver, 1, cMsgAssetSimDRegLWSchema::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetSimDRegSchema::PublicFields[1] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
};
const Hermes::MessageDef cMsgAssetSimDRegSchema::MessageDefinition = { 0xacc43e74u, "cMsgAssetSimDRegSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimDRegSchema::Deliver, 1, cMsgAssetSimDRegSchema::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetSimLWSchemaLoadComplete::PublicFields[3] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x03056291u, 0x3ba58da1u, 0, 4 },     // unsigned int fRecipeHashName
    { 0x6ce5937cu, 0xc4deac4eu, 0, 8 },     // unsigned __int64 fModelKey
};
const Hermes::MessageDef cMsgAssetSimLWSchemaLoadComplete::MessageDefinition = { 0x66a3a429u, "cMsgAssetSimLWSchemaLoadComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimLWSchemaLoadComplete::Deliver, 3, cMsgAssetSimLWSchemaLoadComplete::PublicFields, 32 };

const EventSys::FieldDef cMsgAssetSimLWSchemaUnloadComplete::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x03056291u, 0x3ba58da1u, 0, 4 },     // unsigned int fRecipeHashName
};
const Hermes::MessageDef cMsgAssetSimLWSchemaUnloadComplete::MessageDefinition = { 0x0bd7258du, "cMsgAssetSimLWSchemaUnloadComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimLWSchemaUnloadComplete::Deliver, 2, cMsgAssetSimLWSchemaUnloadComplete::PublicFields, 24 };

const EventSys::FieldDef cMsgAssetSimRegArena::PublicFields[1] =
{
    { 0x706a0c82u, 0x5dd934c4u, 0, 8 },     // assman::cAssetID fArenaID
};
const Hermes::MessageDef cMsgAssetSimRegArena::MessageDefinition = { 0x401fb250u, "cMsgAssetSimRegArena", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimRegArena::Deliver, 1, cMsgAssetSimRegArena::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetSimRegCollection::PublicFields[1] =
{
    { 0x5fa22283u, 0x949131cbu, 0, 8 },     // assman::cAssetID fCollectionID
};
const Hermes::MessageDef cMsgAssetSimRegCollection::MessageDefinition = { 0xf8e29b80u, "cMsgAssetSimRegCollection", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimRegCollection::Deliver, 1, cMsgAssetSimRegCollection::PublicFields, 16 };

const EventSys::FieldDef cMsgAssetSimRegLWSchema::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x6ce5937cu, 0x0d85b4beu, 0, 8 },     // unsigned __int64 fModelAttribKey
};
const Hermes::MessageDef cMsgAssetSimRegLWSchema::MessageDefinition = { 0x904ce89du, "cMsgAssetSimRegLWSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimRegLWSchema::Deliver, 2, cMsgAssetSimRegLWSchema::PublicFields, 24 };

const EventSys::FieldDef cMsgAssetSimRegSchema::PublicFields[1] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
};
const Hermes::MessageDef cMsgAssetSimRegSchema::MessageDefinition = { 0x4aa0c386u, "cMsgAssetSimRegSchema", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAssetSimRegSchema::Deliver, 1, cMsgAssetSimRegSchema::PublicFields, 16 };

const EventSys::FieldDef cMsgAutoTimeComplete::PublicFields[1] =
{
    { 0x1febe3feu, 0xc4005559u, 0, 4 },     // int fAutoTimerID
};
const Hermes::MessageDef cMsgAutoTimeComplete::MessageDefinition = { 0x8f8368abu, "cMsgAutoTimeComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgAutoTimeComplete::Deliver, 1, cMsgAutoTimeComplete::PublicFields, 12 };

const EventSys::FieldDef cMsgBonesBroken::PublicFields[2] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0xbe853ec4u, 0, 4 },     // int fBonesCount
};
const Hermes::MessageDef cMsgBonesBroken::MessageDefinition = { 0x1e32bc46u, "cMsgBonesBroken", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgBonesBroken::Deliver, 2, cMsgBonesBroken::PublicFields, 16 };

const EventSys::FieldDef cMsgBoundaryTriggered::PublicFields[3] =
{
    { 0x1febe3feu, 0x8ee36a62u, 0, 4 },     // int fBoundaryID
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x199f65efu, 0x7440b41au, 0, 1 },     // bool fInBoundary
};
const Hermes::MessageDef cMsgBoundaryTriggered::MessageDefinition = { 0xf84e02f8u, "cMsgBoundaryTriggered", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgBoundaryTriggered::Deliver, 3, cMsgBoundaryTriggered::PublicFields, 20 };

const EventSys::FieldDef cMsgBrightnessValue::PublicFields[1] =
{
    { 0x8d53823cu, 0x23bb1bfau, 0, 4 },     // float fBrightnessValue
};
const Hermes::MessageDef cMsgBrightnessValue::MessageDefinition = { 0x1ac27549u, "cMsgBrightnessValue", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgBrightnessValue::Deliver, 1, cMsgBrightnessValue::PublicFields, 12 };

const EventSys::FieldDef cMsgCallSpeechEnded::PublicFields[2] =
{
    { 0x2bee7146u, 0xad1d9c35u, 0, 4 },     // Sk8::Audio::eSk8Characters fCharacter
    { 0x1febe3feu, 0x8f14c35eu, 0, 4 },     // int fid
};
const Hermes::MessageDef cMsgCallSpeechEnded::MessageDefinition = { 0xa0ee8c11u, "cMsgCallSpeechEnded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgCallSpeechEnded::Deliver, 2, cMsgCallSpeechEnded::PublicFields, 16 };

const EventSys::FieldDef cMsgCallSpeechStarted::PublicFields[2] =
{
    { 0x2bee7146u, 0xad1d9c35u, 0, 4 },     // Sk8::Audio::eSk8Characters fCharacter
    { 0x1febe3feu, 0x8f14c35eu, 0, 4 },     // int fid
};
const Hermes::MessageDef cMsgCallSpeechStarted::MessageDefinition = { 0x3f14984eu, "cMsgCallSpeechStarted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgCallSpeechStarted::Deliver, 2, cMsgCallSpeechStarted::PublicFields, 16 };

const EventSys::FieldDef cMsgCameramanSpeaking::PublicFields[1] =
{
    { 0x199f65efu, 0xf6473bcdu, 0, 1 },     // bool fIsPlaying
};
const Hermes::MessageDef cMsgCameramanSpeaking::MessageDefinition = { 0xcb07b310u, "cMsgCameramanSpeaking", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgCameramanSpeaking::Deliver, 1, cMsgCameramanSpeaking::PublicFields, 12 };

const EventSys::FieldDef cMsgChallengeAssetLoadComplete::PublicFields[1] =
{
    { 0x6ce5937cu, 0x4eb269b4u, 0, 8 },     // unsigned __int64 fActivityKey
};
const Hermes::MessageDef cMsgChallengeAssetLoadComplete::MessageDefinition = { 0x236a2bd8u, "cMsgChallengeAssetLoadComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgChallengeAssetLoadComplete::Deliver, 1, cMsgChallengeAssetLoadComplete::PublicFields, 16 };

const Hermes::MessageDef cMsgChallengeObjectiveComplete::MessageDefinition = { 0x72a3428bu, "cMsgChallengeObjectiveComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgChallengeObjectiveComplete::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgCheatState::PublicFields[1] =
{
    { 0x199f65efu, 0x62c68816u, 0, 1 },     // bool fCheatState
};
const Hermes::MessageDef cMsgCheatState::MessageDefinition = { 0x4c1cc9f8u, "cMsgCheatState", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgCheatState::Deliver, 1, cMsgCheatState::PublicFields, 12 };

const Hermes::MessageDef cMsgClearDebugStateStack::MessageDefinition = { 0x61de1823u, "cMsgClearDebugStateStack", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgClearDebugStateStack::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgClearSessionMarker::MessageDefinition = { 0x523ed4ccu, "cMsgClearSessionMarker", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgClearSessionMarker::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgControllerInserted::PublicFields[1] =
{
    { 0x1febe3feu, 0xe04821d5u, 0, 4 },     // int fControllerIndex
};
const Hermes::MessageDef cMsgControllerInserted::MessageDefinition = { 0x9c2bd2c5u, "cMsgControllerInserted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgControllerInserted::Deliver, 1, cMsgControllerInserted::PublicFields, 12 };

const EventSys::FieldDef cMsgControllerRemoved::PublicFields[1] =
{
    { 0x1febe3feu, 0xe04821d5u, 0, 4 },     // int fControllerIndex
};
const Hermes::MessageDef cMsgControllerRemoved::MessageDefinition = { 0x80b49fe8u, "cMsgControllerRemoved", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgControllerRemoved::Deliver, 1, cMsgControllerRemoved::PublicFields, 12 };

const Hermes::MessageDef cMsgDebugKill::MessageDefinition = { 0x1a64d6dfu, "cMsgDebugKill", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgDebugKill::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgDebugLose::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgDebugLose::MessageDefinition = { 0x26475eebu, "cMsgDebugLose", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgDebugLose::Deliver, 1, cMsgDebugLose::PublicFields, 12 };

const EventSys::FieldDef cMsgDebugWin::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgDebugWin::MessageDefinition = { 0x244142fau, "cMsgDebugWin", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgDebugWin::Deliver, 1, cMsgDebugWin::PublicFields, 12 };

const EventSys::FieldDef cMsgEnableDirectionIndicator::PublicFields[2] =
{
    { 0x1febe3feu, 0x7abaee6cu, 0, 4 },     // int fMode
    { 0x93833e84u, 0x212295adu, 0, 4 },     // unsigned int fId
};
const Hermes::MessageDef cMsgEnableDirectionIndicator::MessageDefinition = { 0xfe2f11cau, "cMsgEnableDirectionIndicator", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnableDirectionIndicator::Deliver, 2, cMsgEnableDirectionIndicator::PublicFields, 16 };

const Hermes::MessageDef cMsgEnterCaCTime::MessageDefinition = { 0xecfda0a2u, "cMsgEnterCaCTime", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnterCaCTime::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgEnterEncoderTime::PublicFields[3] =
{
    { 0x68221259u, 0xbb48e15bu, 0, 4 },     // unsigned int fStartFrameNumber
    { 0x68221259u, 0xd7354187u, 0, 4 },     // unsigned int fEndFrameNumber
    { 0x1febe3feu, 0x2ffcb666u, 0, 4 },     // int fVideoFrameStride
};
const Hermes::MessageDef cMsgEnterEncoderTime::MessageDefinition = { 0x49feece4u, "cMsgEnterEncoderTime", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnterEncoderTime::Deliver, 3, cMsgEnterEncoderTime::PublicFields, 20 };

const EventSys::FieldDef cMsgEnterFilmReplay::PublicFields[4] =
{
    { 0x68221259u, 0xbb48e15bu, 0, 4 },     // unsigned int fStartFrameNumber
    { 0x68221259u, 0xd7354187u, 0, 4 },     // unsigned int fEndFrameNumber
    { 0x1febe3feu, 0xaa4b7346u, 0, 4 },     // int fAutoTimeID
    { 0x199f65efu, 0xfe6708a6u, 0, 1 },     // bool fIsSecurityFilm
};
const Hermes::MessageDef cMsgEnterFilmReplay::MessageDefinition = { 0x3e580fcau, "cMsgEnterFilmReplay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnterFilmReplay::Deliver, 4, cMsgEnterFilmReplay::PublicFields, 24 };

const Hermes::MessageDef cMsgEnterManualTime::MessageDefinition = { 0xdac0875bu, "cMsgEnterManualTime", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnterManualTime::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgEnterPhotoReplay::PublicFields[5] =
{
    { 0x68221259u, 0xbb48e15bu, 0, 4 },     // unsigned int fStartFrameNumber
    { 0x68221259u, 0xd7354187u, 0, 4 },     // unsigned int fEndFrameNumber
    { 0x1febe3feu, 0xaa4b7346u, 0, 4 },     // int fAutoTimeID
    { 0x8c85ade9u, 0x8e676883u, 0, 44 },    // Sk8::Challenge::tReplayFrameList fReplayFrames
    { 0x8d53823cu, 0x340c8f94u, 0, 4 },     // float fFreezeFrameDelay
};
const Hermes::MessageDef cMsgEnterPhotoReplay::MessageDefinition = { 0x184e4681u, "cMsgEnterPhotoReplay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnterPhotoReplay::Deliver, 5, cMsgEnterPhotoReplay::PublicFields, 68 };

const Hermes::MessageDef cMsgEnterRealTime::MessageDefinition = { 0x7a98f6d1u, "cMsgEnterRealTime", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnterRealTime::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgEnterSecurityReplay::PublicFields[3] =
{
    { 0x68221259u, 0xbb48e15bu, 0, 4 },     // unsigned int fStartFrameNumber
    { 0x68221259u, 0xd7354187u, 0, 4 },     // unsigned int fEndFrameNumber
    { 0x1febe3feu, 0xaa4b7346u, 0, 4 },     // int fAutoTimeID
};
const Hermes::MessageDef cMsgEnterSecurityReplay::MessageDefinition = { 0x36b0f2ceu, "cMsgEnterSecurityReplay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgEnterSecurityReplay::Deliver, 3, cMsgEnterSecurityReplay::PublicFields, 20 };

const EventSys::FieldDef cMsgFEMusicStateChange::PublicFields[1] =
{
    { 0xee088560u, 0xaa67938cu, 0, 4 },     // Sk8::FE::eFEMusicState fFEMusicState
};
const Hermes::MessageDef cMsgFEMusicStateChange::MessageDefinition = { 0x19129ff3u, "cMsgFEMusicStateChange", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFEMusicStateChange::Deliver, 1, cMsgFEMusicStateChange::PublicFields, 12 };

const EventSys::FieldDef cMsgFilmReplayAutoplayFinished::PublicFields[1] =
{
    { 0x199f65efu, 0x0056411fu, 0, 1 },     // bool fFilmReplayFinished
};
const Hermes::MessageDef cMsgFilmReplayAutoplayFinished::MessageDefinition = { 0xf5562738u, "cMsgFilmReplayAutoplayFinished", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFilmReplayAutoplayFinished::Deliver, 1, cMsgFilmReplayAutoplayFinished::PublicFields, 12 };

const Hermes::MessageDef cMsgFilmReplayFinished::MessageDefinition = { 0xb63d4790u, "cMsgFilmReplayFinished", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFilmReplayFinished::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgFinalResultsReady::MessageDefinition = { 0x39ea45fdu, "cMsgFinalResultsReady", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFinalResultsReady::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgFlushDefaultSkaterPres::MessageDefinition = { 0x47625ff9u, "cMsgFlushDefaultSkaterPres", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFlushDefaultSkaterPres::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgFlushSkaterPres::PublicFields[1] =
{
    { 0x199f65efu, 0x5a6c3fe8u, 0, 1 },     // bool fFlushRecipes
};
const Hermes::MessageDef cMsgFlushSkaterPres::MessageDefinition = { 0x3b6c5d61u, "cMsgFlushSkaterPres", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFlushSkaterPres::Deliver, 1, cMsgFlushSkaterPres::PublicFields, 12 };

const Hermes::MessageDef cMsgFreezeFrameDetected::MessageDefinition = { 0xd0563944u, "cMsgFreezeFrameDetected", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFreezeFrameDetected::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgFrontEndTest::PublicFields[1] =
{
    { 0x2431b5e7u, 0xe0495a15u, 0, 4 },     // const char *fFrontEndTestString
};
const Hermes::MessageDef cMsgFrontEndTest::MessageDefinition = { 0xc10e8f7bu, "cMsgFrontEndTest", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFrontEndTest::Deliver, 1, cMsgFrontEndTest::PublicFields, 12 };

const EventSys::FieldDef cMsgFunMeterToggle::PublicFields[1] =
{
    { 0x199f65efu, 0xa99b1ff2u, 0, 1 },     // bool fFunMeterValue
};
const Hermes::MessageDef cMsgFunMeterToggle::MessageDefinition = { 0x1c71a4b6u, "cMsgFunMeterToggle", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgFunMeterToggle::Deliver, 1, cMsgFunMeterToggle::PublicFields, 12 };

const EventSys::FieldDef cMsgGrindCompleted::PublicFields[3] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0xbdc2340eu, 0, 4 },     // int fWipedout
    { 0x8d53823cu, 0x77804747u, 0, 4 },     // float fGrindLength
};
const Hermes::MessageDef cMsgGrindCompleted::MessageDefinition = { 0xabe4b475u, "cMsgGrindCompleted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgGrindCompleted::Deliver, 3, cMsgGrindCompleted::PublicFields, 20 };

const Hermes::MessageDef cMsgHUDComplete::MessageDefinition = { 0x3afb7bb6u, "cMsgHUDComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDComplete::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDContinue::MessageDefinition = { 0x1e053b88u, "cMsgHUDContinue", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDContinue::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDLoaded::MessageDefinition = { 0x03561d20u, "cMsgHUDLoaded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDLoaded::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDNo::MessageDefinition = { 0x4edc56c2u, "cMsgHUDNo", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDNo::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDOverlay::MessageDefinition = { 0x4116db66u, "cMsgHUDOverlay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDOverlay::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDRampSelected::MessageDefinition = { 0x016b6b12u, "cMsgHUDRampSelected", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDRampSelected::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDRequestNIS::MessageDefinition = { 0x47828941u, "cMsgHUDRequestNIS", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDRequestNIS::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDRetry::MessageDefinition = { 0xb17fdd0cu, "cMsgHUDRetry", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDRetry::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDStreetSelected::MessageDefinition = { 0x5e1ae043u, "cMsgHUDStreetSelected", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDStreetSelected::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgHUDYes::MessageDefinition = { 0xe4a8382fu, "cMsgHUDYes", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgHUDYes::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgInputEvent::PublicFields[3] =
{
    { 0xea7e409cu, 0x3c6304c2u, 0, 4 },     // const Sk8::Input::InputSK8 *fInput
    { 0x66324914u, 0x9d5055e2u, 0, 4 },     // Sk8::Input::eInputEvent fInputEvent
    { 0x1febe3feu, 0xe0e5a84fu, 0, 4 },     // int fInputIndex
};
const Hermes::MessageDef cMsgInputEvent::MessageDefinition = { 0x7381d2e7u, "cMsgInputEvent", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgInputEvent::Deliver, 3, cMsgInputEvent::PublicFields, 20 };

const EventSys::FieldDef cMsgInputPattern::PublicFields[3] =
{
    { 0xea7e409cu, 0x3c6304c2u, 0, 4 },     // const Sk8::Input::InputSK8 *fInput
    { 0x0b6f8f4eu, 0x4ffd5644u, 0, 16 },    // Recognizer::Pattern::Match fMatch
    { 0x1febe3feu, 0xe0e5a84fu, 0, 4 },     // int fInputIndex
};
const Hermes::MessageDef cMsgInputPattern::MessageDefinition = { 0x6889aa9bu, "cMsgInputPattern", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgInputPattern::Deliver, 3, cMsgInputPattern::PublicFields, 32 };

const EventSys::FieldDef cMsgInputPatternHeld::PublicFields[2] =
{
    { 0x2431b5e7u, 0x3439004du, 0, 4 },     // const char *fPatternName
    { 0x1febe3feu, 0xe0e5a84fu, 0, 4 },     // int fInputIndex
};
const Hermes::MessageDef cMsgInputPatternHeld::MessageDefinition = { 0x95d81395u, "cMsgInputPatternHeld", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgInputPatternHeld::Deliver, 2, cMsgInputPatternHeld::PublicFields, 16 };

const Hermes::MessageDef cMsgIsCameramanSpeaking::MessageDefinition = { 0xc62c7217u, "cMsgIsCameramanSpeaking", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgIsCameramanSpeaking::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgJuiceReply::PublicFields[6] =
{
    { 0x1febe3feu, 0x2450853bu, 0, 4 },     // int fMsgId
    { 0x35961cb4u, 0x66752fb9u, 0, 4 },     // Juice::JuiceMessaging::eJuiceMessageType fMsgType
    { 0x1febe3feu, 0x7dac0ef4u, 0, 4 },     // int fIntegerValue
    { 0x8d53823cu, 0xdef62470u, 0, 4 },     // float fFloatValue
    { 0x9a7e0224u, 0xbc6bd203u, 0, 255 },   // Juice::JuiceMessaging::JuiceString fStringValue
    { 0x65b31b3bu, 0xb683e9edu, 0, 64 },    // rw::math::vpu::Matrix44Affine fMatrix44AffineValue
};
const Hermes::MessageDef cMsgJuiceReply::MessageDefinition = { 0xdf6c6592u, "cMsgJuiceReply", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgJuiceReply::Deliver, 6, cMsgJuiceReply::PublicFields, 352 };

const EventSys::FieldDef cMsgJuiceToFE::PublicFields[5] =
{
    { 0x1febe3feu, 0x2450853bu, 0, 4 },     // int fMsgId
    { 0x35961cb4u, 0x66752fb9u, 0, 4 },     // Juice::JuiceMessaging::eJuiceMessageType fMsgType
    { 0x65b31b3bu, 0xb683e9edu, 0, 64 },    // rw::math::vpu::Matrix44Affine fMatrix44AffineValue
    { 0x9a7e0224u, 0xbc6bd203u, 0, 255 },   // Juice::JuiceMessaging::JuiceString fStringValue
    { 0x1febe3feu, 0x51bb69b4u, 0, 4 },     // int fIntValue
};
const Hermes::MessageDef cMsgJuiceToFE::MessageDefinition = { 0x85073e21u, "cMsgJuiceToFE", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgJuiceToFE::Deliver, 5, cMsgJuiceToFE::PublicFields, 352 };

const EventSys::FieldDef cMsgJuiceToPres::PublicFields[5] =
{
    { 0x1febe3feu, 0x2450853bu, 0, 4 },     // int fMsgId
    { 0x35961cb4u, 0x66752fb9u, 0, 4 },     // Juice::JuiceMessaging::eJuiceMessageType fMsgType
    { 0x65b31b3bu, 0xb683e9edu, 0, 64 },    // rw::math::vpu::Matrix44Affine fMatrix44AffineValue
    { 0x9a7e0224u, 0xbc6bd203u, 0, 255 },   // Juice::JuiceMessaging::JuiceString fStringValue
    { 0x1febe3feu, 0x51bb69b4u, 0, 4 },     // int fIntValue
};
const Hermes::MessageDef cMsgJuiceToPres::MessageDefinition = { 0xf7d652e2u, "cMsgJuiceToPres", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgJuiceToPres::Deliver, 5, cMsgJuiceToPres::PublicFields, 352 };

const EventSys::FieldDef cMsgJuiceToSim::PublicFields[5] =
{
    { 0x1febe3feu, 0x2450853bu, 0, 4 },     // int fMsgId
    { 0x35961cb4u, 0x66752fb9u, 0, 4 },     // Juice::JuiceMessaging::eJuiceMessageType fMsgType
    { 0x65b31b3bu, 0xb683e9edu, 0, 64 },    // rw::math::vpu::Matrix44Affine fMatrix44AffineValue
    { 0x9a7e0224u, 0xbc6bd203u, 0, 255 },   // Juice::JuiceMessaging::JuiceString fStringValue
    { 0x1febe3feu, 0x51bb69b4u, 0, 4 },     // int fIntValue
};
const Hermes::MessageDef cMsgJuiceToSim::MessageDefinition = { 0x384e65cbu, "cMsgJuiceToSim", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgJuiceToSim::Deliver, 5, cMsgJuiceToSim::PublicFields, 352 };

const EventSys::FieldDef cMsgLineTimerExpired::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgLineTimerExpired::MessageDefinition = { 0x87c41bfau, "cMsgLineTimerExpired", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgLineTimerExpired::Deliver, 1, cMsgLineTimerExpired::PublicFields, 12 };

const EventSys::FieldDef cMsgLineTimerStarted::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgLineTimerStarted::MessageDefinition = { 0x49f84dd6u, "cMsgLineTimerStarted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgLineTimerStarted::Deliver, 1, cMsgLineTimerStarted::PublicFields, 12 };

const Hermes::MessageDef cMsgLoadingComplete::MessageDefinition = { 0xa677c499u, "cMsgLoadingComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgLoadingComplete::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgLocalSkaterChanged::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgLocalSkaterChanged::MessageDefinition = { 0x7d7699b8u, "cMsgLocalSkaterChanged", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgLocalSkaterChanged::Deliver, 1, cMsgLocalSkaterChanged::PublicFields, 12 };

const EventSys::FieldDef cMsgLocationAdded::PublicFields[2] =
{
    { 0x82983344u, 0xfecdb3b2u, 0, 16 },    // rw::math::vpu::Vector3 fPosition
    { 0x1febe3feu, 0x45ba16f3u, 0, 4 },     // int fhashname
};
const Hermes::MessageDef cMsgLocationAdded::MessageDefinition = { 0x88a2da98u, "cMsgLocationAdded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgLocationAdded::Deliver, 2, cMsgLocationAdded::PublicFields, 48 };

const EventSys::FieldDef cMsgLocationRemoved::PublicFields[1] =
{
    { 0x93833e84u, 0x1518aec7u, 0, 4 },     // unsigned int fHashName
};
const Hermes::MessageDef cMsgLocationRemoved::MessageDefinition = { 0x1a31b406u, "cMsgLocationRemoved", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgLocationRemoved::Deliver, 1, cMsgLocationRemoved::PublicFields, 12 };

const EventSys::FieldDef cMsgManualCompleted::PublicFields[3] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0xbdc2340eu, 0, 4 },     // int fWipedout
    { 0x8d53823cu, 0xfa60dcc4u, 0, 4 },     // float fManualLength
};
const Hermes::MessageDef cMsgManualCompleted::MessageDefinition = { 0x3df1c471u, "cMsgManualCompleted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgManualCompleted::Deliver, 3, cMsgManualCompleted::PublicFields, 20 };

const EventSys::FieldDef cMsgManualTimeControllerState::PublicFields[1] =
{
    { 0x1250104eu, 0x14168402u, 0, 4 },     // Sk8::ManualTimeController::eManualTimeControlState fState
};
const Hermes::MessageDef cMsgManualTimeControllerState::MessageDefinition = { 0x03fcff70u, "cMsgManualTimeControllerState", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgManualTimeControllerState::Deliver, 1, cMsgManualTimeControllerState::PublicFields, 12 };

const EventSys::FieldDef cMsgManualTimeCurrentFrame::PublicFields[1] =
{
    { 0x68221259u, 0x3d552cdau, 0, 4 },     // unsigned int fCurrentFrame
};
const Hermes::MessageDef cMsgManualTimeCurrentFrame::MessageDefinition = { 0x331ad2d3u, "cMsgManualTimeCurrentFrame", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgManualTimeCurrentFrame::Deliver, 1, cMsgManualTimeCurrentFrame::PublicFields, 12 };

const EventSys::FieldDef cMsgManualTimeStartEndFrames::PublicFields[2] =
{
    { 0x68221259u, 0xd91d84eeu, 0, 4 },     // unsigned int fStartFrame
    { 0x68221259u, 0x0ce7ebb7u, 0, 4 },     // unsigned int fEndFrame
};
const Hermes::MessageDef cMsgManualTimeStartEndFrames::MessageDefinition = { 0xfe5f4951u, "cMsgManualTimeStartEndFrames", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgManualTimeStartEndFrames::Deliver, 2, cMsgManualTimeStartEndFrames::PublicFields, 16 };

const EventSys::FieldDef cMsgMarkerReset::PublicFields[3] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0x14de7f0eu, 0, 4 },     // int fChallengeType
    { 0x1febe3feu, 0xa1766be8u, 0, 4 },     // int fMarkerState
};
const Hermes::MessageDef cMsgMarkerReset::MessageDefinition = { 0xf8d0df8au, "cMsgMarkerReset", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgMarkerReset::Deliver, 3, cMsgMarkerReset::PublicFields, 20 };

const EventSys::FieldDef cMsgMissionKeyChange::PublicFields[1] =
{
    { 0x6ce5937cu, 0xa48b9c1au, 0, 8 },     // unsigned __int64 fAttribKey
};
const Hermes::MessageDef cMsgMissionKeyChange::MessageDefinition = { 0x376198b8u, "cMsgMissionKeyChange", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgMissionKeyChange::Deliver, 1, cMsgMissionKeyChange::PublicFields, 16 };

const EventSys::FieldDef cMsgMorphAsset::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x48d1e751u, 0x030d2fa7u, 0, 100 },   // Sk8::tMorphInfo fvMorphInfo
};
const Hermes::MessageDef cMsgMorphAsset::MessageDefinition = { 0x3252d251u, "cMsgMorphAsset", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgMorphAsset::Deliver, 2, cMsgMorphAsset::PublicFields, 120 };

const EventSys::FieldDef cMsgMorphAssetPres::PublicFields[1] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
};
const Hermes::MessageDef cMsgMorphAssetPres::MessageDefinition = { 0x0961fe3bu, "cMsgMorphAssetPres", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgMorphAssetPres::Deliver, 1, cMsgMorphAssetPres::PublicFields, 16 };

const EventSys::FieldDef cMsgNISChallengeCameraInfo::PublicFields[7] =
{
    { 0x8d53823cu, 0xb771693fu, 0, 4 },     // float fPosX
    { 0x8d53823cu, 0x6f2adaffu, 0, 4 },     // float fPosY
    { 0x8d53823cu, 0x308dbe34u, 0, 4 },     // float fPosZ
    { 0x8d53823cu, 0x72aff9deu, 0, 4 },     // float fDirX
    { 0x8d53823cu, 0xd91ebe8fu, 0, 4 },     // float fDirY
    { 0x8d53823cu, 0xda01092bu, 0, 4 },     // float fDirZ
    { 0x8d53823cu, 0x55562257u, 0, 4 },     // float fFOV
};
const Hermes::MessageDef cMsgNISChallengeCameraInfo::MessageDefinition = { 0xf4cf0f81u, "cMsgNISChallengeCameraInfo", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISChallengeCameraInfo::Deliver, 7, cMsgNISChallengeCameraInfo::PublicFields, 36 };

const EventSys::FieldDef cMsgNISChallengeNotify::PublicFields[1] =
{
    { 0x1febe3feu, 0x16262bdcu, 0, 4 },     // int fNotificationID
};
const Hermes::MessageDef cMsgNISChallengeNotify::MessageDefinition = { 0x95c091d3u, "cMsgNISChallengeNotify", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISChallengeNotify::Deliver, 1, cMsgNISChallengeNotify::PublicFields, 12 };

const Hermes::MessageDef cMsgNISComplete::MessageDefinition = { 0xc2d14440u, "cMsgNISComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISComplete::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgNISEnterBasic::PublicFields[2] =
{
    { 0x1febe3feu, 0xa450a125u, 0, 4 },     // int fSceneType
    { 0x2431b5e7u, 0xb31b34acu, 0, 4 },     // const char *fSceneName
};
const Hermes::MessageDef cMsgNISEnterBasic::MessageDefinition = { 0x70779205u, "cMsgNISEnterBasic", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISEnterBasic::Deliver, 2, cMsgNISEnterBasic::PublicFields, 16 };

const EventSys::FieldDef cMsgNISEnterReplay::PublicFields[4] =
{
    { 0x1febe3feu, 0xa450a125u, 0, 4 },     // int fSceneType
    { 0x2431b5e7u, 0xb31b34acu, 0, 4 },     // const char *fSceneName
    { 0x68221259u, 0xbb48e15bu, 0, 4 },     // unsigned int fStartFrameNumber
    { 0x68221259u, 0xd7354187u, 0, 4 },     // unsigned int fEndFrameNumber
};
const Hermes::MessageDef cMsgNISEnterReplay::MessageDefinition = { 0x01ad5d91u, "cMsgNISEnterReplay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISEnterReplay::Deliver, 4, cMsgNISEnterReplay::PublicFields, 24 };

const EventSys::FieldDef cMsgNISFEEvent::PublicFields[1] =
{
    { 0x1febe3feu, 0xb13c18f6u, 0, 4 },     // int fID
};
const Hermes::MessageDef cMsgNISFEEvent::MessageDefinition = { 0x4eb59f71u, "cMsgNISFEEvent", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISFEEvent::Deliver, 1, cMsgNISFEEvent::PublicFields, 12 };

const Hermes::MessageDef cMsgNISFEGo::MessageDefinition = { 0x5e51f32eu, "cMsgNISFEGo", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISFEGo::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgNISFENotify::PublicFields[1] =
{
    { 0x1febe3feu, 0x16262bdcu, 0, 4 },     // int fNotificationID
};
const Hermes::MessageDef cMsgNISFENotify::MessageDefinition = { 0xf233ecf8u, "cMsgNISFENotify", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISFENotify::Deliver, 1, cMsgNISFENotify::PublicFields, 12 };

const Hermes::MessageDef cMsgNISFEPopState::MessageDefinition = { 0xb0496666u, "cMsgNISFEPopState", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISFEPopState::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgNISFEPreloaded::MessageDefinition = { 0xe2da931fu, "cMsgNISFEPreloaded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISFEPreloaded::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgNISFEPushState::PublicFields[1] =
{
    { 0x199f65efu, 0xf0ae5c2du, 0, 1 },     // bool fLoadScreenRequired
};
const Hermes::MessageDef cMsgNISFEPushState::MessageDefinition = { 0xe93a2220u, "cMsgNISFEPushState", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISFEPushState::Deliver, 1, cMsgNISFEPushState::PublicFields, 12 };

const EventSys::FieldDef cMsgNISFERequestPreload::PublicFields[1] =
{
    { 0x0f84893du, 0x56b0e15eu, 0, 16 },    // Sk8::Scene::SceneOverlayUsage_t fSceneOverlayUsage
};
const Hermes::MessageDef cMsgNISFERequestPreload::MessageDefinition = { 0x77645b8fu, "cMsgNISFERequestPreload", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISFERequestPreload::Deliver, 1, cMsgNISFERequestPreload::PublicFields, 24 };

const Hermes::MessageDef cMsgNISKill::MessageDefinition = { 0xf0653c9cu, "cMsgNISKill", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISKill::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgNISLoadFinish::MessageDefinition = { 0xe22faff7u, "cMsgNISLoadFinish", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISLoadFinish::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgNISLoadStart::MessageDefinition = { 0x163a1d81u, "cMsgNISLoadStart", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISLoadStart::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgNISMgrComplete::MessageDefinition = { 0x62f1478bu, "cMsgNISMgrComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISMgrComplete::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgNISMgrICEMode::PublicFields[1] =
{
    { 0x199f65efu, 0x14168402u, 0, 1 },     // bool fState
};
const Hermes::MessageDef cMsgNISMgrICEMode::MessageDefinition = { 0xa3088244u, "cMsgNISMgrICEMode", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISMgrICEMode::Deliver, 1, cMsgNISMgrICEMode::PublicFields, 12 };

const EventSys::FieldDef cMsgNISPhotoSelect::PublicFields[1] =
{
    { 0x1febe3feu, 0x8145c31bu, 0, 4 },     // int fPhotoIndex
};
const Hermes::MessageDef cMsgNISPhotoSelect::MessageDefinition = { 0x59aa95d5u, "cMsgNISPhotoSelect", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISPhotoSelect::Deliver, 1, cMsgNISPhotoSelect::PublicFields, 12 };

const EventSys::FieldDef cMsgNISSetup::PublicFields[2] =
{
    { 0x1febe3feu, 0xa450a125u, 0, 4 },     // int fSceneType
    { 0x2431b5e7u, 0xb31b34acu, 0, 4 },     // const char *fSceneName
};
const Hermes::MessageDef cMsgNISSetup::MessageDefinition = { 0xa77175c4u, "cMsgNISSetup", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISSetup::Deliver, 2, cMsgNISSetup::PublicFields, 16 };

const Hermes::MessageDef cMsgNISSkip::MessageDefinition = { 0x72dae530u, "cMsgNISSkip", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISSkip::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgNISSubtitle::PublicFields[1] =
{
    { 0x93833e84u, 0xf6344711u, 0, 4 },     // unsigned int fSubtitleHash
};
const Hermes::MessageDef cMsgNISSubtitle::MessageDefinition = { 0x92cf84c3u, "cMsgNISSubtitle", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISSubtitle::Deliver, 1, cMsgNISSubtitle::PublicFields, 12 };

const EventSys::FieldDef cMsgNISTimeSelect::PublicFields[1] =
{
    { 0x8d53823cu, 0xe0e224adu, 0, 4 },     // float fSeconds
};
const Hermes::MessageDef cMsgNISTimeSelect::MessageDefinition = { 0x74cd526au, "cMsgNISTimeSelect", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNISTimeSelect::Deliver, 1, cMsgNISTimeSelect::PublicFields, 12 };

const Hermes::MessageDef cMsgNPCSkaterKnockedDown::MessageDefinition = { 0xf0d28c4au, "cMsgNPCSkaterKnockedDown", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgNPCSkaterKnockedDown::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgOpenDemoUploadPhotoPopup::PublicFields[1] =
{
    { 0x199f65efu, 0x58b4a439u, 0, 1 },     // bool fOpenDemoPopup
};
const Hermes::MessageDef cMsgOpenDemoUploadPhotoPopup::MessageDefinition = { 0x6327ac6cu, "cMsgOpenDemoUploadPhotoPopup", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgOpenDemoUploadPhotoPopup::Deliver, 1, cMsgOpenDemoUploadPhotoPopup::PublicFields, 12 };

const EventSys::FieldDef cMsgOpenMaxMediaPopup::PublicFields[1] =
{
    { 0x1febe3feu, 0xd0f03aa5u, 0, 4 },     // int fMediaType
};
const Hermes::MessageDef cMsgOpenMaxMediaPopup::MessageDefinition = { 0xf23f0d21u, "cMsgOpenMaxMediaPopup", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgOpenMaxMediaPopup::Deliver, 1, cMsgOpenMaxMediaPopup::PublicFields, 12 };

const Hermes::MessageDef cMsgOpenUnlockCoverageOverlay::MessageDefinition = { 0xe3d86340u, "cMsgOpenUnlockCoverageOverlay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgOpenUnlockCoverageOverlay::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgOpenUnlockOverlay::MessageDefinition = { 0xa0c15d93u, "cMsgOpenUnlockOverlay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgOpenUnlockOverlay::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgOutOfBoundaryAmount::PublicFields[1] =
{
    { 0x8d53823cu, 0xc13a7d83u, 0, 4 },     // float fNormalizedAmount
};
const Hermes::MessageDef cMsgOutOfBoundaryAmount::MessageDefinition = { 0xa5be2e3bu, "cMsgOutOfBoundaryAmount", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgOutOfBoundaryAmount::Deliver, 1, cMsgOutOfBoundaryAmount::PublicFields, 12 };

const EventSys::FieldDef cMsgPauseSim::PublicFields[2] =
{
    { 0x1febe3feu, 0xf0cd92a9u, 0, 4 },     // int fPauseOn
    { 0x31e31c38u, 0xc5354c32u, 0, 4 },     // Sk8::ePauseState fPauseState
};
const Hermes::MessageDef cMsgPauseSim::MessageDefinition = { 0xddc8c41au, "cMsgPauseSim", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPauseSim::Deliver, 2, cMsgPauseSim::PublicFields, 16 };

const Hermes::MessageDef cMsgPhotographerKnockedDown::MessageDefinition = { 0xfe38c363u, "cMsgPhotographerKnockedDown", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPhotographerKnockedDown::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgPhotoReplayComplete::PublicFields[1] =
{
    { 0x1febe3feu, 0x9b7a5a99u, 0, 4 },     // int fPhotoReplayID
};
const Hermes::MessageDef cMsgPhotoReplayComplete::MessageDefinition = { 0x65e65c20u, "cMsgPhotoReplayComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPhotoReplayComplete::Deliver, 1, cMsgPhotoReplayComplete::PublicFields, 12 };

const EventSys::FieldDef cMsgPinPlayer::PublicFields[1] =
{
    { 0x199f65efu, 0x4a346624u, 0, 1 },     // bool fPin
};
const Hermes::MessageDef cMsgPinPlayer::MessageDefinition = { 0x7949dac1u, "cMsgPinPlayer", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPinPlayer::Deliver, 1, cMsgPinPlayer::PublicFields, 12 };

const EventSys::FieldDef cMsgPlayerDisconnected::PublicFields[1] =
{
    { 0x1febe3feu, 0x5603a048u, 0, 4 },     // int fPlayerIndex
};
const Hermes::MessageDef cMsgPlayerDisconnected::MessageDefinition = { 0xae2b908eu, "cMsgPlayerDisconnected", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPlayerDisconnected::Deliver, 1, cMsgPlayerDisconnected::PublicFields, 12 };

const EventSys::FieldDef cMsgPlayerRadiusEnter::PublicFields[2] =
{
    { 0x8d53823cu, 0xd62efdccu, 0, 4 },     // float fDistance
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgPlayerRadiusEnter::MessageDefinition = { 0xe84a37deu, "cMsgPlayerRadiusEnter", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPlayerRadiusEnter::Deliver, 2, cMsgPlayerRadiusEnter::PublicFields, 16 };

const EventSys::FieldDef cMsgPlayerRadiusExit::PublicFields[2] =
{
    { 0x8d53823cu, 0xd62efdccu, 0, 4 },     // float fDistance
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgPlayerRadiusExit::MessageDefinition = { 0x77d22733u, "cMsgPlayerRadiusExit", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPlayerRadiusExit::Deliver, 2, cMsgPlayerRadiusExit::PublicFields, 16 };

const EventSys::FieldDef cMsgPlayMenuSound::PublicFields[1] =
{
    { 0x1febe3feu, 0xb13c18f6u, 0, 4 },     // int fID
};
const Hermes::MessageDef cMsgPlayMenuSound::MessageDefinition = { 0x34ff4a33u, "cMsgPlayMenuSound", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPlayMenuSound::Deliver, 1, cMsgPlayMenuSound::PublicFields, 12 };

const EventSys::FieldDef cMsgPlayMissionSFX::PublicFields[2] =
{
    { 0x1febe3feu, 0x22ec8725u, 0, 4 },     // int fSFX
    { 0x6ce5937cu, 0xb13c18f6u, 0, 8 },     // unsigned __int64 fID
};
const Hermes::MessageDef cMsgPlayMissionSFX::MessageDefinition = { 0xe6170a35u, "cMsgPlayMissionSFX", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPlayMissionSFX::Deliver, 2, cMsgPlayMissionSFX::PublicFields, 24 };

const EventSys::FieldDef cMsgPlayMissionSpeech::PublicFields[3] =
{
    { 0x2bee7146u, 0xad1d9c35u, 0, 4 },     // Sk8::Audio::eSk8Characters fCharacter
    { 0x1febe3feu, 0xb13c18f6u, 0, 4 },     // int fID
    { 0x1febe3feu, 0xb32cd24fu, 0, 4 },     // int fAdditionalParameter
};
const Hermes::MessageDef cMsgPlayMissionSpeech::MessageDefinition = { 0x9703d2a4u, "cMsgPlayMissionSpeech", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPlayMissionSpeech::Deliver, 3, cMsgPlayMissionSpeech::PublicFields, 20 };

const EventSys::FieldDef cMsgPlayShoptalkSpeech::PublicFields[2] =
{
    { 0xa93a8d7bu, 0xab72fb8du, 0, 4 },     // SPCHSK8Type_Main_Cast_Context fContext
    { 0x1febe3feu, 0x19084dd4u, 0, 4 },     // int fRank
};
const Hermes::MessageDef cMsgPlayShoptalkSpeech::MessageDefinition = { 0xf5b4b79eu, "cMsgPlayShoptalkSpeech", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPlayShoptalkSpeech::Deliver, 2, cMsgPlayShoptalkSpeech::PublicFields, 16 };

const EventSys::FieldDef cMsgPointsAwarded::PublicFields[2] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0x2bed93d7u, 0, 4 },     // int fScore
};
const Hermes::MessageDef cMsgPointsAwarded::MessageDefinition = { 0x071de273u, "cMsgPointsAwarded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPointsAwarded::Deliver, 2, cMsgPointsAwarded::PublicFields, 16 };

const Hermes::MessageDef cMsgPostChallengeDisplayExit::MessageDefinition = { 0x6dd2e3c4u, "cMsgPostChallengeDisplayExit", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPostChallengeDisplayExit::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgPowerslideCompleted::PublicFields[3] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0xbdc2340eu, 0, 4 },     // int fWipedout
    { 0x8d53823cu, 0xe7f94159u, 0, 4 },     // float fPowerslideLength
};
const Hermes::MessageDef cMsgPowerslideCompleted::MessageDefinition = { 0x79ec5b36u, "cMsgPowerslideCompleted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPowerslideCompleted::Deliver, 3, cMsgPowerslideCompleted::PublicFields, 20 };

const EventSys::FieldDef cMsgPresentationTransitionComplete::PublicFields[2] =
{
    { 0x6a14a13bu, 0x6f1d1e6cu, 0, 4 },     // Sk8::eVisualTransitionType fVisualTransitionType
    { 0xf3fe75a9u, 0xf0001e00u, 0, 4 },     // Sk8::eVisualTransitionDirection fVisualTransitionDirection
};
const Hermes::MessageDef cMsgPresentationTransitionComplete::MessageDefinition = { 0x4e444d11u, "cMsgPresentationTransitionComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPresentationTransitionComplete::Deliver, 2, cMsgPresentationTransitionComplete::PublicFields, 16 };

const EventSys::FieldDef cMsgPresentationTransitionStart::PublicFields[2] =
{
    { 0x6a14a13bu, 0x6f1d1e6cu, 0, 4 },     // Sk8::eVisualTransitionType fVisualTransitionType
    { 0xf3fe75a9u, 0xf0001e00u, 0, 4 },     // Sk8::eVisualTransitionDirection fVisualTransitionDirection
};
const Hermes::MessageDef cMsgPresentationTransitionStart::MessageDefinition = { 0x5d08e80au, "cMsgPresentationTransitionStart", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPresentationTransitionStart::Deliver, 2, cMsgPresentationTransitionStart::PublicFields, 16 };

const Hermes::MessageDef cMsgPresGameLoad::MessageDefinition = { 0x6b320d8fu, "cMsgPresGameLoad", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPresGameLoad::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgPresGameUnload::MessageDefinition = { 0x4b58eb8fu, "cMsgPresGameUnload", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPresGameUnload::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgPresIsInReplay::PublicFields[1] =
{
    { 0x199f65efu, 0x7eb9074bu, 0, 1 },     // bool fPresIsInReplay
};
const Hermes::MessageDef cMsgPresIsInReplay::MessageDefinition = { 0x99f5b31bu, "cMsgPresIsInReplay", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgPresIsInReplay::Deliver, 1, cMsgPresIsInReplay::PublicFields, 12 };

const EventSys::FieldDef cMsgProgressActionDone::PublicFields[1] =
{
    { 0x1febe3feu, 0xa6c60fdbu, 0, 4 },     // int fType
};
const Hermes::MessageDef cMsgProgressActionDone::MessageDefinition = { 0x87efa9c6u, "cMsgProgressActionDone", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgProgressActionDone::Deliver, 1, cMsgProgressActionDone::PublicFields, 12 };

const EventSys::FieldDef cMsgProgressDoBoardSponsor::PublicFields[1] =
{
    { 0x1febe3feu, 0xa6c60fdbu, 0, 4 },     // int fType
};
const Hermes::MessageDef cMsgProgressDoBoardSponsor::MessageDefinition = { 0xfa74f2f9u, "cMsgProgressDoBoardSponsor", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgProgressDoBoardSponsor::Deliver, 1, cMsgProgressDoBoardSponsor::PublicFields, 12 };

const EventSys::FieldDef cMsgProxyUpdate::PublicFields[4] =
{
    { 0x8d53823cu, 0x4d942a7du, 0, 4 },     // float fX1
    { 0x8d53823cu, 0x88b46682u, 0, 4 },     // float fX2
    { 0x8d53823cu, 0xc570ff87u, 0, 4 },     // float fZ1
    { 0x8d53823cu, 0x0bdaf221u, 0, 4 },     // float fZ2
};
const Hermes::MessageDef cMsgProxyUpdate::MessageDefinition = { 0x6803a99fu, "cMsgProxyUpdate", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgProxyUpdate::Deliver, 4, cMsgProxyUpdate::PublicFields, 24 };

const EventSys::FieldDef cMsgRecipeLoaded::PublicFields[1] =
{
    { 0x706a0c82u, 0x43b5ed53u, 0, 8 },     // assman::cAssetID fAssetID
};
const Hermes::MessageDef cMsgRecipeLoaded::MessageDefinition = { 0x7d6c6abdu, "cMsgRecipeLoaded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRecipeLoaded::Deliver, 1, cMsgRecipeLoaded::PublicFields, 16 };

const Hermes::MessageDef cMsgReevaluatePrereqActivities::MessageDefinition = { 0x60630046u, "cMsgReevaluatePrereqActivities", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgReevaluatePrereqActivities::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgRemoveCharacter::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x1febe3feu, 0x7c20b57bu, 0, 4 },     // int fCommand
};
const Hermes::MessageDef cMsgRemoveCharacter::MessageDefinition = { 0xe489e573u, "cMsgRemoveCharacter", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRemoveCharacter::Deliver, 2, cMsgRemoveCharacter::PublicFields, 24 };

const EventSys::FieldDef cMsgRemoveDebugBEStateStack::PublicFields[1] =
{
    { 0x72261f69u, 0xeb385264u, 0, 12 },    // Sk8::FE::BEStateDebug fBEStateDebug
};
const Hermes::MessageDef cMsgRemoveDebugBEStateStack::MessageDefinition = { 0x02c84e73u, "cMsgRemoveDebugBEStateStack", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRemoveDebugBEStateStack::Deliver, 1, cMsgRemoveDebugBEStateStack::PublicFields, 20 };

const EventSys::FieldDef cMsgRemoveDebugFEScreenStack::PublicFields[1] =
{
    { 0xc67fff5cu, 0xb98bed0bu, 0, 128 },   // Sk8::FE::FEString fScreenName
};
const Hermes::MessageDef cMsgRemoveDebugFEScreenStack::MessageDefinition = { 0x27fba78du, "cMsgRemoveDebugFEScreenStack", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRemoveDebugFEScreenStack::Deliver, 1, cMsgRemoveDebugFEScreenStack::PublicFields, 136 };

const EventSys::FieldDef cMsgRenderAndMorphCharacter::PublicFields[5] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x48d1e751u, 0x710394bcu, 0, 100 },   // Sk8::tMorphInfo fvMorphInfoHead
    { 0x48d1e751u, 0x2f7b4f48u, 0, 100 },   // Sk8::tMorphInfo fvMorphInfoBody
    { 0x19bf464bu, 0x4783959fu, 0, 64 },    // rw::math::vpu::Matrix44 fTransformation
    { 0x1febe3feu, 0x37803aa6u, 0, 4 },     // int fCmd
};
const Hermes::MessageDef cMsgRenderAndMorphCharacter::MessageDefinition = { 0x21c424c5u, "cMsgRenderAndMorphCharacter", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRenderAndMorphCharacter::Deliver, 5, cMsgRenderAndMorphCharacter::PublicFields, 304 };

const EventSys::FieldDef cMsgRenderCharacter::PublicFields[4] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x16b03a32u, 0x801c08ffu, 0, 4 },     // Sk8::eRecipeType fRecipeType
    { 0x19bf464bu, 0x4783959fu, 0, 64 },    // rw::math::vpu::Matrix44 fTransformation
    { 0x947e6a80u, 0x7c20b57bu, 0, 4 },     // Sk8::eCommand fCommand
};
const Hermes::MessageDef cMsgRenderCharacter::MessageDefinition = { 0x60952cfcu, "cMsgRenderCharacter", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRenderCharacter::Deliver, 4, cMsgRenderCharacter::PublicFields, 112 };

const EventSys::FieldDef cMsgRenderingPhotoStorageComplete::PublicFields[1] =
{
    { 0x199f65efu, 0x74855bdbu, 0, 1 },     // bool fPhotoStorageComplete
};
const Hermes::MessageDef cMsgRenderingPhotoStorageComplete::MessageDefinition = { 0xd442f580u, "cMsgRenderingPhotoStorageComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRenderingPhotoStorageComplete::Deliver, 1, cMsgRenderingPhotoStorageComplete::PublicFields, 12 };

const EventSys::FieldDef cMsgReplaySetManualTCInput::PublicFields[1] =
{
    { 0x199f65efu, 0x249253b1u, 0, 1 },     // bool fbTimeControllerEnabled
};
const Hermes::MessageDef cMsgReplaySetManualTCInput::MessageDefinition = { 0xb132fe30u, "cMsgReplaySetManualTCInput", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgReplaySetManualTCInput::Deliver, 1, cMsgReplaySetManualTCInput::PublicFields, 12 };

const EventSys::FieldDef cMsgReplaySetReplaySelection::PublicFields[3] =
{
    { 0x54e13373u, 0x9b228266u, 0, 4 },     // Sk8::BE::eSk8_REPLAYEFFECT_TYPES fEffect
    { 0x1febe3feu, 0x8ff62f67u, 0, 4 },     // int fValue
    { 0x199f65efu, 0xeb4ea465u, 0, 1 },     // bool fSelectionModeEnabled
};
const Hermes::MessageDef cMsgReplaySetReplaySelection::MessageDefinition = { 0xa1f8dcacu, "cMsgReplaySetReplaySelection", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgReplaySetReplaySelection::Deliver, 3, cMsgReplaySetReplaySelection::PublicFields, 20 };

const EventSys::FieldDef cMsgRequestCull::PublicFields[1] =
{
    { 0x093cda30u, 0xc75f9514u, 0, 4 },     // Sk8::ILivingEntity *fEntity
};
const Hermes::MessageDef cMsgRequestCull::MessageDefinition = { 0x3bdc78bcu, "cMsgRequestCull", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRequestCull::Deliver, 1, cMsgRequestCull::PublicFields, 12 };

const EventSys::FieldDef cMsgRestartChallenge::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgRestartChallenge::MessageDefinition = { 0x1cfe4364u, "cMsgRestartChallenge", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRestartChallenge::Deliver, 1, cMsgRestartChallenge::PublicFields, 12 };

const EventSys::FieldDef cMsgRumble::PublicFields[4] =
{
    { 0x8d53823cu, 0xaa9be890u, 0, 4 },     // float fLowFrequency
    { 0x8d53823cu, 0x00dccfe5u, 0, 4 },     // float fHighFrequency
    { 0x8d53823cu, 0x320dd715u, 0, 4 },     // float fDecayRate
    { 0x1febe3feu, 0xc3f9f277u, 0, 4 },     // int fPlayerId
};
const Hermes::MessageDef cMsgRumble::MessageDefinition = { 0x406c8867u, "cMsgRumble", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRumble::Deliver, 4, cMsgRumble::PublicFields, 24 };

const EventSys::FieldDef cMsgRumbleChannel::PublicFields[5] =
{
    { 0x8d53823cu, 0xaa9be890u, 0, 4 },     // float fLowFrequency
    { 0x8d53823cu, 0x00dccfe5u, 0, 4 },     // float fHighFrequency
    { 0x8d53823cu, 0x320dd715u, 0, 4 },     // float fDecayRate
    { 0x1febe3feu, 0x94cf8ea9u, 0, 4 },     // int fChannel
    { 0x1febe3feu, 0xc3f9f277u, 0, 4 },     // int fPlayerId
};
const Hermes::MessageDef cMsgRumbleChannel::MessageDefinition = { 0xf59b596fu, "cMsgRumbleChannel", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRumbleChannel::Deliver, 5, cMsgRumbleChannel::PublicFields, 28 };

const EventSys::FieldDef cMsgRumbleReset::PublicFields[1] =
{
    { 0x199f65efu, 0x39583e47u, 0, 1 },     // bool fReset
};
const Hermes::MessageDef cMsgRumbleReset::MessageDefinition = { 0xd82ebcf6u, "cMsgRumbleReset", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRumbleReset::Deliver, 1, cMsgRumbleReset::PublicFields, 12 };

const EventSys::FieldDef cMsgRumbleState::PublicFields[1] =
{
    { 0x199f65efu, 0x3192136du, 0, 1 },     // bool fEnabledState
};
const Hermes::MessageDef cMsgRumbleState::MessageDefinition = { 0xb40f549cu, "cMsgRumbleState", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgRumbleState::Deliver, 1, cMsgRumbleState::PublicFields, 12 };

const EventSys::FieldDef cMsgSceneCharacterAssetLoaded::PublicFields[1] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
};
const Hermes::MessageDef cMsgSceneCharacterAssetLoaded::MessageDefinition = { 0xcb1245dbu, "cMsgSceneCharacterAssetLoaded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSceneCharacterAssetLoaded::Deliver, 1, cMsgSceneCharacterAssetLoaded::PublicFields, 16 };

const EventSys::FieldDef cMsgSecurityCaught::PublicFields[1] =
{
    { 0x1febe3feu, 0xb13c18f6u, 0, 4 },     // int fID
};
const Hermes::MessageDef cMsgSecurityCaught::MessageDefinition = { 0xe5971816u, "cMsgSecurityCaught", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSecurityCaught::Deliver, 1, cMsgSecurityCaught::PublicFields, 12 };

const EventSys::FieldDef cMsgSecurityEnterNoSkate::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgSecurityEnterNoSkate::MessageDefinition = { 0xbebf72f8u, "cMsgSecurityEnterNoSkate", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSecurityEnterNoSkate::Deliver, 1, cMsgSecurityEnterNoSkate::PublicFields, 12 };

const EventSys::FieldDef cMsgSecurityExitNoSkate::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgSecurityExitNoSkate::MessageDefinition = { 0x3b6d3fd6u, "cMsgSecurityExitNoSkate", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSecurityExitNoSkate::Deliver, 1, cMsgSecurityExitNoSkate::PublicFields, 12 };

const EventSys::FieldDef cMsgSecurityGaveUp::PublicFields[1] =
{
    { 0x1febe3feu, 0xb13c18f6u, 0, 4 },     // int fID
};
const Hermes::MessageDef cMsgSecurityGaveUp::MessageDefinition = { 0x5f1eaa2bu, "cMsgSecurityGaveUp", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSecurityGaveUp::Deliver, 1, cMsgSecurityGaveUp::PublicFields, 12 };

const EventSys::FieldDef cMsgSecurityKnockedDown::PublicFields[1] =
{
    { 0x1febe3feu, 0xb13c18f6u, 0, 4 },     // int fID
};
const Hermes::MessageDef cMsgSecurityKnockedDown::MessageDefinition = { 0x88c76dfau, "cMsgSecurityKnockedDown", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSecurityKnockedDown::Deliver, 1, cMsgSecurityKnockedDown::PublicFields, 12 };

const EventSys::FieldDef cMsgSecurityReplayComplete::PublicFields[1] =
{
    { 0x1febe3feu, 0xf50f4f38u, 0, 4 },     // int fSecurityReplayID
};
const Hermes::MessageDef cMsgSecurityReplayComplete::MessageDefinition = { 0x195854a5u, "cMsgSecurityReplayComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSecurityReplayComplete::Deliver, 1, cMsgSecurityReplayComplete::PublicFields, 12 };

const EventSys::FieldDef cMsgSecuritySpotted::PublicFields[1] =
{
    { 0x1febe3feu, 0xb13c18f6u, 0, 4 },     // int fID
};
const Hermes::MessageDef cMsgSecuritySpotted::MessageDefinition = { 0xf566ff27u, "cMsgSecuritySpotted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSecuritySpotted::Deliver, 1, cMsgSecuritySpotted::PublicFields, 12 };

const Hermes::MessageDef cMsgSequenceComplete::MessageDefinition = { 0x781c092du, "cMsgSequenceComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSequenceComplete::Deliver, 8, cMsgSequenceComplete::PublicFields, 40 };
const EventSys::FieldDef cMsgSequenceComplete::PublicFields[8] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0x08c3dd31u, 0, 4 },     // int fSequenceScore
    { 0x1febe3feu, 0x891719dau, 0, 4 },     // int fStartVisualGameTick
    { 0x1febe3feu, 0xa868df19u, 0, 4 },     // int fStartTick
    { 0x1febe3feu, 0xb3fa8857u, 0, 4 },     // int fTotalTrickCount
    { 0x1febe3feu, 0x302dc600u, 0, 4 },     // int fStoredTrickCount
    { 0x199f65efu, 0xbdc2340eu, 0, 1 },     // bool fWipedout
    { 0x1febe3feu, 0xd2d76585u, 0, 4 },     // int fStartSimGameTick
};

const EventSys::FieldDef cMsgSetManualCamState::PublicFields[1] =
{
    { 0x1febe3feu, 0xaaa0d7ceu, 0, 4 },     // int fManualCamState
};
const Hermes::MessageDef cMsgSetManualCamState::MessageDefinition = { 0xbbe60f48u, "cMsgSetManualCamState", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetManualCamState::Deliver, 1, cMsgSetManualCamState::PublicFields, 12 };

const EventSys::FieldDef cMsgSetMarker::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgSetMarker::MessageDefinition = { 0xf90e4922u, "cMsgSetMarker", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetMarker::Deliver, 1, cMsgSetMarker::PublicFields, 12 };

const EventSys::FieldDef cMsgSetPlayer::PublicFields[1] =
{
    { 0x1febe3feu, 0x5603a048u, 0, 4 },     // int fPlayerIndex
};
const Hermes::MessageDef cMsgSetPlayer::MessageDefinition = { 0x48d42c2fu, "cMsgSetPlayer", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetPlayer::Deliver, 1, cMsgSetPlayer::PublicFields, 12 };

const EventSys::FieldDef cMsgSetRenderMode::PublicFields[1] =
{
    { 0x3746e352u, 0x4656e35fu, 0, 4 },     // Sk8::Render::eRenderModeFlags fRenderMode
};
const Hermes::MessageDef cMsgSetRenderMode::MessageDefinition = { 0xde564a22u, "cMsgSetRenderMode", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetRenderMode::Deliver, 1, cMsgSetRenderMode::PublicFields, 12 };

const EventSys::FieldDef cMsgSetSceneCharacterViewAnim::PublicFields[1] =
{
    { 0x2431b5e7u, 0xfcabdbe1u, 0, 4 },     // const char *fAnimName
};
const Hermes::MessageDef cMsgSetSceneCharacterViewAnim::MessageDefinition = { 0x58b0bd5cu, "cMsgSetSceneCharacterViewAnim", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetSceneCharacterViewAnim::Deliver, 1, cMsgSetSceneCharacterViewAnim::PublicFields, 12 };

const EventSys::FieldDef cMsgSetSceneCharacterViewMode::PublicFields[1] =
{
    { 0x199f65efu, 0xfdaf21b1u, 0, 1 },     // bool fViewMode
};
const Hermes::MessageDef cMsgSetSceneCharacterViewMode::MessageDefinition = { 0xf00f5033u, "cMsgSetSceneCharacterViewMode", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetSceneCharacterViewMode::Deliver, 1, cMsgSetSceneCharacterViewMode::PublicFields, 12 };

const EventSys::FieldDef cMsgSetSessionMarker::PublicFields[2] =
{
    { 0x8103b939u, 0x51678e9au, 0, 64 },    // rw::math::vpu::Matrix44Affine fTransform
    { 0x09e1c0b6u, 0xaa417590u, 0, 4 },     // Sk8::Skater::FootForward fFootForward
};
const Hermes::MessageDef cMsgSetSessionMarker::MessageDefinition = { 0x9a96b5f7u, "cMsgSetSessionMarker", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetSessionMarker::Deliver, 2, cMsgSetSessionMarker::PublicFields, 96 };

const EventSys::FieldDef cMsgSetShotEditorState::PublicFields[1] =
{
    { 0x199f65efu, 0x31be0ef7u, 0, 1 },     // bool fShotEditorState
};
const Hermes::MessageDef cMsgSetShotEditorState::MessageDefinition = { 0x485df2a6u, "cMsgSetShotEditorState", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetShotEditorState::Deliver, 1, cMsgSetShotEditorState::PublicFields, 12 };

const EventSys::FieldDef cMsgSetSimRate::PublicFields[2] =
{
    { 0x8d53823cu, 0xd0788ca0u, 0, 4 },     // float fSimTime
    { 0x1febe3feu, 0xe4abcfd5u, 0, 4 },     // int fTicksOfSlowMotion
};
const Hermes::MessageDef cMsgSetSimRate::MessageDefinition = { 0x3fbf5e43u, "cMsgSetSimRate", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetSimRate::Deliver, 2, cMsgSetSimRate::PublicFields, 16 };

const EventSys::FieldDef cMsgSetSpawnStance::PublicFields[1] =
{
    { 0x09e1c0b6u, 0xaa417590u, 0, 4 },     // Sk8::Skater::FootForward fFootForward
};
const Hermes::MessageDef cMsgSetSpawnStance::MessageDefinition = { 0x8bac4885u, "cMsgSetSpawnStance", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetSpawnStance::Deliver, 1, cMsgSetSpawnStance::PublicFields, 12 };

const EventSys::FieldDef cMsgSetSubtitle::PublicFields[1] =
{
    { 0x1febe3feu, 0xd2527335u, 0, 4 },     // int fHalID
};
const Hermes::MessageDef cMsgSetSubtitle::MessageDefinition = { 0x61363201u, "cMsgSetSubtitle", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSetSubtitle::Deliver, 1, cMsgSetSubtitle::PublicFields, 12 };

const Hermes::MessageDef cMsgShopSpeechEnded::MessageDefinition = { 0x134131b0u, "cMsgShopSpeechEnded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgShopSpeechEnded::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgShowAssetName::PublicFields[1] =
{
    { 0x087dbf3bu, 0x2c3418ddu, 0, 3332 },  // Sk8::FE::FEStringList fAttribList
};
const Hermes::MessageDef cMsgShowAssetName::MessageDefinition = { 0x7cb1493du, "cMsgShowAssetName", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgShowAssetName::Deliver, 1, cMsgShowAssetName::PublicFields, 3340 };

const EventSys::FieldDef cMsgSkaterAutoPumped::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgSkaterAutoPumped::MessageDefinition = { 0xefc8c655u, "cMsgSkaterAutoPumped", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSkaterAutoPumped::Deliver, 1, cMsgSkaterAutoPumped::PublicFields, 12 };

const EventSys::FieldDef cMsgSkaterCreated::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgSkaterCreated::MessageDefinition = { 0xebbb2403u, "cMsgSkaterCreated", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSkaterCreated::Deliver, 1, cMsgSkaterCreated::PublicFields, 12 };

const EventSys::FieldDef cMsgSkaterDestroyed::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgSkaterDestroyed::MessageDefinition = { 0xe43ed4d9u, "cMsgSkaterDestroyed", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSkaterDestroyed::Deliver, 1, cMsgSkaterDestroyed::PublicFields, 12 };

const EventSys::FieldDef cMsgSkaterPushed::PublicFields[2] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0x741f8844u, 0, 4 },     // int fPushAttempts
};
const Hermes::MessageDef cMsgSkaterPushed::MessageDefinition = { 0x11474ffau, "cMsgSkaterPushed", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSkaterPushed::Deliver, 2, cMsgSkaterPushed::PublicFields, 16 };

const EventSys::FieldDef cMsgSkaterTeleportComplete::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgSkaterTeleportComplete::MessageDefinition = { 0x1900a023u, "cMsgSkaterTeleportComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSkaterTeleportComplete::Deliver, 1, cMsgSkaterTeleportComplete::PublicFields, 12 };

const EventSys::FieldDef cMsgSnapshotComplete::PublicFields[1] =
{
    { 0x706a0c82u, 0xed3a3b93u, 0, 8 },     // assman::cAssetID fSnapshotAssetID
};
const Hermes::MessageDef cMsgSnapshotComplete::MessageDefinition = { 0xf97c8e13u, "cMsgSnapshotComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSnapshotComplete::Deliver, 1, cMsgSnapshotComplete::PublicFields, 16 };

const EventSys::FieldDef cMsgSpawnAi::PublicFields[5] =
{
    { 0x8103b939u, 0x3864f2bbu, 0, 64 },    // rw::math::vpu::Matrix44Affine fSpawnMatrix
    { 0x1febe3feu, 0xbe01c010u, 0, 4 },     // int fAiIndex
    { 0x1febe3feu, 0xefc46112u, 0, 4 },     // int fClientType
    { 0x1febe3feu, 0xb3f9eaf3u, 0, 4 },     // int fRecipeId
    { 0x2431b5e7u, 0x1f79727au, 0, 4 },     // const char *fSkaterProfileName
};
const Hermes::MessageDef cMsgSpawnAi::MessageDefinition = { 0x3405243eu, "cMsgSpawnAi", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSpawnAi::Deliver, 5, cMsgSpawnAi::PublicFields, 96 };

const Hermes::MessageDef cMsgSpawnPlayer::MessageDefinition = { 0x4d9828b9u, "cMsgSpawnPlayer", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSpawnPlayer::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgSpeechEnded::PublicFields[2] =
{
    { 0x2bee7146u, 0xad1d9c35u, 0, 4 },     // Sk8::Audio::eSk8Characters fCharacter
    { 0x1febe3feu, 0x8f14c35eu, 0, 4 },     // int fid
};
const Hermes::MessageDef cMsgSpeechEnded::MessageDefinition = { 0x157ef735u, "cMsgSpeechEnded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSpeechEnded::Deliver, 2, cMsgSpeechEnded::PublicFields, 16 };

const EventSys::FieldDef cMsgSpeechStarted::PublicFields[2] =
{
    { 0x2bee7146u, 0xad1d9c35u, 0, 4 },     // Sk8::Audio::eSk8Characters fCharacter
    { 0x1febe3feu, 0x8f14c35eu, 0, 4 },     // int fid
};
const Hermes::MessageDef cMsgSpeechStarted::MessageDefinition = { 0xe1009ec5u, "cMsgSpeechStarted", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSpeechStarted::Deliver, 2, cMsgSpeechStarted::PublicFields, 16 };

const EventSys::FieldDef cMsgStateEnter::PublicFields[1] =
{
    { 0x2431b5e7u, 0xf66a59f8u, 0, 4 },     // const char *fStateName
};
const Hermes::MessageDef cMsgStateEnter::MessageDefinition = { 0xf0d714b1u, "cMsgStateEnter", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgStateEnter::Deliver, 1, cMsgStateEnter::PublicFields, 12 };

const EventSys::FieldDef cMsgStateExit::PublicFields[1] =
{
    { 0x2431b5e7u, 0xf66a59f8u, 0, 4 },     // const char *fStateName
};
const Hermes::MessageDef cMsgStateExit::MessageDefinition = { 0x67d6355cu, "cMsgStateExit", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgStateExit::Deliver, 1, cMsgStateExit::PublicFields, 12 };

const EventSys::FieldDef cMsgStopSpeechByChannel::PublicFields[1] =
{
    { 0xf8e39cbau, 0x94cf8ea9u, 0, 4 },     // Sk8::Audio::eSpeechChannels fChannel
};
const Hermes::MessageDef cMsgStopSpeechByChannel::MessageDefinition = { 0x75052452u, "cMsgStopSpeechByChannel", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgStopSpeechByChannel::Deliver, 1, cMsgStopSpeechByChannel::PublicFields, 12 };

const EventSys::FieldDef cMsgStreamerStalledPresToFE::PublicFields[1] =
{
    { 0x199f65efu, 0x49d80b19u, 0, 1 },     // bool fStreamerIsStalled
};
const Hermes::MessageDef cMsgStreamerStalledPresToFE::MessageDefinition = { 0xad5a2f76u, "cMsgStreamerStalledPresToFE", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgStreamerStalledPresToFE::Deliver, 1, cMsgStreamerStalledPresToFE::PublicFields, 12 };

const EventSys::FieldDef cMsgStreamerStalledPresToPres::PublicFields[1] =
{
    { 0x199f65efu, 0x49d80b19u, 0, 1 },     // bool fStreamerIsStalled
};
const Hermes::MessageDef cMsgStreamerStalledPresToPres::MessageDefinition = { 0xa44d13ceu, "cMsgStreamerStalledPresToPres", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgStreamerStalledPresToPres::Deliver, 1, cMsgStreamerStalledPresToPres::PublicFields, 12 };

const EventSys::FieldDef cMsgSwitchAsset::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0xbac2b0c8u, 0x0013c7e2u, 0, 32 },    // Sk8::tSwitchInfo fSwitchInfo
};
const Hermes::MessageDef cMsgSwitchAsset::MessageDefinition = { 0x6e6d20dfu, "cMsgSwitchAsset", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgSwitchAsset::Deliver, 2, cMsgSwitchAsset::PublicFields, 48 };

const EventSys::FieldDef cMsgTeleport::PublicFields[1] =
{
    { 0x8103b939u, 0x51678e9au, 0, 64 },    // rw::math::vpu::Matrix44Affine fTransform
};
const Hermes::MessageDef cMsgTeleport::MessageDefinition = { 0x8fcdc5e2u, "cMsgTeleport", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTeleport::Deliver, 1, cMsgTeleport::PublicFields, 80 };

const Hermes::MessageDef cMsgTerminateChallenge::MessageDefinition = { 0x112ad959u, "cMsgTerminateChallenge", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTerminateChallenge::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgTimerExpired::PublicFields[1] =
{
    { 0x1febe3feu, 0x8867aa2fu, 0, 4 },     // int fTimerID
};
const Hermes::MessageDef cMsgTimerExpired::MessageDefinition = { 0x69572ed6u, "cMsgTimerExpired", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTimerExpired::Deliver, 1, cMsgTimerExpired::PublicFields, 12 };

const Hermes::MessageDef cMsgTransitionBeginComplete::MessageDefinition = { 0xcabd5c35u, "cMsgTransitionBeginComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTransitionBeginComplete::Deliver, 0, NULL, 8 };

const Hermes::MessageDef cMsgTransitionEndComplete::MessageDefinition = { 0xb4e53017u, "cMsgTransitionEndComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTransitionEndComplete::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgTrickCallout::PublicFields[1] =
{
    { 0x1febe3feu, 0x08665030u, 0, 4 },     // int fTrickID
};
const Hermes::MessageDef cMsgTrickCallout::MessageDefinition = { 0x92c8620fu, "cMsgTrickCallout", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTrickCallout::Deliver, 1, cMsgTrickCallout::PublicFields, 12 };

const EventSys::FieldDef cMsgTrickCalloutDone::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgTrickCalloutDone::MessageDefinition = { 0x9aaac548u, "cMsgTrickCalloutDone", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTrickCalloutDone::Deliver, 1, cMsgTrickCalloutDone::PublicFields, 12 };

const EventSys::FieldDef cMsgTrickComplete::PublicFields[7] =
{
    { 0x8ed78abdu, 0xd33af71au, 0, 24 },    // Util::FastString<36> fTrickName
    { 0x1febe3feu, 0x368a0e1bu, 0, 4 },     // int fTrickIndex
    { 0x1febe3feu, 0x05fb7ce3u, 0, 4 },     // int fTrickType
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
    { 0x1febe3feu, 0x2b7d1599u, 0, 4 },     // int fTrickScore
    { 0x1febe3feu, 0x03816d4fu, 0, 4 },     // int fTrickReversed
    { 0x1febe3feu, 0x7fe3c81bu, 0, 4 },     // int fTrickEntry
};
const Hermes::MessageDef cMsgTrickComplete::MessageDefinition = { 0x92cc9bbdu, "cMsgTrickComplete", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTrickComplete::Deliver, 7, cMsgTrickComplete::PublicFields, 56 };

const EventSys::FieldDef cMsgTriggerEnterCollision::PublicFields[3] =
{
    { 0xd5d33a7au, 0xb3676eecu, 0, 8 },     // unsigned __int64 fVolumeID
    { 0xd5d33a7au, 0xcf6b99d0u, 0, 8 },     // unsigned __int64 fPathedVolumeID
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgTriggerEnterCollision::MessageDefinition = { 0x5ead1b62u, "cMsgTriggerEnterCollision", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTriggerEnterCollision::Deliver, 3, cMsgTriggerEnterCollision::PublicFields, 32 };

const EventSys::FieldDef cMsgTriggerExitCollision::PublicFields[3] =
{
    { 0xd5d33a7au, 0xb3676eecu, 0, 8 },     // unsigned __int64 fVolumeID
    { 0xd5d33a7au, 0xcf6b99d0u, 0, 8 },     // unsigned __int64 fPathedVolumeID
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgTriggerExitCollision::MessageDefinition = { 0xe961529au, "cMsgTriggerExitCollision", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTriggerExitCollision::Deliver, 3, cMsgTriggerExitCollision::PublicFields, 32 };

const EventSys::FieldDef cMsgTriggerMissionMusic::PublicFields[2] =
{
    { 0x1febe3feu, 0x7aae5ae7u, 0, 4 },     // int fTrigger
    { 0x6ce5937cu, 0x76e793a5u, 0, 8 },     // unsigned __int64 fKey
};
const Hermes::MessageDef cMsgTriggerMissionMusic::MessageDefinition = { 0xaa868679u, "cMsgTriggerMissionMusic", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgTriggerMissionMusic::Deliver, 2, cMsgTriggerMissionMusic::PublicFields, 24 };

const EventSys::FieldDef cMsgUnspawnAi::PublicFields[1] =
{
    { 0x1febe3feu, 0xbe01c010u, 0, 4 },     // int fAiIndex
};
const Hermes::MessageDef cMsgUnspawnAi::MessageDefinition = { 0x00d237b9u, "cMsgUnspawnAi", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgUnspawnAi::Deliver, 1, cMsgUnspawnAi::PublicFields, 12 };

const Hermes::MessageDef cMsgUnspawnPlayer::MessageDefinition = { 0x9a249e13u, "cMsgUnspawnPlayer", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgUnspawnPlayer::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgUseCaCAsSkater::PublicFields[2] =
{
    { 0x706a0c82u, 0x8fdaaf28u, 0, 8 },     // assman::cAssetID fRecipeID
    { 0x6f16b41du, 0x2e10e72cu, 0, 8 },     // __int64 fPeerID
};
const Hermes::MessageDef cMsgUseCaCAsSkater::MessageDefinition = { 0x7637653fu, "cMsgUseCaCAsSkater", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgUseCaCAsSkater::Deliver, 2, cMsgUseCaCAsSkater::PublicFields, 24 };

const EventSys::FieldDef cMsgUseMarker::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgUseMarker::MessageDefinition = { 0x2fa1e82cu, "cMsgUseMarker", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgUseMarker::Deliver, 1, cMsgUseMarker::PublicFields, 12 };

const EventSys::FieldDef cMsgWaypointGroupAdded::PublicFields[1] =
{
    { 0x26a14bebu, 0xaef6aab4u, 0, 8 },     // unsigned __int64 fGuid
};
const Hermes::MessageDef cMsgWaypointGroupAdded::MessageDefinition = { 0x1ca938ecu, "cMsgWaypointGroupAdded", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgWaypointGroupAdded::Deliver, 1, cMsgWaypointGroupAdded::PublicFields, 16 };

const EventSys::FieldDef cMsgWaypointGroupRemoved::PublicFields[1] =
{
    { 0x26a14bebu, 0xaef6aab4u, 0, 8 },     // unsigned __int64 fGuid
};
const Hermes::MessageDef cMsgWaypointGroupRemoved::MessageDefinition = { 0x56914792u, "cMsgWaypointGroupRemoved", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgWaypointGroupRemoved::Deliver, 1, cMsgWaypointGroupRemoved::PublicFields, 16 };

const Hermes::MessageDef cMsgWinChallenge::MessageDefinition = { 0x6514fcc2u, "cMsgWinChallenge", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgWinChallenge::Deliver, 0, NULL, 8 };

const EventSys::FieldDef cMsgWipeout::PublicFields[1] =
{
    { 0x1febe3feu, 0x2dd20839u, 0, 4 },     // int fPlayerID
};
const Hermes::MessageDef cMsgWipeout::MessageDefinition = { 0x7bc66040u, "cMsgWipeout", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgWipeout::Deliver, 1, cMsgWipeout::PublicFields, 12 };

const EventSys::FieldDef cMsgWorldPainter_KeyChange::PublicFields[2] =
{
    { 0x96416d1eu, 0x2c267f3fu, 0, 4 },     // WorldPainter::eLayerID fLayerID
    { 0x6ce5937cu, 0x76e793a5u, 0, 8 },     // unsigned __int64 fKey
};
const Hermes::MessageDef cMsgWorldPainter_KeyChange::MessageDefinition = { 0x65c43d49u, "cMsgWorldPainter_KeyChange", Hermes::IS_PERSISTENT | Hermes::IS_EXPORTED, cMsgWorldPainter_KeyChange::Deliver, 2, cMsgWorldPainter_KeyChange::PublicFields, 24 };

// The message kinds as an implicit binary search tree for LookupMessage (node i has the
// children 2i+1, smaller, and 2i+2, larger); gMessageDefs[i] is the definition of
// gMessageKeyOrderTable[i].
enum
{
    kMessageCount = 231
};

static const unsigned int gMessageKeyOrderTable[kMessageCount] = {
    0x85DA01E5,  // cMsgAbandonChallenge
    0x49F84DD6,  // cMsgLineTimerStarted
    0xDF6C6592,  // cMsgJuiceReply
    0x24E2E0D5,  // cMsgAreaEnter
    0x67D6355C,  // cMsgStateExit
    0xA6CDE33C,  // cMsgAssetSimDRegLWSchema
    0xF5562738,  // cMsgFilmReplayAutoplayFinished
    0x17C16572,  // cMsgFETimeline
    0x3B6D3FD6,  // cMsgSecurityExitNoSkate
    0x5CA126C0,  // cMsgAddDebugFEScreenStack
    0x77645B8F,  // cMsgNISFERequestPreload
    0x99F5B31B,  // cMsgPresIsInReplay
    0xC2D14440,  // cMsgNISComplete
    0xEFC8C655,  // cMsgSkaterAutoPumped
    0xF8D0DF8A,  // cMsgMarkerReset
    0x071DE273,  // cMsgPointsAwarded
    0x1C71A4B6,  // cMsgFunMeterToggle
    0x3405243E,  // cMsgSpawnAi
    0x4116DB66,  // cMsgHUDOverlay
    0x4E444D11,  // cMsgPresentationTransitionComplete
    0x61363201,  // cMsgSetSubtitle
    0x70779205,  // cMsgNISEnterBasic
    0x7CB1493D,  // cMsgShowAssetName
    0x904CE89D,  // cMsgAssetSimRegLWSchema
    0xA0C15D93,  // cMsgOpenUnlockOverlay
    0xB132FE30,  // cMsgReplaySetManualTCInput
    0xD442F580,  // cMsgRenderingPhotoStorageComplete
    0xE4A8382F,  // cMsgHUDYes
    0xF0D714B1,  // cMsgStateEnter
    0xF77D73C2,  // cMsgAssetPresRegLWSchema
    0xFA74F2F9,  // cMsgProgressDoBoardSponsor
    0x02C84E73,  // cMsgRemoveDebugBEStateStack
    0x11474FFA,  // cMsgSkaterPushed
    0x195854A5,  // cMsgSecurityReplayComplete
    0x1E32BC46,  // cMsgBonesBroken
    0x30756FD0,  // cMsgReceiveEncoderTimeline
    0x384E65CB,  // cMsgJuiceToSim
    0x3F14984E,  // cMsgCallSpeechStarted
    0x47828941,  // cMsgHUDRequestNIS
    0x4B58EB8F,  // cMsgPresGameUnload
    0x56914792,  // cMsgWaypointGroupRemoved
    0x5EAD1B62,  // cMsgTriggerEnterCollision
    0x6514FCC2,  // cMsgWinChallenge
    0x6A2A4650,  // cMsgReplayUseReplayCameras
    0x74CD526A,  // cMsgNISTimeSelect
    0x79EC5B36,  // cMsgPowerslideCompleted
    0x819EBEF3,  // cMsgSetDSSTWaterMarking
    0x88C76DFA,  // cMsgSecurityKnockedDown
    0x92CF84C3,  // cMsgNISSubtitle
    0x9C2BD2C5,  // cMsgControllerInserted
    0xA44D13CE,  // cMsgStreamerStalledPresToPres
    0xACC43E74,  // cMsgAssetSimDRegSchema
    0xB63D4790,  // cMsgFilmReplayFinished
    0xCB07B310,  // cMsgCameramanSpeaking
    0xDAC0875B,  // cMsgEnterManualTime
    0xE3D86340,  // cMsgOpenUnlockCoverageOverlay
    0xE93A2220,  // cMsgNISFEPushState
    0xF0653C9C,  // cMsgNISKill
    0xF23F0D21,  // cMsgOpenMaxMediaPopup
    0xF59B596F,  // cMsgRumbleChannel
    0xF83CCE1A,  // cMsgDataSysResetSystem
    0xF90E4922,  // cMsgSetMarker
    0xFE38C363,  // cMsgPhotographerKnockedDown
    0x016B6B12,  // cMsgHUDRampSelected
    0x03561D20,  // cMsgHUDLoaded
    0x0BD7258D,  // cMsgAssetSimLWSchemaUnloadComplete
    0x157EF735,  // cMsgSpeechEnded
    0x1900A023,  // cMsgSkaterTeleportComplete
    0x1A64D6DF,  // cMsgDebugKill
    0x1CFE4364,  // cMsgRestartChallenge
    0x236A2BD8,  // cMsgChallengeAssetLoadComplete
    0x27FBA78D,  // cMsgRemoveDebugFEScreenStack
    0x331AD2D3,  // cMsgManualTimeCurrentFrame
    0x36B0F2CE,  // cMsgEnterSecurityReplay
    0x3AFB7BB6,  // cMsgHUDComplete
    0x3DF1C471,  // cMsgManualCompleted
    0x401FB250,  // cMsgAssetSimRegArena
    0x460F4247,  // cMsgAssetPresDRegSchema
    0x485DF2A6,  // cMsgSetShotEditorState
    0x4A4E732E,  // cMsgAssetPresRegArena
    0x4C5724D2,  // cMsgAssetPresRegCollection
    0x4EDC56C2,  // cMsgHUDNo
    0x59AA95D5,  // cMsgNISPhotoSelect
    0x5E1AE043,  // cMsgHUDStreetSelected
    0x60630046,  // cMsgReevaluatePrereqActivities
    0x62F1478B,  // cMsgNISMgrComplete
    0x65E65C20,  // cMsgPhotoReplayComplete
    0x6889AA9B,  // cMsgInputPattern
    0x6DD2E3C4,  // cMsgPostChallengeDisplayExit
    0x72DAE530,  // cMsgNISSkip
    0x753E3FA1,  // cMsgAssetPresCollection
    0x781C092D,  // cMsgSequenceComplete
    0x7B7DD8AE,  // cMsgAssetPresRegSchema
    0x7D7699B8,  // cMsgLocalSkaterChanged
    0x84403B90,  // cMsgAssetSimDRegCollection
    0x87EFA9C6,  // cMsgProgressActionDone
    0x8F8368AB,  // cMsgAutoTimeComplete
    0x92C8620F,  // cMsgTrickCallout
    0x95D81395,  // cMsgInputPatternHeld
    0x9A96B5F7,  // cMsgSetSessionMarker
    0x9FAC59F7,  // cMsgAreaExit
    0xA1F8DCAC,  // cMsgReplaySetReplaySelection
    0xA616A75D,  // cMsgAllowObserverCam
    0xAA868679,  // cMsgTriggerMissionMusic
    0xAE2B908E,  // cMsgPlayerDisconnected
    0xB40F549C,  // cMsgRumbleState
    0xBEBF72F8,  // cMsgSecurityEnterNoSkate
    0xC62C7217,  // cMsgIsCameramanSpeaking
    0xCE3FCD14,  // cMsgReplaySetCurrentFrame
    0xD4F1BDAD,  // cMsgAssetPresDRegLWSchema
    0xDDC8C41A,  // cMsgPauseSim
    0xE22FAFF7,  // cMsgNISLoadFinish
    0xE43ED4D9,  // cMsgSkaterDestroyed
    0xE6170A35,  // cMsgPlayMissionSFX
    0xEBBB2403,  // cMsgSkaterCreated
    0xF00F5033,  // cMsgSetSceneCharacterViewMode
    0xF0D28C4A,  // cMsgNPCSkaterKnockedDown
    0xF233ECF8,  // cMsgNISFENotify
    0xF4CF0F81,  // cMsgNISChallengeCameraInfo
    0xF566FF27,  // cMsgSecuritySpotted
    0xF5B4B79E,  // cMsgPlayShoptalkSpeech
    0xF7D652E2,  // cMsgJuiceToPres
    0xF84E02F8,  // cMsgBoundaryTriggered
    0xF8E29B80,  // cMsgAssetSimRegCollection
    0xF97C8E13,  // cMsgSnapshotComplete
    0xFE2F11CA,  // cMsgEnableDirectionIndicator
    0xFE5F4951,  // cMsgManualTimeStartEndFrames
    0x00D237B9,  // cMsgUnspawnAi
    0x01AD5D91,  // cMsgNISEnterReplay
    0x03058D83,  // cMsgAssetPresCallback
    0x03FCFF70,  // cMsgManualTimeControllerState
    0x0961FE3B,  // cMsgMorphAssetPres
    0x112AD959,  // cMsgTerminateChallenge
    0x134131B0,  // cMsgShopSpeechEnded
    0x163A1D81,  // cMsgNISLoadStart
    0x184E4681,  // cMsgEnterPhotoReplay
    0x19129FF3,  // cMsgFEMusicStateChange
    0x1A31B406,  // cMsgLocationRemoved
    0x1AC27549,  // cMsgBrightnessValue
    0x1CA938EC,  // cMsgWaypointGroupAdded
    0x1E053B88,  // cMsgHUDContinue
    0x21C424C5,  // cMsgRenderAndMorphCharacter
    0x244142FA,  // cMsgDebugWin
    0x26475EEB,  // cMsgDebugLose
    0x2FA1E82C,  // cMsgUseMarker
    0x3252D251,  // cMsgMorphAsset
    0x33B34DCC,  // cMsgAirCompleted
    0x34FF4A33,  // cMsgPlayMenuSound
    0x376198B8,  // cMsgMissionKeyChange
    0x39EA45FD,  // cMsgFinalResultsReady
    0x3B6C5D61,  // cMsgFlushSkaterPres
    0x3BDC78BC,  // cMsgRequestCull
    0x3E580FCA,  // cMsgEnterFilmReplay
    0x3FBF5E43,  // cMsgSetSimRate
    0x406C8867,  // cMsgRumble
    0x4158EE18,  // cMsgAssetPresDRegCollection
    0x47625FF9,  // cMsgFlushDefaultSkaterPres
    0x47998A75,  // cMsgReplaySetStartEndFrame
    0x48D42C2F,  // cMsgSetPlayer
    0x49FEECE4,  // cMsgEnterEncoderTime
    0x4AA0C386,  // cMsgAssetSimRegSchema
    0x4C1CC9F8,  // cMsgCheatState
    0x4D9828B9,  // cMsgSpawnPlayer
    0x4EB59F71,  // cMsgNISFEEvent
    0x523ED4CC,  // cMsgClearSessionMarker
    0x58B0BD5C,  // cMsgSetSceneCharacterViewAnim
    0x59FDA893,  // cMsgReplayInMainGUIMode
    0x5D08E80A,  // cMsgPresentationTransitionStart
    0x5E51F32E,  // cMsgNISFEGo
    0x5F1EAA2B,  // cMsgSecurityGaveUp
    0x60952CFC,  // cMsgRenderCharacter
    0x61DE1823,  // cMsgClearDebugStateStack
    0x6327AC6C,  // cMsgOpenDemoUploadPhotoPopup
    0x65C43D49,  // cMsgWorldPainter_KeyChange
    0x66A3A429,  // cMsgAssetSimLWSchemaLoadComplete
    0x6803A99F,  // cMsgProxyUpdate
    0x69572ED6,  // cMsgTimerExpired
    0x6B320D8F,  // cMsgPresGameLoad
    0x6E6D20DF,  // cMsgSwitchAsset
    0x72A3428B,  // cMsgChallengeObjectiveComplete
    0x7381D2E7,  // cMsgInputEvent
    0x75052452,  // cMsgStopSpeechByChannel
    0x7637653F,  // cMsgUseCaCAsSkater
    0x77D22733,  // cMsgPlayerRadiusExit
    0x7949DAC1,  // cMsgPinPlayer
    0x7A98F6D1,  // cMsgEnterRealTime
    0x7BC66040,  // cMsgWipeout
    0x7D6C6ABD,  // cMsgRecipeLoaded
    0x80B49FE8,  // cMsgControllerRemoved
    0x83E972E5,  // cMsgAdvanceTime
    0x85073E21,  // cMsgJuiceToFE
    0x87C41BFA,  // cMsgLineTimerExpired
    0x88A2DA98,  // cMsgLocationAdded
    0x8BAC4885,  // cMsgSetSpawnStance
    0x8FCDC5E2,  // cMsgTeleport
    0x91772140,  // cMsgAssetDeferPresRegArena
    0x92CC9BBD,  // cMsgTrickComplete
    0x95C091D3,  // cMsgNISChallengeNotify
    0x9703D2A4,  // cMsgPlayMissionSpeech
    0x9A249E13,  // cMsgUnspawnPlayer
    0x9AAAC548,  // cMsgTrickCalloutDone
    0x9EB56F8A,  // cMsgAssetSimCallback
    0xA09C2C10,  // cMsgAIAssetsLoaded
    0xA0EE8C11,  // cMsgCallSpeechEnded
    0xA3088244,  // cMsgNISMgrICEMode
    0xA5BE2E3B,  // cMsgOutOfBoundaryAmount
    0xA677C499,  // cMsgLoadingComplete
    0xA77175C4,  // cMsgNISSetup
    0xABE4B475,  // cMsgGrindCompleted
    0xAD5A2F76,  // cMsgStreamerStalledPresToFE
    0xB0496666,  // cMsgNISFEPopState
    0xB17FDD0C,  // cMsgHUDRetry
    0xB4E53017,  // cMsgTransitionEndComplete
    0xBBE60F48,  // cMsgSetManualCamState
    0xC10E8F7B,  // cMsgFrontEndTest
    0xC2E8C04E,  // cMsgAssetSimDRegArena
    0xCABD5C35,  // cMsgTransitionBeginComplete
    0xCB1245DB,  // cMsgSceneCharacterAssetLoaded
    0xD0563944,  // cMsgFreezeFrameDetected
    0xD4971B6A,  // cMsgReplaySetState
    0xD82EBCF6,  // cMsgRumbleReset
    0xDBEFFA66,  // cMsgAssetPresDRegArena
    0xDE564A22,  // cMsgSetRenderMode
    0xE1009EC5,  // cMsgSpeechStarted
    0xE2DA931F,  // cMsgNISFEPreloaded
    0xE43B7D37,  // cMsgAddDebugBEStateStack
    0xE489E573,  // cMsgRemoveCharacter
    0xE5971816,  // cMsgSecurityCaught
    0xE84A37DE,  // cMsgPlayerRadiusEnter
    0xE961529A,  // cMsgTriggerExitCollision
    0xECFDA0A2   // cMsgEnterCaCTime
};

static const Hermes::MessageDef *gMessageDefs[kMessageCount] = {
    &cMsgAbandonChallenge::MessageDefinition,
    &cMsgLineTimerStarted::MessageDefinition,
    &cMsgJuiceReply::MessageDefinition,
    &cMsgAreaEnter::MessageDefinition,
    &cMsgStateExit::MessageDefinition,
    &cMsgAssetSimDRegLWSchema::MessageDefinition,
    &cMsgFilmReplayAutoplayFinished::MessageDefinition,
    &cMsgFETimeline::MessageDefinition,
    &cMsgSecurityExitNoSkate::MessageDefinition,
    &cMsgAddDebugFEScreenStack::MessageDefinition,
    &cMsgNISFERequestPreload::MessageDefinition,
    &cMsgPresIsInReplay::MessageDefinition,
    &cMsgNISComplete::MessageDefinition,
    &cMsgSkaterAutoPumped::MessageDefinition,
    &cMsgMarkerReset::MessageDefinition,
    &cMsgPointsAwarded::MessageDefinition,
    &cMsgFunMeterToggle::MessageDefinition,
    &cMsgSpawnAi::MessageDefinition,
    &cMsgHUDOverlay::MessageDefinition,
    &cMsgPresentationTransitionComplete::MessageDefinition,
    &cMsgSetSubtitle::MessageDefinition,
    &cMsgNISEnterBasic::MessageDefinition,
    &cMsgShowAssetName::MessageDefinition,
    &cMsgAssetSimRegLWSchema::MessageDefinition,
    &cMsgOpenUnlockOverlay::MessageDefinition,
    &cMsgReplaySetManualTCInput::MessageDefinition,
    &cMsgRenderingPhotoStorageComplete::MessageDefinition,
    &cMsgHUDYes::MessageDefinition,
    &cMsgStateEnter::MessageDefinition,
    &cMsgAssetPresRegLWSchema::MessageDefinition,
    &cMsgProgressDoBoardSponsor::MessageDefinition,
    &cMsgRemoveDebugBEStateStack::MessageDefinition,
    &cMsgSkaterPushed::MessageDefinition,
    &cMsgSecurityReplayComplete::MessageDefinition,
    &cMsgBonesBroken::MessageDefinition,
    &cMsgReceiveEncoderTimeline::MessageDefinition,
    &cMsgJuiceToSim::MessageDefinition,
    &cMsgCallSpeechStarted::MessageDefinition,
    &cMsgHUDRequestNIS::MessageDefinition,
    &cMsgPresGameUnload::MessageDefinition,
    &cMsgWaypointGroupRemoved::MessageDefinition,
    &cMsgTriggerEnterCollision::MessageDefinition,
    &cMsgWinChallenge::MessageDefinition,
    &cMsgReplayUseReplayCameras::MessageDefinition,
    &cMsgNISTimeSelect::MessageDefinition,
    &cMsgPowerslideCompleted::MessageDefinition,
    &cMsgSetDSSTWaterMarking::MessageDefinition,
    &cMsgSecurityKnockedDown::MessageDefinition,
    &cMsgNISSubtitle::MessageDefinition,
    &cMsgControllerInserted::MessageDefinition,
    &cMsgStreamerStalledPresToPres::MessageDefinition,
    &cMsgAssetSimDRegSchema::MessageDefinition,
    &cMsgFilmReplayFinished::MessageDefinition,
    &cMsgCameramanSpeaking::MessageDefinition,
    &cMsgEnterManualTime::MessageDefinition,
    &cMsgOpenUnlockCoverageOverlay::MessageDefinition,
    &cMsgNISFEPushState::MessageDefinition,
    &cMsgNISKill::MessageDefinition,
    &cMsgOpenMaxMediaPopup::MessageDefinition,
    &cMsgRumbleChannel::MessageDefinition,
    &cMsgDataSysResetSystem::MessageDefinition,
    &cMsgSetMarker::MessageDefinition,
    &cMsgPhotographerKnockedDown::MessageDefinition,
    &cMsgHUDRampSelected::MessageDefinition,
    &cMsgHUDLoaded::MessageDefinition,
    &cMsgAssetSimLWSchemaUnloadComplete::MessageDefinition,
    &cMsgSpeechEnded::MessageDefinition,
    &cMsgSkaterTeleportComplete::MessageDefinition,
    &cMsgDebugKill::MessageDefinition,
    &cMsgRestartChallenge::MessageDefinition,
    &cMsgChallengeAssetLoadComplete::MessageDefinition,
    &cMsgRemoveDebugFEScreenStack::MessageDefinition,
    &cMsgManualTimeCurrentFrame::MessageDefinition,
    &cMsgEnterSecurityReplay::MessageDefinition,
    &cMsgHUDComplete::MessageDefinition,
    &cMsgManualCompleted::MessageDefinition,
    &cMsgAssetSimRegArena::MessageDefinition,
    &cMsgAssetPresDRegSchema::MessageDefinition,
    &cMsgSetShotEditorState::MessageDefinition,
    &cMsgAssetPresRegArena::MessageDefinition,
    &cMsgAssetPresRegCollection::MessageDefinition,
    &cMsgHUDNo::MessageDefinition,
    &cMsgNISPhotoSelect::MessageDefinition,
    &cMsgHUDStreetSelected::MessageDefinition,
    &cMsgReevaluatePrereqActivities::MessageDefinition,
    &cMsgNISMgrComplete::MessageDefinition,
    &cMsgPhotoReplayComplete::MessageDefinition,
    &cMsgInputPattern::MessageDefinition,
    &cMsgPostChallengeDisplayExit::MessageDefinition,
    &cMsgNISSkip::MessageDefinition,
    &cMsgAssetPresCollection::MessageDefinition,
    &cMsgSequenceComplete::MessageDefinition,
    &cMsgAssetPresRegSchema::MessageDefinition,
    &cMsgLocalSkaterChanged::MessageDefinition,
    &cMsgAssetSimDRegCollection::MessageDefinition,
    &cMsgProgressActionDone::MessageDefinition,
    &cMsgAutoTimeComplete::MessageDefinition,
    &cMsgTrickCallout::MessageDefinition,
    &cMsgInputPatternHeld::MessageDefinition,
    &cMsgSetSessionMarker::MessageDefinition,
    &cMsgAreaExit::MessageDefinition,
    &cMsgReplaySetReplaySelection::MessageDefinition,
    &cMsgAllowObserverCam::MessageDefinition,
    &cMsgTriggerMissionMusic::MessageDefinition,
    &cMsgPlayerDisconnected::MessageDefinition,
    &cMsgRumbleState::MessageDefinition,
    &cMsgSecurityEnterNoSkate::MessageDefinition,
    &cMsgIsCameramanSpeaking::MessageDefinition,
    &cMsgReplaySetCurrentFrame::MessageDefinition,
    &cMsgAssetPresDRegLWSchema::MessageDefinition,
    &cMsgPauseSim::MessageDefinition,
    &cMsgNISLoadFinish::MessageDefinition,
    &cMsgSkaterDestroyed::MessageDefinition,
    &cMsgPlayMissionSFX::MessageDefinition,
    &cMsgSkaterCreated::MessageDefinition,
    &cMsgSetSceneCharacterViewMode::MessageDefinition,
    &cMsgNPCSkaterKnockedDown::MessageDefinition,
    &cMsgNISFENotify::MessageDefinition,
    &cMsgNISChallengeCameraInfo::MessageDefinition,
    &cMsgSecuritySpotted::MessageDefinition,
    &cMsgPlayShoptalkSpeech::MessageDefinition,
    &cMsgJuiceToPres::MessageDefinition,
    &cMsgBoundaryTriggered::MessageDefinition,
    &cMsgAssetSimRegCollection::MessageDefinition,
    &cMsgSnapshotComplete::MessageDefinition,
    &cMsgEnableDirectionIndicator::MessageDefinition,
    &cMsgManualTimeStartEndFrames::MessageDefinition,
    &cMsgUnspawnAi::MessageDefinition,
    &cMsgNISEnterReplay::MessageDefinition,
    &cMsgAssetPresCallback::MessageDefinition,
    &cMsgManualTimeControllerState::MessageDefinition,
    &cMsgMorphAssetPres::MessageDefinition,
    &cMsgTerminateChallenge::MessageDefinition,
    &cMsgShopSpeechEnded::MessageDefinition,
    &cMsgNISLoadStart::MessageDefinition,
    &cMsgEnterPhotoReplay::MessageDefinition,
    &cMsgFEMusicStateChange::MessageDefinition,
    &cMsgLocationRemoved::MessageDefinition,
    &cMsgBrightnessValue::MessageDefinition,
    &cMsgWaypointGroupAdded::MessageDefinition,
    &cMsgHUDContinue::MessageDefinition,
    &cMsgRenderAndMorphCharacter::MessageDefinition,
    &cMsgDebugWin::MessageDefinition,
    &cMsgDebugLose::MessageDefinition,
    &cMsgUseMarker::MessageDefinition,
    &cMsgMorphAsset::MessageDefinition,
    &cMsgAirCompleted::MessageDefinition,
    &cMsgPlayMenuSound::MessageDefinition,
    &cMsgMissionKeyChange::MessageDefinition,
    &cMsgFinalResultsReady::MessageDefinition,
    &cMsgFlushSkaterPres::MessageDefinition,
    &cMsgRequestCull::MessageDefinition,
    &cMsgEnterFilmReplay::MessageDefinition,
    &cMsgSetSimRate::MessageDefinition,
    &cMsgRumble::MessageDefinition,
    &cMsgAssetPresDRegCollection::MessageDefinition,
    &cMsgFlushDefaultSkaterPres::MessageDefinition,
    &cMsgReplaySetStartEndFrame::MessageDefinition,
    &cMsgSetPlayer::MessageDefinition,
    &cMsgEnterEncoderTime::MessageDefinition,
    &cMsgAssetSimRegSchema::MessageDefinition,
    &cMsgCheatState::MessageDefinition,
    &cMsgSpawnPlayer::MessageDefinition,
    &cMsgNISFEEvent::MessageDefinition,
    &cMsgClearSessionMarker::MessageDefinition,
    &cMsgSetSceneCharacterViewAnim::MessageDefinition,
    &cMsgReplayInMainGUIMode::MessageDefinition,
    &cMsgPresentationTransitionStart::MessageDefinition,
    &cMsgNISFEGo::MessageDefinition,
    &cMsgSecurityGaveUp::MessageDefinition,
    &cMsgRenderCharacter::MessageDefinition,
    &cMsgClearDebugStateStack::MessageDefinition,
    &cMsgOpenDemoUploadPhotoPopup::MessageDefinition,
    &cMsgWorldPainter_KeyChange::MessageDefinition,
    &cMsgAssetSimLWSchemaLoadComplete::MessageDefinition,
    &cMsgProxyUpdate::MessageDefinition,
    &cMsgTimerExpired::MessageDefinition,
    &cMsgPresGameLoad::MessageDefinition,
    &cMsgSwitchAsset::MessageDefinition,
    &cMsgChallengeObjectiveComplete::MessageDefinition,
    &cMsgInputEvent::MessageDefinition,
    &cMsgStopSpeechByChannel::MessageDefinition,
    &cMsgUseCaCAsSkater::MessageDefinition,
    &cMsgPlayerRadiusExit::MessageDefinition,
    &cMsgPinPlayer::MessageDefinition,
    &cMsgEnterRealTime::MessageDefinition,
    &cMsgWipeout::MessageDefinition,
    &cMsgRecipeLoaded::MessageDefinition,
    &cMsgControllerRemoved::MessageDefinition,
    &cMsgAdvanceTime::MessageDefinition,
    &cMsgJuiceToFE::MessageDefinition,
    &cMsgLineTimerExpired::MessageDefinition,
    &cMsgLocationAdded::MessageDefinition,
    &cMsgSetSpawnStance::MessageDefinition,
    &cMsgTeleport::MessageDefinition,
    &cMsgAssetDeferPresRegArena::MessageDefinition,
    &cMsgTrickComplete::MessageDefinition,
    &cMsgNISChallengeNotify::MessageDefinition,
    &cMsgPlayMissionSpeech::MessageDefinition,
    &cMsgUnspawnPlayer::MessageDefinition,
    &cMsgTrickCalloutDone::MessageDefinition,
    &cMsgAssetSimCallback::MessageDefinition,
    &cMsgAIAssetsLoaded::MessageDefinition,
    &cMsgCallSpeechEnded::MessageDefinition,
    &cMsgNISMgrICEMode::MessageDefinition,
    &cMsgOutOfBoundaryAmount::MessageDefinition,
    &cMsgLoadingComplete::MessageDefinition,
    &cMsgNISSetup::MessageDefinition,
    &cMsgGrindCompleted::MessageDefinition,
    &cMsgStreamerStalledPresToFE::MessageDefinition,
    &cMsgNISFEPopState::MessageDefinition,
    &cMsgHUDRetry::MessageDefinition,
    &cMsgTransitionEndComplete::MessageDefinition,
    &cMsgSetManualCamState::MessageDefinition,
    &cMsgFrontEndTest::MessageDefinition,
    &cMsgAssetSimDRegArena::MessageDefinition,
    &cMsgTransitionBeginComplete::MessageDefinition,
    &cMsgSceneCharacterAssetLoaded::MessageDefinition,
    &cMsgFreezeFrameDetected::MessageDefinition,
    &cMsgReplaySetState::MessageDefinition,
    &cMsgRumbleReset::MessageDefinition,
    &cMsgAssetPresDRegArena::MessageDefinition,
    &cMsgSetRenderMode::MessageDefinition,
    &cMsgSpeechStarted::MessageDefinition,
    &cMsgNISFEPreloaded::MessageDefinition,
    &cMsgAddDebugBEStateStack::MessageDefinition,
    &cMsgRemoveCharacter::MessageDefinition,
    &cMsgSecurityCaught::MessageDefinition,
    &cMsgPlayerRadiusEnter::MessageDefinition,
    &cMsgTriggerExitCollision::MessageDefinition,
    &cMsgEnterCaCTime::MessageDefinition
};

namespace Hermes {
namespace Registry {

/**
  \brief Finds the definition of a message kind.
  \param key  The message kind (EventSys::Hash32 of the class name).
  \return     Its definition, or NULL for an unknown kind.
*/
// 0x827DA178
const Hermes::MessageDef *LookupMessage(EventSys::Hash32 key)
{
    // The original file had the definitions of the messages above this function on other
    // lines: #line keeps the assert line.
#line 3801
    XCORE_ASSERT_MSG(key.Value != 0, "Invalid tag in resolving message");

    unsigned int node = 0;
    while (node < kMessageCount && gMessageKeyOrderTable[node] != key.Value)
        node = 2 * node + (gMessageKeyOrderTable[node] < key.Value ? 1 : 0) + 1;
    return node < kMessageCount ? gMessageDefs[node] : NULL;
}

/**
  \brief The definition of message number index (in the order of the lookup table).
  \param index  0 to MessageCount() - 1.
  \return       Its definition, or NULL past the end.
*/
// 0x827B12E0
const Hermes::MessageDef *LookupMessageAt(unsigned int index)
{
    return index < kMessageCount ? gMessageDefs[index] : NULL;
}

/**
  \brief The number of messages the registry knows.
  \return  231.
*/
// 0x827B1310
unsigned int MessageCount()
{
    return kMessageCount;
}

} // namespace Registry
} // namespace Hermes

// The Lua bindings of the messages the challenge scripts use:
// - <message>_PostMessage_LuaBinding is the script function named after the message: it posts the
//   message built from the arguments (the port name, then the field values; fields that have no Lua
//   form take no value from the script).
// - <message>_BindToLua registers that function as a Lua global.
// - <message>_BuildMessageTable pushes the message as a table of its fields (nil for a field that has
//   no Lua form).
// - <message>_HandleMessage_LuaBinding is the Hermes handler that routes a message to the scripts.

// 0x827B1320
static int cMsgFilmReplayFinished_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgFilmReplayFinished msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFilmReplayFinished with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B13F8
static void cMsgFilmReplayFinished_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFilmReplayFinished", cMsgFilmReplayFinished_PostMessage_LuaBinding);
}

// 0x827B1458
void cMsgFilmReplayFinished_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B1468
static void cMsgFilmReplayFinished_HandleMessage_LuaBinding(const cMsgFilmReplayFinished &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFilmReplayFinished_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B14F0
static int cMsgIsCameramanSpeaking_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgIsCameramanSpeaking msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgIsCameramanSpeaking with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B15C8
static void cMsgIsCameramanSpeaking_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgIsCameramanSpeaking", cMsgIsCameramanSpeaking_PostMessage_LuaBinding);
}

// 0x827B1628
void cMsgIsCameramanSpeaking_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B1638
static void cMsgIsCameramanSpeaking_HandleMessage_LuaBinding(const cMsgIsCameramanSpeaking &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgIsCameramanSpeaking_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B16C0
static int cMsgMissionKeyChange_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgMissionKeyChange msg(static_cast<unsigned __int64>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgMissionKeyChange with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B17C0
static void cMsgMissionKeyChange_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgMissionKeyChange", cMsgMissionKeyChange_PostMessage_LuaBinding);
}

// 0x827B1820
void cMsgMissionKeyChange_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgMissionKeyChange &message = static_cast<const cMsgMissionKeyChange &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AttribKey");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAttribKey()));
    lua_settable(luaState, -3);
}

// 0x827B18B0
static void cMsgMissionKeyChange_HandleMessage_LuaBinding(const cMsgMissionKeyChange &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgMissionKeyChange_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B1938
static int cMsgPlayMenuSound_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgPlayMenuSound msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPlayMenuSound with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B1A38
static void cMsgPlayMenuSound_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPlayMenuSound", cMsgPlayMenuSound_PostMessage_LuaBinding);
}

// 0x827B1A98
void cMsgPlayMenuSound_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPlayMenuSound &message = static_cast<const cMsgPlayMenuSound &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);
}

// 0x827B1B38
static void cMsgPlayMenuSound_HandleMessage_LuaBinding(const cMsgPlayMenuSound &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPlayMenuSound_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B1BC0
static int cMsgPlayMissionSFX_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgPlayMissionSFX msg(static_cast<int>(lua_tonumber(luaState, 2)),
                               static_cast<unsigned __int64>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPlayMissionSFX with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B1CE8
static void cMsgPlayMissionSFX_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPlayMissionSFX", cMsgPlayMissionSFX_PostMessage_LuaBinding);
}

// 0x827B1D48
void cMsgPlayMissionSFX_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPlayMissionSFX &message = static_cast<const cMsgPlayMissionSFX &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "SFX");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetSFX()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);
}

// 0x827B1E08
static void cMsgPlayMissionSFX_HandleMessage_LuaBinding(const cMsgPlayMissionSFX &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPlayMissionSFX_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B1E90
void cMsgPlayMissionSpeech_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPlayMissionSpeech &message = static_cast<const cMsgPlayMissionSpeech &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Character");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "AdditionalParameter");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAdditionalParameter()));
    lua_settable(luaState, -3);
}

// 0x827B1F80
static void cMsgPlayMissionSpeech_HandleMessage_LuaBinding(const cMsgPlayMissionSpeech &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPlayMissionSpeech_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B2008
void cMsgPlayShoptalkSpeech_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPlayShoptalkSpeech &message = static_cast<const cMsgPlayShoptalkSpeech &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Context");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Rank");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetRank()));
    lua_settable(luaState, -3);
}

// 0x827B20B8
static void cMsgPlayShoptalkSpeech_HandleMessage_LuaBinding(const cMsgPlayShoptalkSpeech &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPlayShoptalkSpeech_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B2140
void cMsgStopSpeechByChannel_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "Channel");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827B21B0
static void cMsgStopSpeechByChannel_HandleMessage_LuaBinding(const cMsgStopSpeechByChannel &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgStopSpeechByChannel_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B2238
static int cMsgTriggerMissionMusic_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgTriggerMissionMusic msg(static_cast<int>(lua_tonumber(luaState, 2)),
                                    static_cast<unsigned __int64>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTriggerMissionMusic with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B2360
static void cMsgTriggerMissionMusic_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTriggerMissionMusic", cMsgTriggerMissionMusic_PostMessage_LuaBinding);
}

// 0x827B23C0
void cMsgTriggerMissionMusic_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgTriggerMissionMusic &message = static_cast<const cMsgTriggerMissionMusic &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Trigger");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTrigger()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Key");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetKey()));
    lua_settable(luaState, -3);
}

// 0x827B2480
static void cMsgTriggerMissionMusic_HandleMessage_LuaBinding(const cMsgTriggerMissionMusic &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTriggerMissionMusic_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B2508
static int cMsgAIAssetsLoaded_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgAIAssetsLoaded msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAIAssetsLoaded with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B25E0
static void cMsgAIAssetsLoaded_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAIAssetsLoaded", cMsgAIAssetsLoaded_PostMessage_LuaBinding);
}

// 0x827B2640
void cMsgAIAssetsLoaded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B2650
static void cMsgAIAssetsLoaded_HandleMessage_LuaBinding(const cMsgAIAssetsLoaded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAIAssetsLoaded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B26D8
static int cMsgLocalSkaterChanged_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgLocalSkaterChanged msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgLocalSkaterChanged with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B27D8
static void cMsgLocalSkaterChanged_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgLocalSkaterChanged", cMsgLocalSkaterChanged_PostMessage_LuaBinding);
}

// 0x827B2838
void cMsgLocalSkaterChanged_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgLocalSkaterChanged &message = static_cast<const cMsgLocalSkaterChanged &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B28D8
static void cMsgLocalSkaterChanged_HandleMessage_LuaBinding(const cMsgLocalSkaterChanged &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgLocalSkaterChanged_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B2960
static int cMsgPlayerRadiusEnter_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgPlayerRadiusEnter msg(lua_tonumber(luaState, 2), static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPlayerRadiusEnter with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B2A70
static void cMsgPlayerRadiusEnter_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPlayerRadiusEnter", cMsgPlayerRadiusEnter_PostMessage_LuaBinding);
}

// 0x827B2AD0
void cMsgPlayerRadiusEnter_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPlayerRadiusEnter &message = static_cast<const cMsgPlayerRadiusEnter &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Distance");
    lua_pushnumber(luaState, message.GetDistance());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B2B80
static void cMsgPlayerRadiusEnter_HandleMessage_LuaBinding(const cMsgPlayerRadiusEnter &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPlayerRadiusEnter_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B2C08
static int cMsgPlayerRadiusExit_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgPlayerRadiusExit msg(lua_tonumber(luaState, 2), static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPlayerRadiusExit with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B2D18
static void cMsgPlayerRadiusExit_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPlayerRadiusExit", cMsgPlayerRadiusExit_PostMessage_LuaBinding);
}

// 0x827B2D78
void cMsgPlayerRadiusExit_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPlayerRadiusExit &message = static_cast<const cMsgPlayerRadiusExit &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Distance");
    lua_pushnumber(luaState, message.GetDistance());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B2E28
static void cMsgPlayerRadiusExit_HandleMessage_LuaBinding(const cMsgPlayerRadiusExit &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPlayerRadiusExit_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B2EB0
static int cMsgSkaterCreated_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSkaterCreated msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSkaterCreated with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B2FB0
static void cMsgSkaterCreated_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSkaterCreated", cMsgSkaterCreated_PostMessage_LuaBinding);
}

// 0x827B3010
void cMsgSkaterCreated_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSkaterCreated &message = static_cast<const cMsgSkaterCreated &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B30B0
static void cMsgSkaterCreated_HandleMessage_LuaBinding(const cMsgSkaterCreated &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSkaterCreated_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B3138
static int cMsgSkaterDestroyed_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSkaterDestroyed msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSkaterDestroyed with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B3238
static void cMsgSkaterDestroyed_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSkaterDestroyed", cMsgSkaterDestroyed_PostMessage_LuaBinding);
}

// 0x827B3298
void cMsgSkaterDestroyed_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSkaterDestroyed &message = static_cast<const cMsgSkaterDestroyed &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B3338
static void cMsgSkaterDestroyed_HandleMessage_LuaBinding(const cMsgSkaterDestroyed &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSkaterDestroyed_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B33C0
static int cMsgAreaEnter_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgAreaEnter msg(lua_tostring(luaState, 2), static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAreaEnter with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B34D8
static void cMsgAreaEnter_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAreaEnter", cMsgAreaEnter_PostMessage_LuaBinding);
}

// 0x827B3538
void cMsgAreaEnter_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAreaEnter &message = static_cast<const cMsgAreaEnter &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AreaName");
    lua_pushstring(luaState, message.GetAreaName());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B35E8
static void cMsgAreaEnter_HandleMessage_LuaBinding(const cMsgAreaEnter &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAreaEnter_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B3670
static int cMsgAreaExit_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgAreaExit msg(lua_tostring(luaState, 2), static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAreaExit with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B3788
static void cMsgAreaExit_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAreaExit", cMsgAreaExit_PostMessage_LuaBinding);
}

// 0x827B37E8
void cMsgAreaExit_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAreaExit &message = static_cast<const cMsgAreaExit &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AreaName");
    lua_pushstring(luaState, message.GetAreaName());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B3898
static void cMsgAreaExit_HandleMessage_LuaBinding(const cMsgAreaExit &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAreaExit_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B3920
static int cMsgChallengeAssetLoadComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgChallengeAssetLoadComplete msg(static_cast<unsigned __int64>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgChallengeAssetLoadComplete with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B3A20
static void cMsgChallengeAssetLoadComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgChallengeAssetLoadComplete", cMsgChallengeAssetLoadComplete_PostMessage_LuaBinding);
}

// 0x827B3A80
void cMsgChallengeAssetLoadComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgChallengeAssetLoadComplete &message = static_cast<const cMsgChallengeAssetLoadComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ActivityKey");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetActivityKey()));
    lua_settable(luaState, -3);
}

// 0x827B3B10
static void cMsgChallengeAssetLoadComplete_HandleMessage_LuaBinding(const cMsgChallengeAssetLoadComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgChallengeAssetLoadComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B3B98
static int cMsgCameramanSpeaking_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgCameramanSpeaking msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgCameramanSpeaking with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B3C90
static void cMsgCameramanSpeaking_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgCameramanSpeaking", cMsgCameramanSpeaking_PostMessage_LuaBinding);
}

// 0x827B3CF0
void cMsgCameramanSpeaking_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgCameramanSpeaking &message = static_cast<const cMsgCameramanSpeaking &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "IsPlaying");
    lua_pushboolean(luaState, message.GetIsPlaying());
    lua_settable(luaState, -3);
}

// 0x827B3D78
static void cMsgCameramanSpeaking_HandleMessage_LuaBinding(const cMsgCameramanSpeaking &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgCameramanSpeaking_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B3E00
void cMsgSpeechEnded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSpeechEnded &message = static_cast<const cMsgSpeechEnded &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Character");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "id");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.Getid()));
    lua_settable(luaState, -3);
}

// 0x827B3EB0
static void cMsgSpeechEnded_HandleMessage_LuaBinding(const cMsgSpeechEnded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSpeechEnded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B3F38
void cMsgSpeechStarted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSpeechStarted &message = static_cast<const cMsgSpeechStarted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Character");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "id");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.Getid()));
    lua_settable(luaState, -3);
}

// 0x827B3FE8
static void cMsgSpeechStarted_HandleMessage_LuaBinding(const cMsgSpeechStarted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSpeechStarted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B4070
static int cMsgAbandonChallenge_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgAbandonChallenge msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAbandonChallenge with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B4168
static void cMsgAbandonChallenge_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAbandonChallenge", cMsgAbandonChallenge_PostMessage_LuaBinding);
}

// 0x827B41C8
void cMsgAbandonChallenge_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAbandonChallenge &message = static_cast<const cMsgAbandonChallenge &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "IsQuitting");
    lua_pushboolean(luaState, message.GetIsQuitting());
    lua_settable(luaState, -3);
}

// 0x827B4250
static void cMsgAbandonChallenge_HandleMessage_LuaBinding(const cMsgAbandonChallenge &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAbandonChallenge_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B42D8
static int cMsgChallengeObjectiveComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgChallengeObjectiveComplete msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgChallengeObjectiveComplete with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B43B0
static void cMsgChallengeObjectiveComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgChallengeObjectiveComplete", cMsgChallengeObjectiveComplete_PostMessage_LuaBinding);
}

// 0x827B4410
void cMsgChallengeObjectiveComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B4420
static void cMsgChallengeObjectiveComplete_HandleMessage_LuaBinding(const cMsgChallengeObjectiveComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgChallengeObjectiveComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B44A8
static int cMsgFinalResultsReady_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgFinalResultsReady msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFinalResultsReady with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B4580
static void cMsgFinalResultsReady_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFinalResultsReady", cMsgFinalResultsReady_PostMessage_LuaBinding);
}

// 0x827B45E0
void cMsgFinalResultsReady_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B45F0
static void cMsgFinalResultsReady_HandleMessage_LuaBinding(const cMsgFinalResultsReady &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFinalResultsReady_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B4678
static int cMsgLoadingComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgLoadingComplete msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgLoadingComplete with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B4750
static void cMsgLoadingComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgLoadingComplete", cMsgLoadingComplete_PostMessage_LuaBinding);
}

// 0x827B47B0
void cMsgLoadingComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B47C0
static void cMsgLoadingComplete_HandleMessage_LuaBinding(const cMsgLoadingComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgLoadingComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B4848
static int cMsgMarkerReset_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgMarkerReset msg(static_cast<int>(lua_tonumber(luaState, 2)),
                            static_cast<int>(lua_tonumber(luaState, 3)),
                            static_cast<int>(lua_tonumber(luaState, 4)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgMarkerReset with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B4998
static void cMsgMarkerReset_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgMarkerReset", cMsgMarkerReset_PostMessage_LuaBinding);
}

// 0x827B49F8
void cMsgMarkerReset_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgMarkerReset &message = static_cast<const cMsgMarkerReset &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ChallengeType");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetChallengeType()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "MarkerState");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetMarkerState()));
    lua_settable(luaState, -3);
}

// 0x827B4B08
static void cMsgMarkerReset_HandleMessage_LuaBinding(const cMsgMarkerReset &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgMarkerReset_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B4B90
static int cMsgPlayerDisconnected_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgPlayerDisconnected msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPlayerDisconnected with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B4C90
static void cMsgPlayerDisconnected_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPlayerDisconnected", cMsgPlayerDisconnected_PostMessage_LuaBinding);
}

// 0x827B4CF0
void cMsgPlayerDisconnected_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPlayerDisconnected &message = static_cast<const cMsgPlayerDisconnected &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerIndex()));
    lua_settable(luaState, -3);
}

// 0x827B4D90
static void cMsgPlayerDisconnected_HandleMessage_LuaBinding(const cMsgPlayerDisconnected &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPlayerDisconnected_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B4E18
static int cMsgPostChallengeDisplayExit_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgPostChallengeDisplayExit msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPostChallengeDisplayExit with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B4EF0
static void cMsgPostChallengeDisplayExit_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPostChallengeDisplayExit", cMsgPostChallengeDisplayExit_PostMessage_LuaBinding);
}

// 0x827B4F50
void cMsgPostChallengeDisplayExit_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B4F60
static void cMsgPostChallengeDisplayExit_HandleMessage_LuaBinding(const cMsgPostChallengeDisplayExit &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPostChallengeDisplayExit_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B4FE8
static int cMsgRestartChallenge_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgRestartChallenge msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgRestartChallenge with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B50E8
static void cMsgRestartChallenge_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgRestartChallenge", cMsgRestartChallenge_PostMessage_LuaBinding);
}

// 0x827B5148
void cMsgRestartChallenge_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRestartChallenge &message = static_cast<const cMsgRestartChallenge &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B51E8
static void cMsgRestartChallenge_HandleMessage_LuaBinding(const cMsgRestartChallenge &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRestartChallenge_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B5270
static int cMsgTerminateChallenge_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgTerminateChallenge msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTerminateChallenge with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B5348
static void cMsgTerminateChallenge_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTerminateChallenge", cMsgTerminateChallenge_PostMessage_LuaBinding);
}

// 0x827B53A8
void cMsgTerminateChallenge_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B53B8
static void cMsgTerminateChallenge_HandleMessage_LuaBinding(const cMsgTerminateChallenge &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTerminateChallenge_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B5440
static int cMsgWinChallenge_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgWinChallenge msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgWinChallenge with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B5518
static void cMsgWinChallenge_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgWinChallenge", cMsgWinChallenge_PostMessage_LuaBinding);
}

// 0x827B5578
void cMsgWinChallenge_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B5588
static void cMsgWinChallenge_HandleMessage_LuaBinding(const cMsgWinChallenge &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgWinChallenge_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B5610
static int cMsgDebugKill_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgDebugKill msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgDebugKill with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B56E8
static void cMsgDebugKill_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgDebugKill", cMsgDebugKill_PostMessage_LuaBinding);
}

// 0x827B5748
void cMsgDebugKill_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B5758
static void cMsgDebugKill_HandleMessage_LuaBinding(const cMsgDebugKill &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgDebugKill_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B57E0
static int cMsgDebugLose_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgDebugLose msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgDebugLose with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B58E0
static void cMsgDebugLose_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgDebugLose", cMsgDebugLose_PostMessage_LuaBinding);
}

// 0x827B5940
void cMsgDebugLose_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgDebugLose &message = static_cast<const cMsgDebugLose &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B59E0
static void cMsgDebugLose_HandleMessage_LuaBinding(const cMsgDebugLose &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgDebugLose_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B5A68
static int cMsgDebugWin_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgDebugWin msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgDebugWin with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B5B68
static void cMsgDebugWin_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgDebugWin", cMsgDebugWin_PostMessage_LuaBinding);
}

// 0x827B5BC8
void cMsgDebugWin_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgDebugWin &message = static_cast<const cMsgDebugWin &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B5C68
static void cMsgDebugWin_HandleMessage_LuaBinding(const cMsgDebugWin &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgDebugWin_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B5CF0
static int cMsgHUDComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDComplete msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDComplete with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B5DC8
static void cMsgHUDComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDComplete", cMsgHUDComplete_PostMessage_LuaBinding);
}

// 0x827B5E28
void cMsgHUDComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B5E38
static void cMsgHUDComplete_HandleMessage_LuaBinding(const cMsgHUDComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B5EC0
static int cMsgHUDContinue_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDContinue msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDContinue with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B5F98
static void cMsgHUDContinue_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDContinue", cMsgHUDContinue_PostMessage_LuaBinding);
}

// 0x827B5FF8
void cMsgHUDContinue_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B6008
static void cMsgHUDContinue_HandleMessage_LuaBinding(const cMsgHUDContinue &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDContinue_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B6090
static int cMsgHUDLoaded_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDLoaded msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDLoaded with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B6168
static void cMsgHUDLoaded_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDLoaded", cMsgHUDLoaded_PostMessage_LuaBinding);
}

// 0x827B61C8
void cMsgHUDLoaded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B61D8
static void cMsgHUDLoaded_HandleMessage_LuaBinding(const cMsgHUDLoaded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDLoaded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B6260
static int cMsgHUDNo_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDNo msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDNo with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B6338
static void cMsgHUDNo_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDNo", cMsgHUDNo_PostMessage_LuaBinding);
}

// 0x827B6398
void cMsgHUDNo_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B63A8
static void cMsgHUDNo_HandleMessage_LuaBinding(const cMsgHUDNo &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDNo_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B6430
static int cMsgHUDOverlay_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDOverlay msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDOverlay with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B6508
static void cMsgHUDOverlay_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDOverlay", cMsgHUDOverlay_PostMessage_LuaBinding);
}

// 0x827B6568
void cMsgHUDOverlay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B6578
static void cMsgHUDOverlay_HandleMessage_LuaBinding(const cMsgHUDOverlay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDOverlay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B6600
static int cMsgHUDRampSelected_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDRampSelected msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDRampSelected with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B66D8
static void cMsgHUDRampSelected_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDRampSelected", cMsgHUDRampSelected_PostMessage_LuaBinding);
}

// 0x827B6738
void cMsgHUDRampSelected_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B6748
static void cMsgHUDRampSelected_HandleMessage_LuaBinding(const cMsgHUDRampSelected &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDRampSelected_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B67D0
static int cMsgHUDRequestNIS_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDRequestNIS msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDRequestNIS with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B68A8
static void cMsgHUDRequestNIS_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDRequestNIS", cMsgHUDRequestNIS_PostMessage_LuaBinding);
}

// 0x827B6908
void cMsgHUDRequestNIS_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B6918
static void cMsgHUDRequestNIS_HandleMessage_LuaBinding(const cMsgHUDRequestNIS &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDRequestNIS_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B69A0
static int cMsgHUDRetry_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDRetry msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDRetry with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B6A78
static void cMsgHUDRetry_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDRetry", cMsgHUDRetry_PostMessage_LuaBinding);
}

// 0x827B6AD8
void cMsgHUDRetry_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B6AE8
static void cMsgHUDRetry_HandleMessage_LuaBinding(const cMsgHUDRetry &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDRetry_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B6B70
static int cMsgHUDStreetSelected_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDStreetSelected msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDStreetSelected with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B6C48
static void cMsgHUDStreetSelected_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDStreetSelected", cMsgHUDStreetSelected_PostMessage_LuaBinding);
}

// 0x827B6CA8
void cMsgHUDStreetSelected_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B6CB8
static void cMsgHUDStreetSelected_HandleMessage_LuaBinding(const cMsgHUDStreetSelected &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDStreetSelected_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B6D40
static int cMsgHUDYes_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgHUDYes msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgHUDYes with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B6E18
static void cMsgHUDYes_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgHUDYes", cMsgHUDYes_PostMessage_LuaBinding);
}

// 0x827B6E78
void cMsgHUDYes_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B6E88
static void cMsgHUDYes_HandleMessage_LuaBinding(const cMsgHUDYes &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgHUDYes_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B6F10
static int cMsgFreezeFrameDetected_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgFreezeFrameDetected msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFreezeFrameDetected with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B6FE8
static void cMsgFreezeFrameDetected_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFreezeFrameDetected", cMsgFreezeFrameDetected_PostMessage_LuaBinding);
}

// 0x827B7048
void cMsgFreezeFrameDetected_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B7058
static void cMsgFreezeFrameDetected_HandleMessage_LuaBinding(const cMsgFreezeFrameDetected &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFreezeFrameDetected_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B70E0
static int cMsgNPCSkaterKnockedDown_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNPCSkaterKnockedDown msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNPCSkaterKnockedDown with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B71B8
static void cMsgNPCSkaterKnockedDown_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNPCSkaterKnockedDown", cMsgNPCSkaterKnockedDown_PostMessage_LuaBinding);
}

// 0x827B7218
void cMsgNPCSkaterKnockedDown_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B7228
static void cMsgNPCSkaterKnockedDown_HandleMessage_LuaBinding(const cMsgNPCSkaterKnockedDown &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNPCSkaterKnockedDown_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B72B0
static int cMsgPhotographerKnockedDown_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgPhotographerKnockedDown msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPhotographerKnockedDown with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B7388
static void cMsgPhotographerKnockedDown_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPhotographerKnockedDown", cMsgPhotographerKnockedDown_PostMessage_LuaBinding);
}

// 0x827B73E8
void cMsgPhotographerKnockedDown_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827B73F8
static void cMsgPhotographerKnockedDown_HandleMessage_LuaBinding(const cMsgPhotographerKnockedDown &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPhotographerKnockedDown_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B7480
static int cMsgSkaterAutoPumped_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSkaterAutoPumped msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSkaterAutoPumped with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B7580
static void cMsgSkaterAutoPumped_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSkaterAutoPumped", cMsgSkaterAutoPumped_PostMessage_LuaBinding);
}

// 0x827B75E0
void cMsgSkaterAutoPumped_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSkaterAutoPumped &message = static_cast<const cMsgSkaterAutoPumped &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B7680
static void cMsgSkaterAutoPumped_HandleMessage_LuaBinding(const cMsgSkaterAutoPumped &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSkaterAutoPumped_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B7708
static int cMsgSkaterPushed_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgSkaterPushed msg(static_cast<int>(lua_tonumber(luaState, 2)),
                             static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSkaterPushed with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B7830
static void cMsgSkaterPushed_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSkaterPushed", cMsgSkaterPushed_PostMessage_LuaBinding);
}

// 0x827B7890
void cMsgSkaterPushed_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSkaterPushed &message = static_cast<const cMsgSkaterPushed &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PushAttempts");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPushAttempts()));
    lua_settable(luaState, -3);
}

// 0x827B7958
static void cMsgSkaterPushed_HandleMessage_LuaBinding(const cMsgSkaterPushed &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSkaterPushed_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B79E0
static int cMsgSkaterTeleportComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSkaterTeleportComplete msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSkaterTeleportComplete with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B7AE0
static void cMsgSkaterTeleportComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSkaterTeleportComplete", cMsgSkaterTeleportComplete_PostMessage_LuaBinding);
}

// 0x827B7B40
void cMsgSkaterTeleportComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSkaterTeleportComplete &message = static_cast<const cMsgSkaterTeleportComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B7BE0
static void cMsgSkaterTeleportComplete_HandleMessage_LuaBinding(const cMsgSkaterTeleportComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSkaterTeleportComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B7C68
static int cMsgAutoTimeComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgAutoTimeComplete msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAutoTimeComplete with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B7D68
static void cMsgAutoTimeComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAutoTimeComplete", cMsgAutoTimeComplete_PostMessage_LuaBinding);
}

// 0x827B7DC8
void cMsgAutoTimeComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAutoTimeComplete &message = static_cast<const cMsgAutoTimeComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AutoTimerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAutoTimerID()));
    lua_settable(luaState, -3);
}

// 0x827B7E68
static void cMsgAutoTimeComplete_HandleMessage_LuaBinding(const cMsgAutoTimeComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAutoTimeComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B7EF0
static int cMsgEnterFilmReplay_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 5)
    {
        cMsgEnterFilmReplay msg(static_cast<unsigned int>(lua_tonumber(luaState, 2)),
                                static_cast<unsigned int>(lua_tonumber(luaState, 3)),
                                static_cast<int>(lua_tonumber(luaState, 4)),
                                lua_toboolean(luaState, 5) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgEnterFilmReplay with %d parameters instead of 4... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B8068
static void cMsgEnterFilmReplay_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgEnterFilmReplay", cMsgEnterFilmReplay_PostMessage_LuaBinding);
}

// 0x827B80C8
void cMsgEnterFilmReplay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgEnterFilmReplay &message = static_cast<const cMsgEnterFilmReplay &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StartFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "EndFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetEndFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "AutoTimeID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAutoTimeID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "IsSecurityFilm");
    lua_pushboolean(luaState, message.GetIsSecurityFilm());
    lua_settable(luaState, -3);
}

// 0x827B8200
static void cMsgEnterFilmReplay_HandleMessage_LuaBinding(const cMsgEnterFilmReplay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnterFilmReplay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B8288
void cMsgEnterPhotoReplay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgEnterPhotoReplay &message = static_cast<const cMsgEnterPhotoReplay &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StartFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "EndFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetEndFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "AutoTimeID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAutoTimeID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ReplayFrames");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "FreezeFrameDelay");
    lua_pushnumber(luaState, message.GetFreezeFrameDelay());
    lua_settable(luaState, -3);
}

// 0x827B83E8
static void cMsgEnterPhotoReplay_HandleMessage_LuaBinding(const cMsgEnterPhotoReplay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnterPhotoReplay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B8470
static int cMsgEnterSecurityReplay_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgEnterSecurityReplay msg(static_cast<unsigned int>(lua_tonumber(luaState, 2)),
                                    static_cast<unsigned int>(lua_tonumber(luaState, 3)),
                                    static_cast<int>(lua_tonumber(luaState, 4)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgEnterSecurityReplay with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B85C0
static void cMsgEnterSecurityReplay_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgEnterSecurityReplay", cMsgEnterSecurityReplay_PostMessage_LuaBinding);
}

// 0x827B8620
void cMsgEnterSecurityReplay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgEnterSecurityReplay &message = static_cast<const cMsgEnterSecurityReplay &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StartFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "EndFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetEndFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "AutoTimeID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAutoTimeID()));
    lua_settable(luaState, -3);
}

// 0x827B8728
static void cMsgEnterSecurityReplay_HandleMessage_LuaBinding(const cMsgEnterSecurityReplay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnterSecurityReplay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B87B0
static int cMsgPhotoReplayComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgPhotoReplayComplete msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPhotoReplayComplete with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B88B0
static void cMsgPhotoReplayComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPhotoReplayComplete", cMsgPhotoReplayComplete_PostMessage_LuaBinding);
}

// 0x827B8910
void cMsgPhotoReplayComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPhotoReplayComplete &message = static_cast<const cMsgPhotoReplayComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PhotoReplayID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPhotoReplayID()));
    lua_settable(luaState, -3);
}

// 0x827B89B0
static void cMsgPhotoReplayComplete_HandleMessage_LuaBinding(const cMsgPhotoReplayComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPhotoReplayComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B8A38
static int cMsgSecurityReplayComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSecurityReplayComplete msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSecurityReplayComplete with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B8B38
static void cMsgSecurityReplayComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSecurityReplayComplete", cMsgSecurityReplayComplete_PostMessage_LuaBinding);
}

// 0x827B8B98
void cMsgSecurityReplayComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSecurityReplayComplete &message = static_cast<const cMsgSecurityReplayComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "SecurityReplayID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetSecurityReplayID()));
    lua_settable(luaState, -3);
}

// 0x827B8C38
static void cMsgSecurityReplayComplete_HandleMessage_LuaBinding(const cMsgSecurityReplayComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSecurityReplayComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B8CC0
static int cMsgAirCompleted_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgAirCompleted msg(static_cast<int>(lua_tonumber(luaState, 2)),
                             static_cast<int>(lua_tonumber(luaState, 3)),
                             static_cast<int>(lua_tonumber(luaState, 4)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAirCompleted with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B8E10
static void cMsgAirCompleted_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAirCompleted", cMsgAirCompleted_PostMessage_LuaBinding);
}

// 0x827B8E70
void cMsgAirCompleted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAirCompleted &message = static_cast<const cMsgAirCompleted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Wipedout");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetWipedout()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "FirstScorableId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetFirstScorableId()));
    lua_settable(luaState, -3);
}

// 0x827B8F80
static void cMsgAirCompleted_HandleMessage_LuaBinding(const cMsgAirCompleted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAirCompleted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B9008
static int cMsgGrindCompleted_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgGrindCompleted msg(static_cast<int>(lua_tonumber(luaState, 2)),
                               static_cast<int>(lua_tonumber(luaState, 3)),
                               lua_tonumber(luaState, 4));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgGrindCompleted with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B9150
static void cMsgGrindCompleted_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgGrindCompleted", cMsgGrindCompleted_PostMessage_LuaBinding);
}

// 0x827B91B0
void cMsgGrindCompleted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgGrindCompleted &message = static_cast<const cMsgGrindCompleted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Wipedout");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetWipedout()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "GrindLength");
    lua_pushnumber(luaState, message.GetGrindLength());
    lua_settable(luaState, -3);
}

// 0x827B92A8
static void cMsgGrindCompleted_HandleMessage_LuaBinding(const cMsgGrindCompleted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgGrindCompleted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B9330
static int cMsgLineTimerExpired_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgLineTimerExpired msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgLineTimerExpired with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B9430
static void cMsgLineTimerExpired_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgLineTimerExpired", cMsgLineTimerExpired_PostMessage_LuaBinding);
}

// 0x827B9490
void cMsgLineTimerExpired_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgLineTimerExpired &message = static_cast<const cMsgLineTimerExpired &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B9530
static void cMsgLineTimerExpired_HandleMessage_LuaBinding(const cMsgLineTimerExpired &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgLineTimerExpired_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B95B8
static int cMsgLineTimerStarted_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgLineTimerStarted msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgLineTimerStarted with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B96B8
static void cMsgLineTimerStarted_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgLineTimerStarted", cMsgLineTimerStarted_PostMessage_LuaBinding);
}

// 0x827B9718
void cMsgLineTimerStarted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgLineTimerStarted &message = static_cast<const cMsgLineTimerStarted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827B97B8
static void cMsgLineTimerStarted_HandleMessage_LuaBinding(const cMsgLineTimerStarted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgLineTimerStarted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B9840
static int cMsgManualCompleted_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgManualCompleted msg(static_cast<int>(lua_tonumber(luaState, 2)),
                                static_cast<int>(lua_tonumber(luaState, 3)),
                                lua_tonumber(luaState, 4));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgManualCompleted with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B9988
static void cMsgManualCompleted_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgManualCompleted", cMsgManualCompleted_PostMessage_LuaBinding);
}

// 0x827B99E8
void cMsgManualCompleted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgManualCompleted &message = static_cast<const cMsgManualCompleted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Wipedout");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetWipedout()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ManualLength");
    lua_pushnumber(luaState, message.GetManualLength());
    lua_settable(luaState, -3);
}

// 0x827B9AE0
static void cMsgManualCompleted_HandleMessage_LuaBinding(const cMsgManualCompleted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgManualCompleted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B9B68
static int cMsgPointsAwarded_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgPointsAwarded msg(static_cast<int>(lua_tonumber(luaState, 2)),
                              static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPointsAwarded with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B9C90
static void cMsgPointsAwarded_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPointsAwarded", cMsgPointsAwarded_PostMessage_LuaBinding);
}

// 0x827B9CF0
void cMsgPointsAwarded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPointsAwarded &message = static_cast<const cMsgPointsAwarded &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Score");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetScore()));
    lua_settable(luaState, -3);
}

// 0x827B9DB8
static void cMsgPointsAwarded_HandleMessage_LuaBinding(const cMsgPointsAwarded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPointsAwarded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827B9E40
static int cMsgPowerslideCompleted_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgPowerslideCompleted msg(static_cast<int>(lua_tonumber(luaState, 2)),
                                    static_cast<int>(lua_tonumber(luaState, 3)),
                                    lua_tonumber(luaState, 4));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPowerslideCompleted with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827B9F88
static void cMsgPowerslideCompleted_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPowerslideCompleted", cMsgPowerslideCompleted_PostMessage_LuaBinding);
}

// 0x827B9FE8
void cMsgPowerslideCompleted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPowerslideCompleted &message = static_cast<const cMsgPowerslideCompleted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Wipedout");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetWipedout()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PowerslideLength");
    lua_pushnumber(luaState, message.GetPowerslideLength());
    lua_settable(luaState, -3);
}

// 0x827BA0E0
static void cMsgPowerslideCompleted_HandleMessage_LuaBinding(const cMsgPowerslideCompleted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPowerslideCompleted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BA168
static int cMsgSecurityCaught_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSecurityCaught msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSecurityCaught with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BA268
static void cMsgSecurityCaught_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSecurityCaught", cMsgSecurityCaught_PostMessage_LuaBinding);
}

// 0x827BA2C8
void cMsgSecurityCaught_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSecurityCaught &message = static_cast<const cMsgSecurityCaught &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);
}

// 0x827BA368
static void cMsgSecurityCaught_HandleMessage_LuaBinding(const cMsgSecurityCaught &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSecurityCaught_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BA3F0
static int cMsgSecurityEnterNoSkate_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSecurityEnterNoSkate msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSecurityEnterNoSkate with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BA4F0
static void cMsgSecurityEnterNoSkate_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSecurityEnterNoSkate", cMsgSecurityEnterNoSkate_PostMessage_LuaBinding);
}

// 0x827BA550
void cMsgSecurityEnterNoSkate_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSecurityEnterNoSkate &message = static_cast<const cMsgSecurityEnterNoSkate &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827BA5F0
static void cMsgSecurityEnterNoSkate_HandleMessage_LuaBinding(const cMsgSecurityEnterNoSkate &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSecurityEnterNoSkate_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BA678
static int cMsgSecurityExitNoSkate_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSecurityExitNoSkate msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSecurityExitNoSkate with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BA778
static void cMsgSecurityExitNoSkate_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSecurityExitNoSkate", cMsgSecurityExitNoSkate_PostMessage_LuaBinding);
}

// 0x827BA7D8
void cMsgSecurityExitNoSkate_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSecurityExitNoSkate &message = static_cast<const cMsgSecurityExitNoSkate &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827BA878
static void cMsgSecurityExitNoSkate_HandleMessage_LuaBinding(const cMsgSecurityExitNoSkate &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSecurityExitNoSkate_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BA900
static int cMsgSecurityGaveUp_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSecurityGaveUp msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSecurityGaveUp with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BAA00
static void cMsgSecurityGaveUp_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSecurityGaveUp", cMsgSecurityGaveUp_PostMessage_LuaBinding);
}

// 0x827BAA60
void cMsgSecurityGaveUp_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSecurityGaveUp &message = static_cast<const cMsgSecurityGaveUp &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);
}

// 0x827BAB00
static void cMsgSecurityGaveUp_HandleMessage_LuaBinding(const cMsgSecurityGaveUp &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSecurityGaveUp_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BAB88
static int cMsgSecurityKnockedDown_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSecurityKnockedDown msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSecurityKnockedDown with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BAC88
static void cMsgSecurityKnockedDown_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSecurityKnockedDown", cMsgSecurityKnockedDown_PostMessage_LuaBinding);
}

// 0x827BACE8
void cMsgSecurityKnockedDown_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSecurityKnockedDown &message = static_cast<const cMsgSecurityKnockedDown &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);
}

// 0x827BAD88
static void cMsgSecurityKnockedDown_HandleMessage_LuaBinding(const cMsgSecurityKnockedDown &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSecurityKnockedDown_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BAE10
static int cMsgSecuritySpotted_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSecuritySpotted msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSecuritySpotted with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BAF10
static void cMsgSecuritySpotted_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSecuritySpotted", cMsgSecuritySpotted_PostMessage_LuaBinding);
}

// 0x827BAF70
void cMsgSecuritySpotted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSecuritySpotted &message = static_cast<const cMsgSecuritySpotted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);
}

// 0x827BB010
static void cMsgSecuritySpotted_HandleMessage_LuaBinding(const cMsgSecuritySpotted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSecuritySpotted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BB098
static int cMsgStateEnter_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgStateEnter msg(lua_tostring(luaState, 2));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgStateEnter with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BB188
static void cMsgStateEnter_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgStateEnter", cMsgStateEnter_PostMessage_LuaBinding);
}

// 0x827BB1E8
void cMsgStateEnter_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgStateEnter &message = static_cast<const cMsgStateEnter &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StateName");
    lua_pushstring(luaState, message.GetStateName());
    lua_settable(luaState, -3);
}

// 0x827BB270
static void cMsgStateEnter_HandleMessage_LuaBinding(const cMsgStateEnter &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgStateEnter_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BB2F8
static int cMsgStateExit_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgStateExit msg(lua_tostring(luaState, 2));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgStateExit with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BB3E8
static void cMsgStateExit_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgStateExit", cMsgStateExit_PostMessage_LuaBinding);
}

// 0x827BB448
void cMsgStateExit_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgStateExit &message = static_cast<const cMsgStateExit &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StateName");
    lua_pushstring(luaState, message.GetStateName());
    lua_settable(luaState, -3);
}

// 0x827BB4D0
static void cMsgStateExit_HandleMessage_LuaBinding(const cMsgStateExit &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgStateExit_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BB558
static int cMsgTimerExpired_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgTimerExpired msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTimerExpired with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BB658
static void cMsgTimerExpired_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTimerExpired", cMsgTimerExpired_PostMessage_LuaBinding);
}

// 0x827BB6B8
void cMsgTimerExpired_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgTimerExpired &message = static_cast<const cMsgTimerExpired &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "TimerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTimerID()));
    lua_settable(luaState, -3);
}

// 0x827BB758
static void cMsgTimerExpired_HandleMessage_LuaBinding(const cMsgTimerExpired &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTimerExpired_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BB7E0
static int cMsgTransitionBeginComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgTransitionBeginComplete msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTransitionBeginComplete with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BB8B8
static void cMsgTransitionBeginComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTransitionBeginComplete", cMsgTransitionBeginComplete_PostMessage_LuaBinding);
}

// 0x827BB918
void cMsgTransitionBeginComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827BB928
static void cMsgTransitionBeginComplete_HandleMessage_LuaBinding(const cMsgTransitionBeginComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTransitionBeginComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BB9B0
static int cMsgTransitionEndComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgTransitionEndComplete msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTransitionEndComplete with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BBA88
static void cMsgTransitionEndComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTransitionEndComplete", cMsgTransitionEndComplete_PostMessage_LuaBinding);
}

// 0x827BBAE8
void cMsgTransitionEndComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827BBAF8
static void cMsgTransitionEndComplete_HandleMessage_LuaBinding(const cMsgTransitionEndComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTransitionEndComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BBB80
static int cMsgBonesBroken_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgBonesBroken msg(static_cast<int>(lua_tonumber(luaState, 2)),
                            static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgBonesBroken with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BBCA8
static void cMsgBonesBroken_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgBonesBroken", cMsgBonesBroken_PostMessage_LuaBinding);
}

// 0x827BBD08
void cMsgBonesBroken_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgBonesBroken &message = static_cast<const cMsgBonesBroken &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "BonesCount");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetBonesCount()));
    lua_settable(luaState, -3);
}

// 0x827BBDD0
static void cMsgBonesBroken_HandleMessage_LuaBinding(const cMsgBonesBroken &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgBonesBroken_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BBE58
static int cMsgSequenceComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 9)
    {
        cMsgSequenceComplete msg(static_cast<int>(lua_tonumber(luaState, 2)),
                                 static_cast<int>(lua_tonumber(luaState, 3)),
                                 static_cast<int>(lua_tonumber(luaState, 4)),
                                 static_cast<int>(lua_tonumber(luaState, 5)),
                                 static_cast<int>(lua_tonumber(luaState, 6)),
                                 static_cast<int>(lua_tonumber(luaState, 7)),
                                 lua_toboolean(luaState, 8) != 0,
                                 static_cast<int>(lua_tonumber(luaState, 9)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSequenceComplete with %d parameters instead of 8... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BC070
static void cMsgSequenceComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSequenceComplete", cMsgSequenceComplete_PostMessage_LuaBinding);
}

// 0x827BC0D0
void cMsgSequenceComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSequenceComplete &message = static_cast<const cMsgSequenceComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "SequenceScore");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetSequenceScore()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StartVisualGameTick");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartVisualGameTick()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StartTick");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartTick()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "TotalTrickCount");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTotalTrickCount()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StoredTrickCount");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStoredTrickCount()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Wipedout");
    lua_pushboolean(luaState, message.GetWipedout());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StartSimGameTick");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartSimGameTick()));
    lua_settable(luaState, -3);
}

// 0x827BC328
static void cMsgSequenceComplete_HandleMessage_LuaBinding(const cMsgSequenceComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSequenceComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BC3B0
static int cMsgTrickCallout_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgTrickCallout msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTrickCallout with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BC4B0
static void cMsgTrickCallout_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTrickCallout", cMsgTrickCallout_PostMessage_LuaBinding);
}

// 0x827BC510
void cMsgTrickCallout_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgTrickCallout &message = static_cast<const cMsgTrickCallout &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "TrickID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTrickID()));
    lua_settable(luaState, -3);
}

// 0x827BC5B0
static void cMsgTrickCallout_HandleMessage_LuaBinding(const cMsgTrickCallout &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTrickCallout_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BC638
static int cMsgTrickCalloutDone_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgTrickCalloutDone msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTrickCalloutDone with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BC738
static void cMsgTrickCalloutDone_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTrickCalloutDone", cMsgTrickCalloutDone_PostMessage_LuaBinding);
}

// 0x827BC798
void cMsgTrickCalloutDone_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgTrickCalloutDone &message = static_cast<const cMsgTrickCalloutDone &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827BC838
static void cMsgTrickCalloutDone_HandleMessage_LuaBinding(const cMsgTrickCalloutDone &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTrickCalloutDone_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827E6EF8
static int cMsgTrickComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 8)
    {
        Util::FastString<36> trickName(lua_tostring(luaState, 2));
        cMsgTrickComplete msg(trickName,
                              static_cast<int>(lua_tonumber(luaState, 3)),
                              static_cast<int>(lua_tonumber(luaState, 4)),
                              static_cast<int>(lua_tonumber(luaState, 5)),
                              static_cast<int>(lua_tonumber(luaState, 6)),
                              static_cast<int>(lua_tonumber(luaState, 7)),
                              static_cast<int>(lua_tonumber(luaState, 8)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTrickComplete with %d parameters instead of 7... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827E7B40
static void cMsgTrickComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTrickComplete", cMsgTrickComplete_PostMessage_LuaBinding);
}

// 0x827BC8C0
void cMsgTrickComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgTrickComplete &message = static_cast<const cMsgTrickComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "TrickName");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "TrickIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTrickIndex()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "TrickType");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTrickType()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "TrickScore");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTrickScore()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "TrickReversed");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTrickReversed()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "TrickEntry");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTrickEntry()));
    lua_settable(luaState, -3);
}

// 0x827BCAC8
static void cMsgTrickComplete_HandleMessage_LuaBinding(const cMsgTrickComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTrickComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BCB50
static int cMsgWipeout_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgWipeout msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgWipeout with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BCC50
static void cMsgWipeout_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgWipeout", cMsgWipeout_PostMessage_LuaBinding);
}

// 0x827BCCB0
void cMsgWipeout_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgWipeout &message = static_cast<const cMsgWipeout &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827BCD50
static void cMsgWipeout_HandleMessage_LuaBinding(const cMsgWipeout &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgWipeout_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BCDD8
static int cMsgBoundaryTriggered_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgBoundaryTriggered msg(static_cast<int>(lua_tonumber(luaState, 2)),
                                  static_cast<int>(lua_tonumber(luaState, 3)),
                                  lua_toboolean(luaState, 4) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgBoundaryTriggered with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BCF28
static void cMsgBoundaryTriggered_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgBoundaryTriggered", cMsgBoundaryTriggered_PostMessage_LuaBinding);
}

// 0x827BCF88
void cMsgBoundaryTriggered_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgBoundaryTriggered &message = static_cast<const cMsgBoundaryTriggered &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "BoundaryID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetBoundaryID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "InBoundary");
    lua_pushboolean(luaState, message.GetInBoundary());
    lua_settable(luaState, -3);
}

// 0x827BD080
static void cMsgBoundaryTriggered_HandleMessage_LuaBinding(const cMsgBoundaryTriggered &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgBoundaryTriggered_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BD108
static int cMsgTriggerEnterCollision_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgTriggerEnterCollision msg(static_cast<unsigned __int64>(lua_tonumber(luaState, 2)),
                                      static_cast<unsigned __int64>(lua_tonumber(luaState, 3)),
                                      static_cast<int>(lua_tonumber(luaState, 4)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTriggerEnterCollision with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BD258
static void cMsgTriggerEnterCollision_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTriggerEnterCollision", cMsgTriggerEnterCollision_PostMessage_LuaBinding);
}

// 0x827BD2B8
void cMsgTriggerEnterCollision_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgTriggerEnterCollision &message = static_cast<const cMsgTriggerEnterCollision &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "VolumeID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetVolumeID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PathedVolumeID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPathedVolumeID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827BD3A8
static void cMsgTriggerEnterCollision_HandleMessage_LuaBinding(const cMsgTriggerEnterCollision &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTriggerEnterCollision_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BD430
static int cMsgTriggerExitCollision_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgTriggerExitCollision msg(static_cast<unsigned __int64>(lua_tonumber(luaState, 2)),
                                     static_cast<unsigned __int64>(lua_tonumber(luaState, 3)),
                                     static_cast<int>(lua_tonumber(luaState, 4)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgTriggerExitCollision with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BD580
static void cMsgTriggerExitCollision_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgTriggerExitCollision", cMsgTriggerExitCollision_PostMessage_LuaBinding);
}

// 0x827BD5E0
void cMsgTriggerExitCollision_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgTriggerExitCollision &message = static_cast<const cMsgTriggerExitCollision &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "VolumeID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetVolumeID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PathedVolumeID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPathedVolumeID()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827BD6D0
static void cMsgTriggerExitCollision_HandleMessage_LuaBinding(const cMsgTriggerExitCollision &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTriggerExitCollision_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BD758
void cMsgCallSpeechEnded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgCallSpeechEnded &message = static_cast<const cMsgCallSpeechEnded &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Character");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "id");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.Getid()));
    lua_settable(luaState, -3);
}

// 0x827BD808
static void cMsgCallSpeechEnded_HandleMessage_LuaBinding(const cMsgCallSpeechEnded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgCallSpeechEnded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BD890
void cMsgCallSpeechStarted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgCallSpeechStarted &message = static_cast<const cMsgCallSpeechStarted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Character");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "id");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.Getid()));
    lua_settable(luaState, -3);
}

// 0x827BD940
static void cMsgCallSpeechStarted_HandleMessage_LuaBinding(const cMsgCallSpeechStarted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgCallSpeechStarted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BD9C8
static int cMsgControllerInserted_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgControllerInserted msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgControllerInserted with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BDAC8
static void cMsgControllerInserted_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgControllerInserted", cMsgControllerInserted_PostMessage_LuaBinding);
}

// 0x827BDB28
void cMsgControllerInserted_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgControllerInserted &message = static_cast<const cMsgControllerInserted &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ControllerIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetControllerIndex()));
    lua_settable(luaState, -3);
}

// 0x827BDBC8
static void cMsgControllerInserted_HandleMessage_LuaBinding(const cMsgControllerInserted &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgControllerInserted_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BDC50
static int cMsgControllerRemoved_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgControllerRemoved msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgControllerRemoved with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BDD50
static void cMsgControllerRemoved_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgControllerRemoved", cMsgControllerRemoved_PostMessage_LuaBinding);
}

// 0x827BDDB0
void cMsgControllerRemoved_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgControllerRemoved &message = static_cast<const cMsgControllerRemoved &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ControllerIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetControllerIndex()));
    lua_settable(luaState, -3);
}

// 0x827BDE50
static void cMsgControllerRemoved_HandleMessage_LuaBinding(const cMsgControllerRemoved &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgControllerRemoved_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BDED8
void cMsgFEMusicStateChange_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "FEMusicState");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827BDF48
static void cMsgFEMusicStateChange_HandleMessage_LuaBinding(const cMsgFEMusicStateChange &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFEMusicStateChange_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BDFD0
static int cMsgFilmReplayAutoplayFinished_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgFilmReplayAutoplayFinished msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFilmReplayAutoplayFinished with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BE0C8
static void cMsgFilmReplayAutoplayFinished_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFilmReplayAutoplayFinished", cMsgFilmReplayAutoplayFinished_PostMessage_LuaBinding);
}

// 0x827BE128
void cMsgFilmReplayAutoplayFinished_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgFilmReplayAutoplayFinished &message = static_cast<const cMsgFilmReplayAutoplayFinished &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "FilmReplayFinished");
    lua_pushboolean(luaState, message.GetFilmReplayFinished());
    lua_settable(luaState, -3);
}

// 0x827BE1B0
static void cMsgFilmReplayAutoplayFinished_HandleMessage_LuaBinding(const cMsgFilmReplayAutoplayFinished &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFilmReplayAutoplayFinished_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BE238
static int cMsgFrontEndTest_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgFrontEndTest msg(lua_tostring(luaState, 2));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFrontEndTest with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BE328
static void cMsgFrontEndTest_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFrontEndTest", cMsgFrontEndTest_PostMessage_LuaBinding);
}

// 0x827BE388
void cMsgFrontEndTest_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgFrontEndTest &message = static_cast<const cMsgFrontEndTest &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "FrontEndTestString");
    lua_pushstring(luaState, message.GetFrontEndTestString());
    lua_settable(luaState, -3);
}

// 0x827BE410
static void cMsgFrontEndTest_HandleMessage_LuaBinding(const cMsgFrontEndTest &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFrontEndTest_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BE498
void cMsgManualTimeControllerState_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "State");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827BE508
static void cMsgManualTimeControllerState_HandleMessage_LuaBinding(const cMsgManualTimeControllerState &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgManualTimeControllerState_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BE590
static int cMsgManualTimeCurrentFrame_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgManualTimeCurrentFrame msg(static_cast<unsigned int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgManualTimeCurrentFrame with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BE690
static void cMsgManualTimeCurrentFrame_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgManualTimeCurrentFrame", cMsgManualTimeCurrentFrame_PostMessage_LuaBinding);
}

// 0x827BE6F0
void cMsgManualTimeCurrentFrame_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgManualTimeCurrentFrame &message = static_cast<const cMsgManualTimeCurrentFrame &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "CurrentFrame");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetCurrentFrame()));
    lua_settable(luaState, -3);
}

// 0x827BE788
static void cMsgManualTimeCurrentFrame_HandleMessage_LuaBinding(const cMsgManualTimeCurrentFrame &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgManualTimeCurrentFrame_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BE810
static int cMsgManualTimeStartEndFrames_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgManualTimeStartEndFrames msg(static_cast<unsigned int>(lua_tonumber(luaState, 2)),
                                         static_cast<unsigned int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgManualTimeStartEndFrames with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BE938
static void cMsgManualTimeStartEndFrames_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgManualTimeStartEndFrames", cMsgManualTimeStartEndFrames_PostMessage_LuaBinding);
}

// 0x827BE998
void cMsgManualTimeStartEndFrames_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgManualTimeStartEndFrames &message = static_cast<const cMsgManualTimeStartEndFrames &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StartFrame");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartFrame()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "EndFrame");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetEndFrame()));
    lua_settable(luaState, -3);
}

// 0x827BEA58
static void cMsgManualTimeStartEndFrames_HandleMessage_LuaBinding(const cMsgManualTimeStartEndFrames &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgManualTimeStartEndFrames_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BEAE0
static int cMsgOpenDemoUploadPhotoPopup_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgOpenDemoUploadPhotoPopup msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgOpenDemoUploadPhotoPopup with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BEBD8
static void cMsgOpenDemoUploadPhotoPopup_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgOpenDemoUploadPhotoPopup", cMsgOpenDemoUploadPhotoPopup_PostMessage_LuaBinding);
}

// 0x827BEC38
void cMsgOpenDemoUploadPhotoPopup_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgOpenDemoUploadPhotoPopup &message = static_cast<const cMsgOpenDemoUploadPhotoPopup &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "OpenDemoPopup");
    lua_pushboolean(luaState, message.GetOpenDemoPopup());
    lua_settable(luaState, -3);
}

// 0x827BECC0
static void cMsgOpenDemoUploadPhotoPopup_HandleMessage_LuaBinding(const cMsgOpenDemoUploadPhotoPopup &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgOpenDemoUploadPhotoPopup_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BED48
static int cMsgOpenMaxMediaPopup_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgOpenMaxMediaPopup msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgOpenMaxMediaPopup with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BEE48
static void cMsgOpenMaxMediaPopup_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgOpenMaxMediaPopup", cMsgOpenMaxMediaPopup_PostMessage_LuaBinding);
}

// 0x827BEEA8
void cMsgOpenMaxMediaPopup_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgOpenMaxMediaPopup &message = static_cast<const cMsgOpenMaxMediaPopup &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "MediaType");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetMediaType()));
    lua_settable(luaState, -3);
}

// 0x827BEF48
static void cMsgOpenMaxMediaPopup_HandleMessage_LuaBinding(const cMsgOpenMaxMediaPopup &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgOpenMaxMediaPopup_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BEFD0
static int cMsgOpenUnlockCoverageOverlay_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgOpenUnlockCoverageOverlay msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgOpenUnlockCoverageOverlay with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BF0A8
static void cMsgOpenUnlockCoverageOverlay_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgOpenUnlockCoverageOverlay", cMsgOpenUnlockCoverageOverlay_PostMessage_LuaBinding);
}

// 0x827BF108
void cMsgOpenUnlockCoverageOverlay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827BF118
static void cMsgOpenUnlockCoverageOverlay_HandleMessage_LuaBinding(const cMsgOpenUnlockCoverageOverlay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgOpenUnlockCoverageOverlay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BF1A0
static int cMsgOpenUnlockOverlay_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgOpenUnlockOverlay msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgOpenUnlockOverlay with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BF278
static void cMsgOpenUnlockOverlay_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgOpenUnlockOverlay", cMsgOpenUnlockOverlay_PostMessage_LuaBinding);
}

// 0x827BF2D8
void cMsgOpenUnlockOverlay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827BF2E8
static void cMsgOpenUnlockOverlay_HandleMessage_LuaBinding(const cMsgOpenUnlockOverlay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgOpenUnlockOverlay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BF370
void cMsgRecipeLoaded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "AssetID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827BF3E0
static void cMsgRecipeLoaded_HandleMessage_LuaBinding(const cMsgRecipeLoaded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRecipeLoaded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BF468
static int cMsgRenderingPhotoStorageComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgRenderingPhotoStorageComplete msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgRenderingPhotoStorageComplete with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BF560
static void cMsgRenderingPhotoStorageComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgRenderingPhotoStorageComplete", cMsgRenderingPhotoStorageComplete_PostMessage_LuaBinding);
}

// 0x827BF5C0
void cMsgRenderingPhotoStorageComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRenderingPhotoStorageComplete &message = static_cast<const cMsgRenderingPhotoStorageComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PhotoStorageComplete");
    lua_pushboolean(luaState, message.GetPhotoStorageComplete());
    lua_settable(luaState, -3);
}

// 0x827BF648
static void cMsgRenderingPhotoStorageComplete_HandleMessage_LuaBinding(const cMsgRenderingPhotoStorageComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRenderingPhotoStorageComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BF6D0
static int cMsgReplaySetManualTCInput_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgReplaySetManualTCInput msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgReplaySetManualTCInput with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BF7C8
static void cMsgReplaySetManualTCInput_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgReplaySetManualTCInput", cMsgReplaySetManualTCInput_PostMessage_LuaBinding);
}

// 0x827BF828
void cMsgReplaySetManualTCInput_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgReplaySetManualTCInput &message = static_cast<const cMsgReplaySetManualTCInput &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "bTimeControllerEnabled");
    lua_pushboolean(luaState, message.GetbTimeControllerEnabled());
    lua_settable(luaState, -3);
}

// 0x827BF8B0
static void cMsgReplaySetManualTCInput_HandleMessage_LuaBinding(const cMsgReplaySetManualTCInput &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgReplaySetManualTCInput_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BF938
void cMsgReplaySetReplaySelection_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgReplaySetReplaySelection &message = static_cast<const cMsgReplaySetReplaySelection &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Effect");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Value");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetValue()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "SelectionModeEnabled");
    lua_pushboolean(luaState, message.GetSelectionModeEnabled());
    lua_settable(luaState, -3);
}

// 0x827BFA10
static void cMsgReplaySetReplaySelection_HandleMessage_LuaBinding(const cMsgReplaySetReplaySelection &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgReplaySetReplaySelection_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BFA98
static int cMsgSetSubtitle_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSetSubtitle msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetSubtitle with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BFB98
static void cMsgSetSubtitle_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetSubtitle", cMsgSetSubtitle_PostMessage_LuaBinding);
}

// 0x827BFBF8
void cMsgSetSubtitle_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetSubtitle &message = static_cast<const cMsgSetSubtitle &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "HalID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetHalID()));
    lua_settable(luaState, -3);
}

// 0x827BFC98
static void cMsgSetSubtitle_HandleMessage_LuaBinding(const cMsgSetSubtitle &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetSubtitle_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BFD20
static int cMsgShopSpeechEnded_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgShopSpeechEnded msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgShopSpeechEnded with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827BFDF8
static void cMsgShopSpeechEnded_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgShopSpeechEnded", cMsgShopSpeechEnded_PostMessage_LuaBinding);
}

// 0x827BFE58
void cMsgShopSpeechEnded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827BFE68
static void cMsgShopSpeechEnded_HandleMessage_LuaBinding(const cMsgShopSpeechEnded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgShopSpeechEnded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BFEF0
void cMsgSnapshotComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "SnapshotAssetID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827BFF60
static void cMsgSnapshotComplete_HandleMessage_LuaBinding(const cMsgSnapshotComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSnapshotComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827BFFE8
void cMsgAddDebugBEStateStack_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "BEStateDebug");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C0058
static void cMsgAddDebugBEStateStack_HandleMessage_LuaBinding(const cMsgAddDebugBEStateStack &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAddDebugBEStateStack_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C00E0
void cMsgAddDebugFEScreenStack_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "ScreenName");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C0150
static void cMsgAddDebugFEScreenStack_HandleMessage_LuaBinding(const cMsgAddDebugFEScreenStack &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAddDebugFEScreenStack_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C01D8
static int cMsgAllowObserverCam_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgAllowObserverCam msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAllowObserverCam with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C02D0
static void cMsgAllowObserverCam_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAllowObserverCam", cMsgAllowObserverCam_PostMessage_LuaBinding);
}

// 0x827C0330
void cMsgAllowObserverCam_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAllowObserverCam &message = static_cast<const cMsgAllowObserverCam &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Allow");
    lua_pushboolean(luaState, message.GetAllow());
    lua_settable(luaState, -3);
}

// 0x827C03B8
static void cMsgAllowObserverCam_HandleMessage_LuaBinding(const cMsgAllowObserverCam &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAllowObserverCam_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0440
static int cMsgClearDebugStateStack_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgClearDebugStateStack msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgClearDebugStateStack with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C0518
static void cMsgClearDebugStateStack_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgClearDebugStateStack", cMsgClearDebugStateStack_PostMessage_LuaBinding);
}

// 0x827C0578
void cMsgClearDebugStateStack_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C0588
static void cMsgClearDebugStateStack_HandleMessage_LuaBinding(const cMsgClearDebugStateStack &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgClearDebugStateStack_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0610
void cMsgEnableDirectionIndicator_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgEnableDirectionIndicator &message = static_cast<const cMsgEnableDirectionIndicator &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Mode");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetMode()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Id");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C06C0
static void cMsgEnableDirectionIndicator_HandleMessage_LuaBinding(const cMsgEnableDirectionIndicator &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnableDirectionIndicator_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0748
void cMsgMorphAsset_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "vMorphInfo");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C07F0
static void cMsgMorphAsset_HandleMessage_LuaBinding(const cMsgMorphAsset &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgMorphAsset_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0878
void cMsgPresentationTransitionStart_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "VisualTransitionType");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "VisualTransitionDirection");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C0920
static void cMsgPresentationTransitionStart_HandleMessage_LuaBinding(const cMsgPresentationTransitionStart &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPresentationTransitionStart_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C09A8
static int cMsgPresIsInReplay_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgPresIsInReplay msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPresIsInReplay with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C0AA0
static void cMsgPresIsInReplay_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPresIsInReplay", cMsgPresIsInReplay_PostMessage_LuaBinding);
}

// 0x827C0B00
void cMsgPresIsInReplay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPresIsInReplay &message = static_cast<const cMsgPresIsInReplay &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PresIsInReplay");
    lua_pushboolean(luaState, message.GetPresIsInReplay());
    lua_settable(luaState, -3);
}

// 0x827C0B88
static void cMsgPresIsInReplay_HandleMessage_LuaBinding(const cMsgPresIsInReplay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPresIsInReplay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0C10
void cMsgRemoveCharacter_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRemoveCharacter &message = static_cast<const cMsgRemoveCharacter &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Command");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetCommand()));
    lua_settable(luaState, -3);
}

// 0x827C0CC0
static void cMsgRemoveCharacter_HandleMessage_LuaBinding(const cMsgRemoveCharacter &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRemoveCharacter_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0D48
void cMsgRemoveDebugBEStateStack_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "BEStateDebug");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C0DB8
static void cMsgRemoveDebugBEStateStack_HandleMessage_LuaBinding(const cMsgRemoveDebugBEStateStack &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRemoveDebugBEStateStack_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0E40
void cMsgRemoveDebugFEScreenStack_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "ScreenName");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C0EB0
static void cMsgRemoveDebugFEScreenStack_HandleMessage_LuaBinding(const cMsgRemoveDebugFEScreenStack &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRemoveDebugFEScreenStack_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C0F38
void cMsgRenderAndMorphCharacter_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRenderAndMorphCharacter &message = static_cast<const cMsgRenderAndMorphCharacter &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "vMorphInfoHead");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "vMorphInfoBody");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Transformation");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Cmd");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetCmd()));
    lua_settable(luaState, -3);
}

// 0x827C1060
static void cMsgRenderAndMorphCharacter_HandleMessage_LuaBinding(const cMsgRenderAndMorphCharacter &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRenderAndMorphCharacter_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C10E8
void cMsgRenderCharacter_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "RecipeType");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Transformation");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Command");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C11E0
static void cMsgRenderCharacter_HandleMessage_LuaBinding(const cMsgRenderCharacter &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRenderCharacter_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C1268
static int cMsgSetManualCamState_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSetManualCamState msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetManualCamState with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C1368
static void cMsgSetManualCamState_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetManualCamState", cMsgSetManualCamState_PostMessage_LuaBinding);
}

// 0x827C13C8
void cMsgSetManualCamState_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetManualCamState &message = static_cast<const cMsgSetManualCamState &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ManualCamState");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetManualCamState()));
    lua_settable(luaState, -3);
}

// 0x827C1468
static void cMsgSetManualCamState_HandleMessage_LuaBinding(const cMsgSetManualCamState &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetManualCamState_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C14F0
void cMsgSetRenderMode_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RenderMode");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C1560
static void cMsgSetRenderMode_HandleMessage_LuaBinding(const cMsgSetRenderMode &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetRenderMode_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C15E8
static int cMsgSetShotEditorState_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSetShotEditorState msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetShotEditorState with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C16E0
static void cMsgSetShotEditorState_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetShotEditorState", cMsgSetShotEditorState_PostMessage_LuaBinding);
}

// 0x827C1740
void cMsgSetShotEditorState_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetShotEditorState &message = static_cast<const cMsgSetShotEditorState &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ShotEditorState");
    lua_pushboolean(luaState, message.GetShotEditorState());
    lua_settable(luaState, -3);
}

// 0x827C17C8
static void cMsgSetShotEditorState_HandleMessage_LuaBinding(const cMsgSetShotEditorState &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetShotEditorState_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C1850
void cMsgShowAssetName_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "AttribList");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C18C0
static void cMsgShowAssetName_HandleMessage_LuaBinding(const cMsgShowAssetName &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgShowAssetName_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C1948
static int cMsgStreamerStalledPresToFE_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgStreamerStalledPresToFE msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgStreamerStalledPresToFE with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C1A40
static void cMsgStreamerStalledPresToFE_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgStreamerStalledPresToFE", cMsgStreamerStalledPresToFE_PostMessage_LuaBinding);
}

// 0x827C1AA0
void cMsgStreamerStalledPresToFE_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgStreamerStalledPresToFE &message = static_cast<const cMsgStreamerStalledPresToFE &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StreamerIsStalled");
    lua_pushboolean(luaState, message.GetStreamerIsStalled());
    lua_settable(luaState, -3);
}

// 0x827C1B28
static void cMsgStreamerStalledPresToFE_HandleMessage_LuaBinding(const cMsgStreamerStalledPresToFE &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgStreamerStalledPresToFE_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C1BB0
void cMsgSwitchAsset_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "SwitchInfo");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C1C58
static void cMsgSwitchAsset_HandleMessage_LuaBinding(const cMsgSwitchAsset &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSwitchAsset_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C1CE0
void cMsgUseCaCAsSkater_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PeerID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C1D88
static void cMsgUseCaCAsSkater_HandleMessage_LuaBinding(const cMsgUseCaCAsSkater &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgUseCaCAsSkater_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C1E10
static int cMsgClearSessionMarker_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgClearSessionMarker msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgClearSessionMarker with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C1EE8
static void cMsgClearSessionMarker_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgClearSessionMarker", cMsgClearSessionMarker_PostMessage_LuaBinding);
}

// 0x827C1F48
void cMsgClearSessionMarker_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C1F58
static void cMsgClearSessionMarker_HandleMessage_LuaBinding(const cMsgClearSessionMarker &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgClearSessionMarker_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C1FE0
static int cMsgLocationAdded_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        // A Vector3 has no Lua form: Position is zero whatever the script passes.
        rw::math::vpu::Vector3 position = rw::math::vpu::GetVector3_Zero();
        cMsgLocationAdded msg(position, static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgLocationAdded with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C2100
static void cMsgLocationAdded_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgLocationAdded", cMsgLocationAdded_PostMessage_LuaBinding);
}

// 0x827C2160
void cMsgLocationAdded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgLocationAdded &message = static_cast<const cMsgLocationAdded &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Position");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "hashname");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.Gethashname()));
    lua_settable(luaState, -3);
}

// 0x827C2210
static void cMsgLocationAdded_HandleMessage_LuaBinding(const cMsgLocationAdded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgLocationAdded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C2298
void cMsgLocationRemoved_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "HashName");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C2308
static void cMsgLocationRemoved_HandleMessage_LuaBinding(const cMsgLocationRemoved &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgLocationRemoved_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C2390
static int cMsgOutOfBoundaryAmount_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgOutOfBoundaryAmount msg(lua_tonumber(luaState, 2));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgOutOfBoundaryAmount with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C2478
static void cMsgOutOfBoundaryAmount_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgOutOfBoundaryAmount", cMsgOutOfBoundaryAmount_PostMessage_LuaBinding);
}

// 0x827C24D8
void cMsgOutOfBoundaryAmount_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgOutOfBoundaryAmount &message = static_cast<const cMsgOutOfBoundaryAmount &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "NormalizedAmount");
    lua_pushnumber(luaState, message.GetNormalizedAmount());
    lua_settable(luaState, -3);
}

// 0x827C2560
static void cMsgOutOfBoundaryAmount_HandleMessage_LuaBinding(const cMsgOutOfBoundaryAmount &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgOutOfBoundaryAmount_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C25E8
static int cMsgPinPlayer_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgPinPlayer msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPinPlayer with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C26E0
static void cMsgPinPlayer_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPinPlayer", cMsgPinPlayer_PostMessage_LuaBinding);
}

// 0x827C2740
void cMsgPinPlayer_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPinPlayer &message = static_cast<const cMsgPinPlayer &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Pin");
    lua_pushboolean(luaState, message.GetPin());
    lua_settable(luaState, -3);
}

// 0x827C27C8
static void cMsgPinPlayer_HandleMessage_LuaBinding(const cMsgPinPlayer &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPinPlayer_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C2850
void cMsgPresentationTransitionComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "VisualTransitionType");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "VisualTransitionDirection");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C28F8
static void cMsgPresentationTransitionComplete_HandleMessage_LuaBinding(const cMsgPresentationTransitionComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPresentationTransitionComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C2980
static int cMsgProgressActionDone_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgProgressActionDone msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgProgressActionDone with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C2A80
static void cMsgProgressActionDone_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgProgressActionDone", cMsgProgressActionDone_PostMessage_LuaBinding);
}

// 0x827C2AE0
void cMsgProgressActionDone_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgProgressActionDone &message = static_cast<const cMsgProgressActionDone &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Type");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetType()));
    lua_settable(luaState, -3);
}

// 0x827C2B80
static void cMsgProgressActionDone_HandleMessage_LuaBinding(const cMsgProgressActionDone &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgProgressActionDone_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C2C08
static int cMsgProgressDoBoardSponsor_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgProgressDoBoardSponsor msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgProgressDoBoardSponsor with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C2D08
static void cMsgProgressDoBoardSponsor_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgProgressDoBoardSponsor", cMsgProgressDoBoardSponsor_PostMessage_LuaBinding);
}

// 0x827C2D68
void cMsgProgressDoBoardSponsor_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgProgressDoBoardSponsor &message = static_cast<const cMsgProgressDoBoardSponsor &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Type");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetType()));
    lua_settable(luaState, -3);
}

// 0x827C2E08
static void cMsgProgressDoBoardSponsor_HandleMessage_LuaBinding(const cMsgProgressDoBoardSponsor &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgProgressDoBoardSponsor_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C2E90
static int cMsgReevaluatePrereqActivities_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgReevaluatePrereqActivities msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgReevaluatePrereqActivities with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C2F68
static void cMsgReevaluatePrereqActivities_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgReevaluatePrereqActivities", cMsgReevaluatePrereqActivities_PostMessage_LuaBinding);
}

// 0x827C2FC8
void cMsgReevaluatePrereqActivities_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C2FD8
static void cMsgReevaluatePrereqActivities_HandleMessage_LuaBinding(const cMsgReevaluatePrereqActivities &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgReevaluatePrereqActivities_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C3060
static int cMsgRequestCull_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgRequestCull msg(static_cast<Sk8::ILivingEntity *>(lua_touserdata(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgRequestCull with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C3150
static void cMsgRequestCull_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgRequestCull", cMsgRequestCull_PostMessage_LuaBinding);
}

// 0x827C31B0
void cMsgRequestCull_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRequestCull &message = static_cast<const cMsgRequestCull &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Entity");
    if (message.GetEntity())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<Sk8::ILivingEntity **>(lua_newuserdata(luaState, sizeof(Sk8::ILivingEntity *))) =
            message.GetEntity();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "Sk8::ILivingEntity");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);
}

// 0x827C3260
static void cMsgRequestCull_HandleMessage_LuaBinding(const cMsgRequestCull &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRequestCull_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C32E8
static int cMsgRumble_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 5)
    {
        cMsgRumble msg(lua_tonumber(luaState, 2),
                       lua_tonumber(luaState, 3),
                       lua_tonumber(luaState, 4),
                       static_cast<int>(lua_tonumber(luaState, 5)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgRumble with %d parameters instead of 4... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C3440
static void cMsgRumble_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgRumble", cMsgRumble_PostMessage_LuaBinding);
}

// 0x827C34A0
void cMsgRumble_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRumble &message = static_cast<const cMsgRumble &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "LowFrequency");
    lua_pushnumber(luaState, message.GetLowFrequency());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "HighFrequency");
    lua_pushnumber(luaState, message.GetHighFrequency());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "DecayRate");
    lua_pushnumber(luaState, message.GetDecayRate());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerId()));
    lua_settable(luaState, -3);
}

// 0x827C35B0
static void cMsgRumble_HandleMessage_LuaBinding(const cMsgRumble &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRumble_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C3638
static int cMsgRumbleChannel_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 6)
    {
        cMsgRumbleChannel msg(lua_tonumber(luaState, 2),
                              lua_tonumber(luaState, 3),
                              lua_tonumber(luaState, 4),
                              static_cast<int>(lua_tonumber(luaState, 5)),
                              static_cast<int>(lua_tonumber(luaState, 6)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgRumbleChannel with %d parameters instead of 5... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C37B8
static void cMsgRumbleChannel_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgRumbleChannel", cMsgRumbleChannel_PostMessage_LuaBinding);
}

// 0x827C3818
void cMsgRumbleChannel_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRumbleChannel &message = static_cast<const cMsgRumbleChannel &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "LowFrequency");
    lua_pushnumber(luaState, message.GetLowFrequency());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "HighFrequency");
    lua_pushnumber(luaState, message.GetHighFrequency());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "DecayRate");
    lua_pushnumber(luaState, message.GetDecayRate());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Channel");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetChannel()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PlayerId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerId()));
    lua_settable(luaState, -3);
}

// 0x827C3968
static void cMsgRumbleChannel_HandleMessage_LuaBinding(const cMsgRumbleChannel &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRumbleChannel_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C39F0
static int cMsgRumbleReset_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgRumbleReset msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgRumbleReset with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C3AE8
static void cMsgRumbleReset_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgRumbleReset", cMsgRumbleReset_PostMessage_LuaBinding);
}

// 0x827C3B48
void cMsgRumbleReset_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRumbleReset &message = static_cast<const cMsgRumbleReset &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Reset");
    lua_pushboolean(luaState, message.GetReset());
    lua_settable(luaState, -3);
}

// 0x827C3BD0
static void cMsgRumbleReset_HandleMessage_LuaBinding(const cMsgRumbleReset &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRumbleReset_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C3C58
static int cMsgRumbleState_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgRumbleState msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgRumbleState with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C3D50
static void cMsgRumbleState_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgRumbleState", cMsgRumbleState_PostMessage_LuaBinding);
}

// 0x827C3DB0
void cMsgRumbleState_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgRumbleState &message = static_cast<const cMsgRumbleState &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "EnabledState");
    lua_pushboolean(luaState, message.GetEnabledState());
    lua_settable(luaState, -3);
}

// 0x827C3E38
static void cMsgRumbleState_HandleMessage_LuaBinding(const cMsgRumbleState &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgRumbleState_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C3EC0
static int cMsgSetMarker_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSetMarker msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetMarker with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C3FC0
static void cMsgSetMarker_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetMarker", cMsgSetMarker_PostMessage_LuaBinding);
}

// 0x827C4020
void cMsgSetMarker_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetMarker &message = static_cast<const cMsgSetMarker &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827C40C0
static void cMsgSetMarker_HandleMessage_LuaBinding(const cMsgSetMarker &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetMarker_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C4148
static int cMsgSetPlayer_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSetPlayer msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetPlayer with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C4248
static void cMsgSetPlayer_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetPlayer", cMsgSetPlayer_PostMessage_LuaBinding);
}

// 0x827C42A8
void cMsgSetPlayer_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetPlayer &message = static_cast<const cMsgSetPlayer &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerIndex()));
    lua_settable(luaState, -3);
}

// 0x827C4348
static void cMsgSetPlayer_HandleMessage_LuaBinding(const cMsgSetPlayer &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetPlayer_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C43D0
void cMsgSetSessionMarker_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "Transform");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "FootForward");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C4478
static void cMsgSetSessionMarker_HandleMessage_LuaBinding(const cMsgSetSessionMarker &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetSessionMarker_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C4500
static int cMsgSetSimRate_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgSetSimRate msg(lua_tonumber(luaState, 2), static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetSimRate with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C4610
static void cMsgSetSimRate_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetSimRate", cMsgSetSimRate_PostMessage_LuaBinding);
}

// 0x827C4670
void cMsgSetSimRate_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetSimRate &message = static_cast<const cMsgSetSimRate &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "SimTime");
    lua_pushnumber(luaState, message.GetSimTime());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "TicksOfSlowMotion");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetTicksOfSlowMotion()));
    lua_settable(luaState, -3);
}

// 0x827C4720
static void cMsgSetSimRate_HandleMessage_LuaBinding(const cMsgSetSimRate &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetSimRate_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C47A8
void cMsgSetSpawnStance_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "FootForward");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C4818
static void cMsgSetSpawnStance_HandleMessage_LuaBinding(const cMsgSetSpawnStance &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetSpawnStance_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C48A0
void cMsgSpawnAi_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSpawnAi &message = static_cast<const cMsgSpawnAi &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "SpawnMatrix");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "AiIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAiIndex()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ClientType");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetClientType()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "RecipeId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetRecipeId()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "SkaterProfileName");
    lua_pushstring(luaState, message.GetSkaterProfileName());
    lua_settable(luaState, -3);
}

// 0x827C4A08
static void cMsgSpawnAi_HandleMessage_LuaBinding(const cMsgSpawnAi &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSpawnAi_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C4A90
static int cMsgSpawnPlayer_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgSpawnPlayer msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSpawnPlayer with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C4B68
static void cMsgSpawnPlayer_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSpawnPlayer", cMsgSpawnPlayer_PostMessage_LuaBinding);
}

// 0x827C4BC8
void cMsgSpawnPlayer_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C4BD8
static void cMsgSpawnPlayer_HandleMessage_LuaBinding(const cMsgSpawnPlayer &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSpawnPlayer_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C4C60
void cMsgTeleport_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "Transform");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C4CD0
static void cMsgTeleport_HandleMessage_LuaBinding(const cMsgTeleport &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgTeleport_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C4D58
static int cMsgUnspawnAi_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgUnspawnAi msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgUnspawnAi with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C4E58
static void cMsgUnspawnAi_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgUnspawnAi", cMsgUnspawnAi_PostMessage_LuaBinding);
}

// 0x827C4EB8
void cMsgUnspawnAi_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgUnspawnAi &message = static_cast<const cMsgUnspawnAi &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AiIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetAiIndex()));
    lua_settable(luaState, -3);
}

// 0x827C4F58
static void cMsgUnspawnAi_HandleMessage_LuaBinding(const cMsgUnspawnAi &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgUnspawnAi_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C4FE0
static int cMsgUnspawnPlayer_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgUnspawnPlayer msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgUnspawnPlayer with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C50B8
static void cMsgUnspawnPlayer_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgUnspawnPlayer", cMsgUnspawnPlayer_PostMessage_LuaBinding);
}

// 0x827C5118
void cMsgUnspawnPlayer_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C5128
static void cMsgUnspawnPlayer_HandleMessage_LuaBinding(const cMsgUnspawnPlayer &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgUnspawnPlayer_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C51B0
static int cMsgUseMarker_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgUseMarker msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgUseMarker with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C52B0
static void cMsgUseMarker_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgUseMarker", cMsgUseMarker_PostMessage_LuaBinding);
}

// 0x827C5310
void cMsgUseMarker_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgUseMarker &message = static_cast<const cMsgUseMarker &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PlayerID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPlayerID()));
    lua_settable(luaState, -3);
}

// 0x827C53B0
static void cMsgUseMarker_HandleMessage_LuaBinding(const cMsgUseMarker &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgUseMarker_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C5438
void cMsgWaypointGroupAdded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "Guid");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C54A8
static void cMsgWaypointGroupAdded_HandleMessage_LuaBinding(const cMsgWaypointGroupAdded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgWaypointGroupAdded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C5530
void cMsgWaypointGroupRemoved_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "Guid");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C55A0
static void cMsgWaypointGroupRemoved_HandleMessage_LuaBinding(const cMsgWaypointGroupRemoved &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgWaypointGroupRemoved_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C5628
void cMsgInputEvent_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgInputEvent &message = static_cast<const cMsgInputEvent &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Input");
    if (message.GetInput())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<const Sk8::Input::InputSK8 **>(lua_newuserdata(luaState, sizeof(const Sk8::Input::InputSK8 *))) =
            message.GetInput();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "const Sk8::Input::InputSK8");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "InputEvent");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "InputIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetInputIndex()));
    lua_settable(luaState, -3);
}

// 0x827C5738
static void cMsgInputEvent_HandleMessage_LuaBinding(const cMsgInputEvent &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgInputEvent_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C57C0
void cMsgInputPattern_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgInputPattern &message = static_cast<const cMsgInputPattern &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Input");
    if (message.GetInput())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<const Sk8::Input::InputSK8 **>(lua_newuserdata(luaState, sizeof(const Sk8::Input::InputSK8 *))) =
            message.GetInput();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "const Sk8::Input::InputSK8");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Match");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "InputIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetInputIndex()));
    lua_settable(luaState, -3);
}

// 0x827C58D0
static void cMsgInputPattern_HandleMessage_LuaBinding(const cMsgInputPattern &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgInputPattern_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C5958
static int cMsgInputPatternHeld_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgInputPatternHeld msg(lua_tostring(luaState, 2), static_cast<int>(lua_tonumber(luaState, 3)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgInputPatternHeld with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C5A70
static void cMsgInputPatternHeld_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgInputPatternHeld", cMsgInputPatternHeld_PostMessage_LuaBinding);
}

// 0x827C5AD0
void cMsgInputPatternHeld_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgInputPatternHeld &message = static_cast<const cMsgInputPatternHeld &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PatternName");
    lua_pushstring(luaState, message.GetPatternName());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "InputIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetInputIndex()));
    lua_settable(luaState, -3);
}

// 0x827C5B80
static void cMsgInputPatternHeld_HandleMessage_LuaBinding(const cMsgInputPatternHeld &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgInputPatternHeld_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C5C08
void cMsgJuiceReply_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgJuiceReply &message = static_cast<const cMsgJuiceReply &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "MsgId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetMsgId()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "MsgType");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "IntegerValue");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetIntegerValue()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "FloatValue");
    lua_pushnumber(luaState, message.GetFloatValue());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StringValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Matrix44AffineValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C5D78
static void cMsgJuiceReply_HandleMessage_LuaBinding(const cMsgJuiceReply &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgJuiceReply_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C5E00
void cMsgJuiceToFE_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgJuiceToFE &message = static_cast<const cMsgJuiceToFE &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "MsgId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetMsgId()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "MsgType");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Matrix44AffineValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StringValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "IntValue");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetIntValue()));
    lua_settable(luaState, -3);
}

// 0x827C5F40
static void cMsgJuiceToFE_HandleMessage_LuaBinding(const cMsgJuiceToFE &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgJuiceToFE_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C5FC8
void cMsgJuiceToPres_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgJuiceToPres &message = static_cast<const cMsgJuiceToPres &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "MsgId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetMsgId()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "MsgType");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Matrix44AffineValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StringValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "IntValue");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetIntValue()));
    lua_settable(luaState, -3);
}

// 0x827C6108
static void cMsgJuiceToPres_HandleMessage_LuaBinding(const cMsgJuiceToPres &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgJuiceToPres_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C6190
void cMsgJuiceToSim_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgJuiceToSim &message = static_cast<const cMsgJuiceToSim &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "MsgId");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetMsgId()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "MsgType");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Matrix44AffineValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StringValue");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "IntValue");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetIntValue()));
    lua_settable(luaState, -3);
}

// 0x827C62D0
static void cMsgJuiceToSim_HandleMessage_LuaBinding(const cMsgJuiceToSim &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgJuiceToSim_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C6358
static int cMsgNISMgrComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISMgrComplete msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISMgrComplete with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C6430
static void cMsgNISMgrComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISMgrComplete", cMsgNISMgrComplete_PostMessage_LuaBinding);
}

// 0x827C6490
void cMsgNISMgrComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C64A0
static void cMsgNISMgrComplete_HandleMessage_LuaBinding(const cMsgNISMgrComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISMgrComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C6528
static int cMsgNISMgrICEMode_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgNISMgrICEMode msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISMgrICEMode with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C6620
static void cMsgNISMgrICEMode_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISMgrICEMode", cMsgNISMgrICEMode_PostMessage_LuaBinding);
}

// 0x827C6680
void cMsgNISMgrICEMode_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISMgrICEMode &message = static_cast<const cMsgNISMgrICEMode &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "State");
    lua_pushboolean(luaState, message.GetState());
    lua_settable(luaState, -3);
}

// 0x827C6708
static void cMsgNISMgrICEMode_HandleMessage_LuaBinding(const cMsgNISMgrICEMode &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISMgrICEMode_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C6790
static int cMsgNISEnterBasic_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgNISEnterBasic msg(static_cast<int>(lua_tonumber(luaState, 2)), lua_tostring(luaState, 3));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISEnterBasic with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C68B8
static void cMsgNISEnterBasic_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISEnterBasic", cMsgNISEnterBasic_PostMessage_LuaBinding);
}

// 0x827C6918
void cMsgNISEnterBasic_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISEnterBasic &message = static_cast<const cMsgNISEnterBasic &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "SceneType");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetSceneType()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "SceneName");
    lua_pushstring(luaState, message.GetSceneName());
    lua_settable(luaState, -3);
}

// 0x827C69C8
static void cMsgNISEnterBasic_HandleMessage_LuaBinding(const cMsgNISEnterBasic &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISEnterBasic_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C6A50
static int cMsgNISEnterReplay_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 5)
    {
        cMsgNISEnterReplay msg(static_cast<int>(lua_tonumber(luaState, 2)),
                               lua_tostring(luaState, 3),
                               static_cast<unsigned int>(lua_tonumber(luaState, 4)),
                               static_cast<unsigned int>(lua_tonumber(luaState, 5)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISEnterReplay with %d parameters instead of 4... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C6BC8
static void cMsgNISEnterReplay_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISEnterReplay", cMsgNISEnterReplay_PostMessage_LuaBinding);
}

// 0x827C6C28
void cMsgNISEnterReplay_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISEnterReplay &message = static_cast<const cMsgNISEnterReplay &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "SceneType");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetSceneType()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "SceneName");
    lua_pushstring(luaState, message.GetSceneName());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "StartFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "EndFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetEndFrameNumber()));
    lua_settable(luaState, -3);
}

// 0x827C6D60
static void cMsgNISEnterReplay_HandleMessage_LuaBinding(const cMsgNISEnterReplay &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISEnterReplay_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C6DE8
static int cMsgNISFEGo_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISFEGo msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISFEGo with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C6EC0
static void cMsgNISFEGo_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISFEGo", cMsgNISFEGo_PostMessage_LuaBinding);
}

// 0x827C6F20
void cMsgNISFEGo_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C6F30
static void cMsgNISFEGo_HandleMessage_LuaBinding(const cMsgNISFEGo &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISFEGo_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C6FB8
static int cMsgNISFEPreloaded_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISFEPreloaded msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISFEPreloaded with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C7090
static void cMsgNISFEPreloaded_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISFEPreloaded", cMsgNISFEPreloaded_PostMessage_LuaBinding);
}

// 0x827C70F0
void cMsgNISFEPreloaded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C7100
static void cMsgNISFEPreloaded_HandleMessage_LuaBinding(const cMsgNISFEPreloaded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISFEPreloaded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C7188
static int cMsgNISKill_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISKill msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISKill with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C7260
static void cMsgNISKill_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISKill", cMsgNISKill_PostMessage_LuaBinding);
}

// 0x827C72C0
void cMsgNISKill_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C72D0
static void cMsgNISKill_HandleMessage_LuaBinding(const cMsgNISKill &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISKill_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C7358
static int cMsgNISPhotoSelect_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgNISPhotoSelect msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISPhotoSelect with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C7458
static void cMsgNISPhotoSelect_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISPhotoSelect", cMsgNISPhotoSelect_PostMessage_LuaBinding);
}

// 0x827C74B8
void cMsgNISPhotoSelect_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISPhotoSelect &message = static_cast<const cMsgNISPhotoSelect &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PhotoIndex");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPhotoIndex()));
    lua_settable(luaState, -3);
}

// 0x827C7558
static void cMsgNISPhotoSelect_HandleMessage_LuaBinding(const cMsgNISPhotoSelect &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISPhotoSelect_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C75E0
static int cMsgNISSetup_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 3)
    {
        cMsgNISSetup msg(static_cast<int>(lua_tonumber(luaState, 2)), lua_tostring(luaState, 3));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISSetup with %d parameters instead of 2... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C7708
static void cMsgNISSetup_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISSetup", cMsgNISSetup_PostMessage_LuaBinding);
}

// 0x827C7768
void cMsgNISSetup_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISSetup &message = static_cast<const cMsgNISSetup &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "SceneType");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetSceneType()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "SceneName");
    lua_pushstring(luaState, message.GetSceneName());
    lua_settable(luaState, -3);
}

// 0x827C7818
static void cMsgNISSetup_HandleMessage_LuaBinding(const cMsgNISSetup &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISSetup_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C78A0
static int cMsgNISSkip_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISSkip msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISSkip with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C7978
static void cMsgNISSkip_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISSkip", cMsgNISSkip_PostMessage_LuaBinding);
}

// 0x827C79D8
void cMsgNISSkip_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C79E8
static void cMsgNISSkip_HandleMessage_LuaBinding(const cMsgNISSkip &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISSkip_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C7A70
static int cMsgNISTimeSelect_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgNISTimeSelect msg(lua_tonumber(luaState, 2));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISTimeSelect with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C7B58
static void cMsgNISTimeSelect_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISTimeSelect", cMsgNISTimeSelect_PostMessage_LuaBinding);
}

// 0x827C7BB8
void cMsgNISTimeSelect_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISTimeSelect &message = static_cast<const cMsgNISTimeSelect &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "Seconds");
    lua_pushnumber(luaState, message.GetSeconds());
    lua_settable(luaState, -3);
}

// 0x827C7C40
static void cMsgNISTimeSelect_HandleMessage_LuaBinding(const cMsgNISTimeSelect &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISTimeSelect_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C7CC8
static int cMsgNISChallengeCameraInfo_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 8)
    {
        cMsgNISChallengeCameraInfo msg(lua_tonumber(luaState, 2),
                                       lua_tonumber(luaState, 3),
                                       lua_tonumber(luaState, 4),
                                       lua_tonumber(luaState, 5),
                                       lua_tonumber(luaState, 6),
                                       lua_tonumber(luaState, 7),
                                       lua_tonumber(luaState, 8));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISChallengeCameraInfo with %d parameters instead of 7... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C7E58
static void cMsgNISChallengeCameraInfo_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISChallengeCameraInfo", cMsgNISChallengeCameraInfo_PostMessage_LuaBinding);
}

// 0x827C7EB8
void cMsgNISChallengeCameraInfo_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISChallengeCameraInfo &message = static_cast<const cMsgNISChallengeCameraInfo &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PosX");
    lua_pushnumber(luaState, message.GetPosX());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PosY");
    lua_pushnumber(luaState, message.GetPosY());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PosZ");
    lua_pushnumber(luaState, message.GetPosZ());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "DirX");
    lua_pushnumber(luaState, message.GetDirX());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "DirY");
    lua_pushnumber(luaState, message.GetDirY());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "DirZ");
    lua_pushnumber(luaState, message.GetDirZ());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "FOV");
    lua_pushnumber(luaState, message.GetFOV());
    lua_settable(luaState, -3);
}

// 0x827C8030
static void cMsgNISChallengeCameraInfo_HandleMessage_LuaBinding(const cMsgNISChallengeCameraInfo &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISChallengeCameraInfo_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C80B8
static int cMsgNISChallengeNotify_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgNISChallengeNotify msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISChallengeNotify with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C81B8
static void cMsgNISChallengeNotify_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISChallengeNotify", cMsgNISChallengeNotify_PostMessage_LuaBinding);
}

// 0x827C8218
void cMsgNISChallengeNotify_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISChallengeNotify &message = static_cast<const cMsgNISChallengeNotify &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "NotificationID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetNotificationID()));
    lua_settable(luaState, -3);
}

// 0x827C82B8
static void cMsgNISChallengeNotify_HandleMessage_LuaBinding(const cMsgNISChallengeNotify &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISChallengeNotify_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C8340
static int cMsgNISComplete_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISComplete msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISComplete with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C8418
static void cMsgNISComplete_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISComplete", cMsgNISComplete_PostMessage_LuaBinding);
}

// 0x827C8478
void cMsgNISComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C8488
static void cMsgNISComplete_HandleMessage_LuaBinding(const cMsgNISComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C8510
static int cMsgNISFEEvent_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgNISFEEvent msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISFEEvent with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C8610
static void cMsgNISFEEvent_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISFEEvent", cMsgNISFEEvent_PostMessage_LuaBinding);
}

// 0x827C8670
void cMsgNISFEEvent_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISFEEvent &message = static_cast<const cMsgNISFEEvent &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetID()));
    lua_settable(luaState, -3);
}

// 0x827C8710
static void cMsgNISFEEvent_HandleMessage_LuaBinding(const cMsgNISFEEvent &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISFEEvent_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C8798
static int cMsgNISFENotify_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgNISFENotify msg(static_cast<int>(lua_tonumber(luaState, 2)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISFENotify with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C8898
static void cMsgNISFENotify_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISFENotify", cMsgNISFENotify_PostMessage_LuaBinding);
}

// 0x827C88F8
void cMsgNISFENotify_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISFENotify &message = static_cast<const cMsgNISFENotify &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "NotificationID");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetNotificationID()));
    lua_settable(luaState, -3);
}

// 0x827C8998
static void cMsgNISFENotify_HandleMessage_LuaBinding(const cMsgNISFENotify &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISFENotify_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C8A20
static int cMsgNISFEPopState_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISFEPopState msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISFEPopState with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C8AF8
static void cMsgNISFEPopState_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISFEPopState", cMsgNISFEPopState_PostMessage_LuaBinding);
}

// 0x827C8B58
void cMsgNISFEPopState_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C8B68
static void cMsgNISFEPopState_HandleMessage_LuaBinding(const cMsgNISFEPopState &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISFEPopState_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C8BF0
static int cMsgNISFEPushState_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgNISFEPushState msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISFEPushState with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C8CE8
static void cMsgNISFEPushState_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISFEPushState", cMsgNISFEPushState_PostMessage_LuaBinding);
}

// 0x827C8D48
void cMsgNISFEPushState_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgNISFEPushState &message = static_cast<const cMsgNISFEPushState &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "LoadScreenRequired");
    lua_pushboolean(luaState, message.GetLoadScreenRequired());
    lua_settable(luaState, -3);
}

// 0x827C8DD0
static void cMsgNISFEPushState_HandleMessage_LuaBinding(const cMsgNISFEPushState &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISFEPushState_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C8E58
void cMsgNISFERequestPreload_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "SceneOverlayUsage");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C8EC8
static void cMsgNISFERequestPreload_HandleMessage_LuaBinding(const cMsgNISFERequestPreload &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISFERequestPreload_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C8F50
static int cMsgNISLoadFinish_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISLoadFinish msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISLoadFinish with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C9028
static void cMsgNISLoadFinish_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISLoadFinish", cMsgNISLoadFinish_PostMessage_LuaBinding);
}

// 0x827C9088
void cMsgNISLoadFinish_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C9098
static void cMsgNISLoadFinish_HandleMessage_LuaBinding(const cMsgNISLoadFinish &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISLoadFinish_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C9120
static int cMsgNISLoadStart_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgNISLoadStart msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgNISLoadStart with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C91F8
static void cMsgNISLoadStart_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgNISLoadStart", cMsgNISLoadStart_PostMessage_LuaBinding);
}

// 0x827C9258
void cMsgNISLoadStart_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C9268
static void cMsgNISLoadStart_HandleMessage_LuaBinding(const cMsgNISLoadStart &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISLoadStart_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C92F0
void cMsgNISSubtitle_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "SubtitleHash");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C9360
static void cMsgNISSubtitle_HandleMessage_LuaBinding(const cMsgNISSubtitle &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgNISSubtitle_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C93E8
static int cMsgAdvanceTime_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgAdvanceTime msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgAdvanceTime with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827C94C0
static void cMsgAdvanceTime_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgAdvanceTime", cMsgAdvanceTime_PostMessage_LuaBinding);
}

// 0x827C9520
void cMsgAdvanceTime_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827C9530
static void cMsgAdvanceTime_HandleMessage_LuaBinding(const cMsgAdvanceTime &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAdvanceTime_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C95B8
void cMsgAssetDeferPresRegArena_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetDeferPresRegArena &message = static_cast<const cMsgAssetDeferPresRegArena &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ArenaID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Callback");
    if (message.GetCallback())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<assman::cAssetRequestCallback **>(lua_newuserdata(luaState, sizeof(assman::cAssetRequestCallback *))) =
            message.GetCallback();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "assman::cAssetRequestCallback");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);
}

// 0x827C9690
static void cMsgAssetDeferPresRegArena_HandleMessage_LuaBinding(const cMsgAssetDeferPresRegArena &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetDeferPresRegArena_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C9718
void cMsgAssetPresCallback_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetPresCallback &message = static_cast<const cMsgAssetPresCallback &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AssetID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Callback");
    if (message.GetCallback())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<assman::cAssetRequestCallback **>(lua_newuserdata(luaState, sizeof(assman::cAssetRequestCallback *))) =
            message.GetCallback();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "assman::cAssetRequestCallback");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);
}

// 0x827C97F0
static void cMsgAssetPresCallback_HandleMessage_LuaBinding(const cMsgAssetPresCallback &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresCallback_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C9878
void cMsgAssetPresCollection_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetPresCollection &message = static_cast<const cMsgAssetPresCollection &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "HighID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "LowID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ProxyID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "HighState");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetHighState()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "LowState");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetLowState()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ProxyState");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetProxyState()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "HighCallback");
    if (message.GetHighCallback())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<assman::cAssetRequestCallback **>(lua_newuserdata(luaState, sizeof(assman::cAssetRequestCallback *))) =
            message.GetHighCallback();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "assman::cAssetRequestCallback");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "LowCallback");
    if (message.GetLowCallback())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<assman::cAssetRequestCallback **>(lua_newuserdata(luaState, sizeof(assman::cAssetRequestCallback *))) =
            message.GetLowCallback();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "assman::cAssetRequestCallback");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ProxyCallback");
    if (message.GetProxyCallback())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<assman::cAssetRequestCallback **>(lua_newuserdata(luaState, sizeof(assman::cAssetRequestCallback *))) =
            message.GetProxyCallback();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "assman::cAssetRequestCallback");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Deferred");
    lua_pushboolean(luaState, message.GetDeferred());
    lua_settable(luaState, -3);
}

// 0x827C9B48
static void cMsgAssetPresCollection_HandleMessage_LuaBinding(const cMsgAssetPresCollection &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresCollection_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C9BD0
void cMsgAssetPresDRegArena_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "ArenaID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C9C40
static void cMsgAssetPresDRegArena_HandleMessage_LuaBinding(const cMsgAssetPresDRegArena &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresDRegArena_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C9CC8
void cMsgAssetPresDRegCollection_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "CollectionID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C9D38
static void cMsgAssetPresDRegCollection_HandleMessage_LuaBinding(const cMsgAssetPresDRegCollection &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresDRegCollection_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C9DC0
void cMsgAssetPresDRegLWSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827C9E30
static void cMsgAssetPresDRegLWSchema_HandleMessage_LuaBinding(const cMsgAssetPresDRegLWSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresDRegLWSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827C9EB8
void cMsgAssetPresDRegSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetPresDRegSchema &message = static_cast<const cMsgAssetPresDRegSchema &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PeerID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Callback");
    if (message.GetCallback())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<assman::cAssetRequestCallback **>(lua_newuserdata(luaState, sizeof(assman::cAssetRequestCallback *))) =
            message.GetCallback();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "assman::cAssetRequestCallback");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);
}

// 0x827C9FB8
static void cMsgAssetPresDRegSchema_HandleMessage_LuaBinding(const cMsgAssetPresDRegSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresDRegSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CA040
void cMsgAssetPresRegArena_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "ArenaID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CA0B0
static void cMsgAssetPresRegArena_HandleMessage_LuaBinding(const cMsgAssetPresRegArena &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresRegArena_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CA138
void cMsgAssetPresRegCollection_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "CollectionID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CA1A8
static void cMsgAssetPresRegCollection_HandleMessage_LuaBinding(const cMsgAssetPresRegCollection &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresRegCollection_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CA230
void cMsgAssetPresRegLWSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetPresRegLWSchema &message = static_cast<const cMsgAssetPresRegLWSchema &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ModelAttribKey");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetModelAttribKey()));
    lua_settable(luaState, -3);
}

// 0x827CA2D0
static void cMsgAssetPresRegLWSchema_HandleMessage_LuaBinding(const cMsgAssetPresRegLWSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresRegLWSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CA358
void cMsgAssetPresRegSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PeerID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CA400
static void cMsgAssetPresRegSchema_HandleMessage_LuaBinding(const cMsgAssetPresRegSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetPresRegSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CA488
static int cMsgBrightnessValue_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgBrightnessValue msg(lua_tonumber(luaState, 2));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgBrightnessValue with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CA570
static void cMsgBrightnessValue_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgBrightnessValue", cMsgBrightnessValue_PostMessage_LuaBinding);
}

// 0x827CA5D0
void cMsgBrightnessValue_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgBrightnessValue &message = static_cast<const cMsgBrightnessValue &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "BrightnessValue");
    lua_pushnumber(luaState, message.GetBrightnessValue());
    lua_settable(luaState, -3);
}

// 0x827CA658
static void cMsgBrightnessValue_HandleMessage_LuaBinding(const cMsgBrightnessValue &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgBrightnessValue_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CA6E0
static int cMsgCheatState_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgCheatState msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgCheatState with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CA7D8
static void cMsgCheatState_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgCheatState", cMsgCheatState_PostMessage_LuaBinding);
}

// 0x827CA838
void cMsgCheatState_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgCheatState &message = static_cast<const cMsgCheatState &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "CheatState");
    lua_pushboolean(luaState, message.GetCheatState());
    lua_settable(luaState, -3);
}

// 0x827CA8C0
static void cMsgCheatState_HandleMessage_LuaBinding(const cMsgCheatState &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgCheatState_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CA948
static int cMsgEnterCaCTime_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgEnterCaCTime msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgEnterCaCTime with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CAA20
static void cMsgEnterCaCTime_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgEnterCaCTime", cMsgEnterCaCTime_PostMessage_LuaBinding);
}

// 0x827CAA80
void cMsgEnterCaCTime_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827CAA90
static void cMsgEnterCaCTime_HandleMessage_LuaBinding(const cMsgEnterCaCTime &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnterCaCTime_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CAB18
static int cMsgEnterEncoderTime_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 4)
    {
        cMsgEnterEncoderTime msg(static_cast<unsigned int>(lua_tonumber(luaState, 2)),
                                 static_cast<unsigned int>(lua_tonumber(luaState, 3)),
                                 static_cast<int>(lua_tonumber(luaState, 4)));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgEnterEncoderTime with %d parameters instead of 3... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CAC68
static void cMsgEnterEncoderTime_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgEnterEncoderTime", cMsgEnterEncoderTime_PostMessage_LuaBinding);
}

// 0x827CACC8
void cMsgEnterEncoderTime_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgEnterEncoderTime &message = static_cast<const cMsgEnterEncoderTime &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StartFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetStartFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "EndFrameNumber");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetEndFrameNumber()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "VideoFrameStride");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetVideoFrameStride()));
    lua_settable(luaState, -3);
}

// 0x827CADD0
static void cMsgEnterEncoderTime_HandleMessage_LuaBinding(const cMsgEnterEncoderTime &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnterEncoderTime_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CAE58
static int cMsgEnterManualTime_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgEnterManualTime msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgEnterManualTime with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CAF30
static void cMsgEnterManualTime_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgEnterManualTime", cMsgEnterManualTime_PostMessage_LuaBinding);
}

// 0x827CAF90
void cMsgEnterManualTime_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827CAFA0
static void cMsgEnterManualTime_HandleMessage_LuaBinding(const cMsgEnterManualTime &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnterManualTime_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CB028
static int cMsgEnterRealTime_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgEnterRealTime msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgEnterRealTime with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CB100
static void cMsgEnterRealTime_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgEnterRealTime", cMsgEnterRealTime_PostMessage_LuaBinding);
}

// 0x827CB160
void cMsgEnterRealTime_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827CB170
static void cMsgEnterRealTime_HandleMessage_LuaBinding(const cMsgEnterRealTime &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgEnterRealTime_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CB1F8
static int cMsgFlushDefaultSkaterPres_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgFlushDefaultSkaterPres msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFlushDefaultSkaterPres with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CB2D0
static void cMsgFlushDefaultSkaterPres_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFlushDefaultSkaterPres", cMsgFlushDefaultSkaterPres_PostMessage_LuaBinding);
}

// 0x827CB330
void cMsgFlushDefaultSkaterPres_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827CB340
static void cMsgFlushDefaultSkaterPres_HandleMessage_LuaBinding(const cMsgFlushDefaultSkaterPres &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFlushDefaultSkaterPres_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CB3C8
static int cMsgFlushSkaterPres_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgFlushSkaterPres msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFlushSkaterPres with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CB4C0
static void cMsgFlushSkaterPres_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFlushSkaterPres", cMsgFlushSkaterPres_PostMessage_LuaBinding);
}

// 0x827CB520
void cMsgFlushSkaterPres_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgFlushSkaterPres &message = static_cast<const cMsgFlushSkaterPres &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "FlushRecipes");
    lua_pushboolean(luaState, message.GetFlushRecipes());
    lua_settable(luaState, -3);
}

// 0x827CB5A8
static void cMsgFlushSkaterPres_HandleMessage_LuaBinding(const cMsgFlushSkaterPres &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFlushSkaterPres_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CB630
static int cMsgFunMeterToggle_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgFunMeterToggle msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgFunMeterToggle with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CB728
static void cMsgFunMeterToggle_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgFunMeterToggle", cMsgFunMeterToggle_PostMessage_LuaBinding);
}

// 0x827CB788
void cMsgFunMeterToggle_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgFunMeterToggle &message = static_cast<const cMsgFunMeterToggle &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "FunMeterValue");
    lua_pushboolean(luaState, message.GetFunMeterValue());
    lua_settable(luaState, -3);
}

// 0x827CB810
static void cMsgFunMeterToggle_HandleMessage_LuaBinding(const cMsgFunMeterToggle &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgFunMeterToggle_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CB898
void cMsgMorphAssetPres_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CB908
static void cMsgMorphAssetPres_HandleMessage_LuaBinding(const cMsgMorphAssetPres &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgMorphAssetPres_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CB990
static int cMsgPresGameLoad_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgPresGameLoad msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPresGameLoad with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CBA68
static void cMsgPresGameLoad_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPresGameLoad", cMsgPresGameLoad_PostMessage_LuaBinding);
}

// 0x827CBAC8
void cMsgPresGameLoad_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827CBAD8
static void cMsgPresGameLoad_HandleMessage_LuaBinding(const cMsgPresGameLoad &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPresGameLoad_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CBB60
static int cMsgPresGameUnload_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 1)
    {
        cMsgPresGameUnload msg;
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgPresGameUnload with %d parameters instead of 0... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CBC38
static void cMsgPresGameUnload_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgPresGameUnload", cMsgPresGameUnload_PostMessage_LuaBinding);
}

// 0x827CBC98
void cMsgPresGameUnload_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);
}

// 0x827CBCA8
static void cMsgPresGameUnload_HandleMessage_LuaBinding(const cMsgPresGameUnload &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPresGameUnload_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CBD30
static int cMsgProxyUpdate_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 5)
    {
        cMsgProxyUpdate msg(lua_tonumber(luaState, 2),
                            lua_tonumber(luaState, 3),
                            lua_tonumber(luaState, 4),
                            lua_tonumber(luaState, 5));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgProxyUpdate with %d parameters instead of 4... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CBE80
static void cMsgProxyUpdate_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgProxyUpdate", cMsgProxyUpdate_PostMessage_LuaBinding);
}

// 0x827CBEE0
void cMsgProxyUpdate_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgProxyUpdate &message = static_cast<const cMsgProxyUpdate &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "X1");
    lua_pushnumber(luaState, message.GetX1());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "X2");
    lua_pushnumber(luaState, message.GetX2());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Z1");
    lua_pushnumber(luaState, message.GetZ1());
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Z2");
    lua_pushnumber(luaState, message.GetZ2());
    lua_settable(luaState, -3);
}

// 0x827CBFD0
static void cMsgProxyUpdate_HandleMessage_LuaBinding(const cMsgProxyUpdate &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgProxyUpdate_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CC058
void cMsgSceneCharacterAssetLoaded_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CC0C8
static void cMsgSceneCharacterAssetLoaded_HandleMessage_LuaBinding(const cMsgSceneCharacterAssetLoaded &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSceneCharacterAssetLoaded_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CC150
static int cMsgSetSceneCharacterViewAnim_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSetSceneCharacterViewAnim msg(lua_tostring(luaState, 2));
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetSceneCharacterViewAnim with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CC240
static void cMsgSetSceneCharacterViewAnim_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetSceneCharacterViewAnim", cMsgSetSceneCharacterViewAnim_PostMessage_LuaBinding);
}

// 0x827CC2A0
void cMsgSetSceneCharacterViewAnim_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetSceneCharacterViewAnim &message = static_cast<const cMsgSetSceneCharacterViewAnim &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AnimName");
    lua_pushstring(luaState, message.GetAnimName());
    lua_settable(luaState, -3);
}

// 0x827CC328
static void cMsgSetSceneCharacterViewAnim_HandleMessage_LuaBinding(const cMsgSetSceneCharacterViewAnim &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetSceneCharacterViewAnim_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CC3B0
static int cMsgSetSceneCharacterViewMode_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgSetSceneCharacterViewMode msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgSetSceneCharacterViewMode with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CC4A8
static void cMsgSetSceneCharacterViewMode_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgSetSceneCharacterViewMode", cMsgSetSceneCharacterViewMode_PostMessage_LuaBinding);
}

// 0x827CC508
void cMsgSetSceneCharacterViewMode_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgSetSceneCharacterViewMode &message = static_cast<const cMsgSetSceneCharacterViewMode &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "ViewMode");
    lua_pushboolean(luaState, message.GetViewMode());
    lua_settable(luaState, -3);
}

// 0x827CC590
static void cMsgSetSceneCharacterViewMode_HandleMessage_LuaBinding(const cMsgSetSceneCharacterViewMode &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgSetSceneCharacterViewMode_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CC618
static int cMsgStreamerStalledPresToPres_PostMessage_LuaBinding(lua_State *luaState)
{
    int argumentCount = lua_gettop(luaState);
    if (argumentCount == 2)
    {
        cMsgStreamerStalledPresToPres msg(lua_toboolean(luaState, 2) != 0);
        msg.Post(EventSys::Hash32(lua_tostring(luaState, 1)));
    }
    else
    {
        Sk8::EventSysPrint("Script called cMsgStreamerStalledPresToPres with %d parameters instead of 1... ignoring\n",
                           argumentCount - 1);
    }

    return 0;
}

// 0x827CC710
static void cMsgStreamerStalledPresToPres_BindToLua(lua_State *luaState)
{
    lua_register(luaState, "cMsgStreamerStalledPresToPres", cMsgStreamerStalledPresToPres_PostMessage_LuaBinding);
}

// 0x827CC770
void cMsgStreamerStalledPresToPres_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgStreamerStalledPresToPres &message = static_cast<const cMsgStreamerStalledPresToPres &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "StreamerIsStalled");
    lua_pushboolean(luaState, message.GetStreamerIsStalled());
    lua_settable(luaState, -3);
}

// 0x827CC7F8
static void cMsgStreamerStalledPresToPres_HandleMessage_LuaBinding(const cMsgStreamerStalledPresToPres &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgStreamerStalledPresToPres_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CC880
void cMsgAssetSimCallback_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetSimCallback &message = static_cast<const cMsgAssetSimCallback &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "AssetID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Callback");
    if (message.GetCallback())
    {
        // a pointer goes to Lua as a userdata holding it, with the metatable of its type
        *static_cast<assman::cAssetRequestCallback **>(lua_newuserdata(luaState, sizeof(assman::cAssetRequestCallback *))) =
            message.GetCallback();
        ChallengeRuntime::LuaBindUtil::AttachMetatable(luaState, "assman::cAssetRequestCallback");
    }
    else
    {
        lua_pushnil(luaState);
    }
    lua_settable(luaState, -3);
}

// 0x827CC958
static void cMsgAssetSimCallback_HandleMessage_LuaBinding(const cMsgAssetSimCallback &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimCallback_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CC9E0
void cMsgAssetSimDRegArena_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "ArenaID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CCA50
static void cMsgAssetSimDRegArena_HandleMessage_LuaBinding(const cMsgAssetSimDRegArena &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimDRegArena_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CCAD8
void cMsgAssetSimDRegCollection_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "CollectionID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CCB48
static void cMsgAssetSimDRegCollection_HandleMessage_LuaBinding(const cMsgAssetSimDRegCollection &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimDRegCollection_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CCBD0
void cMsgAssetSimDRegLWSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CCC40
static void cMsgAssetSimDRegLWSchema_HandleMessage_LuaBinding(const cMsgAssetSimDRegLWSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimDRegLWSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CCCC8
void cMsgAssetSimDRegSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CCD38
static void cMsgAssetSimDRegSchema_HandleMessage_LuaBinding(const cMsgAssetSimDRegSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimDRegSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CCDC0
void cMsgAssetSimLWSchemaLoadComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetSimLWSchemaLoadComplete &message = static_cast<const cMsgAssetSimLWSchemaLoadComplete &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "RecipeHashName");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ModelKey");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetModelKey()));
    lua_settable(luaState, -3);
}

// 0x827CCE88
static void cMsgAssetSimLWSchemaLoadComplete_HandleMessage_LuaBinding(const cMsgAssetSimLWSchemaLoadComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimLWSchemaLoadComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CCF10
void cMsgAssetSimLWSchemaUnloadComplete_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "RecipeHashName");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CCFB8
static void cMsgAssetSimLWSchemaUnloadComplete_HandleMessage_LuaBinding(const cMsgAssetSimLWSchemaUnloadComplete &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimLWSchemaUnloadComplete_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CD040
void cMsgAssetSimRegArena_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "ArenaID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CD0B0
static void cMsgAssetSimRegArena_HandleMessage_LuaBinding(const cMsgAssetSimRegArena &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimRegArena_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CD138
void cMsgAssetSimRegCollection_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "CollectionID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CD1A8
static void cMsgAssetSimRegCollection_HandleMessage_LuaBinding(const cMsgAssetSimRegCollection &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimRegCollection_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CD230
void cMsgAssetSimRegLWSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgAssetSimRegLWSchema &message = static_cast<const cMsgAssetSimRegLWSchema &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "ModelAttribKey");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetModelAttribKey()));
    lua_settable(luaState, -3);
}

// 0x827CD2D0
static void cMsgAssetSimRegLWSchema_HandleMessage_LuaBinding(const cMsgAssetSimRegLWSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimRegLWSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CD358
void cMsgAssetSimRegSchema_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    lua_newtable(luaState);

    lua_pushstring(luaState, "RecipeID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CD3C8
static void cMsgAssetSimRegSchema_HandleMessage_LuaBinding(const cMsgAssetSimRegSchema &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgAssetSimRegSchema_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CD450
void cMsgPauseSim_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgPauseSim &message = static_cast<const cMsgPauseSim &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "PauseOn");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetPauseOn()));
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "PauseState");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);
}

// 0x827CD500
static void cMsgPauseSim_HandleMessage_LuaBinding(const cMsgPauseSim &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgPauseSim_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

// 0x827CD588
void cMsgWorldPainter_KeyChange_BuildMessageTable(lua_State *luaState, const Hermes::Message &messageBase)
{
    const cMsgWorldPainter_KeyChange &message = static_cast<const cMsgWorldPainter_KeyChange &>(messageBase);

    lua_newtable(luaState);

    lua_pushstring(luaState, "LayerID");
    lua_pushnil(luaState);     // no Lua form for this field
    lua_settable(luaState, -3);

    lua_pushstring(luaState, "Key");
    lua_pushnumber(luaState, static_cast<lua_Number>(message.GetKey()));
    lua_settable(luaState, -3);
}

// 0x827CD628
static void cMsgWorldPainter_KeyChange_HandleMessage_LuaBinding(const cMsgWorldPainter_KeyChange &message)
{
    ChallengeRuntime::cLuaMessageDeliveryInfo deliveryInfo(message, cMsgWorldPainter_KeyChange_BuildMessageTable,
                                                           ChallengeRuntime::cChallengeSystem::GetLuaStateManager());
    ChallengeRuntime::cChallengeSystem::GetLuaPostOffice().RouteMessage(deliveryInfo);
}

/**
  \brief Registers the Lua handler of every message on the "Challenge" port.
  \param handlers  Receives the handler keys (to remove them again).
*/
// 0x827E99E0
void BindAllMessageHandlersToLua(eastl::fixed_vector<Hermes::_h_HHANDLER__ *,256,1,eastl::allocator> &handlers)
{
    Hermes::_h_HHANDLER__ *newHandlers[] = {
        Hermes::Handler::Create<cMsgFilmReplayFinished>(cMsgFilmReplayFinished_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgIsCameramanSpeaking>(cMsgIsCameramanSpeaking_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgMissionKeyChange>(cMsgMissionKeyChange_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPlayMenuSound>(cMsgPlayMenuSound_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPlayMissionSFX>(cMsgPlayMissionSFX_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPlayMissionSpeech>(cMsgPlayMissionSpeech_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPlayShoptalkSpeech>(cMsgPlayShoptalkSpeech_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgStopSpeechByChannel>(cMsgStopSpeechByChannel_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTriggerMissionMusic>(cMsgTriggerMissionMusic_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAIAssetsLoaded>(cMsgAIAssetsLoaded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgLocalSkaterChanged>(cMsgLocalSkaterChanged_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPlayerRadiusEnter>(cMsgPlayerRadiusEnter_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPlayerRadiusExit>(cMsgPlayerRadiusExit_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSkaterCreated>(cMsgSkaterCreated_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSkaterDestroyed>(cMsgSkaterDestroyed_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAreaEnter>(cMsgAreaEnter_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAreaExit>(cMsgAreaExit_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgChallengeAssetLoadComplete>(cMsgChallengeAssetLoadComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgCameramanSpeaking>(cMsgCameramanSpeaking_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSpeechEnded>(cMsgSpeechEnded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSpeechStarted>(cMsgSpeechStarted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAbandonChallenge>(cMsgAbandonChallenge_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgChallengeObjectiveComplete>(cMsgChallengeObjectiveComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFinalResultsReady>(cMsgFinalResultsReady_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgLoadingComplete>(cMsgLoadingComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgMarkerReset>(cMsgMarkerReset_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPlayerDisconnected>(cMsgPlayerDisconnected_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPostChallengeDisplayExit>(cMsgPostChallengeDisplayExit_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRestartChallenge>(cMsgRestartChallenge_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTerminateChallenge>(cMsgTerminateChallenge_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgWinChallenge>(cMsgWinChallenge_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgDebugKill>(cMsgDebugKill_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgDebugLose>(cMsgDebugLose_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgDebugWin>(cMsgDebugWin_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDComplete>(cMsgHUDComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDContinue>(cMsgHUDContinue_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDLoaded>(cMsgHUDLoaded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDNo>(cMsgHUDNo_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDOverlay>(cMsgHUDOverlay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDRampSelected>(cMsgHUDRampSelected_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDRequestNIS>(cMsgHUDRequestNIS_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDRetry>(cMsgHUDRetry_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDStreetSelected>(cMsgHUDStreetSelected_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgHUDYes>(cMsgHUDYes_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFreezeFrameDetected>(cMsgFreezeFrameDetected_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNPCSkaterKnockedDown>(cMsgNPCSkaterKnockedDown_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPhotographerKnockedDown>(cMsgPhotographerKnockedDown_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSkaterAutoPumped>(cMsgSkaterAutoPumped_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSkaterPushed>(cMsgSkaterPushed_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSkaterTeleportComplete>(cMsgSkaterTeleportComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAutoTimeComplete>(cMsgAutoTimeComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnterFilmReplay>(cMsgEnterFilmReplay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnterPhotoReplay>(cMsgEnterPhotoReplay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnterSecurityReplay>(cMsgEnterSecurityReplay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPhotoReplayComplete>(cMsgPhotoReplayComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSecurityReplayComplete>(cMsgSecurityReplayComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAirCompleted>(cMsgAirCompleted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgGrindCompleted>(cMsgGrindCompleted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgLineTimerExpired>(cMsgLineTimerExpired_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgLineTimerStarted>(cMsgLineTimerStarted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgManualCompleted>(cMsgManualCompleted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPointsAwarded>(cMsgPointsAwarded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPowerslideCompleted>(cMsgPowerslideCompleted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSecurityCaught>(cMsgSecurityCaught_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSecurityEnterNoSkate>(cMsgSecurityEnterNoSkate_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSecurityExitNoSkate>(cMsgSecurityExitNoSkate_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSecurityGaveUp>(cMsgSecurityGaveUp_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSecurityKnockedDown>(cMsgSecurityKnockedDown_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSecuritySpotted>(cMsgSecuritySpotted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgStateEnter>(cMsgStateEnter_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgStateExit>(cMsgStateExit_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTimerExpired>(cMsgTimerExpired_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTransitionBeginComplete>(cMsgTransitionBeginComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTransitionEndComplete>(cMsgTransitionEndComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgBonesBroken>(cMsgBonesBroken_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSequenceComplete>(cMsgSequenceComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTrickCallout>(cMsgTrickCallout_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTrickCalloutDone>(cMsgTrickCalloutDone_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTrickComplete>(cMsgTrickComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgWipeout>(cMsgWipeout_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgBoundaryTriggered>(cMsgBoundaryTriggered_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTriggerEnterCollision>(cMsgTriggerEnterCollision_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTriggerExitCollision>(cMsgTriggerExitCollision_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgCallSpeechEnded>(cMsgCallSpeechEnded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgCallSpeechStarted>(cMsgCallSpeechStarted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgControllerInserted>(cMsgControllerInserted_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgControllerRemoved>(cMsgControllerRemoved_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFEMusicStateChange>(cMsgFEMusicStateChange_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFilmReplayAutoplayFinished>(cMsgFilmReplayAutoplayFinished_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFrontEndTest>(cMsgFrontEndTest_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgManualTimeControllerState>(cMsgManualTimeControllerState_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgManualTimeCurrentFrame>(cMsgManualTimeCurrentFrame_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgManualTimeStartEndFrames>(cMsgManualTimeStartEndFrames_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgOpenDemoUploadPhotoPopup>(cMsgOpenDemoUploadPhotoPopup_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgOpenMaxMediaPopup>(cMsgOpenMaxMediaPopup_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgOpenUnlockCoverageOverlay>(cMsgOpenUnlockCoverageOverlay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgOpenUnlockOverlay>(cMsgOpenUnlockOverlay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRecipeLoaded>(cMsgRecipeLoaded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRenderingPhotoStorageComplete>(cMsgRenderingPhotoStorageComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgReplaySetManualTCInput>(cMsgReplaySetManualTCInput_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgReplaySetReplaySelection>(cMsgReplaySetReplaySelection_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetSubtitle>(cMsgSetSubtitle_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgShopSpeechEnded>(cMsgShopSpeechEnded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSnapshotComplete>(cMsgSnapshotComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAddDebugBEStateStack>(cMsgAddDebugBEStateStack_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAddDebugFEScreenStack>(cMsgAddDebugFEScreenStack_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAllowObserverCam>(cMsgAllowObserverCam_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgClearDebugStateStack>(cMsgClearDebugStateStack_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnableDirectionIndicator>(cMsgEnableDirectionIndicator_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgMorphAsset>(cMsgMorphAsset_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPresentationTransitionStart>(cMsgPresentationTransitionStart_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPresIsInReplay>(cMsgPresIsInReplay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRemoveCharacter>(cMsgRemoveCharacter_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRemoveDebugBEStateStack>(cMsgRemoveDebugBEStateStack_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRemoveDebugFEScreenStack>(cMsgRemoveDebugFEScreenStack_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRenderAndMorphCharacter>(cMsgRenderAndMorphCharacter_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRenderCharacter>(cMsgRenderCharacter_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetManualCamState>(cMsgSetManualCamState_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetRenderMode>(cMsgSetRenderMode_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetShotEditorState>(cMsgSetShotEditorState_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgShowAssetName>(cMsgShowAssetName_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgStreamerStalledPresToFE>(cMsgStreamerStalledPresToFE_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSwitchAsset>(cMsgSwitchAsset_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgUseCaCAsSkater>(cMsgUseCaCAsSkater_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgClearSessionMarker>(cMsgClearSessionMarker_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgLocationAdded>(cMsgLocationAdded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgLocationRemoved>(cMsgLocationRemoved_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgOutOfBoundaryAmount>(cMsgOutOfBoundaryAmount_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPinPlayer>(cMsgPinPlayer_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPresentationTransitionComplete>(cMsgPresentationTransitionComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgProgressActionDone>(cMsgProgressActionDone_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgProgressDoBoardSponsor>(cMsgProgressDoBoardSponsor_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgReevaluatePrereqActivities>(cMsgReevaluatePrereqActivities_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRequestCull>(cMsgRequestCull_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRumble>(cMsgRumble_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRumbleChannel>(cMsgRumbleChannel_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRumbleReset>(cMsgRumbleReset_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgRumbleState>(cMsgRumbleState_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetMarker>(cMsgSetMarker_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetPlayer>(cMsgSetPlayer_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetSessionMarker>(cMsgSetSessionMarker_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetSimRate>(cMsgSetSimRate_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetSpawnStance>(cMsgSetSpawnStance_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSpawnAi>(cMsgSpawnAi_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSpawnPlayer>(cMsgSpawnPlayer_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgTeleport>(cMsgTeleport_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgUnspawnAi>(cMsgUnspawnAi_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgUnspawnPlayer>(cMsgUnspawnPlayer_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgUseMarker>(cMsgUseMarker_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgWaypointGroupAdded>(cMsgWaypointGroupAdded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgWaypointGroupRemoved>(cMsgWaypointGroupRemoved_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgInputEvent>(cMsgInputEvent_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgInputPattern>(cMsgInputPattern_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgInputPatternHeld>(cMsgInputPatternHeld_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgJuiceReply>(cMsgJuiceReply_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgJuiceToFE>(cMsgJuiceToFE_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgJuiceToPres>(cMsgJuiceToPres_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgJuiceToSim>(cMsgJuiceToSim_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISMgrComplete>(cMsgNISMgrComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISMgrICEMode>(cMsgNISMgrICEMode_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISEnterBasic>(cMsgNISEnterBasic_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISEnterReplay>(cMsgNISEnterReplay_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISFEGo>(cMsgNISFEGo_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISFEPreloaded>(cMsgNISFEPreloaded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISKill>(cMsgNISKill_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISPhotoSelect>(cMsgNISPhotoSelect_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISSetup>(cMsgNISSetup_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISSkip>(cMsgNISSkip_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISTimeSelect>(cMsgNISTimeSelect_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISChallengeCameraInfo>(cMsgNISChallengeCameraInfo_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISChallengeNotify>(cMsgNISChallengeNotify_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISComplete>(cMsgNISComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISFEEvent>(cMsgNISFEEvent_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISFENotify>(cMsgNISFENotify_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISFEPopState>(cMsgNISFEPopState_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISFEPushState>(cMsgNISFEPushState_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISFERequestPreload>(cMsgNISFERequestPreload_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISLoadFinish>(cMsgNISLoadFinish_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISLoadStart>(cMsgNISLoadStart_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgNISSubtitle>(cMsgNISSubtitle_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAdvanceTime>(cMsgAdvanceTime_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetDeferPresRegArena>(cMsgAssetDeferPresRegArena_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresCallback>(cMsgAssetPresCallback_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresCollection>(cMsgAssetPresCollection_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresDRegArena>(cMsgAssetPresDRegArena_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresDRegCollection>(cMsgAssetPresDRegCollection_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresDRegLWSchema>(cMsgAssetPresDRegLWSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresDRegSchema>(cMsgAssetPresDRegSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresRegArena>(cMsgAssetPresRegArena_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresRegCollection>(cMsgAssetPresRegCollection_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresRegLWSchema>(cMsgAssetPresRegLWSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetPresRegSchema>(cMsgAssetPresRegSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgBrightnessValue>(cMsgBrightnessValue_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgCheatState>(cMsgCheatState_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnterCaCTime>(cMsgEnterCaCTime_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnterEncoderTime>(cMsgEnterEncoderTime_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnterManualTime>(cMsgEnterManualTime_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgEnterRealTime>(cMsgEnterRealTime_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFlushDefaultSkaterPres>(cMsgFlushDefaultSkaterPres_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFlushSkaterPres>(cMsgFlushSkaterPres_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgFunMeterToggle>(cMsgFunMeterToggle_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgMorphAssetPres>(cMsgMorphAssetPres_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPresGameLoad>(cMsgPresGameLoad_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPresGameUnload>(cMsgPresGameUnload_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgProxyUpdate>(cMsgProxyUpdate_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSceneCharacterAssetLoaded>(cMsgSceneCharacterAssetLoaded_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetSceneCharacterViewAnim>(cMsgSetSceneCharacterViewAnim_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgSetSceneCharacterViewMode>(cMsgSetSceneCharacterViewMode_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgStreamerStalledPresToPres>(cMsgStreamerStalledPresToPres_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimCallback>(cMsgAssetSimCallback_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimDRegArena>(cMsgAssetSimDRegArena_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimDRegCollection>(cMsgAssetSimDRegCollection_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimDRegLWSchema>(cMsgAssetSimDRegLWSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimDRegSchema>(cMsgAssetSimDRegSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimLWSchemaLoadComplete>(cMsgAssetSimLWSchemaLoadComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimLWSchemaUnloadComplete>(cMsgAssetSimLWSchemaUnloadComplete_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimRegArena>(cMsgAssetSimRegArena_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimRegCollection>(cMsgAssetSimRegCollection_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimRegLWSchema>(cMsgAssetSimRegLWSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgAssetSimRegSchema>(cMsgAssetSimRegSchema_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgPauseSim>(cMsgPauseSim_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0),
        Hermes::Handler::Create<cMsgWorldPainter_KeyChange>(cMsgWorldPainter_KeyChange_HandleMessage_LuaBinding, EventSys::Hash32("Challenge"), 0)
    };
    const unsigned int handlerCount = sizeof(newHandlers) / sizeof(newHandlers[0]);

    handlers.reserve(handlerCount);
    for (unsigned int i = 0; i < handlerCount; ++i)
        handlers.push_back(newHandlers[i]);
}

/**
  \brief Registers the script function of every message the scripts can post (the BindToLua functions).
  \param luaState  The Lua state.
*/
// 0x827E7BA0
void BindAllMessageExportersToLua(lua_State *luaState)
{
    cMsgFilmReplayFinished_BindToLua(luaState);
    cMsgIsCameramanSpeaking_BindToLua(luaState);
    cMsgMissionKeyChange_BindToLua(luaState);
    cMsgPlayMenuSound_BindToLua(luaState);
    cMsgPlayMissionSFX_BindToLua(luaState);
    cMsgTriggerMissionMusic_BindToLua(luaState);
    cMsgAIAssetsLoaded_BindToLua(luaState);
    cMsgLocalSkaterChanged_BindToLua(luaState);
    cMsgPlayerRadiusEnter_BindToLua(luaState);
    cMsgPlayerRadiusExit_BindToLua(luaState);
    cMsgSkaterCreated_BindToLua(luaState);
    cMsgSkaterDestroyed_BindToLua(luaState);
    cMsgAreaEnter_BindToLua(luaState);
    cMsgAreaExit_BindToLua(luaState);
    cMsgChallengeAssetLoadComplete_BindToLua(luaState);
    cMsgCameramanSpeaking_BindToLua(luaState);
    cMsgAbandonChallenge_BindToLua(luaState);
    cMsgChallengeObjectiveComplete_BindToLua(luaState);
    cMsgFinalResultsReady_BindToLua(luaState);
    cMsgLoadingComplete_BindToLua(luaState);
    cMsgMarkerReset_BindToLua(luaState);
    cMsgPlayerDisconnected_BindToLua(luaState);
    cMsgPostChallengeDisplayExit_BindToLua(luaState);
    cMsgRestartChallenge_BindToLua(luaState);
    cMsgTerminateChallenge_BindToLua(luaState);
    cMsgWinChallenge_BindToLua(luaState);
    cMsgDebugKill_BindToLua(luaState);
    cMsgDebugLose_BindToLua(luaState);
    cMsgDebugWin_BindToLua(luaState);
    cMsgHUDComplete_BindToLua(luaState);
    cMsgHUDContinue_BindToLua(luaState);
    cMsgHUDLoaded_BindToLua(luaState);
    cMsgHUDNo_BindToLua(luaState);
    cMsgHUDOverlay_BindToLua(luaState);
    cMsgHUDRampSelected_BindToLua(luaState);
    cMsgHUDRequestNIS_BindToLua(luaState);
    cMsgHUDRetry_BindToLua(luaState);
    cMsgHUDStreetSelected_BindToLua(luaState);
    cMsgHUDYes_BindToLua(luaState);
    cMsgFreezeFrameDetected_BindToLua(luaState);
    cMsgNPCSkaterKnockedDown_BindToLua(luaState);
    cMsgPhotographerKnockedDown_BindToLua(luaState);
    cMsgSkaterAutoPumped_BindToLua(luaState);
    cMsgSkaterPushed_BindToLua(luaState);
    cMsgSkaterTeleportComplete_BindToLua(luaState);
    cMsgAutoTimeComplete_BindToLua(luaState);
    cMsgEnterFilmReplay_BindToLua(luaState);
    cMsgEnterSecurityReplay_BindToLua(luaState);
    cMsgPhotoReplayComplete_BindToLua(luaState);
    cMsgSecurityReplayComplete_BindToLua(luaState);
    cMsgAirCompleted_BindToLua(luaState);
    cMsgGrindCompleted_BindToLua(luaState);
    cMsgLineTimerExpired_BindToLua(luaState);
    cMsgLineTimerStarted_BindToLua(luaState);
    cMsgManualCompleted_BindToLua(luaState);
    cMsgPointsAwarded_BindToLua(luaState);
    cMsgPowerslideCompleted_BindToLua(luaState);
    cMsgSecurityCaught_BindToLua(luaState);
    cMsgSecurityEnterNoSkate_BindToLua(luaState);
    cMsgSecurityExitNoSkate_BindToLua(luaState);
    cMsgSecurityGaveUp_BindToLua(luaState);
    cMsgSecurityKnockedDown_BindToLua(luaState);
    cMsgSecuritySpotted_BindToLua(luaState);
    cMsgStateEnter_BindToLua(luaState);
    cMsgStateExit_BindToLua(luaState);
    cMsgTimerExpired_BindToLua(luaState);
    cMsgTransitionBeginComplete_BindToLua(luaState);
    cMsgTransitionEndComplete_BindToLua(luaState);
    cMsgBonesBroken_BindToLua(luaState);
    cMsgSequenceComplete_BindToLua(luaState);
    cMsgTrickCallout_BindToLua(luaState);
    cMsgTrickCalloutDone_BindToLua(luaState);
    cMsgTrickComplete_BindToLua(luaState);
    cMsgWipeout_BindToLua(luaState);
    cMsgBoundaryTriggered_BindToLua(luaState);
    cMsgTriggerEnterCollision_BindToLua(luaState);
    cMsgTriggerExitCollision_BindToLua(luaState);
    cMsgControllerInserted_BindToLua(luaState);
    cMsgControllerRemoved_BindToLua(luaState);
    cMsgFilmReplayAutoplayFinished_BindToLua(luaState);
    cMsgFrontEndTest_BindToLua(luaState);
    cMsgManualTimeCurrentFrame_BindToLua(luaState);
    cMsgManualTimeStartEndFrames_BindToLua(luaState);
    cMsgOpenDemoUploadPhotoPopup_BindToLua(luaState);
    cMsgOpenMaxMediaPopup_BindToLua(luaState);
    cMsgOpenUnlockCoverageOverlay_BindToLua(luaState);
    cMsgOpenUnlockOverlay_BindToLua(luaState);
    cMsgRenderingPhotoStorageComplete_BindToLua(luaState);
    cMsgReplaySetManualTCInput_BindToLua(luaState);
    cMsgSetSubtitle_BindToLua(luaState);
    cMsgShopSpeechEnded_BindToLua(luaState);
    cMsgAllowObserverCam_BindToLua(luaState);
    cMsgClearDebugStateStack_BindToLua(luaState);
    cMsgPresIsInReplay_BindToLua(luaState);
    cMsgSetManualCamState_BindToLua(luaState);
    cMsgSetShotEditorState_BindToLua(luaState);
    cMsgStreamerStalledPresToFE_BindToLua(luaState);
    cMsgClearSessionMarker_BindToLua(luaState);
    cMsgLocationAdded_BindToLua(luaState);
    cMsgOutOfBoundaryAmount_BindToLua(luaState);
    cMsgPinPlayer_BindToLua(luaState);
    cMsgProgressActionDone_BindToLua(luaState);
    cMsgProgressDoBoardSponsor_BindToLua(luaState);
    cMsgReevaluatePrereqActivities_BindToLua(luaState);
    cMsgRequestCull_BindToLua(luaState);
    cMsgRumble_BindToLua(luaState);
    cMsgRumbleChannel_BindToLua(luaState);
    cMsgRumbleReset_BindToLua(luaState);
    cMsgRumbleState_BindToLua(luaState);
    cMsgSetMarker_BindToLua(luaState);
    cMsgSetPlayer_BindToLua(luaState);
    cMsgSetSimRate_BindToLua(luaState);
    cMsgSpawnPlayer_BindToLua(luaState);
    cMsgUnspawnAi_BindToLua(luaState);
    cMsgUnspawnPlayer_BindToLua(luaState);
    cMsgUseMarker_BindToLua(luaState);
    cMsgInputPatternHeld_BindToLua(luaState);
    cMsgNISMgrComplete_BindToLua(luaState);
    cMsgNISMgrICEMode_BindToLua(luaState);
    cMsgNISEnterBasic_BindToLua(luaState);
    cMsgNISEnterReplay_BindToLua(luaState);
    cMsgNISFEGo_BindToLua(luaState);
    cMsgNISFEPreloaded_BindToLua(luaState);
    cMsgNISKill_BindToLua(luaState);
    cMsgNISPhotoSelect_BindToLua(luaState);
    cMsgNISSetup_BindToLua(luaState);
    cMsgNISSkip_BindToLua(luaState);
    cMsgNISTimeSelect_BindToLua(luaState);
    cMsgNISChallengeCameraInfo_BindToLua(luaState);
    cMsgNISChallengeNotify_BindToLua(luaState);
    cMsgNISComplete_BindToLua(luaState);
    cMsgNISFEEvent_BindToLua(luaState);
    cMsgNISFENotify_BindToLua(luaState);
    cMsgNISFEPopState_BindToLua(luaState);
    cMsgNISFEPushState_BindToLua(luaState);
    cMsgNISLoadFinish_BindToLua(luaState);
    cMsgNISLoadStart_BindToLua(luaState);
    cMsgAdvanceTime_BindToLua(luaState);
    cMsgBrightnessValue_BindToLua(luaState);
    cMsgCheatState_BindToLua(luaState);
    cMsgEnterCaCTime_BindToLua(luaState);
    cMsgEnterEncoderTime_BindToLua(luaState);
    cMsgEnterManualTime_BindToLua(luaState);
    cMsgEnterRealTime_BindToLua(luaState);
    cMsgFlushDefaultSkaterPres_BindToLua(luaState);
    cMsgFlushSkaterPres_BindToLua(luaState);
    cMsgFunMeterToggle_BindToLua(luaState);
    cMsgPresGameLoad_BindToLua(luaState);
    cMsgPresGameUnload_BindToLua(luaState);
    cMsgProxyUpdate_BindToLua(luaState);
    cMsgSetSceneCharacterViewAnim_BindToLua(luaState);
    cMsgSetSceneCharacterViewMode_BindToLua(luaState);
    cMsgStreamerStalledPresToPres_BindToLua(luaState);
}

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x827B0BB8: cMsgAbandonChallenge::~cMsgAbandonChallenge() (compiler-generated)
// 0x827B0BC0: cMsgAddDebugBEStateStack::~cMsgAddDebugBEStateStack() (compiler-generated)
// 0x827B0BC8: cMsgAddDebugFEScreenStack::~cMsgAddDebugFEScreenStack() (compiler-generated)
// 0x827B0BD8: cMsgAdvanceTime::~cMsgAdvanceTime() (compiler-generated)
// 0x827B0BE0: cMsgAIAssetsLoaded::~cMsgAIAssetsLoaded() (compiler-generated)
// 0x827B0BE8: cMsgAirCompleted::~cMsgAirCompleted() (compiler-generated)
// 0x827B0BF0: cMsgAllowObserverCam::~cMsgAllowObserverCam() (compiler-generated)
// 0x827B0BF8: cMsgAreaEnter::~cMsgAreaEnter() (compiler-generated)
// 0x827B0C00: cMsgAreaExit::~cMsgAreaExit() (compiler-generated)
// 0x827B0C08: cMsgAssetDeferPresRegArena::~cMsgAssetDeferPresRegArena() (compiler-generated)
// 0x827B0C10: cMsgAssetPresCallback::~cMsgAssetPresCallback() (compiler-generated)
// 0x827B0C18: cMsgAssetPresCollection::~cMsgAssetPresCollection() (compiler-generated)
// 0x827B0C20: cMsgAssetPresDRegArena::~cMsgAssetPresDRegArena() (compiler-generated)
// 0x827B0C28: cMsgAssetPresDRegCollection::~cMsgAssetPresDRegCollection() (compiler-generated)
// 0x827B0C30: cMsgAssetPresDRegLWSchema::~cMsgAssetPresDRegLWSchema() (compiler-generated)
// 0x827B0C38: cMsgAssetPresDRegSchema::~cMsgAssetPresDRegSchema() (compiler-generated)
// 0x827B0C40: cMsgAssetPresRegArena::~cMsgAssetPresRegArena() (compiler-generated)
// 0x827B0C48: cMsgAssetPresRegCollection::~cMsgAssetPresRegCollection() (compiler-generated)
// 0x827B0C50: cMsgAssetPresRegLWSchema::~cMsgAssetPresRegLWSchema() (compiler-generated)
// 0x827B0C58: cMsgAssetPresRegSchema::~cMsgAssetPresRegSchema() (compiler-generated)
// 0x827B0C60: cMsgAssetSimCallback::~cMsgAssetSimCallback() (compiler-generated)
// 0x827B0C68: cMsgAssetSimDRegArena::~cMsgAssetSimDRegArena() (compiler-generated)
// 0x827B0C70: cMsgAssetSimDRegCollection::~cMsgAssetSimDRegCollection() (compiler-generated)
// 0x827B0C78: cMsgAssetSimDRegLWSchema::~cMsgAssetSimDRegLWSchema() (compiler-generated)
// 0x827B0C80: cMsgAssetSimDRegSchema::~cMsgAssetSimDRegSchema() (compiler-generated)
// 0x827B0C88: cMsgAssetSimLWSchemaLoadComplete::~cMsgAssetSimLWSchemaLoadComplete() (compiler-generated)
// 0x827B0C90: cMsgAssetSimLWSchemaUnloadComplete::~cMsgAssetSimLWSchemaUnloadComplete() (compiler-generated)
// 0x827B0C98: cMsgAssetSimRegArena::~cMsgAssetSimRegArena() (compiler-generated)
// 0x827B0CA0: cMsgAssetSimRegCollection::~cMsgAssetSimRegCollection() (compiler-generated)
// 0x827B0CA8: cMsgAssetSimRegLWSchema::~cMsgAssetSimRegLWSchema() (compiler-generated)
// 0x827B0CB0: cMsgAssetSimRegSchema::~cMsgAssetSimRegSchema() (compiler-generated)
// 0x827B0CB8: cMsgAutoTimeComplete::~cMsgAutoTimeComplete() (compiler-generated)
// 0x827B0CC0: cMsgBonesBroken::~cMsgBonesBroken() (compiler-generated)
// 0x827B0CC8: cMsgBoundaryTriggered::~cMsgBoundaryTriggered() (compiler-generated)
// 0x827B0CD0: cMsgBrightnessValue::~cMsgBrightnessValue() (compiler-generated)
// 0x827B0CD8: cMsgCallSpeechEnded::~cMsgCallSpeechEnded() (compiler-generated)
// 0x827B0CE0: cMsgCallSpeechStarted::~cMsgCallSpeechStarted() (compiler-generated)
// 0x827B0CE8: cMsgCameramanSpeaking::~cMsgCameramanSpeaking() (compiler-generated)
// 0x827B0CF0: cMsgChallengeAssetLoadComplete::~cMsgChallengeAssetLoadComplete() (compiler-generated)
// 0x827B0CF8: cMsgChallengeObjectiveComplete::~cMsgChallengeObjectiveComplete() (compiler-generated)
// 0x827B0D00: cMsgCheatState::~cMsgCheatState() (compiler-generated)
// 0x827B0D08: cMsgClearDebugStateStack::~cMsgClearDebugStateStack() (compiler-generated)
// 0x827B0D10: cMsgClearSessionMarker::~cMsgClearSessionMarker() (compiler-generated)
// 0x827B0D18: cMsgControllerInserted::~cMsgControllerInserted() (compiler-generated)
// 0x827B0D20: cMsgControllerRemoved::~cMsgControllerRemoved() (compiler-generated)
// 0x827B0D28: cMsgDebugKill::~cMsgDebugKill() (compiler-generated)
// 0x827B0D30: cMsgDebugLose::~cMsgDebugLose() (compiler-generated)
// 0x827B0D38: cMsgDebugWin::~cMsgDebugWin() (compiler-generated)
// 0x827B0D40: cMsgEnableDirectionIndicator::~cMsgEnableDirectionIndicator() (compiler-generated)
// 0x827B0D48: cMsgEnterCaCTime::~cMsgEnterCaCTime() (compiler-generated)
// 0x827B0D50: cMsgEnterEncoderTime::~cMsgEnterEncoderTime() (compiler-generated)
// 0x827B0D58: cMsgEnterFilmReplay::~cMsgEnterFilmReplay() (compiler-generated)
// 0x827B0D60: cMsgEnterManualTime::~cMsgEnterManualTime() (compiler-generated)
// 0x827B0D68: cMsgEnterPhotoReplay::~cMsgEnterPhotoReplay() (compiler-generated)
// 0x827B0D70: cMsgEnterRealTime::~cMsgEnterRealTime() (compiler-generated)
// 0x827B0D78: cMsgEnterSecurityReplay::~cMsgEnterSecurityReplay() (compiler-generated)
// 0x827B0D80: cMsgFEMusicStateChange::~cMsgFEMusicStateChange() (compiler-generated)
// 0x827B0D88: cMsgFilmReplayAutoplayFinished::~cMsgFilmReplayAutoplayFinished() (compiler-generated)
// 0x827B0D90: cMsgFilmReplayFinished::~cMsgFilmReplayFinished() (compiler-generated)
// 0x827B0D98: cMsgFinalResultsReady::~cMsgFinalResultsReady() (compiler-generated)
// 0x827B0DA0: cMsgFlushDefaultSkaterPres::~cMsgFlushDefaultSkaterPres() (compiler-generated)
// 0x827B0DA8: cMsgFlushSkaterPres::~cMsgFlushSkaterPres() (compiler-generated)
// 0x827B0DB0: cMsgFreezeFrameDetected::~cMsgFreezeFrameDetected() (compiler-generated)
// 0x827B0DB8: cMsgFrontEndTest::~cMsgFrontEndTest() (compiler-generated)
// 0x827B0DC0: cMsgFunMeterToggle::~cMsgFunMeterToggle() (compiler-generated)
// 0x827B0DC8: cMsgGrindCompleted::~cMsgGrindCompleted() (compiler-generated)
// 0x827B0DD0: cMsgHUDComplete::~cMsgHUDComplete() (compiler-generated)
// 0x827B0DD8: cMsgHUDContinue::~cMsgHUDContinue() (compiler-generated)
// 0x827B0DE0: cMsgHUDLoaded::~cMsgHUDLoaded() (compiler-generated)
// 0x827B0DE8: cMsgHUDNo::~cMsgHUDNo() (compiler-generated)
// 0x827B0DF0: cMsgHUDOverlay::~cMsgHUDOverlay() (compiler-generated)
// 0x827B0DF8: cMsgHUDRampSelected::~cMsgHUDRampSelected() (compiler-generated)
// 0x827B0E00: cMsgHUDRequestNIS::~cMsgHUDRequestNIS() (compiler-generated)
// 0x827B0E08: cMsgHUDRetry::~cMsgHUDRetry() (compiler-generated)
// 0x827B0E10: cMsgHUDStreetSelected::~cMsgHUDStreetSelected() (compiler-generated)
// 0x827B0E18: cMsgHUDYes::~cMsgHUDYes() (compiler-generated)
// 0x827B0E20: cMsgInputEvent::~cMsgInputEvent() (compiler-generated)
// 0x827B0E28: cMsgInputPattern::~cMsgInputPattern() (compiler-generated)
// 0x827B0E30: cMsgInputPatternHeld::~cMsgInputPatternHeld() (compiler-generated)
// 0x827B0E38: cMsgIsCameramanSpeaking::~cMsgIsCameramanSpeaking() (compiler-generated)
// 0x827B0E40: cMsgJuiceReply::~cMsgJuiceReply() (compiler-generated)
// 0x827B0E50: cMsgJuiceToFE::~cMsgJuiceToFE() (compiler-generated)
// 0x827B0E60: cMsgJuiceToPres::~cMsgJuiceToPres() (compiler-generated)
// 0x827B0E70: cMsgJuiceToSim::~cMsgJuiceToSim() (compiler-generated)
// 0x827B0E80: cMsgLineTimerExpired::~cMsgLineTimerExpired() (compiler-generated)
// 0x827B0E88: cMsgLineTimerStarted::~cMsgLineTimerStarted() (compiler-generated)
// 0x827B0E90: cMsgLoadingComplete::~cMsgLoadingComplete() (compiler-generated)
// 0x827B0E98: cMsgLocalSkaterChanged::~cMsgLocalSkaterChanged() (compiler-generated)
// 0x827B0EA0: cMsgLocationAdded::~cMsgLocationAdded() (compiler-generated)
// 0x827B0EA8: cMsgLocationRemoved::~cMsgLocationRemoved() (compiler-generated)
// 0x827B0EB0: cMsgManualCompleted::~cMsgManualCompleted() (compiler-generated)
// 0x827B0EB8: cMsgManualTimeControllerState::~cMsgManualTimeControllerState() (compiler-generated)
// 0x827B0EC0: cMsgManualTimeCurrentFrame::~cMsgManualTimeCurrentFrame() (compiler-generated)
// 0x827B0EC8: cMsgManualTimeStartEndFrames::~cMsgManualTimeStartEndFrames() (compiler-generated)
// 0x827B0ED0: cMsgMarkerReset::~cMsgMarkerReset() (compiler-generated)
// 0x827B0ED8: cMsgMissionKeyChange::~cMsgMissionKeyChange() (compiler-generated)
// 0x827B0EE0: cMsgMorphAsset::~cMsgMorphAsset() (compiler-generated)
// 0x827B0EE8: cMsgMorphAssetPres::~cMsgMorphAssetPres() (compiler-generated)
// 0x827B0EF0: cMsgNISChallengeCameraInfo::~cMsgNISChallengeCameraInfo() (compiler-generated)
// 0x827B0EF8: cMsgNISChallengeNotify::~cMsgNISChallengeNotify() (compiler-generated)
// 0x827B0F00: cMsgNISComplete::~cMsgNISComplete() (compiler-generated)
// 0x827B0F08: cMsgNISEnterBasic::~cMsgNISEnterBasic() (compiler-generated)
// 0x827B0F10: cMsgNISEnterReplay::~cMsgNISEnterReplay() (compiler-generated)
// 0x827B0F18: cMsgNISFEEvent::~cMsgNISFEEvent() (compiler-generated)
// 0x827B0F20: cMsgNISFEGo::~cMsgNISFEGo() (compiler-generated)
// 0x827B0F28: cMsgNISFENotify::~cMsgNISFENotify() (compiler-generated)
// 0x827B0F30: cMsgNISFEPopState::~cMsgNISFEPopState() (compiler-generated)
// 0x827B0F38: cMsgNISFEPreloaded::~cMsgNISFEPreloaded() (compiler-generated)
// 0x827B0F40: cMsgNISFEPushState::~cMsgNISFEPushState() (compiler-generated)
// 0x827B0F48: cMsgNISFERequestPreload::~cMsgNISFERequestPreload() (compiler-generated)
// 0x827B0F50: cMsgNISKill::~cMsgNISKill() (compiler-generated)
// 0x827B0F58: cMsgNISLoadFinish::~cMsgNISLoadFinish() (compiler-generated)
// 0x827B0F60: cMsgNISLoadStart::~cMsgNISLoadStart() (compiler-generated)
// 0x827B0F68: cMsgNISMgrComplete::~cMsgNISMgrComplete() (compiler-generated)
// 0x827B0F70: cMsgNISMgrICEMode::~cMsgNISMgrICEMode() (compiler-generated)
// 0x827B0F78: cMsgNISPhotoSelect::~cMsgNISPhotoSelect() (compiler-generated)
// 0x827B0F80: cMsgNISSetup::~cMsgNISSetup() (compiler-generated)
// 0x827B0F88: cMsgNISSkip::~cMsgNISSkip() (compiler-generated)
// 0x827B0F90: cMsgNISSubtitle::~cMsgNISSubtitle() (compiler-generated)
// 0x827B0F98: cMsgNISTimeSelect::~cMsgNISTimeSelect() (compiler-generated)
// 0x827B0FA0: cMsgNPCSkaterKnockedDown::~cMsgNPCSkaterKnockedDown() (compiler-generated)
// 0x827B0FA8: cMsgOpenDemoUploadPhotoPopup::~cMsgOpenDemoUploadPhotoPopup() (compiler-generated)
// 0x827B0FB0: cMsgOpenMaxMediaPopup::~cMsgOpenMaxMediaPopup() (compiler-generated)
// 0x827B0FB8: cMsgOpenUnlockCoverageOverlay::~cMsgOpenUnlockCoverageOverlay() (compiler-generated)
// 0x827B0FC0: cMsgOpenUnlockOverlay::~cMsgOpenUnlockOverlay() (compiler-generated)
// 0x827B0FC8: cMsgOutOfBoundaryAmount::~cMsgOutOfBoundaryAmount() (compiler-generated)
// 0x827B0FD0: cMsgPauseSim::~cMsgPauseSim() (compiler-generated)
// 0x827B0FD8: cMsgPhotographerKnockedDown::~cMsgPhotographerKnockedDown() (compiler-generated)
// 0x827B0FE0: cMsgPhotoReplayComplete::~cMsgPhotoReplayComplete() (compiler-generated)
// 0x827B0FE8: cMsgPinPlayer::~cMsgPinPlayer() (compiler-generated)
// 0x827B0FF0: cMsgPlayerDisconnected::~cMsgPlayerDisconnected() (compiler-generated)
// 0x827B0FF8: cMsgPlayerRadiusEnter::~cMsgPlayerRadiusEnter() (compiler-generated)
// 0x827B1000: cMsgPlayerRadiusExit::~cMsgPlayerRadiusExit() (compiler-generated)
// 0x827B1008: cMsgPlayMenuSound::~cMsgPlayMenuSound() (compiler-generated)
// 0x827B1010: cMsgPlayMissionSFX::~cMsgPlayMissionSFX() (compiler-generated)
// 0x827B1018: cMsgPlayMissionSpeech::~cMsgPlayMissionSpeech() (compiler-generated)
// 0x827B1020: cMsgPlayShoptalkSpeech::~cMsgPlayShoptalkSpeech() (compiler-generated)
// 0x827B1028: cMsgPointsAwarded::~cMsgPointsAwarded() (compiler-generated)
// 0x827B1030: cMsgPostChallengeDisplayExit::~cMsgPostChallengeDisplayExit() (compiler-generated)
// 0x827B1038: cMsgPowerslideCompleted::~cMsgPowerslideCompleted() (compiler-generated)
// 0x827B1040: cMsgPresentationTransitionComplete::~cMsgPresentationTransitionComplete() (compiler-generated)
// 0x827B1048: cMsgPresentationTransitionStart::~cMsgPresentationTransitionStart() (compiler-generated)
// 0x827B1050: cMsgPresGameLoad::~cMsgPresGameLoad() (compiler-generated)
// 0x827B1058: cMsgPresGameUnload::~cMsgPresGameUnload() (compiler-generated)
// 0x827B1060: cMsgPresIsInReplay::~cMsgPresIsInReplay() (compiler-generated)
// 0x827B1068: cMsgProgressActionDone::~cMsgProgressActionDone() (compiler-generated)
// 0x827B1070: cMsgProgressDoBoardSponsor::~cMsgProgressDoBoardSponsor() (compiler-generated)
// 0x827B1078: cMsgProxyUpdate::~cMsgProxyUpdate() (compiler-generated)
// 0x827B1080: cMsgRecipeLoaded::~cMsgRecipeLoaded() (compiler-generated)
// 0x827B1088: cMsgReevaluatePrereqActivities::~cMsgReevaluatePrereqActivities() (compiler-generated)
// 0x827B1090: cMsgRemoveCharacter::~cMsgRemoveCharacter() (compiler-generated)
// 0x827B1098: cMsgRemoveDebugBEStateStack::~cMsgRemoveDebugBEStateStack() (compiler-generated)
// 0x827B10A0: cMsgRemoveDebugFEScreenStack::~cMsgRemoveDebugFEScreenStack() (compiler-generated)
// 0x827B10B0: cMsgRenderAndMorphCharacter::~cMsgRenderAndMorphCharacter() (compiler-generated)
// 0x827B10B8: cMsgRenderCharacter::~cMsgRenderCharacter() (compiler-generated)
// 0x827B10C0: cMsgRenderingPhotoStorageComplete::~cMsgRenderingPhotoStorageComplete() (compiler-generated)
// 0x827B10C8: cMsgReplaySetManualTCInput::~cMsgReplaySetManualTCInput() (compiler-generated)
// 0x827B10D0: cMsgReplaySetReplaySelection::~cMsgReplaySetReplaySelection() (compiler-generated)
// 0x827B10D8: cMsgRequestCull::~cMsgRequestCull() (compiler-generated)
// 0x827B10E0: cMsgRestartChallenge::~cMsgRestartChallenge() (compiler-generated)
// 0x827B10E8: cMsgRumble::~cMsgRumble() (compiler-generated)
// 0x827B10F0: cMsgRumbleChannel::~cMsgRumbleChannel() (compiler-generated)
// 0x827B10F8: cMsgRumbleReset::~cMsgRumbleReset() (compiler-generated)
// 0x827B1100: cMsgRumbleState::~cMsgRumbleState() (compiler-generated)
// 0x827B1108: cMsgSceneCharacterAssetLoaded::~cMsgSceneCharacterAssetLoaded() (compiler-generated)
// 0x827B1110: cMsgSecurityCaught::~cMsgSecurityCaught() (compiler-generated)
// 0x827B1118: cMsgSecurityEnterNoSkate::~cMsgSecurityEnterNoSkate() (compiler-generated)
// 0x827B1120: cMsgSecurityExitNoSkate::~cMsgSecurityExitNoSkate() (compiler-generated)
// 0x827B1128: cMsgSecurityGaveUp::~cMsgSecurityGaveUp() (compiler-generated)
// 0x827B1130: cMsgSecurityKnockedDown::~cMsgSecurityKnockedDown() (compiler-generated)
// 0x827B1138: cMsgSecurityReplayComplete::~cMsgSecurityReplayComplete() (compiler-generated)
// 0x827B1140: cMsgSecuritySpotted::~cMsgSecuritySpotted() (compiler-generated)
// 0x827B1148: cMsgSequenceComplete::~cMsgSequenceComplete() (compiler-generated)
// 0x827B1150: cMsgSetManualCamState::~cMsgSetManualCamState() (compiler-generated)
// 0x827B1158: cMsgSetMarker::~cMsgSetMarker() (compiler-generated)
// 0x827B1160: cMsgSetPlayer::~cMsgSetPlayer() (compiler-generated)
// 0x827B1168: cMsgSetRenderMode::~cMsgSetRenderMode() (compiler-generated)
// 0x827B1170: cMsgSetSceneCharacterViewAnim::~cMsgSetSceneCharacterViewAnim() (compiler-generated)
// 0x827B1178: cMsgSetSceneCharacterViewMode::~cMsgSetSceneCharacterViewMode() (compiler-generated)
// 0x827B1180: cMsgSetSessionMarker::~cMsgSetSessionMarker() (compiler-generated)
// 0x827B1188: cMsgSetShotEditorState::~cMsgSetShotEditorState() (compiler-generated)
// 0x827B1190: cMsgSetSimRate::~cMsgSetSimRate() (compiler-generated)
// 0x827B1198: cMsgSetSpawnStance::~cMsgSetSpawnStance() (compiler-generated)
// 0x827B11A0: cMsgSetSubtitle::~cMsgSetSubtitle() (compiler-generated)
// 0x827B11A8: cMsgShopSpeechEnded::~cMsgShopSpeechEnded() (compiler-generated)
// 0x827B11B0: cMsgShowAssetName::~cMsgShowAssetName() (compiler-generated)
// 0x827B11C0: cMsgSkaterAutoPumped::~cMsgSkaterAutoPumped() (compiler-generated)
// 0x827B11C8: cMsgSkaterCreated::~cMsgSkaterCreated() (compiler-generated)
// 0x827B11D0: cMsgSkaterDestroyed::~cMsgSkaterDestroyed() (compiler-generated)
// 0x827B11D8: cMsgSkaterPushed::~cMsgSkaterPushed() (compiler-generated)
// 0x827B11E0: cMsgSkaterTeleportComplete::~cMsgSkaterTeleportComplete() (compiler-generated)
// 0x827B11E8: cMsgSnapshotComplete::~cMsgSnapshotComplete() (compiler-generated)
// 0x827B11F0: cMsgSpawnAi::~cMsgSpawnAi() (compiler-generated)
// 0x827B11F8: cMsgSpawnPlayer::~cMsgSpawnPlayer() (compiler-generated)
// 0x827B1200: cMsgSpeechEnded::~cMsgSpeechEnded() (compiler-generated)
// 0x827B1208: cMsgSpeechStarted::~cMsgSpeechStarted() (compiler-generated)
// 0x827B1210: cMsgStateEnter::~cMsgStateEnter() (compiler-generated)
// 0x827B1218: cMsgStateExit::~cMsgStateExit() (compiler-generated)
// 0x827B1220: cMsgStopSpeechByChannel::~cMsgStopSpeechByChannel() (compiler-generated)
// 0x827B1228: cMsgStreamerStalledPresToFE::~cMsgStreamerStalledPresToFE() (compiler-generated)
// 0x827B1230: cMsgStreamerStalledPresToPres::~cMsgStreamerStalledPresToPres() (compiler-generated)
// 0x827B1238: cMsgSwitchAsset::~cMsgSwitchAsset() (compiler-generated)
// 0x827B1240: cMsgTeleport::~cMsgTeleport() (compiler-generated)
// 0x827B1248: cMsgTerminateChallenge::~cMsgTerminateChallenge() (compiler-generated)
// 0x827B1250: cMsgTimerExpired::~cMsgTimerExpired() (compiler-generated)
// 0x827B1258: cMsgTransitionBeginComplete::~cMsgTransitionBeginComplete() (compiler-generated)
// 0x827B1260: cMsgTransitionEndComplete::~cMsgTransitionEndComplete() (compiler-generated)
// 0x827B1268: cMsgTrickCallout::~cMsgTrickCallout() (compiler-generated)
// 0x827B1270: cMsgTrickCalloutDone::~cMsgTrickCalloutDone() (compiler-generated)
// 0x827B1278: cMsgTrickComplete::~cMsgTrickComplete() (compiler-generated)
// 0x827B1280: cMsgTriggerEnterCollision::~cMsgTriggerEnterCollision() (compiler-generated)
// 0x827B1288: cMsgTriggerExitCollision::~cMsgTriggerExitCollision() (compiler-generated)
// 0x827B1290: cMsgTriggerMissionMusic::~cMsgTriggerMissionMusic() (compiler-generated)
// 0x827B1298: cMsgUnspawnAi::~cMsgUnspawnAi() (compiler-generated)
// 0x827B12A0: cMsgUnspawnPlayer::~cMsgUnspawnPlayer() (compiler-generated)
// 0x827B12A8: cMsgUseCaCAsSkater::~cMsgUseCaCAsSkater() (compiler-generated)
// 0x827B12B0: cMsgUseMarker::~cMsgUseMarker() (compiler-generated)
// 0x827B12B8: cMsgWaypointGroupAdded::~cMsgWaypointGroupAdded() (compiler-generated)
// 0x827B12C0: cMsgWaypointGroupRemoved::~cMsgWaypointGroupRemoved() (compiler-generated)
// 0x827B12C8: cMsgWinChallenge::~cMsgWinChallenge() (compiler-generated)
// 0x827B12D0: cMsgWipeout::~cMsgWipeout() (compiler-generated)
// 0x827B12D8: cMsgWorldPainter_KeyChange::~cMsgWorldPainter_KeyChange() (compiler-generated)
// 0x827DA268: std::_DebugHeapAllocator<char>::_DebugHeapAllocator() (compiler-generated)
// 0x827DA270: std::_DebugHeapAllocator<char>::_DebugHeapAllocator(const std::_DebugHeapAllocator<char> &) (compiler-generated)
// The unit's other compiler output: the deleting destructors of std::exception (0x827A6FF8),
// std::bad_alloc (0x827A7098) and cVarBoolRef (0x827A7338), and the atexit destructor of the
// console variable Sk8::BE::kbEnableAssetAttributeAsserts (0x8431FD30).
