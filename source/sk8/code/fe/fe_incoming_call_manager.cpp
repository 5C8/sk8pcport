// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Incoming calls (smartphone messages): the call table, receiving and completing calls by code, and
/// IncomingCallManager (visible list, playing a call and tracking its speech).

#include "fe_incoming_call_manager.h"

#include "fe.h"
#include "audio/audiosystem.h"
#include "fe/apt/aptintegration.h"
#include "generated/eventsys/messages/cmsgcallspeechended.h"
#include "generated/eventsys/messages/cmsgcallspeechstarted.h"
#include "main/debugmenus/fedebugmenu.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {
namespace FE {

/// Every incoming call: id, caller, summary and text string ids, status, speech id and unlock texts
/// (eIncomingCalls order; entry 15 repeats teamfilm_enjoi, as in the binary).
sIncomingCallTemplates gIncomingCallTemplates[74] = {
    { eIncomingCalls_shingo01, Sk8::Audio::eSk8Character_Shingo, "ID_INCOMING_CALL_SHINGO01_SUMMARY", "ID_INCOMING_CALL_SHINGO01", eIncomingCallStatus_NotReceived, 5000, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SHINGO01_UNLOCK" },
    { eIncomingCalls_shingo02, Sk8::Audio::eSk8Character_Shingo, "ID_INCOMING_CALL_SHINGO02_SUMMARY", "ID_INCOMING_CALL_SHINGO02", eIncomingCallStatus_NotReceived, 5001, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SHINGO02_UNLOCK" },
    { eIncomingCalls_joel01, Sk8::Audio::eSk8Character_Joel, "ID_INCOMING_CALL_JOEL01_SUMMARY", "ID_INCOMING_CALL_JOEL01", eIncomingCallStatus_NotReceived, 5000, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_JOEL01_UNLOCK" },
    { eIncomingCalls_seb01, Sk8::Audio::eSk8Character_Photographer1, "ID_INCOMING_CALL_SEB01_SUMMARY", "ID_INCOMING_CALL_SEB01", eIncomingCallStatus_NotReceived, 5001, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SEB01_UNLOCK" },
    { eIncomingCalls_seb02, Sk8::Audio::eSk8Character_Photographer1, "ID_INCOMING_CALL_SEB02_SUMMARY", "ID_INCOMING_CALL_SEB02", eIncomingCallStatus_NotReceived, 5002, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SEB02_UNLOCK" },
    { eIncomingCalls_joel02, Sk8::Audio::eSk8Character_Joel, "ID_INCOMING_CALL_JOEL02_SUMMARY", "ID_INCOMING_CALL_JOEL02", eIncomingCallStatus_NotReceived, 5002, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_JOEL02_UNLOCK" },
    { eIncomingCalls_seb03, Sk8::Audio::eSk8Character_Photographer1, "ID_INCOMING_CALL_SEB03_SUMMARY", "ID_INCOMING_CALL_SEB03", eIncomingCallStatus_NotReceived, 5003, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SEB03_UNLOCK" },
    { eIncomingCalls_teamfilm_zero, Sk8::Audio::eSk8Character_Cole, "ID_INCOMING_CALL_BSP_TEAMFILM_ZERO_COLE_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_ZERO_COLE", eIncomingCallStatus_NotReceived, 5017, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_ZERO_COLE_UNLOCK" },
    { eIncomingCalls_teamfilm_alien, Sk8::Audio::eSk8Character_Dill, "ID_INCOMING_CALL_BSP_TEAMFILM_ALIEN_DILL_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_ALIEN_DILL", eIncomingCallStatus_NotReceived, 5011, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_ALIEN_DILL_UNLOCK" },
    { eIncomingCalls_teamfilm_girl, Sk8::Audio::eSk8Character_Caroll, "ID_INCOMING_CALL_BSP_TEAMFILM_GIRL_CARROLL_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_GIRL_CARROLL", eIncomingCallStatus_NotReceived, 5012, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_GIRL_CARROLL_UNLOCK" },
    { eIncomingCalls_teamfilm_planb, Sk8::Audio::eSk8Character_Way, "ID_INCOMING_CALL_BSP_TEAMFILM_PLANB_DANNYWAY_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_PLANB_DANNYWAY", eIncomingCallStatus_NotReceived, 5008, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_PLANB_DANNYWAY_UNLOCK" },
    { eIncomingCalls_teamfilm_almost, Sk8::Audio::eSk8Character_Haslam, "ID_INCOMING_CALL_BSP_TEAMFILM_ALMOST_HASLAM_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_ALMOST_HASLAM", eIncomingCallStatus_NotReceived, 5012, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_ALMOST_HASLAM_UNLOCK" },
    { eIncomingCalls_teamfilm_mystery, Sk8::Audio::eSk8Character_Smith, "ID_INCOMING_CALL_BSP_TEAMFILM_MYSTERY_SMITH_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_MYSTERY_SMITH", eIncomingCallStatus_NotReceived, 5013, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_MYSTERY_SMITH_UNLOCK" },
    { eIncomingCalls_teamfilm_baker, Sk8::Audio::eSk8Character_Kennedy, "ID_INCOMING_CALL_BSP_TEAMFILM_BAKER_KENNEDY_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_BAKER_KENNEDY", eIncomingCallStatus_NotReceived, 5018, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_BAKER_KENNEDY_UNLOCK" },
    { eIncomingCalls_teamfilm_enjoi, Sk8::Audio::eSk8Character_Hsu, "ID_INCOMING_CALL_BSP_TEAMFILM_ENJOI_HSU_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_ENJOI_HSU", eIncomingCallStatus_NotReceived, 5009, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_ENJOI_HSU_UNLOCK" },
    { eIncomingCalls_teamfilm_flip, Sk8::Audio::eSk8Character_Boulala, "ID_INCOMING_CALL_BSP_TEAMFILM_FLIP_BOULALA_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_FLIP_BOULALA", eIncomingCallStatus_NotReceived, 5010, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_FLIP_BOULALA_UNLOCK" },
    { eIncomingCalls_teamfilm_real, Sk8::Audio::eSk8Character_Busenitz, "ID_INCOMING_CALL_BSP_TEAMFILM_REAL_BUSENITZ_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM_REAL_BUSENITZ", eIncomingCallStatus_NotReceived, 5009, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM_REAL_BUSENITZ_UNLOCK" },
    { eIncomingCalls_procongrats_zero, Sk8::Audio::eSk8Character_Cole, "ID_INCOMING_CALL_BSP_PROCONGRATS_ZERO_COLE_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_ZERO_COLE", eIncomingCallStatus_NotReceived, 5019, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_ZERO_COLE_UNLOCK" },
    { eIncomingCalls_procongrats_alien, Sk8::Audio::eSk8Character_Dill, "ID_INCOMING_CALL_BSP_PROCONGRATS_ALIEN_DILL_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_ALIEN_DILL", eIncomingCallStatus_NotReceived, 5012, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_ALIEN_DILL_UNLOCK" },
    { eIncomingCalls_procongrats_girl, Sk8::Audio::eSk8Character_Caroll, "ID_INCOMING_CALL_BSP_PROCONGRATS_GIRL_CARROLL_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_GIRL_CARROLL", eIncomingCallStatus_NotReceived, 5013, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_GIRL_CARROLL_UNLOCK" },
    { eIncomingCalls_procongrats_planb, Sk8::Audio::eSk8Character_Way, "ID_INCOMING_CALL_BSP_PROCONGRATS_PLANB_WAY_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_PLANB_WAY", eIncomingCallStatus_NotReceived, 5009, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_PLANB_WAY_UNLOCK" },
    { eIncomingCalls_procongrats_almost, Sk8::Audio::eSk8Character_Haslam, "ID_INCOMING_CALL_BSP_PROCONGRATS_ALMOST_HASLAM_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_ALMOST_HASLAM", eIncomingCallStatus_NotReceived, 5013, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_ALMOST_HASLAM_UNLOCK" },
    { eIncomingCalls_procongrats_mystery, Sk8::Audio::eSk8Character_Smith, "ID_INCOMING_CALL_BSP_PROCONGRATS_MYSTERY_SMITH_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_MYSTERY_SMITH", eIncomingCallStatus_NotReceived, 5014, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_MYSTERY_SMITH_UNLOCK" },
    { eIncomingCalls_procongrats_baker, Sk8::Audio::eSk8Character_Kennedy, "ID_INCOMING_CALL_BSP_PROCONGRATS_BAKER_KENNEDY_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_BAKER_KENNEDY", eIncomingCallStatus_NotReceived, 5019, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_BAKER_KENNEDY_UNLOCK" },
    { eIncomingCalls_procongrats_enjoi, Sk8::Audio::eSk8Character_Hsu, "ID_INCOMING_CALL_BSP_PROCONGRATS_ENJOI_HSU_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_ENJOI_HSU", eIncomingCallStatus_NotReceived, 5011, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_ENJOI_HSU_UNLOCK" },
    { eIncomingCalls_procongrats_flip, Sk8::Audio::eSk8Character_Boulala, "ID_INCOMING_CALL_BSP_PROCONGRATS_FLIP_BOULALA_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_FLIP_BOULALA", eIncomingCallStatus_NotReceived, 5011, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_FLIP_BOULALA_UNLOCK" },
    { eIncomingCalls_procongrats_real, Sk8::Audio::eSk8Character_Busenitz, "ID_INCOMING_CALL_BSP_PROCONGRATS_REAL_BUSENITZ_SUMMARY", "ID_INCOMING_CALL_BSP_PROCONGRATS_REAL_BUSENITZ", eIncomingCallStatus_NotReceived, 5017, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROCONGRATS_REAL_BUSENITZ_UNLOCK" },
    { eIncomingCalls_promodel2_zero, Sk8::Audio::eSk8Character_Cole, "ID_INCOMING_CALL_BSP_PROMODEL2_ZERO_COLE_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_ZERO_COLE", eIncomingCallStatus_NotReceived, 5010, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_ZERO_COLE_UNLOCK" },
    { eIncomingCalls_promodel2_alien, Sk8::Audio::eSk8Character_Dill, "ID_INCOMING_CALL_BSP_PROMODEL2_ALIEN_DILL_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_ALIEN_DILL", eIncomingCallStatus_NotReceived, 5009, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_ALIEN_DILL_UNLOCK" },
    { eIncomingCalls_promodel2_girl, Sk8::Audio::eSk8Character_Caroll, "ID_INCOMING_CALL_BSP_PROMODEL2_GIRL_CARROLL_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_GIRL_CARROLL", eIncomingCallStatus_NotReceived, 5009, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_GIRL_CARROLL_UNLOCK" },
    { eIncomingCalls_promodel2_planb, Sk8::Audio::eSk8Character_Way, "ID_INCOMING_CALL_BSP_PROMODEL2_PLANB_WAY_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_PLANB_WAY", eIncomingCallStatus_NotReceived, 5007, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_PLANB_WAY_UNLOCK" },
    { eIncomingCalls_promodel2_almost, Sk8::Audio::eSk8Character_Haslam, "ID_INCOMING_CALL_BSP_PROMODEL2_ALMOST_HASLAM_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_ALMOST_HASLAM", eIncomingCallStatus_NotReceived, 5010, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_ALMOST_HASLAM_UNLOCK" },
    { eIncomingCalls_promodel2_mystery, Sk8::Audio::eSk8Character_Smith, "ID_INCOMING_CALL_BSP_PROMODEL2_MYSTERY_SMITH_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_MYSTERY_SMITH", eIncomingCallStatus_NotReceived, 5009, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_MYSTERY_SMITH_UNLOCK" },
    { eIncomingCalls_promodel2_baker, Sk8::Audio::eSk8Character_Kennedy, "ID_INCOMING_CALL_BSP_PROMODEL2_BAKER_KENNEDY_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_BAKER_KENNEDY", eIncomingCallStatus_NotReceived, 5020, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_BAKER_KENNEDY_UNLOCK" },
    { eIncomingCalls_promodel2_enjoi, Sk8::Audio::eSk8Character_Hsu, "ID_INCOMING_CALL_BSP_PROMODEL2_ENJOI_HSU_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_ENJOI_HSU", eIncomingCallStatus_NotReceived, 5007, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_ENJOI_HSU_UNLOCK" },
    { eIncomingCalls_promodel2_flip, Sk8::Audio::eSk8Character_Boulala, "ID_INCOMING_CALL_BSP_PROMODEL2_FLIP_BOULALA_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_FLIP_BOULALA", eIncomingCallStatus_NotReceived, 5008, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_FLIP_BOULALA_UNLOCK" },
    { eIncomingCalls_promodel2_real, Sk8::Audio::eSk8Character_Busenitz, "ID_INCOMING_CALL_BSP_PROMODEL2_REAL_BUSENITZ_SUMMARY", "ID_INCOMING_CALL_BSP_PROMODEL2_REAL_BUSENITZ", eIncomingCallStatus_NotReceived, 5007, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_PROMODEL2_REAL_BUSENITZ_UNLOCK" },
    { eIncomingCalls_switchteam_zero, Sk8::Audio::eSk8Character_Cole, "ID_INCOMING_CALL_BSP_SWITCHTEAM_ZERO_COLE_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ZERO_COLE", eIncomingCallStatus_NotReceived, 5023, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ZERO_COLE_UNLOCK" },
    { eIncomingCalls_switchteam_alien, Sk8::Audio::eSk8Character_Dill, "ID_INCOMING_CALL_BSP_SWITCHTEAM_ALIEN_DILL_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ALIEN_DILL", eIncomingCallStatus_NotReceived, 5019, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ALIEN_DILL_UNLOCK" },
    { eIncomingCalls_switchteam_girl, Sk8::Audio::eSk8Character_Caroll, "ID_INCOMING_CALL_BSP_SWITCHTEAM_GIRL_CARROLL_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_GIRL_CARROLL", eIncomingCallStatus_NotReceived, 5020, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_GIRL_CARROLL_UNLOCK" },
    { eIncomingCalls_switchteam_planb, Sk8::Audio::eSk8Character_Way, "ID_INCOMING_CALL_BSP_SWITCHTEAM_PLANB_WAY_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_PLANB_WAY", eIncomingCallStatus_NotReceived, 5006, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_PLANB_WAY_UNLOCK" },
    { eIncomingCalls_switchteam_almost, Sk8::Audio::eSk8Character_Haslam, "ID_INCOMING_CALL_BSP_SWITCHTEAM_ALMOST_HASLAM_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ALMOST_HASLAM", eIncomingCallStatus_NotReceived, 5022, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ALMOST_HASLAM_UNLOCK" },
    { eIncomingCalls_switchteam_mystery, Sk8::Audio::eSk8Character_Smith, "ID_INCOMING_CALL_BSP_SWITCHTEAM_MYSTERY_SMITH_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_MYSTERY_SMITH", eIncomingCallStatus_NotReceived, 5021, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_MYSTERY_SMITH_UNLOCK" },
    { eIncomingCalls_switchteam_baker, Sk8::Audio::eSk8Character_Kennedy, "ID_INCOMING_CALL_BSP_SWITCHTEAM_BAKER_KENNEDY_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_BAKER_KENNEDY", eIncomingCallStatus_NotReceived, 5021, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_BAKER_KENNEDY_UNLOCK" },
    { eIncomingCalls_switchteam_enjoi, Sk8::Audio::eSk8Character_Hsu, "ID_INCOMING_CALL_BSP_SWITCHTEAM_ENJOI_HSU_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ENJOI_HSU", eIncomingCallStatus_NotReceived, 5015, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_ENJOI_HSU_UNLOCK" },
    { eIncomingCalls_switchteam_flip, Sk8::Audio::eSk8Character_Boulala, "ID_INCOMING_CALL_BSP_SWITCHTEAM_FLIP_BOULALA_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_FLIP_BOULALA", eIncomingCallStatus_NotReceived, 5016, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_FLIP_BOULALA_UNLOCK" },
    { eIncomingCalls_switchteam_real, Sk8::Audio::eSk8Character_Busenitz, "ID_INCOMING_CALL_BSP_SWITCHTEAM_REAL_BUSENITZ_SUMMARY", "ID_INCOMING_CALL_BSP_SWITCHTEAM_REAL_BUSENITZ", eIncomingCallStatus_NotReceived, 5018, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_SWITCHTEAM_REAL_BUSENITZ_UNLOCK" },
    { eIncomingCalls_seb04, Sk8::Audio::eSk8Character_Photographer1, "ID_INCOMING_CALL_SEB04_SUMMARY", "ID_INCOMING_CALL_SEB04", eIncomingCallStatus_NotReceived, 5004, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SEB04_UNLOCK" },
    { eIncomingCalls_joel03, Sk8::Audio::eSk8Character_Joel, "ID_INCOMING_CALL_JOEL03_SUMMARY", "ID_INCOMING_CALL_JOEL03", eIncomingCallStatus_NotReceived, 5004, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_JOEL03_UNLOCK" },
    { eIncomingCalls_seb05, Sk8::Audio::eSk8Character_Photographer1, "ID_INCOMING_CALL_SEB05_SUMMARY", "ID_INCOMING_CALL_SEB05", eIncomingCallStatus_NotReceived, 5005, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SEB05_UNLOCK" },
    { eIncomingCalls_joel04, Sk8::Audio::eSk8Character_Joel, "ID_INCOMING_CALL_JOEL04_SUMMARY", "ID_INCOMING_CALL_JOEL04", eIncomingCallStatus_NotReceived, 5003, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_JOEL04_UNLOCK" },
    { eIncomingCalls_gonz01, Sk8::Audio::eSk8Character_Gonzales, "ID_INCOMING_CALL_GONZ_SUMMARY", "ID_INCOMING_CALL_GONZ", eIncomingCallStatus_NotReceived, 5006, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL__UNLOCK" },
    { eIncomingCalls_teamfilm02_zero, Sk8::Audio::eSk8Character_Cole, "ID_INCOMING_CALL_BSP_TEAMFILM02_ZERO_COLE_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_ZERO_COLE", eIncomingCallStatus_NotReceived, 5022, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_ZERO_COLE_UNLOCK" },
    { eIncomingCalls_teamfilm02_alien, Sk8::Audio::eSk8Character_Dill, "ID_INCOMING_CALL_BSP_TEAMFILM02_ALIEN_DILL_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_ALIEN_DILL", eIncomingCallStatus_NotReceived, 5016, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_ALIEN_DILL_UNLOCK" },
    { eIncomingCalls_teamfilm02_girl, Sk8::Audio::eSk8Character_Caroll, "ID_INCOMING_CALL_BSP_TEAMFILM02_GIRL_CARROLL_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_GIRL_CARROLL", eIncomingCallStatus_NotReceived, 5019, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_GIRL_CARROLL_UNLOCK" },
    { eIncomingCalls_teamfilm02_planb, Sk8::Audio::eSk8Character_Way, "ID_INCOMING_CALL_BSP_TEAMFILM02_PLANB_WAY_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_PLANB_WAY", eIncomingCallStatus_NotReceived, 5015, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_PLANB_WAY_UNLOCK" },
    { eIncomingCalls_teamfilm02_almost, Sk8::Audio::eSk8Character_Haslam, "ID_INCOMING_CALL_BSP_TEAMFILM02_ALMOST_HASLAM_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_ALMOST_HASLAM", eIncomingCallStatus_NotReceived, 5018, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_ALMOST_HASLAM_UNLOCK" },
    { eIncomingCalls_teamfilm02_mystery, Sk8::Audio::eSk8Character_Smith, "ID_INCOMING_CALL_BSP_TEAMFILM02_MYSTERY_SMITH_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_MYSTERY_SMITH", eIncomingCallStatus_NotReceived, 5018, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_MYSTERY_SMITH_UNLOCK" },
    { eIncomingCalls_teamfilm02_baker, Sk8::Audio::eSk8Character_Kennedy, "ID_INCOMING_CALL_BSP_TEAMFILM02_BAKER_KENNEDY_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_BAKER_KENNEDY", eIncomingCallStatus_NotReceived, 5022, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_BAKER_KENNEDY_UNLOCK" },
    { eIncomingCalls_teamfilm02_enjoi, Sk8::Audio::eSk8Character_Hsu, "ID_INCOMING_CALL_BSP_TEAMFILM02_ENJOI_HSU_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_ENJOI_HSU", eIncomingCallStatus_NotReceived, 5014, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_ENJOI_HSU_UNLOCK" },
    { eIncomingCalls_teamfilm02_flip, Sk8::Audio::eSk8Character_Boulala, "ID_INCOMING_CALL_BSP_TEAMFILM02_FLIP_BOULALA_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_FLIP_BOULALA", eIncomingCallStatus_NotReceived, 5015, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_FLIP_BOULALA_UNLOCK" },
    { eIncomingCalls_teamfilm02_real, Sk8::Audio::eSk8Character_Busenitz, "ID_INCOMING_CALL_BSP_TEAMFILM02_REAL_BUSENITZ_SUMMARY", "ID_INCOMING_CALL_BSP_TEAMFILM02_REAL_BUSENITZ", eIncomingCallStatus_NotReceived, 5016, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_BSP_TEAMFILM02_REAL_BUSENITZ_UNLOCK" },
    { eIncomingCalls_sal01, Sk8::Audio::eSk8Character_ESPN, "ID_INCOMING_CALL_SAL01_SUMMARY", "ID_INCOMING_CALL_SAL01", eIncomingCallStatus_NotReceived, 5000, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SAL01_UNLOCK" },
    { eIncomingCalls_way01, Sk8::Audio::eSk8Character_Way, "ID_INCOMING_CALL_WAY01_SUMMARY", "ID_INCOMING_CALL_WAY01", eIncomingCallStatus_NotReceived, 5016, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_WAY01_UNLOCK" },
    { eIncomingCalls_mikef01, Sk8::Audio::eSk8Character_MikeHawk, "ID_INCOMING_CALL_MIKEF01_SUMMARY", "ID_INCOMING_CALL_MIKEF01", eIncomingCallStatus_NotReceived, 5024, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_MIKEF01_UNLOCK" },
    { eIncomingCalls_mikef02, Sk8::Audio::eSk8Character_MikeHawk, "ID_INCOMING_CALL_MIKEF02_SUMMARY", "ID_INCOMING_CALL_MIKEF02", eIncomingCallStatus_NotReceived, 5009, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_MIKEF02_UNLOCK" },
    { eIncomingCalls_mikef03, Sk8::Audio::eSk8Character_MikeHawk, "ID_INCOMING_CALL_MIKEF03_SUMMARY", "ID_INCOMING_CALL_MIKEF03", eIncomingCallStatus_NotReceived, 5010, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_MIKEF03_UNLOCK" },
    { eIncomingCalls_mikef04, Sk8::Audio::eSk8Character_MikeHawk, "ID_INCOMING_CALL_MIKEF04_SUMMARY", "ID_INCOMING_CALL_MIKEF04", eIncomingCallStatus_NotReceived, 5011, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_MIKEF04_UNLOCK" },
    { eIncomingCalls_mikef05, Sk8::Audio::eSk8Character_MikeHawk, "ID_INCOMING_CALL_MIKEF05_SUMMARY", "ID_INCOMING_CALL_MIKEF05", eIncomingCallStatus_NotReceived, 5012, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_MIKEF05_UNLOCK" },
    { eIncomingCalls_mikef06, Sk8::Audio::eSk8Character_MikeHawk, "ID_INCOMING_CALL_MIKEF06_SUMMARY", "ID_INCOMING_CALL_MIKEF06", eIncomingCallStatus_NotReceived, 5013, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_MIKEF06_UNLOCK" },
    { eIncomingCalls_mikef07, Sk8::Audio::eSk8Character_MikeHawk, "ID_INCOMING_CALL_MIKEF07_SUMMARY", "ID_INCOMING_CALL_MIKEF07", eIncomingCallStatus_NotReceived, 5026, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_MIKEF07_UNLOCK" },
    { eIncomingCalls_slappy01, Sk8::Audio::eSk8Character_Slappy, "ID_INCOMING_CALL_SLAPPY01_SUMMARY", "ID_INCOMING_CALL_SLAPPY01", eIncomingCallStatus_NotReceived, 5003, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SLAPPY01_UNLOCK" },
    { eIncomingCalls_adidascode_gonz, Sk8::Audio::eSk8Character_Gonzales, "ID_INCOMING_CALL_ADIDASCODE_GONZ_TITLE", "ID_INCOMING_CALL_ADIDASCODE_GONZ_TEXT", eIncomingCallStatus_NotReceived, 0, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SLAPPY01_UNLOCK" },
    { eIncomingCalls_adidascode_pro, Sk8::Audio::eSk8Character_Busenitz, "ID_INCOMING_CALL_ADIDASCODE_PRO_TITLE", "ID_INCOMING_CALL_ADIDASCODE_PRO_TEXT", eIncomingCallStatus_NotReceived, 0, "ID_UNLOCK_NEW_AT_REGS", "ID_INCOMING_CALL_SLAPPY01_UNLOCK" }
};

/// The audio system singleton.
typedef SingletonHolder<Sk8::Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Sk8::Audio::AudioSystem> > TheAudioSystem;
/// The Apt integration singleton.
typedef SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> > TheAptIntegration;
/// The front-end manager singleton.
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

/// PlayMissionSpeech's third argument for the incoming calls.
enum { kIncomingCallSpeechParam = -2 };

// 0x8380A2F8
/**
  \brief The call whose code (gIncomingCallCodes) is callCode, or eIncomingCalls_Unknown.
*/
#line 48
eIncomingCalls GetCallIdFromCode(const char *callCode)
{
    for (int i = eIncomingCalls_shingo01; i < eIncomingCalls_Count; ++i)
    {
        if (rw::core::stdc::StringCompare(callCode, gIncomingCallCodes[i]) == 0)
        {
            return (eIncomingCalls)i;
        }
    }

    return eIncomingCalls_Unknown;
}

// 0x8380A370
/**
  \brief Marks a call received (shown in bold) and opens the smartphone on the incoming calls.
*/
#line 60
void ReceiveIncomingCall(const char *callCode)
{
    eIncomingCalls callId = GetCallIdFromCode(callCode);
    XCORE_ASSERT_MSG(callId < eIncomingCalls_Count, "call <%s> id <%d> is out of range\n", callCode, callId);
    gIncomingCallTemplates[callId].mStatus = eIncomingCallStatus_ReceivedBold;






    Sk8::Flow::Manager *manager = &Sk8::SK8App->GetFlowMan();
    Sk8::Flow::StateMessage_OpenSmartPhone *phone =
        new (kMemCategory_System, "FlowMessage", EA::Allocator::MEM_PERM) Sk8::Flow::StateMessage_OpenSmartPhone();
    phone->mSmartPhoneState = Sk8::BackEndState_Sidekick::eSidekick_IncomingCall;
    phone->mFromProgression = true;

    manager->SendMessage(phone);
}

// 0x8380A498
/**
  \brief Marks a call received (shown in bold) without opening the smartphone.
*/
#line 80
void MarkReceiveIncomingCall(const char *callCode)
{
    eIncomingCalls callId = GetCallIdFromCode(callCode);
    XCORE_ASSERT_MSG(callId < eIncomingCalls_Count, "call <%s> id <%d> is out of range\n", callCode, callId);
    gIncomingCallTemplates[callId].mStatus = eIncomingCallStatus_ReceivedBold;
}

// 0x8380A520
/**
  \brief Marks a call listened to (no longer bold).
*/
#line 87
void MarkIncomingCallComplete(const char *callCode)
{
    eIncomingCalls callId = GetCallIdFromCode(callCode);
    XCORE_ASSERT(callId < eIncomingCalls_Count);
    gIncomingCallTemplates[callId].mStatus = eIncomingCallStatus_Received;
}

// 0x8380A590
/**
  \brief Starts with no call played and builds the visible list.
*/
IncomingCallManager::IncomingCallManager()
{
    mShowHUDOverlay = false;
    mOnlineGameInvite = false;
    mLastPlayedCall = eIncomingCalls_Unknown;
    mIsPlaying = false;
    GenerateVisibleList();
}

// 0x8380A610
/**
  \brief Listens for the call speech started and ended messages on the front-end broadcaster.
*/
void IncomingCallManager::Init()
{
    mSpeechStartedMessageHandler = TheFrontEndManager::Instance().GetBroadcaster().AddHandler(this, &IncomingCallManager::ReceiveSpeechStartedMessage, 0);
    mSpeechEndedMessageHandler = TheFrontEndManager::Instance().GetBroadcaster().AddHandler(this, &IncomingCallManager::ReceiveSpeechEndedMessage, 0);
}

// 0x8380A6A8
/**
  \brief When the speech of a call starts: marks it playing and tells ActionScript.
*/
void IncomingCallManager::ReceiveSpeechStartedMessage(const cMsgCallSpeechStarted &msg)
{
    for (int i = 0; i < eIncomingCalls_Count; ++i)
    {
        if (gIncomingCallTemplates[i].mCaller == msg.GetCharacter() && gIncomingCallTemplates[i].mAudioId == msg.Getid())
        {
            mIsPlaying = true;
            AptIntegration *aptInt = &TheAptIntegration::Get();
            aptInt->CallFunction(eASCall_IncomingCallStarted, true, NULL, NULL, 0);
            return;
        }
    }
}

// 0x8380A788
/**
  \brief When the speech of a call ends: marks it no longer playing and tells ActionScript.
*/
void IncomingCallManager::ReceiveSpeechEndedMessage(const cMsgCallSpeechEnded &msg)
{
    for (int i = 0; i < eIncomingCalls_Count; ++i)
    {
        if (gIncomingCallTemplates[i].mCaller == msg.GetCharacter() && gIncomingCallTemplates[i].mAudioId == msg.Getid())
        {
            mIsPlaying = false;
            AptIntegration *aptInt = &TheAptIntegration::Get();
            aptInt->CallFunction(eASCall_IncomingCallEnded, true, NULL, NULL, 0);
            return;
        }
    }
}

// 0x8380A868
/**
  \brief Destructor.
*/
IncomingCallManager::~IncomingCallManager()
{
}

// 0x8380A8A8
/**
  \brief Rebuilds the visible list: the unheard (bold) calls first, then the heard ones, each in table order.
*/
void IncomingCallManager::GenerateVisibleList()
{
    mVisibleList.clear();

    for (int i = 0; i < eIncomingCalls_Count; ++i)
    {
        if (gIncomingCallTemplates[i].mStatus == eIncomingCallStatus_ReceivedBold)
            mVisibleList.push_back(gIncomingCallTemplates[i].mType);
    }

    for (int i = 0; i < eIncomingCalls_Count; ++i)
    {
        if (gIncomingCallTemplates[i].mStatus == eIncomingCallStatus_Received)
            mVisibleList.push_back(gIncomingCallTemplates[i].mType);
    }
}

// 0x8380A998
/**
  \brief Plays the speech of a call and remembers it as the last played.
*/
void IncomingCallManager::PlayCall(eIncomingCalls call)
{
    Sk8::Audio::eSk8Characters character = gIncomingCallTemplates[call].mCaller;
    int id = gIncomingCallTemplates[call].mAudioId;
    TheAudioSystem::Get().PlayMissionSpeech(character, id, kIncomingCallSpeechParam);
    mLastPlayedCall = call;
}

// 0x8380AA30
/**
  \brief Index of the last played call in the visible list (-1 if it is not there).
*/
int IncomingCallManager::GetLastPlayedCallIndex()
{
    int callIndex = -1;

    for (int i = 0; i < (int)mVisibleList.size(); ++i)
    {
        if (mVisibleList[i] == mLastPlayedCall)
        {
            callIndex = i;
            break;
        }
    }

    return callIndex;
}

} // namespace FE
} // namespace Sk8
