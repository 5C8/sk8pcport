// graph/graph_names.cpp - the definitions of the sk83 name globals the OffBoard graph classes and the input listener
// use (SK3_EXTERN in state/skaterintentnames_offboard.h, state/motiongraph_e2.h, state/motiongraph_lanee_anim.h; sk83
// builds them in static initializers, addresses in those headers). The mod owns its own copies: Skate 1's
// skaterintentnames / skaterattributenames are not touched (MOD_DESIGN 1.8 "Intent names").

#include "glue/port_prelude.h"
#include "state/motiongraph_e2.h"
#include "state/motiongraph_lanee_anim.h"
#include "state/skaterintentnames_offboard.h"

namespace Sk8 {
namespace OB {

namespace Skater {

// state/skaterintentnames_offboard.h (action graph intents; the input listener inserts them, H17)
const Util::FastString<36> DismountIntent("Dismount");
const Util::FastString<36> NewDismountIntent("NewDismount");
const Util::FastString<36> ToggleOffBoardStateIntent("ToggleOffBoardState");
const Util::FastString<36> NewToggleOffBoardStateIntent("NewToggleOffBoardState");
const Util::FastString<36> OB_SprintIntent("OB_Sprint");
const Util::FastString<36> OB_SteerIntent("OB_Steer");
const Util::FastString<36> OB_MagIntent("OB_Mag");
const Util::FastString<36> OB_MagHeldIntent("OB_MagHeld");
// RETAIL (Phase C): the retail Fill's world-stick intents (retail FastStrings 0x830BFD20 / 0x830BE558 / 0x830BEBBC)
const Util::FastString<36> OB_BipedWorldXIntent("OB_BipedWorldX");
const Util::FastString<36> OB_BipedWorldZIntent("OB_BipedWorldZ");
const Util::FastString<36> OB_BipedStickMagIntent("OB_BipedStickMag");
const Util::FastString<36> OB_JumpIntent("OB_Jump");
const Util::FastString<36> OB_LookAtXIntent("OB_LookAtX");
const Util::FastString<36> OB_LookAtYIntent("OB_LookAtY");
const Util::FastString<36> OB_DropBoardIntent("OB_DropBoard");
const Util::FastString<36> OB_ThrowBoardIntent("OB_ThrowBoard");
const Util::FastString<36> OB_RetrieveBoardIntent("OB_RetrieveBoard");
const Util::FastString<36> OB_DoAirBodyTweakIntent("OB_DoAirBodyTweak");
const Util::FastString<36> OB_AirBodyTweakXIntent("OB_AirBodyTweakX");
const Util::FastString<36> OB_AirBodyTweakYIntent("OB_AirBodyTweakY");
const Util::FastString<36> OB_ObjectMvZIntent("OB_ObjectMvZ");
const Util::FastString<36> OB_ObjectMvXIntent("OB_ObjectMvX");
const Util::FastString<36> OB_ObjectMvRotIntent("OB_ObjectMvRot");
const Util::FastString<36> GrabWorldIntent("GrabWorld");

// state/motiongraph_e2.h (MonitorUnderflip)
const Util::FastString<36> U_L_F_KickflipIntent("U_L_F_Kickflip");
const Util::FastString<36> U_L_F_HeelflipIntent("U_L_F_Heelflip");
const Util::FastString<36> U_L_B_KickflipIntent("U_L_B_Kickflip");
const Util::FastString<36> U_L_B_HeelflipIntent("U_L_B_Heelflip");
const Util::FastString<36> U_NollieIntent("U_Nollie");
const Util::FastString<36> U_FingerflipIntent("U_Fingerflip");
const Util::FastString<36> U_KickflipIntent("U_Kickflip");
const Util::FastString<36> U_HeelflipIntent("U_Heelflip");
const Util::FastString<36> U_N_KickflipIntent("U_N_Kickflip");
const Util::FastString<36> U_N_HeelflipIntent("U_N_Heelflip");
const Util::FastString<36> DarkCatchIntent("DarkCatch");

} // namespace Skater

namespace Behaviours {

// state/motiongraph_lanee_anim.h (anim channels and tree attributes of the OffBoard behaviours)
Util::FastString<36> kRetrieveBoardChannel("RetrieveBoard");
Util::FastString<36> kAirBodyTweakChannel("AirBodyTweak");
Util::FastString<36> kShoveChannel("Shove");
Util::FastString<36> kSkitchAnticChannel("SkitchAntic");
Util::FastString<30> kAttr_BipedStartAngle("BipedStartAngle");
Util::FastString<30> kAttr_BipedSpeed("BipedSpeed");
Util::FastString<30> kAttr_GstrDistToCog("GstrDistToCog");
Util::FastString<30> kAttr_ShoveDirection("ShoveDirection");

} // namespace Behaviours

} // namespace OB
} // namespace Sk8
