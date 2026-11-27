// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::Sk8SpeechSystem: the game's speech: main cast, living world (pedestrians), camera man,
/// announcer and NIS/mission speech through SPCH, with tuning, interrupts, subtitles and the console samplers.
#include "sk8speechsystem.h"

#include "audiocore.h"
#include "audiosystem.h"
#include "emittersystem.h"
#include "sk8_spch_debug.hpp"
#include "audio/StateManager/statemgr_pedestrian.hpp"
#include "audio/StateManager/statemgr_player.hpp"
#include "challenge/sk8challengesystem.h"
#include "fe/fe.h"
#include "fe/localize/languagemanager.h"
#include "generated/attribsys/classes/aud_an_speechevent.h"
#include "generated/attribsys/classes/aud_cm_speechevent.h"
#include "generated/attribsys/classes/aud_lw_speechevent.h"
#include "generated/attribsys/classes/aud_mc_speechevent.h"
#include "generated/eventsys/messages/cmsgcallspeechended.h"
#include "generated/eventsys/messages/cmsgcallspeechstarted.h"
#include "generated/eventsys/messages/cmsgsetsubtitle.h"
#include "generated/eventsys/messages/cmsgshopspeechended.h"
#include "generated/eventsys/messages/cmsgspeechended.h"
#include "generated/eventsys/messages/cmsgspeechstarted.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/system.h"
#include "rw/audio/core/voice.h"
#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/submix.h"
#include "rw/core/bigfile/handler.h"
#include "spch/spch.h"
#include "util/globalattributecollection.h"
#include "xcore/impl/bigfile.h"

#include <stdlib.h>
#include <string.h>
#include <xmp.h>

/// Collection key of the "default" speech tuning collections.
#define SPEECH_TUNING_DEFAULT_KEY 0xD7EDBD362D7D2152ull
/// Mission speech ids from this one on are NIS samples (nis.big); lower ones map to speech events.
#define MISSION_SPEECH_FIRST_NIS_ID 5000
/// The NIS mission speech that cuts off all other speech before it plays.
#define MISSION_SPEECH_STOP_ALL_ID 5203
/// SED id of the post in the resident NIS sample names.
#define NIS_POST_SED_ID 99
/// The post sample played with the post's voice muted.
#define NIS_POST_MUTED_ID 1
/// Frames the background music stays held after a post sample with music.
#define NIS_MUSIC_RESTORE_FRAMES 20
/// The announcer's arena voice: longest echo (seconds), its pan angle (behind the listener) and its
/// processing stage (after the speech voices).
#define ANNOUNCER_MAX_DELAY 0.101f
#define ANNOUNCER_PAN_ANGLE 180.0f
#define ANNOUNCER_PROCESSING_STAGE 100

/// The plug-ins of the announcer's arena voice, in chain order.
enum
{
    kAnnouncerSubMix = 0,
    kAnnouncerGain = 1,
    kAnnouncerDelay = 2,
    kAnnouncerPanner = 3,
    kAnnouncerSend = 4,
    kAnnouncerNumPlugIns = 5
};

/// SPCH project ids of the speech projects (SPCH_MakeEventSpec).
enum
{
    kSPCHProject_MainCast = 0,
    kSPCHProject_LivingWorld = 1,
    kSPCHProject_CameraMan = 2,
    kSPCHProject_Announcer = 3
};

/// The SPCH events the console samplers list, in the order of their enumerations (announcer, camera
/// man, main cast, living world).
static const int gANSpeechEventArray[38] = {
    24578,
    24579,
    24580,
    24581,
    24583,
    24584,
    24588,
    24589,
    24590,
    24591,
    24594,
    24595,
    24597,
    24599,
    24602,
    24604,
    24609,
    24610,
    24611,
    24612,
    24613,
    24614,
    24615,
    24616,
    24617,
    24618,
    24619,
    24620,
    24621,
    24622,
    24623,
    24624,
    24625,
    24626,
    24629,
    24630,
    24631,
    24632
};
static const int gCMSpeechEventArray[180] = {
    16391,
    16392,
    16393,
    16398,
    16399,
    16406,
    16407,
    16408,
    16409,
    16411,
    16412,
    16413,
    16414,
    16416,
    16417,
    16418,
    16419,
    16423,
    16424,
    16425,
    16426,
    16427,
    16428,
    16430,
    16431,
    16432,
    16433,
    16435,
    16440,
    16441,
    16468,
    16480,
    16482,
    16483,
    16484,
    16506,
    16508,
    16509,
    16510,
    16511,
    16512,
    16513,
    16514,
    16516,
    16517,
    16534,
    16535,
    16538,
    16542,
    16543,
    16545,
    16550,
    16553,
    16554,
    16558,
    16576,
    16580,
    16584,
    16586,
    16590,
    16591,
    16594,
    16596,
    16598,
    16602,
    16603,
    16604,
    16605,
    16606,
    16635,
    16648,
    16652,
    16653,
    16656,
    16657,
    16658,
    16659,
    16660,
    16661,
    16663,
    16664,
    16666,
    16667,
    16668,
    16669,
    16671,
    16672,
    16673,
    16674,
    16678,
    16679,
    16680,
    16681,
    16682,
    16683,
    16684,
    16685,
    16686,
    16687,
    16688,
    16689,
    16690,
    16691,
    16692,
    16693,
    16695,
    16696,
    16697,
    16698,
    16699,
    16700,
    16701,
    16702,
    16703,
    16704,
    16705,
    16706,
    16707,
    16709,
    16710,
    16711,
    16712,
    16713,
    16714,
    16715,
    16716,
    16717,
    16718,
    16719,
    16720,
    16726,
    16727,
    16728,
    16729,
    16730,
    16731,
    16732,
    16733,
    16735,
    16736,
    16737,
    16738,
    16740,
    16741,
    16742,
    16743,
    16744,
    16748,
    16799,
    16802,
    16803,
    16804,
    16807,
    16809,
    16810,
    16811,
    16812,
    16813,
    16814,
    16815,
    16816,
    16819,
    16820,
    16821,
    16822,
    16823,
    16824,
    16825,
    16826,
    16827,
    16829,
    16830,
    16831,
    16832,
    16833,
    16834,
    16836,
    16837,
    16839,
    16840
};
static const int gMCSpeechEventArray[49] = {
    6,
    12,
    13,
    103,
    112,
    113,
    114,
    117,
    118,
    119,
    120,
    121,
    122,
    124,
    125,
    126,
    127,
    128,
    130,
    131,
    132,
    133,
    134,
    161,
    162,
    163,
    164,
    165,
    166,
    167,
    169,
    188,
    189,
    190,
    200,
    201,
    202,
    203,
    204,
    205,
    206,
    211,
    218,
    219,
    220,
    256,
    258,
    262,
    264
};
static const int gSpeechEventArray[44] = {
    8192,
    8193,
    8194,
    8195,
    8197,
    8198,
    8199,
    8200,
    8201,
    8202,
    8203,
    8204,
    8205,
    8206,
    8207,
    8208,
    8209,
    8210,
    8211,
    8212,
    8213,
    8214,
    8215,
    8216,
    8217,
    8218,
    8229,
    8231,
    8232,
    8233,
    8234,
    8235,
    8243,
    8244,
    8251,
    8258,
    8259,
    8260,
    8261,
    8268,
    8269,
    8270,
    8273,
    8276
};
/// Mission speech ids of the camera man, photographers, announcer and main cast and the SPCH events
/// they play.
static const Sk8::Audio::tCameraManMapping cameraManMapping[180] = {
    { 204, kSPCH2_EventID_C0204_PostRaceWin },
    { 205, kSPCH2_EventID_C0205_PostRaceLose },
    { 208, kSPCH2_EventID_C0208_DeathRace_MissGates },
    { 314, kSPCH2_EventID_C0314_SKATE_PostWin },
    { 315, kSPCH2_EventID_C0315_SKATE_PostLose },
    { 600, kSPCH2_EventID_C0600_GenChase_GettingAway },
    { 601, kSPCH2_EventID_C0601_GenChase_GettingClose },
    { 602, kSPCH2_EventID_C0602_GenChase_CatchAttempt },
    { 603, kSPCH2_EventID_C0603_GenChase_CatchFail },
    { 605, kSPCH2_EventID_C0605_Chase_Initiate },
    { 606, kSPCH2_EventID_C0606_Chase_Join },
    { 607, kSPCH2_EventID_C0607_Chase_TooLong },
    { 609, kSPCH2_EventID_C0609_Chase_CatchPlayer },
    { 701, kSPCH2_EventID_C0701_Start },
    { 702, kSPCH2_EventID_C0702_LineIndicatorLow },
    { 704, kSPCH2_EventID_C0704_LineIndicatorMaintain },
    { 705, kSPCH2_EventID_C0705_TimeLimitWarning },
    { 710, kSPCH2_EventID_C0710_SuccessToss },
    { 711, kSPCH2_EventID_C0711_SuccessKeep },
    { 803, kSPCH2_EventID_C0803_GenVehCollideWithPlayer },
    { 810, kSPCH2_EventID_C0810_NPCKnockdown_Skater },
    { 811, kSPCH2_EventID_C0811_NPCKnockdown_Guard },
    { 812, kSPCH2_EventID_C0812_NPCKnockdown_Jock },
    { 814, kSPCH2_EventID_C0814_NPCKnockdown_Granny },
    { 816, kSPCH2_EventID_C0816_Slam },
    { 817, kSPCH2_EventID_C0817_HeadImpact },
    { 820, kSPCH2_EventID_C0820_GroinImpact },
    { 841, kSPCH2_EventID_C0841_NewClothes },
    { 907, kSPCH2_EventID_C0907_EfficientPushing },
    { 911, kSPCH2_EventID_C0911_PlayerIsPoor },
    { 1502, kSPCH2_EventID_C1502_Pro_Greet },
    { 815, kSPCH2_EventID_C0815_NPCKnockdown_General },
    { 835, kSPCH2_EventID_C0835_ProlongedGameAbsence },
    { 838, kSPCH2_EventID_C0838_NewBoardNotSponsor },
    { 906, kSPCH2_EventID_C0906_InefficientPushing },
    { 1404, kSPCH2_EventID_C1404_LeaderLost },
    { 1905, kSPCH2_EventID_C1905_Basic_Success },
    { 1203, kSPCH2_EventID_C1203_SpotFound },
    { 1202, kSPCH2_EventID_C1202_SpotOwned },
    { 1006, kSPCH2_EventID_C1006_OutOfBounds },
    { 1003, kSPCH2_EventID_C1003_Loss },
    { 1002, kSPCH2_EventID_C1002_BigWin },
    { 1001, kSPCH2_EventID_C1001_Win },
    { 760, kSPCH2_EventID_C0760_AllObjectivesComplete },
    { 759, kSPCH2_EventID_C0759_OneObjectiveLeft },
    { 715, kSPCH2_EventID_C0715_NoSkateZoneNotInside },
    { 714, kSPCH2_EventID_C0714_NoSkateZoneInside },
    { 413, kSPCH2_EventID_C0413_PostLoseJam },
    { 706, kSPCH2_EventID_C0706_Success },
    { 707, kSPCH2_EventID_C0707_FailLineIndicator },
    { 1902, kSPCH2_EventID_C1902_Distracted },
    { 1907, kSPCH2_EventID_C1907_Basics_HiOllie },
    { 1910, kSPCH2_EventID_C1910_Basics_6to2Opposite },
    { 1911, kSPCH2_EventID_C1911_Basics_6to2Bail },
    { 1915, kSPCH2_EventID_C1915_Basics_ShuvitOpposite },
    { 1934, kSPCH2_EventID_C1934_AirGrabs_WeakAir },
    { 1938, kSPCH2_EventID_C1938_AirGrabs_AirGrabQuick },
    { 1942, kSPCH2_EventID_C1942_AirGrabs_NotEnoughSpin },
    { 1944, kSPCH2_EventID_C1944_AirGrabs_SpinGrabBail },
    { 1948, kSPCH2_EventID_C1948_AirGrabs_AirTweakQuick },
    { 1949, kSPCH2_EventID_C1949_AirGrabs_AirTweakBail },
    { 1952, kSPCH2_EventID_C1952_Grinds_Ledge },
    { 1954, kSPCH2_EventID_C1954_Grinds_ShortGrind },
    { 1956, kSPCH2_EventID_C1956_Grinds_BailAfterGrind },
    { 309, kSPCH2_EventID_C0309_RepeatTrick },
    { 404, kSPCH2_EventID_C0404_PostWinBestTrick },
    { 405, kSPCH2_EventID_C0405_PostLoseBestTrick },
    { 412, kSPCH2_EventID_C0412_PostWinJam },
    { 708, kSPCH2_EventID_C0708_FailTimeLimit },
    { 761, kSPCH2_EventID_C0761_LeaveNoSk8 },
    { 842, kSPCH2_EventID_C0842_ChangeClothes },
    { 943, kSPCH2_EventID_C0943_GeneralAttaboys },
    { 944, kSPCH2_EventID_C0944_ReplayWorthy },
    { 1702, kSPCH2_EventID_C1702_JDill_NoFlipIn },
    { 1703, kSPCH2_EventID_C1703_JDill_ManualLost },
    { 1704, kSPCH2_EventID_C1704_JDill_NoFlipOut },
    { 1706, kSPCH2_EventID_C1706_PRod_GateMiss },
    { 1708, kSPCH2_EventID_C1708_PRod_StayClose },
    { 1710, kSPCH2_EventID_C1710_PRod_NoOllieWarning },
    { 1714, kSPCH2_EventID_C1714_DWay_PushFail },
    { 1715, kSPCH2_EventID_C1715_DWay_StoppedFail },
    { 1719, kSPCH2_EventID_C1719_CHas_NoFlipIn },
    { 1720, kSPCH2_EventID_C1720_CHas_InGrindComments },
    { 1721, kSPCH2_EventID_C1721_CHas_NoFlipOut },
    { 1722, kSPCH2_EventID_C1722_CHas_GrindLoss },
    { 1725, kSPCH2_EventID_C1725_MCar_Line_Warning },
    { 1727, kSPCH2_EventID_C1727_MCar_TimeWarning },
    { 1931, kSPCH2_EventID_C1931_AdvFlips_6to10Opposite },
    { 830, kSPCH2_EventID_C0830_SlamFrequencyHigh },
    { 929, kSPCH2_EventID_C0929_PerBest_VLongManual },
    { 930, kSPCH2_EventID_C0930_PerBest_MaxSpeedDuring },
    { 931, kSPCH2_EventID_C0931_PerBest_MaxSpeedAfter },
    { 932, kSPCH2_EventID_C0932_PerBest_AirTimeLandOnBoar },
    { 933, kSPCH2_EventID_C0933_PerBest_VLongGrind },
    { 934, kSPCH2_EventID_C0934_PerBest_VLongLine },
    { 928, kSPCH2_EventID_C0928_PerBest_HugeDrop },
    { 927, kSPCH2_EventID_C0927_PerBest_HugeGap },
    { 1707, kSPCH2_EventID_C1707_PRod_MissedGatesFail },
    { 1716, kSPCH2_EventID_C1716_Dway_TrickCallout },
    { 1713, kSPCH2_EventID_C1713_DWay_NoPushPrompt },
    { 302, kSPCH2_EventID_C0302_SKATE_Reveal },
    { 201, kSPCH2_EventID_C0201_FirstRace },
    { 210, kSPCH2_EventID_C210_45_WrongWay },
    { 836, kSPCH2_EventID_C0836_Gen_Idle },
    { 914, kSPCH2_EventID_C0914_ShopEntry },
    { 938, kSPCH2_EventID_C938_45_BestGen },
    { 1301, kSPCH2_EventID_C1301_Photo_Success },
    { 1302, kSPCH2_EventID_C1302_photo_fail },
    { 1501, kSPCH2_EventID_C1501_Pro_Encounter },
    { 1705, kSPCH2_EventID_C1705_JDill_Success },
    { 1709, kSPCH2_EventID_C1709_Prod_Cya },
    { 1711, kSPCH2_EventID_C1711_Prod_Success },
    { 1717, kSPCH2_EventID_C1717_Dway_Success },
    { 1723, kSPCH2_EventID_C1723_Chas_Success },
    { 1726, kSPCH2_EventID_C1726_MCar_Time_Expire },
    { 1728, kSPCH2_EventID_C1728_MCar_Succ },
    { 1729, kSPCH2_EventID_C1729_MCar_Start },
    { 1901, kSPCH2_EventID_C1901_Idle },
    { 1904, kSPCH2_EventID_C1904_Basics_Start },
    { 1906, kSPCH2_EventID_C1906_Basic_Ollie },
    { 1401, kSPCH2_EventID_C1401_Leader_Far },
    { 1908, kSPCH2_EventID_C1908_OllieKudo },
    { 1909, kSPCH2_EventID_C1909_Basic_Flip },
    { 1912, kSPCH2_EventID_C1912_Kick_Succ },
    { 1913, kSPCH2_EventID_C1913_Flip_Succ },
    { 1914, kSPCH2_EventID_C1914_Basic_Shuv },
    { 1917, kSPCH2_EventID_C1917_ShuvSuccess },
    { 1918, kSPCH2_EventID_C1918_Basic_Success },
    { 1919, kSPCH2_EventID_C1919_Timimg_Start },
    { 1921, kSPCH2_EventID_C1921_Timing_Success },
    { 1930, kSPCH2_EventID_C1930_AdvStart },
    { 1933, kSPCH2_EventID_C1933_GetAir },
    { 1935, kSPCH2_EventID_C1935_Air_Success },
    { 1936, kSPCH2_EventID_C1936_Air_Grab },
    { 1937, kSPCH2_EventID_C1937_Air_GroundGrab },
    { 1939, kSPCH2_EventID_C1939_Air_Slam },
    { 1940, kSPCH2_EventID_C1940_Air_Succ },
    { 1941, kSPCH2_EventID_C1941_Air_Spin },
    { 1946, kSPCH2_EventID_C1946_Air_Tweak },
    { 1947, kSPCH2_EventID_C1947_AirGrab },
    { 1950, kSPCH2_EventID_C1950_AirGrab_Success },
    { 1951, kSPCH2_EventID_C1951_Grind_Start },
    { 1958, kSPCH2_EventID_C1958_BothRails },
    { 1959, kSPCH2_EventID_C1959_Tut_Cmplt },
    { 2300, kSPCH2_EventID_C2300_PersonalBest },
    { 2301, kSPCH2_EventID_C2301_NewSpot },
    { 2302, kSPCH2_EventID_C2302_NewTrick },
    { 2307, kSPCH2_EventID_C2307_Sequence },
    { 2920, kSPCH2_EventID_C2920_Pool_5 },
    { 2905, kSPCH2_EventID_C2905_FilmRemind },
    { 2907, kSPCH2_EventID_C2907_Best_Trick_Remind },
    { 2908, kSPCH2_EventID_C2908_Regs_Go },
    { 2912, kSPCH2_EventID_C2912_PoolMike },
    { 2914, kSPCH2_EventID_C2914_Pros_in_World },
    { 2915, kSPCH2_EventID_C2915_SponRemind },
    { 2916, kSPCH2_EventID_C2916_Pool_2 },
    { 2917, kSPCH2_EventID_C2917_PoolGall },
    { 2918, kSPCH2_EventID_C2918_Pool_4 },
    { 2919, kSPCH2_EventID_C2919_1st_Team_Vid },
    { 2921, kSPCH2_EventID_C2921_Pool_5_alt },
    { 2922, kSPCH2_EventID_C2922_2nd_Spon_Switch },
    { 2925, kSPCH2_EventID_C2925_Pool_Gonz },
    { 2926, kSPCH2_EventID_C2926_Gonz_remind },
    { 2927, kSPCH2_EventID_C2927_Pool_7 },
    { 2928, kSPCH2_EventID_C2928_Leave_Photo_Chall },
    { 2929, kSPCH2_EventID_C2929_AntiHeroFilm },
    { 2930, kSPCH2_EventID_C2930_Race_Remind },
    { 2931, kSPCH2_EventID_C2931_Mike_Thrasher },
    { 2932, kSPCH2_EventID_C2932_Shoe_Sponsor },
    { 2934, kSPCH2_EventID_C2934_Poll_Chalm },
    { 2936, kSPCH2_EventID_C2936_Pool_Ratt },
    { 2937, kSPCH2_EventID_C2937_Pool_Duff },
    { 2938, kSPCH2_EventID_C2938_Rob_Big },
    { 2989, kSPCH2_EventID_C2989_XGame_Remind },
    { 2901, kSPCH2_EventID_C2901_Shingo_Remind },
    { 2902, kSPCH2_EventID_C2902_Mcar_Appear },
    { 1932, kSPCH2_EventID_C1932_Adv6_10_Succ },
    { 801, kSPCH2_EventID_C0801_FirstSlam },
    { 2303, kSPCH2_EventID_C2303_FirstChall },
    { 604, kSPCH2_EventID_C0604_Chase_Warn }
};
static const Sk8::Audio::tPhotoMapping photoMapping[8] = { { 101, kSPCHLW_EventID_L101_SpectatePositive }, { 1001, kSPCHLW_EventID_L1001_Photo_Greet }, { 1002, kSPCHLW_EventID_L1002_Photo_Amb_Chat }, { 1003, kSPCHLW_EventID_L1003_Photo_Almost }, { 201, kSPCHLW_EventID_L201_HitGrunt }, { 202, kSPCHLW_EventID_L202_HeavyImpactReaction }, { 104, kSPCHLW_EventID_L104_SpectateWipeout }, { 501, kSPCHLW_EventID_L501_Warn } };
static const Sk8::Audio::tContestMapping contestMapping[38] = {
    { 103, kSPCH3_EventID_A0103_47_FEDisqualified },
    { 104, kSPCH3_EventID_A0104_47_OutOfBounds },
    { 105, kSPCH3_EventID_A0105_47_Leaderboard_NewLeader },
    { 106, kSPCH3_EventID_A0106_47_Leaderboard_NoNewLead },
    { 108, kSPCH3_EventID_A0108_47_PositiveTrickResponse },
    { 109, kSPCH3_EventID_A0109_47_SuperSlam },
    { 201, kSPCH3_EventID_A0201_47_NPCKnockdown },
    { 202, kSPCH3_EventID_A0202_47_NewLeader },
    { 203, kSPCH3_EventID_A0203_47_TimeWarning },
    { 204, kSPCH3_EventID_A0204_47_TimeUpLeaderbaord },
    { 207, kSPCH3_EventID_A0207_47_FinalRoundStart },
    { 208, kSPCH3_EventID_A0208_47_NoLeadChange_Idle },
    { 210, kSPCH3_EventID_A0210_47_ProSickTrick },
    { 301, kSPCH3_EventID_A0301_47_RamplLandGood },
    { 304, kSPCH3_EventID_A0304_47_PlayerFinalRoundStart },
    { 306, kSPCH3_EventID_A0306_47_GapLandGood },
    { 350, kSPCH3_EventID_A0350_47_PipeLand },
    { 111, kSPCH3_EventID_A0111_47_Leaderboard },
    { 400, kSPCH3_EventID_A0400_46_RoundStarts },
    { 401, kSPCH3_EventID_A0401_46_NewLeader },
    { 402, kSPCH3_EventID_A0402_46_BonusTrickNPC },
    { 403, kSPCH3_EventID_A0403_46_BonusTrickPlayer },
    { 404, kSPCH3_EventID_A0404_46_NoNewLeaderComments },
    { 405, kSPCH3_EventID_A0405_46_OutOfBounds },
    { 406, kSPCH3_EventID_A0406_46_Time_Best_Trick },
    { 407, kSPCH3_EventID_A0407_46_Slam },
    { 408, kSPCH3_EventID_A0408_46_SuperSlam },
    { 409, kSPCH3_EventID_A0409_46_PositiveReaction },
    { 410, kSPCH3_EventID_A0410_46_1stRoundTimeUp },
    { 411, kSPCH3_EventID_A0411_46_RoundXTimeUp },
    { 412, kSPCH3_EventID_A0412_46_LastRoundPlayerLose },
    { 413, kSPCH3_EventID_A0413_46_LastRoundPlayerWin },
    { 414, kSPCH3_EventID_A0414_46_Warning },
    { 415, kSPCH3_EventID_A0415_46_Disqualified },
    { 107, kSPCH3_EventID_A0107_47_Slam },
    { 416, kSPCH3_EventID_A0416_46_Time_Jam },
    { 209, kSPCH3_EventID_A0209_47_Street_PlyrWin },
    { 307, kSPCH3_EventID_A0307_47_MegaRamp_Plyr }
};
static const Sk8::Audio::tMainCastMapping maincastMapping[49] = {
    { 205, kSPCHSK8_EventID_P205_ProChallComplete },
    { 333, kSPCHSK8_EventID_P333_ProTutorialFail },
    { 334, kSPCHSK8_EventID_P334_ProTutorialRepeat },
    { 311, kSPCHSK8_EventID_P311_RaceFinish },
    { 405, kSPCHSK8_EventID_P405_SKATE_UserWin },
    { 406, kSPCHSK8_EventID_P406_SKATE_UserLose },
    { 407, kSPCHSK8_EventID_P407_SKATE_UserSketch },
    { 411, kSPCHSK8_EventID_P411_SKATE_UserVeryPos },
    { 412, kSPCHSK8_EventID_P412_SKATE_IPSketch },
    { 413, kSPCHSK8_EventID_P413_SKATE_IPMiss },
    { 414, kSPCHSK8_EventID_P414_SKATE_IPSlam },
    { 415, kSPCHSK8_EventID_P415_SKATE_IPGenPos },
    { 417, kSPCHSK8_EventID_P417_SKATE_IPVeryPos },
    { 600, kSPCHSK8_EventID_P600_ShopTalk },
    { 337, kSPCHSK8_EventID_P337_FollowMeIntro },
    { 308, kSPCHSK8_EventID_P308_FollowMeChatter },
    { 309, kSPCHSK8_EventID_P309_RaceUserSlam },
    { 310, kSPCHSK8_EventID_P310_RaceStart },
    { 312, kSPCHSK8_EventID_P312_UserPass },
    { 313, kSPCHSK8_EventID_P313_IPPass },
    { 314, kSPCHSK8_EventID_P314_IPCrash },
    { 315, kSPCHSK8_EventID_P315_IPwin },
    { 316, kSPCHSK8_EventID_P316_UserWin },
    { 318, kSPCHSK8_EventID_P318_JamTaunt },
    { 319, kSPCHSK8_EventID_P319_JamIPLandPos },
    { 320, kSPCHSK8_EventID_P320_JamIPLandNeg },
    { 321, kSPCHSK8_EventID_P321_JamUserLandPos },
    { 322, kSPCHSK8_EventID_P322_JamUserLandNeg },
    { 323, kSPCHSK8_EventID_P323_JamUserWin },
    { 324, kSPCHSK8_EventID_P324_JamUserLose },
    { 409, kSPCHSK8_EventID_P409_SKATE_UserSlam },
    { 202, kSPCHSK8_EventID_P202_IPImpactReaction },
    { 104, kSPCHSK8_EventID_P104_IPSpectateSlam },
    { 101, kSPCHSK8_EventID_P101_SpectatePositive },
    { 204, kSPCHSK8_EventID_P204_Gasp },
    { 302, kSPCHSK8_EventID_P302_HeroAm },
    { 303, kSPCHSK8_EventID_P303_HeroPro },
    { 304, kSPCHSK8_EventID_P304_HeroIcon },
    { 305, kSPCHSK8_EventID_P305_AntiAm },
    { 306, kSPCHSK8_EventID_P306_AntiPro },
    { 307, kSPCHSK8_EventID_P307_AntiIcon },
    { 328, kSPCHSK8_EventID_P328_DRaceChat },
    { 408, kSPCHSK8_EventID_P408_SKATETrkMiss },
    { 410, kSPCHSK8_EventID_P410_SKATE_UserTrkPos },
    { 102, kSPCHSK8_EventID_P102_SpectateVeryPos },
    { 210, kSPCHSK8_EventID_P210_HitGrunt },
    { 603, kSPCHSK8_EventID_P603_Challenge_Not_Complete },
    { 404, kSPCHSK8_EventID_P404_SKATETrick },
    { 650, kSPCHSK8_EventID_P650_Gonz_Gallery }
};
/// The character of each SED id in the resident NIS sample names.
static const Sk8::Audio::tSEDIDMapping SED_IDMapping[42] = {
    { 0, Sk8::Audio::eSk8Character_Player },
    { 1, Sk8::Audio::eSk8Character_Ladd },
    { 2, Sk8::Audio::eSk8Character_Rodriquez },
    { 3, Sk8::Audio::eSk8Character_Duffy },
    { 4, Sk8::Audio::eSk8Character_Cole },
    { 5, Sk8::Audio::eSk8Character_Dill },
    { 6, Sk8::Audio::eSk8Character_Caroll },
    { 7, Sk8::Audio::eSk8Character_Gonzales },
    { 8, Sk8::Audio::eSk8Character_Way },
    { 9, Sk8::Audio::eSk8Character_Haslam },
    { 10, Sk8::Audio::eSk8Character_Chalmers },
    { 11, Sk8::Audio::eSk8Character_Gallant },
    { 12, Sk8::Audio::eSk8Character_Mackay },
    { 13, Sk8::Audio::eSk8Character_Smith },
    { 14, Sk8::Audio::eSk8Character_Kennedy },
    { 15, Sk8::Audio::eSk8Character_Hsu },
    { 16, Sk8::Audio::eSk8Character_Dyrdek },
    { 17, Sk8::Audio::eSk8Character_Boykin },
    { 18, Sk8::Audio::eSk8Character_Rattray },
    { 19, Sk8::Audio::eSk8Character_Boulala },
    { 20, Sk8::Audio::eSk8Character_Busenitz },
    { 30, Sk8::Audio::eSk8Character_Joel },
    { 31, Sk8::Audio::eSk8Character_Fabio },
    { 32, Sk8::Audio::eSk8Character_Eric },
    { 33, Sk8::Audio::eSk8Character_Shingo },
    { 35, Sk8::Audio::eSk8Character_Slappy },
    { 36, Sk8::Audio::eSk8Character_Freeway },
    { 37, Sk8::Audio::eSk8Character_Sammy },
    { 38, Sk8::Audio::eSk8Character_MikeHawk },
    { 39, Sk8::Audio::eSk8Character_Photographer1 },
    { 38, Sk8::Audio::eSk8Character_Photographer2 },
    { 45, Sk8::Audio::eSk8Character_CameraMan },
    { 46, Sk8::Audio::eSk8Character_Announcer },
    { 47, Sk8::Audio::eSk8Character_ESPN },
    { 48, Sk8::Audio::eSk8Character_Post },
    { 49, Sk8::Audio::eSk8Character_Unknown },
    { 75, Sk8::Audio::eSk8Character_TeenMale1 },
    { 76, Sk8::Audio::eSk8Character_TeenMale2 },
    { 77, Sk8::Audio::eSk8Character_TeenMale3 },
    { 82, Sk8::Audio::eSk8Character_TeenFemale1 },
    { 83, Sk8::Audio::eSk8Character_TeenFemale2 },
    { 84, Sk8::Audio::eSk8Character_TeenFemale3 }
};
/// The post NIS samples that come with music of their own (the player's music is held back).
static const int cNISWithMusicInstruct[34] = {
    5089,
    5589,
    5090,
    5091,
    5092,
    5093,
    5094,
    5095,
    5595,
    5096,
    5097,
    5003,
    5503,
    5098,
    5598,
    5099,
    5100,
    5101,
    5102,
    5103,
    5104,
    5105,
    5106,
    5098,
    5011,
    5004,
    5010,
    5002,
    5012,
    5007,
    5009,
    5006,
    5008,
    5004
};
// spch's event entry point (defined in spch:spchdata.obj, as the map has it).
extern int (*gSPCH_AddEvent)(int, int, ...);
namespace Sk8 {
namespace Audio {

static cVarBoolRef kEnableLWSpeech("Audio_Speech", "kEnableLWSpeech", "Living World Speech Enabled", true, NULL);
static cVarBoolRef kEnableCMSpeech("Audio_Speech", "kEnableCMSpeech", "CameraMan Speech Enabled", true, NULL);
static cVarBoolRef kEnableANSpeech("Audio_Speech", "kEnableANSpeech", "Announcer Speech Enabled", true, NULL);
static cVarBoolRef kEnableMCSpeech("Audio_Speech", "kEnableMCSpeech", "Main Cast Speech Enabled", true, NULL);
static cVarEnumRef kForceLWType("Audio_Pedestrian", "kForceLWType", "Force LW Character Type", 18, "Invalid_CharType_Context,Context_TeenageMale,Context_TeenageFemale,Context_BusinessMan,Context_BusinessWoman,Context" "_AudltMale,Context_AdultFemale,Context_BeautifulWoman,Context_Granny,Context_SkaterMale,Context_Jock,Context_Redneck" ",Context_SkaterFemale,Context_SecurityGuard,Context_RadioChat,Context_Click,Context_Crowd,Context_Photographer,Nothing", NULL);
static cVarEnumRef kForceLWId("Audio_Pedestrian", "kForceLWId", "Force LW Character Id", 9, "Invalid_Char_ID_Context,Context_CharID_1,Context_CharID_2,Context_CharID_3,Context_CharID_4,Context_CharID_5,Context" "_CharID_6,Context_CharID_7,Context_CharID_8,Nothing", NULL);
static cVarEnumRef kSelectedLWSample("Audio_LWSpeechSampler", "kSelectedLWSample", "Play LW Speech Sample", 44, "L101_SpectatePositive,L102_SpectateVeryPositive,L103_SpectateRepeat,L104_SpectateWipeout,L202_HeavyImpactReaction,L2" "03_HeavyImpactConcern,L204_ColisionAvoidanceGasp,L302_RecognitionHeroAmateur,L303_RecognitionHeroPro,L304_Recognitio" "nHeroIcon,L305_RecognitionAntiHeroAm,L306_RecognitionAnti_HeroPro,L401_GreetHelloGeneric,L406_GreetHelloColorful,L40" "2__GreetHelloCellphone,L403_GreetGoodByeGeneric,L404_GreetGoodByeAngry,L405_GreetGoodByeCellPhone,L501_Warn,L801_Con" "versationGeneric,L802_ConversationHappy,L803_ConversationArgue,L804_ConversationLaugh,L805_ConversationCellPhone,L90" "1_Shout,L307_RecognitionAnti_HeroIcon,L601_1stWarning,L603_StartChase,L604_HotPursuit,L605_ChaseTerminate,L606_Chase" "Catch,L607_ChaseJoin,L902_ShoutB,L609_Lunge,L201_HitGrunt,L1001_Photo_Greet,L1002_Photo_Amb_Chat,L1003_Photo_Almost," "R101_AmbientRadioChatter,L1004_Pro_Greet,Radio_Interrupt,L602_2ndWarning,L1007_Pro_Grunt,L1008_Pro_Hit_React,Nothing", DebugLivingWorldSpeechCallback);
static cVarEnumRef kSelectedLWCharType("Audio_LWSpeechSampler", "kSelectedLWCharType", "LW Char Type", 18, "Invalid_CharType_Context,Context_TeenageMale,Context_TeenageFemale,Context_BusinessMan,Context_BusinessWoman,Context" "_AudltMale,Context_AdultFemale,Context_BeautifulWoman,Context_Granny,Context_SkaterMale,Context_Jock,Context_Redneck" ",Context_SkaterFemale,Context_SecurityGuard,Context_RadioChat,Context_Click,Context_Crowd,Context_Photographer,Nothing", NULL);
static cVarEnumRef kSelectedLWContextId("Audio_LWSpeechSampler", "kSelectedLWContextId", "LW Context Id", 9, "Invalid_Char_ID_Context,Context_CharID_1,Context_CharID_2,Context_CharID_3,Context_CharID_4,Context_CharID_5,Context" "_CharID_6,Context_CharID_7,Context_CharID_8,Nothing", NULL);
static cVarEnumRef kSelectedLWDistance("Audio_LWSpeechSampler", "kSelectedLWDistance", "LW Distance", 3, "Invalid,Near,Far,Nothing", NULL);
static cVarEnumRef kSelectedLWProId("Audio_LWSpeechSampler", "kSelectedLWProId", "LW Pro", 21, "Invalid,Ladd,Prod,Duff,Cole,Dill,Mcar,Gonz,Dway,Chas,Alex,Gall,Cmac,Smit,Tken,JHsu,Dyrd,Big,Ratt,Ali,Buse,Nothing", NULL);
static cVarEnumRef kSelectedMCSample("Audio_MCSpeechSampler", "kSelectedMCSample", "Play MC Speech Sample", 49, "P205_ProChallComplete,P333_ProTutorialFail,P334_ProTutorialRepeat,P311_RaceFinish,P405_SKATE_UserWin,P406_SKATE_User" "Lose,P407_SKATE_UserSketch,P411_SKATE_UserVeryPos,P412_SKATE_IPSketch,P413_SKATE_IPMiss,P414_SKATE_IPSlam,P415_SKATE" "_IPGenPos,P417_SKATE_IPVeryPos,P600_ShopTalk,P337_FollowMeIntro,P308_FollowMeChatter,P309_RaceUserSlam,P310_RaceStar" "t,P312_UserPass,P313_IPPass,P314_IPCrash,P315_IPwin,P316_UserWin,P318_JamTaunt,P319_JamIPLandPos,P320_JamIPLandNeg,P" "321_JamUserLandPos,P322_JamUserLandNeg,P323_JamUserWin,P324_JamUserLose,P409_SKATE_UserSlam,P202_IPImpactReaction,P1" "04_IPSpectateSlam,P101_SpectatePositive,P204_Gasp,P302_HeroAm,P303_HeroPro,P304_HeroIcon,P305_AntiAm,P306_AntiPro,P3" "07_AntiIcon,P328_DRaceChat,P408_SKATETrkMiss,P410_SKATE_UserTrkPos,P102_SpectateVeryPos,P210_HitGrunt,P603_Challenge" "_Not_Complete,P404_SKATETrick,P650_Gonz_Gallery,Nothing", DebugMainCastSpeechCallback);
static cVarEnumRef kSelectedChar("Audio_MCSpeechSampler", "kSelectedChar", "Main Cast Speech Char", 32, "Invalid,01_Ladd,02_Prod,03_Duff,04_Cole,05_Dill,06_Mcar,07_Gonz,08_Dway,09_Chas,10_Alex,11_Gall,12_Cmac,13_Smit,14_T" "ken,15_Jhsu,16_Dyrd,17_Big,18_Ratt,19_Ali,20_Buse,IP30_Joel,IP31_Fabio,IP32_eric,IP33_Shingo,IP35_Slappy,IP36_Freewa" "y,IP37_Sammi,IP38_Mike,IP39_Photg1,SkaterFemale,SkaterMale,Nothing", NULL);
static cVarEnumRef kSelectedCharId("Audio_MCSpeechSampler", "kSelectedCharId", "Main Cast Char ID", 8, "Invalid_Context,Char_ID_Context_1,Char_ID_Context_2,Char_ID_Context_3,Char_ID_Context_4,Char_ID_Context_5,Char_ID_Co" "ntext_6,Char_ID_Context_7,Nothing", NULL);
static cVarEnumRef kSelectedShopLevel("Audio_MCSpeechSampler", "kSelectedShopLevel", "Main Cast Shop Talk Level", 11, "Invalid,One,Two,Three,Four,Five,Six,Seven,Eight,Gerneric,Special,Nothing", NULL);
static cVarEnumRef kSelectedCMSample("Audio_CMSpeechSampler", "kSelectedCMSample", "Play Camera Man Speech Sample", 180, "C0204_PostRaceWin,C0205_PostRaceLose,C0208_DeathRace_MissGates,C0314_SKATE_PostWin,C0315_SKATE_PostLose,C0600_GenCha" "se_GettingAway,C0601_GenChase_GettingClose,C0602_GenChase_CatchAttempt,C0603_GenChase_CatchFail,C0605_Chase_Initiate" ",C0606_Chase_Join,C0607_Chase_TooLong,C0609_Chase_CatchPlayer,C0701_Start,C0702_LineIndicatorLow,C0704_LineIndicator" "Maintain,C0705_TimeLimitWarning,C0710_SuccessToss,C0711_SuccessKeep,C0803_GenVehCollideWithPlayer,C0810_NPCKnockdown" "_Skater,C0811_NPCKnockdown_Guard,C0812_NPCKnockdown_Jock,C0814_NPCKnockdown_Granny,C0816_Slam,C0817_HeadImpact,C0820" "_GroinImpact,C0841_NewClothes,C0907_EfficientPushing,C0911_PlayerIsPoor,C1502_Pro_Greet,C0815_NPCKnockdown_General,C" "0835_ProlongedGameAbsence,C0838_NewBoardNotSponsor,C0906_InefficientPushing,C1404_LeaderLost,C1905_Basic_Success,C12" "03_SpotFound,C1202_SpotOwned,C1006_OutOfBounds,C1003_Loss,C1002_BigWin,C1001_Win,C0760_AllObjectivesComplete,C0759_O" "neObjectiveLeft,C0715_NoSkateZoneNotInside,C0714_NoSkateZoneInside,C0413_PostLoseJam,C0706_Success,C0707_FailLineInd" "icator,C1902_Distracted,C1907_Basics_HiOllie,C1910_Basics_6to2Opposite,C1911_Basics_6to2Bail,C1915_Basics_ShuvitOppo" "site,C1934_AirGrabs_WeakAir,C1938_AirGrabs_AirGrabQuick,C1942_AirGrabs_NotEnoughSpin,C1944_AirGrabs_SpinGrabBail,C19" "48_AirGrabs_AirTweakQuick,C1949_AirGrabs_AirTweakBail,C1952_Grinds_Ledge,C1954_Grinds_ShortGrind,C1956_Grinds_BailAf" "terGrind,C0309_RepeatTrick,C0404_PostWinBestTrick,C0405_PostLoseBestTrick,C0412_PostWinJam,C0708_FailTimeLimit,C0761" "_LeaveNoSk8,C0842_ChangeClothes,C0943_GeneralAttaboys,C0944_ReplayWorthy,C1702_JDill_NoFlipIn,C1703_JDill_ManualLost" ",C1704_JDill_NoFlipOut,C1706_PRod_GateMiss,C1708_PRod_StayClose,C1710_PRod_NoOllieWarning,C1714_DWay_PushFail,C1715_" "DWay_StoppedFail,C1719_CHas_NoFlipIn,C1720_CHas_InGrindComments,C1721_CHas_NoFlipOut,C1722_CHas_GrindLoss,C1725_MCar" "_Line_Warning,C1727_MCar_TimeWarning,C1931_AdvFlips_6to10Opposite,C0830_SlamFrequencyHigh,C0929_PerBest_VLongManual," "C0930_PerBest_MaxSpeedDuring,C0931_PerBest_MaxSpeedAfter,C0932_PerBest_AirTimeLandOnBoar,C0933_PerBest_VLongGrind,C0" "934_PerBest_VLongLine,C0928_PerBest_HugeDrop,C0927_PerBest_HugeGap,C1707_PRod_MissedGatesFail,C1716_Dway_TrickCallou" "t,C1713_DWay_NoPushPrompt,C0302_SKATE_Reveal,C0201_FirstRace,C210_45_WrongWay,C0836_Gen_Idle,C0914_ShopEntry,C938_45" "_BestGen,C1301_Photo_Success,C1302_photo_fail,C1501_Pro_Encounter,C1705_JDill_Success,C1709_Prod_Cya,C1711_Prod_Succ" "ess,C1717_Dway_Success,C1723_Chas_Success,C1726_MCar_Time_Expire,C1728_MCar_Succ,C1729_MCar_Start,C1901_Idle,C1904_B" "asics_Start,C1906_Basic_Ollie,C1401_Leader_Far,C1908_OllieKudo,C1909_Basic_Flip,C1912_Kick_Succ,C1913_Flip_Succ,C191" "4_Basic_Shuv,C1917_ShuvSuccess,C1918_Basic_Success,C1919_Timimg_Start,C1921_Timing_Success,C1930_AdvStart,C1933_GetA" "ir,C1935_Air_Success,C1936_Air_Grab,C1937_Air_GroundGrab,C1939_Air_Slam,C1940_Air_Succ,C1941_Air_Spin,C1946_Air_Twea" "k,C1947_AirGrab,C1950_AirGrab_Success,C1951_Grind_Start,C1958_BothRails,C1959_Tut_Cmplt,C2300_PersonalBest,C2301_New" "Spot,C2302_NewTrick,C2307_Sequence,C2920_Pool_5,C2905_FilmRemind,C2907_Best_Trick_Remind,C2908_Regs_Go,C2912_PoolMik" "e,C2914_Pros_in_World,C2915_SponRemind,C2916_Pool_2,C2917_PoolGall,C2918_Pool_4,C2919_1st_Team_Vid,C2921_Pool_5_alt," "C2922_2nd_Spon_Switch,C2925_Pool_Gonz,C2926_Gonz_remind,C2927_Pool_7,C2928_Leave_Photo_Chall,C2929_AntiHeroFilm,C293" "0_Race_Remind,C2931_Mike_Thrasher,C2932_Shoe_Sponsor,C2934_Poll_Chalm,C2936_Pool_Ratt,C2937_Pool_Duff,C2938_Rob_Big," "C2989_XGame_Remind,C2901_Shingo_Remind,C2902_Mcar_Appear,C1932_Adv6_10_Succ,C0801_FirstSlam,C2303_FirstChall,C0604_C" "hase_Warn,Nothing", DebugCameraManSpeechCallback);
static cVarEnumRef kSelectedCMProgression("Audio_CMSpeechSampler", "kSelectedCMProgression", "Progression", 4, "Invalid,Unknown,Amateur,Pro,Nothing", NULL);
static cVarEnumRef kSelectedCMCharacter("Audio_CMSpeechSampler", "kSelectedCMCharacter", "Speech Character", 30, "Invalid,Ladd,Prod,Duff,Cole,Dill,Mcar,Gonz,Dway,Chas,Alex,Gall,Cmac,Smit,Tken,Jhsu,Dyrd,Big,Ratt,Ali,Buse,Joel,Fabio" ",Eric,Shingo,Slappy,Free,Sammi,Mike,Seb,Nothing", NULL);
static cVarEnumRef kSelectedCMChaser("Audio_CMSpeechSampler", "kSelectedCMChaser", "Chaser", 5, "Invalid,General,Granny,Security,Jock,Nothing", NULL);
static cVarEnumRef kSelectedCMSpot("Audio_CMSpeechSampler", "kSelectedCMSpot", "Spot", 5, "Invalid,General,Gap,Ledge,Rail,Nothing", NULL);
static cVarEnumRef kSelectedCMFollow("Audio_CMSpeechSampler", "kSelectedCMFollow", "Follow", 4, "Invalid,Gen,Gonz,Free,Nothing", NULL);
static cVarEnumRef kSelectedANSample("Audio_ANSpeechSampler", "kSelectedANSample", "Play Announcer Speech Sample", 38, "A0103_47_FEDisqualified,A0104_47_OutOfBounds,A0105_47_Leaderboard_NewLeader,A0106_47_Leaderboard_NoNewLead,A0108_47_" "PositiveTrickResponse,A0109_47_SuperSlam,A0201_47_NPCKnockdown,A0202_47_NewLeader,A0203_47_TimeWarning,A0204_47_Time" "UpLeaderbaord,A0207_47_FinalRoundStart,A0208_47_NoLeadChange_Idle,A0210_47_ProSickTrick,A0301_47_RamplLandGood,A0304" "_47_PlayerFinalRoundStart,A0306_47_GapLandGood,A0350_47_PipeLand,A0111_47_Leaderboard,A0400_46_RoundStarts,A0401_46_" "NewLeader,A0402_46_BonusTrickNPC,A0403_46_BonusTrickPlayer,A0404_46_NoNewLeaderComments,A0405_46_OutOfBounds,A0406_4" "6_Time_Best_Trick,A0407_46_Slam,A0408_46_SuperSlam,A0409_46_PositiveReaction,A0410_46_1stRoundTimeUp,A0411_46_RoundX" "TimeUp,A0412_46_LastRoundPlayerLose,A0413_46_LastRoundPlayerWin,A0414_46_Warning,A0415_46_Disqualified,A0107_47_Slam" ",A0416_46_Time_Jam,A0209_47_Street_PlyrWin,A0307_47_MegaRamp_Plyr,Nothing", DebugAnnouncerSpeechCallback);
static cVarEnumRef kSelectedANChar("Audio_ANSpeechSampler", "kSelectedANChar", "Announcer Speech Char", 27, "kSPCH3_Invalid_Char_ID,kSPCH3_Char_ID_Ladd,kSPCH3_Char_ID_Prod,kSPCH3_Char_ID_Duff,kSPCH3_Char_ID_Cole,kSPCH3_Char_I" "D_Dill,kSPCH3_Char_ID_MCar,kSPCH3_Char_ID_Gonz,kSPCH3_Char_ID_Dway,kSPCH3_Char_ID_CHas,kSPCH3_Char_ID_Alex,kSPCH3_Ch" "ar_ID_Gall,kSPCH3_Char_ID_CMac,kSPCH3_Char_ID_Smit,kSPCH3_Char_ID_TKen,kSPCH3_Char_ID_JHsu,kSPCH3_Char_ID_Dyrd,kSPCH" "3_Char_ID_Black,kSPCH3_Char_ID_Ratt,kSPCH3_Char_ID_Ali,kSPCH3_Char_ID_Buse,kSPCH3_Char_ID_Fab,kSPCH3_Char_ID_Eric,kS" "PCH3_Char_ID_Shin,kSPCH3_Char_ID_Samm,kSPCH3_Char_ID_Plyr,kSPCH3_Char_ID_Mike,Nothing", NULL);
static cVarEnumRef kSelectedNISChar("Audio_NISSpeechSampler", "kSelectedNISChar", "NIS Character", 42, "Player,Ladd,Rodriquez,Duffy,Cole,Dill,Caroll,Gonzales,Way,Haslam,Chalmers,Gallant,Mackay,Smith,Kennedy,Hsu,Dyrdek,Bo" "ykin,Rattray,Boulala,Busenitz,Joel,Fabio,Eric,Shingo,Slappy,Freeway,Sammy,MikeHawk,Photographer1,Photographer2,Camer" "aMan,Announcer,ESPN,Post,Unknown,TeenMale1,TeenMale2,TeenMale3,TeenFemale1,TeenFemale2,TeenFemale3,Nothing", NULL);
static cVarIntRef kSelectedNISSample("Audio_NISSpeechSampler", "kSelectedNISSample", "Play NIS Speech Sample", 5000, 5000, 5500, DebugNISSpeechCallback);

typedef SingletonHolder<AudioSystem, DynamicMemorySingletonTypeTraits<AudioSystem> > AudioSystemSingleton;
typedef SingletonHolder<Sk8SpeechSystem, DynamicMemorySingletonTypeTraits<Sk8SpeechSystem> > Sk8SpeechSystemSingleton;
typedef SingletonHolder<AudioCore, DynamicMemorySingletonTypeTraits<AudioCore> > AudioCoreSingleton;
typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > GlobalAttributeCollectionSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;
typedef SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> > FrontEndManagerSingleton;


/**
  \brief Console callback of kSelectedMCSample: plays the selected main cast sample.
*/
// 0x828F7290
void DebugMainCastSpeechCallback()
{
    Sk8SpeechSystemSingleton::Get().DebugPlayMainCastSpeech();
}

/**
  \brief Console callback of kSelectedLWSample: plays the selected living world sample.
*/
// 0x828F7300
void DebugLivingWorldSpeechCallback()
{
    Sk8SpeechSystemSingleton::Get().DebugPlayLivingWorldSpeech();
}

/**
  \brief Console callback of kSelectedCMSample: plays the selected camera man sample.
*/
// 0x828F1690
void DebugCameraManSpeechCallback()
{
    Sk8SpeechSystemSingleton::Get().DebugPlayCameraManSpeech();
}

/**
  \brief Console callback of kSelectedANSample: plays the selected announcer sample.
*/
// 0x828F1700
void DebugAnnouncerSpeechCallback()
{
    Sk8SpeechSystemSingleton::Get().DebugPlayAnnouncerSpeech();
}

/**
  \brief Console callback of kSelectedNISSample: plays the selected NIS sample.
*/
// 0x828FB2C8
void DebugNISSpeechCallback()
{
    Sk8SpeechSystemSingleton::Get().DebugPlayNISSpeech();
}

/**
  \brief Makes the game's speech system: opens the speech bigfiles of the current language, loads the
         resident NIS data and the subtitle (HAL) tables, the tuning attributes and the announcer's
         special voice.
*/
// 0x828F1770
Sk8SpeechSystem::Sk8SpeechSystem()
: mMissionSpeechStatus(eMissionSpeechStatus_None),
      pNISSamples(NULL),
      mNumNISSamples(0),
      pResidentData(NULL),
      mbError(false),
      mInterrupting(false),
      mbPhotoChallengeTried(false),
      mbPlayingNISPost(false),
      mpLWHALData(NULL),
      mNumLWValues(0),
      mpLWHALArray(NULL),
      mpMCHALData(NULL),
      mNumMCValues(0),
      mpMCHALArray(NULL),
      mpAnnHALData(NULL),
      mNumAnnValues(0),
      mpAnnHALArray(NULL),
      mpCMHALData(NULL),
      mNumCMValues(0),
      mpCMHALArray(NULL),
      mbOverridingMusic(false),
      mbDisablingVolume(false),
      mXMPCount(0),
      mScriptedHash(0)
{
    if (Sk8::FE::LanguageManager::GetCurrentLanguage() == Sk8::FE::LanguageManager::eLANGUAGE_FRENCH)
    {
        mpMainCastBigFile = new (kMemCategory_Audio, "BigFile_Speech_MainCast", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/french/maincastspeech.big", false);
        mpLivingWorldBigFile = new (kMemCategory_Audio, "BigFile_Speech_LivingWorld", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/french/livingworldspeech.big", false);
        mpCameraManBigFile = new (kMemCategory_Audio, "BigFile_CameraMan", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/french/cameramanspeech.big", false);
        mpAnnouncerBigFile = new (kMemCategory_Audio, "BigFile_Announcer", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/french/announcerspeech.big", false);
        mpNISBigFile = new (kMemCategory_Audio, "BigFile_NIS", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/french/nis.big", false);
    }
    else if (Sk8::FE::LanguageManager::GetCurrentLanguage() == Sk8::FE::LanguageManager::eLANGUAGE_GERMAN)
    {
        mpMainCastBigFile = new (kMemCategory_Audio, "BigFile_Speech_MainCast", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/german/maincastspeech.big", false);
        mpLivingWorldBigFile = new (kMemCategory_Audio, "BigFile_Speech_LivingWorld", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/german/livingworldspeech.big", false);
        mpCameraManBigFile = new (kMemCategory_Audio, "BigFile_CameraMan", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/german/cameramanspeech.big", false);
        mpAnnouncerBigFile = new (kMemCategory_Audio, "BigFile_Announcer", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/german/announcerspeech.big", false);
        mpNISBigFile = new (kMemCategory_Audio, "BigFile_NIS", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/german/nis.big", false);
    }
    else
    {
        mpMainCastBigFile = new (kMemCategory_Audio, "BigFile_Speech_MainCast", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/english/maincastspeech.big", false);
        mpLivingWorldBigFile = new (kMemCategory_Audio, "BigFile_Speech_LivingWorld", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/english/livingworldspeech.big", false);
        mpCameraManBigFile = new (kMemCategory_Audio, "BigFile_CameraMan", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/english/cameramanspeech.big", false);
        mpAnnouncerBigFile = new (kMemCategory_Audio, "BigFile_Announcer", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/english/announcerspeech.big", false);
        mpNISBigFile = new (kMemCategory_Audio, "BigFile_NIS", EA::Allocator::MEM_PERM) xcore::BigFile("data\\audio/english/nis.big", false);
    }

    LoadResidentData();
    LoadHALData();

    for (int i = 0; i < 2; ++i)
        playingNISSample[i].Reset();
    mSpeakingSkater = -1;
    mPedestrianSpeechId = 0;
    mSpeakingPedestrianVolume = 0;
    for (int i = 0; i < 3; ++i)
        mCurrentTuningParams[i].Init();

    mLWSpeechAttrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    mMCSpeechAttrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    mCMSpeechAttrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    mANSpeechAttrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    mSpeechDeltaTime = 0.0f;

    for (int i = 0; i < arraysize(mProximitySpeech); ++i)
        mProximitySpeech[i] = true;

    CreateSpecialAnnouncerVoice();
    mbUsingProVO = false;
    mbShopTalkTriggered = false;
    // Which of the three teen female voices the female skater uses (CheckForTeenFemaleSkater).
    mTeenFemaleSkater = rw::math::Random() % 3;
}

/**
  \brief Frees the resident NIS data, the subtitle tables and the speech bigfiles.
*/
// 0x828E3EF0
Sk8SpeechSystem::~Sk8SpeechSystem()
{
    CleanUpResidentData();
    UnloadHALData();

    if (mpMainCastBigFile != NULL)
    {
        delete mpMainCastBigFile;
        mpMainCastBigFile = NULL;
    }
    if (mpLivingWorldBigFile != NULL)
    {
        delete mpLivingWorldBigFile;
        mpLivingWorldBigFile = NULL;
    }
    if (mpNISBigFile != NULL)
    {
        delete mpNISBigFile;
        mpNISBigFile = NULL;
    }
    if (mpCameraManBigFile != NULL)
    {
        delete mpCameraManBigFile;
        mpCameraManBigFile = NULL;
    }
    if (mpAnnouncerBigFile != NULL)
    {
        delete mpAnnouncerBigFile;
        mpAnnouncerBigFile = NULL;
    }
}

/**
  \brief Per frame: mission and NIS speech, the speech instances, timed events, the announcer's voice,
         and the background music an XMP override held back.
*/
// 0x828FD4C0
void Sk8SpeechSystem::Update(float dt)
{
    UpdateMissionSpeech();
    UpdatePlayingNISSpeech();
    SpeechSystem::Update(dt);
    CheckForTimedEvents(dt);
    UpdateAnnouncerVoice();

    if (mXMPCount > 0)
    {
        if (--mXMPCount == 0)
            XMPRestoreBackgroundMusic();
    }
}

/**
  \brief Plays a mission speech line: an NIS sample (ids from MISSION_SPEECH_FIRST_NIS_ID on) queued on
         the voices instance and held when it ends, or a camera man, announcer, photographer or main
         cast event looked up in the mapping tables.
  \param character  Who speaks.
  \param id         The mission speech id.
  \param param      Event parameter (camera man event parameter, announcer character).
  \return           false when an NIS sample cannot be played now (another one loads) or is missing.
*/
// 0x828FB338
bool Sk8SpeechSystem::PlayMissionSpeech(eSk8Characters character, int id, int param)
{
    if (id < MISSION_SPEECH_FIRST_NIS_ID)
    {
        mMissionSpeechCharacter = character;
        mMissionSpeechId = id;
        switch (character)
        {
            case eSk8Character_CameraMan:
                PlayCameraMissionSpeech(id, param);
                break;
            case eSk8Character_Announcer:
            case eSk8Character_ESPN:
                PlayAnnouncerMissionSpeech(id, param);
                break;
            case eSk8Character_Photographer1:
            case eSk8Character_Photographer2:
                PlayPhotographerMissionSpeech(character, id);
                break;
            default:
                PlayMainCastMissionSpeech(character, id);
                break;
        }
        return true;
    }

    bool played = true;
    if (mMissionSpeechStatus != eMissionSpeechStatus_Playing)
    {
        if (mMissionSpeechStatus == eMissionSpeechStatus_None)
        {
            // This sample cuts off any speech.
            if (id == MISSION_SPEECH_STOP_ALL_ID)
            {
                StopSpeech(eSpeechInstance_Voices);
                StopSpeech(eSpeechInstance_Characters);
            }

            QueueSpeech(eSpeechInstance_Voices, true);
            HoldOnFinish(eSpeechInstance_Voices, true);
            mMissionSpeechCharacter = character;
            mMissionSpeechId = id;
            mScriptedMissionSpeechCharacter = character;
            mScriptedMissionSpeechId = id;

            NISSample *pSample = GetNISSample(character, id, false);
            if (pSample != NULL)
            {
                StopSpeech(eSpeechInstance_Voices);
                PlayData(eSpeechInstance_Voices, pSample->pSnr, 0, pSample->filename, GetChannelFromCharacter(character), id);
                mMissionSpeechStatus = eMissionSpeechStatus_Loading;
            }
            else
            {
                played = false;
            }
        }
        else
        {
            played = false;
        }
    }

    mbError = !played;
    return played;
}

/**
  \brief Plays the camera man event mapped to a mission speech id.
*/
// 0x828F2098
void Sk8SpeechSystem::PlayCameraMissionSpeech(int id, int param)
{
    for (int i = 0; i < arraysize(cameraManMapping); ++i)
    {
        if (cameraManMapping[i].id == id)
        {
            SetMonitoredEvent(cameraManMapping[i].sedEvent);
            PlayCameraManSpeech(cameraManMapping[i].sedEvent, param);
            return;
        }
    }
}

/**
  \brief Plays the announcer event mapped to a mission speech id.
  \param param  The announcer's character (SPCH3Type_Char_ID).
*/
// 0x828F7370
void Sk8SpeechSystem::PlayAnnouncerMissionSpeech(int id, int param)
{
    for (int i = 0; i < arraysize(contestMapping); ++i)
    {
        if (contestMapping[i].id == id)
        {
            SetMonitoredEvent(contestMapping[i].sedEvent);
            PlayAnnouncerSpeech(contestMapping[i].sedEvent, (SPCH3Type_Char_ID)param);
            return;
        }
    }
}

/**
  \brief Plays the living world event mapped to a mission speech id on the pedestrian that is the
         photographer.
*/
// 0x828F7420
void Sk8SpeechSystem::PlayPhotographerMissionSpeech(eSk8Characters character, int id)
{
    SPCHLWType_Char_ID_Context charId = kSPCHLW_Char_ID_Context_CharID_1;
    if (character == eSk8Character_Photographer2)
        charId = kSPCHLW_Char_ID_Context_CharID_2;

    for (int i = 0; i < arraysize(photoMapping); ++i)
    {
        if (photoMapping[i].id == id)
        {
            CSTATEMGR_Pedestrian *pPedestrianManager = (CSTATEMGR_Pedestrian *)AudioSystemSingleton::Get().GetStateManager(eMM_PEDESTRIAN);
            if (pPedestrianManager != NULL)
            {
                SPCHLWType_Distance distance = kSPCHLW_Invalid_Distance;
                unsigned int pedestrianId = pPedestrianManager->GetAttatchedPedestrianID(kSPCHLW_CharType_Context_Photographer, charId, distance);
                if (pedestrianId != 0)
                {
                    SetMonitoredEvent(photoMapping[i].sedEvent);
                    PlayPedestrianSpeech(pedestrianId, photoMapping[i].sedEvent, kSPCHLW_CharType_Context_Photographer, charId, distance, kSPCHLW_Invalid_Pro_ID_);
                }
            }
            return;
        }
    }
}

/**
  \brief Not implemented: always the invalid main cast context.
*/
// 0x828C8898
SPCHSK8Type_Main_Cast_Context Sk8SpeechSystem::MainCastIDToSEDID(eSk8Characters character)
{
    return kSPCHSK8_Invalid_Main_Cast_Context;
}

/**
  \brief Plays the main cast event mapped to a mission speech id, by the given character or (unknown
         character) by the one the player's state manager picks.
*/
// 0x828F2148
void Sk8SpeechSystem::PlayMainCastMissionSpeech(eSk8Characters character, int id)
{
    for (int i = 0; i < arraysize(maincastMapping); ++i)
    {
        if (maincastMapping[i].id == id)
        {
            if (character == eSk8Character_Unknown)
            {
                CSTATEMGR_Player *pPlayerManager = (CSTATEMGR_Player *)AudioSystemSingleton::Get().GetStateManager(eMM_PLAYER);
                SPCHSK8Type_Main_Cast_Context char_type = kSPCHSK8_Invalid_Main_Cast_Context;
                SPCHSK8Type_Char_ID_Context char_id_context = kSPCHSK8_Invalid_Char_ID_Context;
                if (pPlayerManager->FindCharacterToSpeak(char_type, char_id_context) != eSk8Character_Unknown)
                {
                    SetMonitoredEvent(maincastMapping[i].sedEvent);
                    PlayMainCastSpeech(maincastMapping[i].sedEvent, char_type, char_id_context, kSPCHSK8_Invalid_ShopTalklevel_Context, true);
                }
            }
            else
            {
                int speechIndex = AudioSystemSingleton::Get().FindMCSpeechIndex((eMCSpeechCharacter)gSk8CharactersSedIDArray[character]);
                if (speechIndex >= 0)
                {
                    SPCHSK8Type_Main_Cast_Context char_type = AudioSystemSingleton::Get().GetMCCharType(speechIndex);
                    SPCHSK8Type_Char_ID_Context char_id_context = AudioSystemSingleton::Get().GetMCCharID(speechIndex);
                    SetMonitoredEvent(maincastMapping[i].sedEvent);
                    PlayMainCastSpeech(maincastMapping[i].sedEvent, char_type, char_id_context, kSPCHSK8_Invalid_ShopTalklevel_Context, true);
                }
            }
            return;
        }
    }
}

/**
  \brief The speech channel of a character: camera man, announcer (announcer and ESPN) or main cast.
*/
// 0x828C88A8
eSpeechChannels Sk8SpeechSystem::GetChannelFromCharacter(eSk8Characters character)
{
    eSpeechChannels channel = eSpeechChannel_Main_Cast;
    if (character == eSk8Character_CameraMan)
        channel = eSpeechChannel_CameraMan;
    else if (character > eSk8Character_CameraMan && character <= eSk8Character_ESPN)
        channel = eSpeechChannel_Announcer;
    return channel;
}

/**
  \brief Picks the living world event for a pedestrian's audio state and plays it (some states also
         make the camera man comment on a chase).
  \param type                   The pedestrian's character type (kForceLWType overrides it).
  \param pro_context            The pro, for pro pedestrians.
  \param context                The character id (kForceLWId overrides it).
  \param pedstate               The pedestrian's audio state.
  \param pedId                  The pedestrian.
  \param fromidle               Not used.
  \param distance               Near or far.
  \param playercausedcollision  Not used.
  \return                       The event played, or kSPCHLW_EventID_MaxEventID.
*/
// 0x828F7568
SPCHType_LW_EventID Sk8SpeechSystem::PlayPedestrianSpeechSample(SPCHLWType_CharType_Context type, SPCHLWType_Pro_ID_ pro_context, SPCHLWType_Char_ID_Context context, ePedestrianAudioState pedstate, unsigned int pedId, bool fromidle, SPCHLWType_Distance distance, bool playercausedcollision)
{
    // The first chase warning makes the camera man warn the player, once.
    static bool guard = true;

    SPCHType_LW_EventID eventid = kSPCHLW_EventID_MaxEventID;

    // The console can force the character type and id (one bit each; "Nothing" forces nothing).
    SPCHLWType_CharType_Context forcedType = (SPCHLWType_CharType_Context)(1 << (kForceLWType - 1));
    if (forcedType >= kSPCHLW_CharType_Context_TeenageMale && forcedType <= kSPCHLW_CharType_Context_Photographer)
        type = forcedType;
    SPCHLWType_Char_ID_Context forcedId = (SPCHLWType_Char_ID_Context)(1 << (kForceLWId - 1));
    if (forcedId >= kSPCHLW_Char_ID_Context_CharID_1 && forcedId <= kSPCHLW_Char_ID_Context_CharID_8)
        context = forcedId;

    if (!kEnableLWSpeech)
        return eventid;

    switch (pedstate)
    {
        case ePedestrianAudioState_PedestrianAvoidJump:
        case ePedestrianAudioState_PedestrianAvoidSkater:
            // A pedestrian that has to dodge stops talking.
            if (Sk8SpeechSystemSingleton::Get().GetSpeakingPedestrian() == pedId)
            {
                if (Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Characters))
                    Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Characters);
                else if (Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Voices))
                    Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Voices);
            }
            eventid = kSPCHLW_EventID_L204_ColisionAvoidanceGasp;
            break;
        case ePedestrianAudioState_PedestrianRecoveringFromCollision:
            eventid = kSPCHLW_EventID_L202_HeavyImpactReaction;
            break;
        case ePedestrianAudioState_PedestrianDoWarning:
        case ePedestrianAudioState_PedestrianPissedOff:
            if (type != kSPCHLW_CharType_Context_SecurityGuard)
                eventid = kSPCHLW_EventID_L501_Warn;
            break;
        case ePedestrianAudioState_PedestrianWitnessCollision:
            eventid = kSPCHLW_EventID_L203_HeavyImpactConcern;
            break;
        case ePedestrianAudioState_PedestrianLongCheer:
            eventid = kSPCHLW_EventID_L102_SpectateVeryPositive;
            break;
        case ePedestrianAudioState_PedestrianShortCheer:
            eventid = kSPCHLW_EventID_L101_SpectatePositive;
            break;
        case ePedestrianAudioState_PedestrianStopCheer:
            eventid = kSPCHLW_EventID_L104_SpectateWipeout;
            break;
        case ePedestrianAudioState_PedestrianBored:
            eventid = kSPCHLW_EventID_L103_SpectateRepeat;
            break;
        case ePedestrianAudioState_PedestrianShout:
            eventid = kSPCHLW_EventID_L901_Shout;
            break;
        case ePedestrianAudioState_GreetPlayer:
            if (type == kSPCHLW_CharType_Context_Photographer)
                eventid = kSPCHLW_EventID_L1001_Photo_Greet;
            else if (AudioSystemSingleton::Get().GetCurrentChallengeType() != Sk8::Challenge::eChallengeTypes_Pro
                     && AudioSystemSingleton::Get().GetCurrentChallengeType() != Sk8::Challenge::eChallengeTypes_Tutorial)
                eventid = kSPCHLW_EventID_L1004_Pro_Greet;
            break;
        case ePedestrianAudioState_PictureTaking:
            eventid = kSPCHLW_EventID_L1002_Photo_Amb_Chat;
            break;
        case ePedestrianAudioState_BumpedWhileTakingPictures:
            eventid = (rw::math::Random() & 1) ? kSPCHLW_EventID_L201_HitGrunt : kSPCHLW_EventID_L202_HeavyImpactReaction;
            break;
        case ePedestrianAudioState_PhotographerGreetsPlayer:
            eventid = kSPCHLW_EventID_L1001_Photo_Greet;
            break;
        case ePedestrianAudioState_SecurityInvestigating:
        case ePedestrianAudioState_SecurityWatchWarnedSkater:
        case ePedestrianAudioState_SecurityGuardIssueWarning:
        case ePedestrianAudioState_SecurityReturnToGuardArea:
        case ePedestrianAudioState_SecurityGuardArea:
        case ePedestrianAudioState_SecurityWaitingForSkaterToLeaveArea:
            eventid = kSPCHLW_EventID_R101_AmbientRadioChatter;
            break;
        case ePedestrianAudioState_SecurityGuardIssueWarningOne:
            if (guard)
            {
                guard = false;
                Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0604_Chase_Warn, kSPCH2_Chaser_ID_Security);
            }
            eventid = kSPCHLW_EventID_L601_1stWarning;
            break;
        case ePedestrianAudioState_SecurityGuardIssueWarningTwo:
            eventid = kSPCHLW_EventID_L602_2ndWarning;
            break;
        case ePedestrianAudioState_SecurityAttemptTakeDown:
            eventid = kSPCHLW_EventID_L609_Lunge;
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0602_GenChase_CatchAttempt, 0);
            break;
        case ePedestrianAudioState_SecurityChaseStarted:
            eventid = kSPCHLW_EventID_L603_StartChase;
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0605_Chase_Initiate, kSPCH2_Chaser_ID_Security);
            break;
        case ePedestrianAudioState_SecurityAlmostCaught:
            eventid = kSPCHLW_EventID_L604_HotPursuit;
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0603_GenChase_CatchFail, 0);
            break;
        case ePedestrianAudioState_SecurityChaseCaught:
            eventid = kSPCHLW_EventID_L606_ChaseCatch;
            break;
        case ePedestrianAudioState_SecurityChaseEscape:
        case ePedestrianAudioState_SecurityChaseResting:
            eventid = kSPCHLW_EventID_L605_ChaseTerminate;
            Sk8SpeechSystemSingleton::Get().PlayCameraManSpeech(kSPCH2_EventID_C0603_GenChase_CatchFail, 0);
            break;
        case ePedestrianAudioState_PedestrianRestFromChase:
            eventid = kSPCHLW_EventID_L605_ChaseTerminate;
            break;
        case ePedestrianAudioState_PedestrianConverseNeutral:
            eventid = kSPCHLW_EventID_L801_ConversationGeneric;
            break;
        case ePedestrianAudioState_PedestrianConversePositive:
            eventid = (rw::math::Random() & 1) ? kSPCHLW_EventID_L802_ConversationHappy : kSPCHLW_EventID_L804_ConversationLaugh;
            break;
        case ePedestrianAudioState_PedestrianConverseNegative:
            eventid = kSPCHLW_EventID_L803_ConversationArgue;
            break;
        case ePedestrianAudioState_PedestrianConverseNeutralBye:
            eventid = kSPCHLW_EventID_L403_GreetGoodByeGeneric;
            break;
        case ePedestrianAudioState_PedestrianConversePositiveBye:
            eventid = (rw::math::Random() & 1) ? kSPCHLW_EventID_L403_GreetGoodByeGeneric : kSPCHLW_EventID_L405_GreetGoodByeCellPhone;
            break;
        case ePedestrianAudioState_PedestrianConverseNegativeBye:
            eventid = kSPCHLW_EventID_L404_GreetGoodByeAngry;
            break;
        case ePedestrianAudioState_PedestrianConverseNeutralGreet:
        case ePedestrianAudioState_PedestrianConversePositiveGreet:
        case ePedestrianAudioState_PedestrianConverseNegativeGreet:
            eventid = kSPCHLW_EventID_L401_GreetHelloGeneric;
            break;
        case ePedestrianAudioState_RecognitionHeroOne:
            eventid = kSPCHLW_EventID_L302_RecognitionHeroAmateur;
            break;
        case ePedestrianAudioState_RecognitionHeroTwo:
            eventid = kSPCHLW_EventID_L303_RecognitionHeroPro;
            break;
        case ePedestrianAudioState_RecognitionHeroThree:
            eventid = kSPCHLW_EventID_L304_RecognitionHeroIcon;
            break;
        case ePedestrianAudioState_RecognitionAntiHeroOne:
            eventid = kSPCHLW_EventID_L305_RecognitionAntiHeroAm;
            break;
        case ePedestrianAudioState_RecognitionAntiHeroTwo:
            eventid = kSPCHLW_EventID_L306_RecognitionAnti_HeroPro;
            break;
        case ePedestrianAudioState_RecognitionAntiHeroThree:
            eventid = kSPCHLW_EventID_L307_RecognitionAnti_HeroIcon;
            break;
        case ePedestrianAudioState_PedestrianOnCellPhone:
            eventid = kSPCHLW_EventID_L805_ConversationCellPhone;
            break;
        case ePedestrianAudioState_PedestrianCellHello:
            eventid = kSPCHLW_EventID_L402__GreetHelloCellphone;
            break;
        case ePedestrianAudioState_PedestrianCellGoodBye:
            eventid = kSPCHLW_EventID_L405_GreetGoodByeCellPhone;
            break;
        case ePedestrianAudioState_PedGrunt:
            // The crowd context is a pro's voice.
            if (type == kSPCHLW_CharType_Context_Crowd)
                eventid = (rw::math::Random() & 1) ? kSPCHLW_EventID_L1007_Pro_Grunt : kSPCHLW_EventID_L1008_Pro_Hit_React;
            else
                eventid = kSPCHLW_EventID_L201_HitGrunt;
            break;
        default:
            break;
    }

    if (eventid != kSPCHLW_EventID_MaxEventID)
        PlayPedestrianSpeech(pedId, eventid, type, context, distance, pro_context);
    return eventid;
}

/**
  \brief Adds a living world event to SPCH (if its tuning's frequency lets it play), interrupting the
         character speech when the tuning allows, and remembers which pedestrian it is for.
  \param pedestrianId  The pedestrian.
  \param eventid       The event.
  \param char_type     The pedestrian's character type.
  \param id_context    Its character id.
  \param distance      Near or far.
  \param pro_context   The pro, for pro events.
*/
// 0x828F2398
void Sk8SpeechSystem::PlayPedestrianSpeech(unsigned int pedestrianId, SPCHType_LW_EventID eventid, SPCHLWType_CharType_Context char_type, SPCHLWType_Char_ID_Context id_context, SPCHLWType_Distance distance, SPCHLWType_Pro_ID_ pro_context)
{
    // The event's tuning: its entry in the tuning table, else the default one.
    Attrib::Gen::aud_lw_speechevent lw_speech_new_event_attrib;
    lw_speech_new_event_attrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mLWSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mLWSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            lw_speech_new_event_attrib.Change(mLWSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    if (!ShouldPlayEvent(lw_speech_new_event_attrib.Params().Frequency))
        return;

    if (eventid == kSPCHLW_EventID_L101_SpectatePositive && char_type == kSPCHLW_CharType_Context_Photographer)
        AudioSystemSingleton::Get().SetUseDefaultVoiceInfo(true);

    switch (eventid)
    {
        case kSPCHLW_EventID_L102_SpectateVeryPositive:
        case kSPCHLW_EventID_L104_SpectateWipeout:
        case kSPCHLW_EventID_L202_HeavyImpactReaction:
        case kSPCHLW_EventID_L203_HeavyImpactConcern:
        case kSPCHLW_EventID_L501_Warn:
        case kSPCHLW_EventID_L601_1stWarning:
        case kSPCHLW_EventID_L603_StartChase:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_LivingWorld, 0, eventid), 3, char_type, id_context, distance);
            break;
        case kSPCHLW_EventID_L1004_Pro_Greet:
        case kSPCHLW_EventID_L1007_Pro_Grunt:
        case kSPCHLW_EventID_L1008_Pro_Hit_React:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_LivingWorld, 0, eventid), 1, pro_context);
            break;
        default:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_LivingWorld, 0, eventid), 2, char_type, id_context);
            break;
    }

    bool current_interruptable = false;
    int current_priority = 0;
    bool new_interrupt = false;
    int new_priority = 0;
    if (Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Characters))
    {
        CheckForInterruptLW(current_interruptable, current_priority, new_interrupt, new_priority, eventid);
        if (new_interrupt && current_interruptable && current_priority <= new_priority)
            Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Characters);
    }

    PedestrianSpeechIdent temp(pedestrianId, char_type, id_context, pro_context);
    mPedSpeechIdentBuffer[Utils::ConvertSpeechEventToIndex(eventid)].Add(temp);
}

/**
  \brief The voice of a pedestrian event: the first pedestrian remembered for the event with the
         matching character (or pro) whose state manager has a voice for it; it becomes the speaking
         pedestrian.
  \return The voice info, or NULL.
*/
// 0x828D2140
VoiceInfo *Sk8SpeechSystem::GetPedestrianVoiceInfo(SPCHType_LW_EventID eventid, SPCHLWType_CharType_Context char_type, SPCHLWType_Char_ID_Context char_id_context, CSTATEMGR_Pedestrian *stateptr, SPCHLWType_Pro_ID_ proid)
{
    VoiceInfo *pVoiceInfo = NULL;
    if (stateptr == NULL)
        return pVoiceInfo;

    SmallBuffer<PedestrianSpeechIdent> &idents = mPedSpeechIdentBuffer[Utils::ConvertSpeechEventToIndex(eventid)];
    int capacity = idents.Capacity();
    for (int i = 0; i < capacity; ++i)
    {
        if (idents[i].pedestrianId != 0 && idents[i].charType == char_type)
        {
            // Pros (crowd context) are told apart by pro, the others by character id.
            bool matches = false;
            if (char_type == kSPCHLW_CharType_Context_Crowd ? idents[i].proId == proid : idents[i].charId == char_id_context)
                matches = true;

            if (matches)
            {
                pVoiceInfo = stateptr->GetPedestrianVoiceInfoFromState(eventid, idents[i].pedestrianId, char_type, char_id_context, proid);
                if (pVoiceInfo != NULL)
                {
                    mPedestrianSpeechId = idents[i].pedestrianId;
                    return pVoiceInfo;
                }
            }
        }
    }
    return pVoiceInfo;
}

/**
  \brief The voice of a main cast event from the player's state manager (which sets the speaking
         skater).
*/
// 0x828C88E0
VoiceInfo *Sk8SpeechSystem::GetPlayerVoiceInfo(SPCHType_SK8_EventID eventid, SPCHSK8Type_Main_Cast_Context char_type, SPCHSK8Type_Char_ID_Context char_id_context, CSTATEMGR_Player *stateptr)
{
    if (stateptr != NULL)
        return stateptr->GetPlayerVoiceInfoFromState(eventid, char_type, char_id_context, mSpeakingSkater);
    return NULL;
}

/**
  \brief Adds the main cast event selected in the console (kSelectedMCSample, character, id and shop
         level) to SPCH with the debug voice.
*/
// 0x828F2A78
void Sk8SpeechSystem::DebugPlayMainCastSpeech()
{
    AudioSystemSingleton::Get().SetUseDebugVoiceInfo(true);

    // The console enumerations list the SPCH context bits in order (0 = invalid).
    int eventid = gMCSpeechEventArray[kSelectedMCSample];
    int charType = 1 << (kSelectedChar - 1);
    int charId = 1 << (kSelectedCharId - 1);
    int shopLevel = 1 << (kSelectedShopLevel - 1);

    switch (eventid)
    {
        case kSPCHSK8_EventID_P311_RaceFinish:
        case kSPCHSK8_EventID_P310_RaceStart:
        case kSPCHSK8_EventID_P312_UserPass:
        case kSPCHSK8_EventID_P313_IPPass:
        case kSPCHSK8_EventID_P314_IPCrash:
        case kSPCHSK8_EventID_P319_JamIPLandPos:
        case kSPCHSK8_EventID_P320_JamIPLandNeg:
        case kSPCHSK8_EventID_P322_JamUserLandNeg:
        case kSPCHSK8_EventID_P202_IPImpactReaction:
        case kSPCHSK8_EventID_P104_IPSpectateSlam:
        case kSPCHSK8_EventID_P101_SpectatePositive:
        case kSPCHSK8_EventID_P204_Gasp:
        case kSPCHSK8_EventID_P302_HeroAm:
        case kSPCHSK8_EventID_P303_HeroPro:
        case kSPCHSK8_EventID_P304_HeroIcon:
        case kSPCHSK8_EventID_P305_AntiAm:
        case kSPCHSK8_EventID_P306_AntiPro:
        case kSPCHSK8_EventID_P307_AntiIcon:
        case kSPCHSK8_EventID_P328_DRaceChat:
        case kSPCHSK8_EventID_P102_SpectateVeryPos:
        case kSPCHSK8_EventID_P210_HitGrunt:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 2, charType, charId);
            break;
        case kSPCHSK8_EventID_P600_ShopTalk:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 2, charType, shopLevel);
            break;
        default:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 1, charType);
            break;
    }

    CheckForInterrupt(eSpeechChannel_Main_Cast, eventid);
}

/**
  \brief Adds the camera man event selected in the console (kSelectedCMSample and its parameter:
         progression, character, chaser, spot or follow) to SPCH with the debug voice.
*/
// 0x828E4090
void Sk8SpeechSystem::DebugPlayCameraManSpeech()
{
    AudioSystemSingleton::Get().SetUseDebugVoiceInfo(true);

    int eventid = gCMSpeechEventArray[kSelectedCMSample];
    int progression = 1 << (kSelectedCMProgression - 1);
    int character = 1 << (kSelectedCMCharacter - 1);
    int chaser = 1 << (kSelectedCMChaser - 1);
    int spot = 1 << (kSelectedCMSpot - 1);
    int follow = 1 << (kSelectedCMFollow - 1);

    switch (eventid)
    {
        case kSPCH2_EventID_C0314_SKATE_PostWin:
        case kSPCH2_EventID_C0315_SKATE_PostLose:
        case kSPCH2_EventID_C1502_Pro_Greet:
        case kSPCH2_EventID_C0302_SKATE_Reveal:
        case kSPCH2_EventID_C1301_Photo_Success:
        case kSPCH2_EventID_C1302_photo_fail:
        case kSPCH2_EventID_C1501_Pro_Encounter:
        case kSPCH2_EventID_C2928_Leave_Photo_Chall:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, eventid), 1, character);
            break;
        case kSPCH2_EventID_C0605_Chase_Initiate:
        case kSPCH2_EventID_C0609_Chase_CatchPlayer:
        case kSPCH2_EventID_C0604_Chase_Warn:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, eventid), 1, chaser);
            break;
        case kSPCH2_EventID_C0702_LineIndicatorLow:
        case kSPCH2_EventID_C0705_TimeLimitWarning:
        case kSPCH2_EventID_C0816_Slam:
        case kSPCH2_EventID_C0817_HeadImpact:
        case kSPCH2_EventID_C0820_GroinImpact:
        case kSPCH2_EventID_C0835_ProlongedGameAbsence:
        case kSPCH2_EventID_C0708_FailTimeLimit:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, eventid), 1, progression);
            break;
        case kSPCH2_EventID_C1202_SpotOwned:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, eventid), 1, spot);
            break;
        case kSPCH2_EventID_C1401_Leader_Far:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, eventid), 1, follow);
            break;
        default:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, eventid), 0);
            break;
    }
}

/**
  \brief Adds the announcer event selected in the console (kSelectedANSample, character) to SPCH with
         the debug voice.
*/
// 0x828E4470
void Sk8SpeechSystem::DebugPlayAnnouncerSpeech()
{
    AudioSystemSingleton::Get().SetUseDebugVoiceInfo(true);

    int eventid = gANSpeechEventArray[kSelectedANSample];
    int character = 1 << (kSelectedANChar - 1);

    if (eventid == kSPCH3_EventID_A0210_47_ProSickTrick || eventid == kSPCH3_EventID_A0350_47_PipeLand || eventid == kSPCH3_EventID_A0401_46_NewLeader)
        gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_Announcer, 0, eventid), 1, character);
    else
        gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_Announcer, 0, eventid), 0);
}

/**
  \brief Adds the living world event selected in the console (kSelectedLWSample, character type, id,
         distance and pro) to SPCH with the debug voice.
*/
// 0x828F2F58
void Sk8SpeechSystem::DebugPlayLivingWorldSpeech()
{
    AudioSystemSingleton::Get().SetUseDebugVoiceInfo(true);

    int eventid = gSpeechEventArray[kSelectedLWSample];
    int charType = 1 << (kSelectedLWCharType - 1);
    int charId = 1 << (kSelectedLWContextId - 1);
    int distance = 1 << (kSelectedLWDistance - 1);
    int pro = 1 << (kSelectedLWProId - 1);

    switch (eventid)
    {
        case kSPCHLW_EventID_L102_SpectateVeryPositive:
        case kSPCHLW_EventID_L104_SpectateWipeout:
        case kSPCHLW_EventID_L202_HeavyImpactReaction:
        case kSPCHLW_EventID_L203_HeavyImpactConcern:
        case kSPCHLW_EventID_L501_Warn:
        case kSPCHLW_EventID_L601_1stWarning:
        case kSPCHLW_EventID_L603_StartChase:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_LivingWorld, 0, gSpeechEventArray[kSelectedLWSample]), 3, charType, charId, distance);
            break;
        case kSPCHLW_EventID_L1004_Pro_Greet:
        case kSPCHLW_EventID_L1007_Pro_Grunt:
        case kSPCHLW_EventID_L1008_Pro_Hit_React:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_LivingWorld, 0, gSpeechEventArray[kSelectedLWSample]), 1, pro);
            break;
        default:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_LivingWorld, 0, gSpeechEventArray[kSelectedLWSample]), 2, charType, charId);
            break;
    }

    CheckForInterrupt(eSpeechChannel_Living_World, eventid);
}

/**
  \brief Plays the NIS sample selected in the console (kSelectedNISChar, kSelectedNISSample) with the
         debug voice.
*/
// 0x828F7C48
void Sk8SpeechSystem::DebugPlayNISSpeech()
{
    AudioSystemSingleton::Get().SetUseDebugVoiceInfo(true);
    Sk8SpeechSystemSingleton::Get().PlayNISSpeech((eSk8Characters)(int)kSelectedNISChar, kSelectedNISSample);
}

/**
  \brief Runs a queued mission speech line: starts it once it is buffered (telling the challenges and
         the front end), ends it when it has finished (then plays an interrupting line that waited),
         or reports a line that could not be played as started and ended at once.
*/
// 0x828FB650
void Sk8SpeechSystem::UpdateMissionSpeech()
{
    if (mMissionSpeechStatus == eMissionSpeechStatus_Loading)
    {
        if (SpeechQueued(eSpeechInstance_Voices))
        {
            cMsgSpeechStarted message(mMissionSpeechCharacter, mMissionSpeechId);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(message);
            cMsgCallSpeechStarted feMsg(mScriptedMissionSpeechCharacter, mScriptedMissionSpeechId);
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(feMsg);

            StartQueuedSpeech(eSpeechInstance_Voices);
            QueueSpeech(eSpeechInstance_Voices, false);
            mMissionSpeechStatus = eMissionSpeechStatus_Playing;
        }
    }
    else if (mMissionSpeechStatus == eMissionSpeechStatus_Playing)
    {
        if (SpeechFinished(eSpeechInstance_Voices))
        {
            cMsgSpeechEnded message(mMissionSpeechCharacter, mMissionSpeechId);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(message);
            cMsgCallSpeechEnded feMsg(mScriptedMissionSpeechCharacter, mScriptedMissionSpeechId);
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(feMsg);

            ReleaseSpeech(eSpeechInstance_Voices);
            HoldOnFinish(eSpeechInstance_Voices, false);
            mMissionSpeechStatus = eMissionSpeechStatus_None;

            if (mInterrupting)
            {
                mInterrupting = false;
                PlayMissionSpeech(mInterruptingCharacter, mInterruptingId, 0);
            }
        }
    }
    else if (mbError)
    {
        // The line could not be played: the scripts still get its start and end.
        QueueSpeech(eSpeechInstance_Voices, false);
        HoldOnFinish(eSpeechInstance_Voices, false);

        cMsgSpeechStarted message1(mMissionSpeechCharacter, mMissionSpeechId);
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(message1);
        cMsgCallSpeechStarted feMsg1(mScriptedMissionSpeechCharacter, mScriptedMissionSpeechId);
        FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(feMsg1);

        cMsgSpeechEnded message2(mMissionSpeechCharacter, mMissionSpeechId);
        TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(message2);
        cMsgCallSpeechEnded feMsg2(mScriptedMissionSpeechCharacter, mScriptedMissionSpeechId);
        FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(feMsg2);

        mbError = false;
    }
}

/**
  \brief Loads nisresident.big, the NIS samples kept in memory, and indexes them: each member is named
         "CC_EEEE..." with the character's SED id (99: the post) and the event id.
*/
// 0x828E45B8
#line 1465
void Sk8SpeechSystem::LoadResidentData()
{
    pResidentData = (char *)FileLoaderSingleton::Get().SyncLoad("nisresident.big", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
    XCORE_ASSERT(pResidentData != 0);

    rw::core::Big residentBig(pResidentData, NULL);
    mNumNISSamples = residentBig.GetCount();
    pNISSamples = new (kMemCategory_Audio, "NISSamples", EA::Allocator::MEM_PERM) NISSample[mNumNISSamples];

    for (int i = 0; i < mNumNISSamples; ++i)
    {
        unsigned __int64 entryOffset = 0;
        unsigned __int64 entrySize = 0;
        void *dataPtr = NULL;
        int dataIndex = 0;
        residentBig.LocateEntry(NULL, i, &entryOffset, &entrySize, &dataPtr, &dataIndex);
        pNISSamples[i].pSnr = pResidentData + entryOffset;

        char temp[32];
        residentBig.GetName(i, temp);


        int length = strlen(temp);
        XCORE_ASSERT(length < 32);
        // The sample is played by its file name with the last letter of the extension changed to 's'.
        strcpy(&temp[length - 1], "s");
        strcpy(pNISSamples[i].filename, temp);

        temp[2] = '\0';
        int sedId = atoi(temp);
        if (sedId == NIS_POST_SED_ID)
        {
            pNISSamples[i].character = eSk8Character_Post;
        }
        else
        {
            for (int j = 0; j < arraysize(SED_IDMapping); ++j)
            {
                if (SED_IDMapping[j].SED_id == sedId)
                {
                    pNISSamples[i].character = SED_IDMapping[j].character;
                    break;
                }
            }
        }

        temp[7] = '\0';
        pNISSamples[i].event = atoi(&temp[3]);
    }
}

/**
  \brief Frees the resident NIS data and its index.
*/
// 0x828C8910
void Sk8SpeechSystem::CleanUpResidentData()
{
    delete[] pResidentData;
    pResidentData = NULL;
    delete[] pNISSamples;
    pNISSamples = NULL;
    mNumNISSamples = 0;
}

/**
  \brief Finds a resident NIS sample and shows (or caches) its subtitle.
  \param character       The speaker (the second photographer is Mike Hawk).
  \param event           The sample's event id.
  \param bCacheSubtitle  Keep the subtitle for later instead of showing it now.
  \return                The sample, or NULL.
*/
// 0x828D2318
NISSample *Sk8SpeechSystem::GetNISSample(eSk8Characters character, int event, bool bCacheSubtitle)
{
    if (character == eSk8Character_Photographer2)
        character = eSk8Character_MikeHawk;

    for (int i = 0; i < mNumNISSamples; ++i)
    {
        if (pNISSamples[i].character == character && pNISSamples[i].event == event)
        {
            ShowScriptedSubtitle(&pNISSamples[i], bCacheSubtitle);
            return &pNISSamples[i];
        }
    }
    return NULL;
}

/**
  \brief Shows the subtitle of a scripted sample ("SPEECH_SCRIPTED_" and the file name without its
         extension, upper case, hashed), or keeps it for later; the post has none.
*/
// 0x828C8978
#line 1553
void Sk8SpeechSystem::ShowScriptedSubtitle(NISSample *pSample, bool bCacheSubtitle)
{
    if (pSample->character == eSk8Character_Post)
    {
        mScriptedHash = 0;
        return;
    }

    char halString[256];
    char upperHalString[256];
    // The subtitle id is the hash of the upper case name.
    strcpy(halString, "SPEECH_SCRIPTED_");
    strcat(halString, pSample->filename);
    unsigned int halLength = strlen(halString);
    XCORE_ASSERT(halLength < xcore::kMaxFilenameSize);
    halString[halLength - 4] = '\0';
    rw::core::stdc::StringToUpperCase(upperHalString, halString);
    unsigned int hash = EA::Localizer::LocalizerManager::StringHash(upperHalString);

    if (bCacheSubtitle)
        mScriptedHash = hash;
    else
        ShowSubtitle(hash);
}

/**
  \brief Not implemented: never interrupts.
*/
// 0x828C8AE0
bool Sk8SpeechSystem::InterruptSpeech(eSk8Characters character, int id)
{
    return false;
}

/**
  \brief Not implemented.
*/
// 0x828C8AF0
void Sk8SpeechSystem::NoteSpeech(eSk8Characters character, int id)
{
}

/**
  \brief Returns whether any instance is actually playing speech on a channel.
*/
// 0x828C8AF8
bool Sk8SpeechSystem::IsPlayingSpeechOnChannel(eSpeechChannels channel)
{
    for (int instance = 0; instance < eSpeechInstance_Max; ++instance)
    {
        if (SpeechActuallyPlaying(instance) && GetPlayingChannel(instance) == channel)
            return true;
    }
    return false;
}

/**
  \brief Queues an NIS sample in a free NIS slot: on the post instance (after stopping the others) for
         the post, else on the characters instance, or the voices one when that is busy.
  \return The slot, or 2 when no slot is free or the sample is missing.
*/
// 0x828F32F0
int Sk8SpeechSystem::QueueNISSpeech(eSk8Characters character, int id)
{
    int instance;
    if (character == eSk8Character_Post)
    {
        StopSpeech(eSpeechInstance_Characters);
        StopSpeech(eSpeechInstance_Voices);
        instance = eSpeechInstance_Post;
    }
    else
    {
        instance = SpeechPlaying(eSpeechInstance_Characters) ? eSpeechInstance_Voices : eSpeechInstance_Characters;
    }

    int slot;
    for (slot = 0; slot < 2; ++slot)
    {
        if (playingNISSample[slot].character == eSk8Character_Max)
            break;
    }
    if (slot == 2)
        return 2;

    NISSample *pSample = GetNISSample(character, id, true);
    if (pSample == NULL)
        return 2;

    playingNISSample[slot].id = id;
    playingNISSample[slot].character = character;
    playingNISSample[slot].instance = (eSpeechInstances)instance;
    StopSpeech(instance);
    QueueSpeech(instance, true);
    PlayData(instance, pSample->pSnr, 0, pSample->filename, GetChannelFromCharacter(character), id);
    return slot;
}

/**
  \brief Returns whether a queued NIS sample is buffered (true when it is not queued at all).
*/
// 0x828F35A8
bool Sk8SpeechSystem::IsNISSpeechQueued(eSk8Characters character, int id)
{
    int slot;
    for (slot = 0; slot < 2; ++slot)
    {
        if (playingNISSample[slot].character == character && playingNISSample[slot].id == id)
            break;
    }
    if (slot == 2)
        return true;
    return SpeechQueued(playingNISSample[slot].instance);
}

/**
  \brief Starts an NIS sample (queuing it first when it is not queued) and shows its cached subtitle;
         the post can hold the background music back and mute its voice for the sample.
*/
// 0x828F3690
void Sk8SpeechSystem::PlayNISSpeech(eSk8Characters character, int id)
{
    int slot;
    for (slot = 0; slot < 2; ++slot)
    {
        if (playingNISSample[slot].character == character && playingNISSample[slot].id == id)
            break;
    }
    if (slot == 2)
    {
        slot = QueueNISSpeech(character, id);
        if (slot == 2)
            return;
    }

    StartQueuedSpeech(playingNISSample[slot].instance);
    QueueSpeech(playingNISSample[slot].instance, false);

    if (mScriptedHash != 0)
    {
        ShowSubtitle(mScriptedHash);
        mScriptedHash = 0;
    }

    if (character == eSk8Character_Post)
    {
        mbPlayingNISPost = true;

        // Some post samples have music of their own: hold the player's music back.
        bool withMusic = false;
        for (int i = 0; i < arraysize(cNISWithMusicInstruct); ++i)
        {
            if (id == cNISWithMusicInstruct[i])
                withMusic = true;
        }
        if (withMusic)
        {
            XMPOverrideBackgroundMusic();
            mbOverridingMusic = true;
        }

        if (id == NIS_POST_MUTED_ID)
        {
            DisableVolume(playingNISSample[slot].instance, true);
            mbDisablingVolume = true;
        }
    }
}

/**
  \brief Ends the NIS: starts what is still queued and stops it (the post keeps playing through a
         spot intro), and undoes the post's music hold and muting.
*/
// 0x828F38D0
void Sk8SpeechSystem::FinishNIS()
{
    for (int slot = 0; slot < 2; ++slot)
    {
        if (playingNISSample[slot].character != eSk8Character_Max)
        {
            StartQueuedSpeech(playingNISSample[slot].instance);
            QueueSpeech(playingNISSample[slot].instance, false);

            bool stop = true;
            if (AudioSystemSingleton::Get().GetCurrentSceneType() == Sk8::Scene::SCENE_TYPE_SPOT_INTRO && playingNISSample[slot].character != eSk8Character_Post)
                stop = false;
            if (stop)
                StopSpeech(playingNISSample[slot].instance);

            if (mbPlayingNISPost)
            {
                if (mbOverridingMusic)
                {
                    mXMPCount = NIS_MUSIC_RESTORE_FRAMES;
                    mbOverridingMusic = false;
                }
                if (mbDisablingVolume)
                {
                    DisableVolume(playingNISSample[slot].instance, false);
                    mbDisablingVolume = false;
                }
            }
            mbPlayingNISPost = false;
        }
    }
}

/**
  \brief Frees the NIS slots whose sample has finished (undoing the post's music hold and muting).
*/
// 0x828D23E8
void Sk8SpeechSystem::UpdatePlayingNISSpeech()
{
    for (int slot = 0; slot < 2; ++slot)
    {
        if (playingNISSample[slot].character != eSk8Character_Max && !SpeechPlaying(playingNISSample[slot].instance))
        {
            if (playingNISSample[slot].character == eSk8Character_Post)
            {
                if (mbPlayingNISPost)
                {
                    if (mbOverridingMusic)
                    {
                        mXMPCount = NIS_MUSIC_RESTORE_FRAMES;
                        mbOverridingMusic = false;
                    }
                    if (mbDisablingVolume)
                    {
                        DisableVolume(playingNISSample[slot].instance, false);
                        mbDisablingVolume = false;
                    }
                }
                mbPlayingNISPost = false;
            }

            QueueSpeech(playingNISSample[slot].instance, false);
            playingNISSample[slot].Reset();
        }
    }
}

// 0x828C8C00
int Sk8SpeechSystem::GetEventPriority(SpeechInstance *pInstance, int channel, unsigned short eventID)
{
    return SpeechSystem::GetEventPriority(pInstance, channel, eventID);
}

/**
  \brief Takes the tuning of a announcer event (its entry in the tuning table, else the default) as the
         current commentator tuning.
*/
// 0x828D2560
void Sk8SpeechSystem::UpdateTuning(SPCHType_3_EventID eventid)
{
    Attrib::Gen::aud_an_speechevent event_tuning;
    event_tuning.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mANSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mANSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            event_tuning.Change(mANSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    mCurrentTuningParams[1] = event_tuning.Params();
    mCurrentTuningParams[1].eventId = eventid;
}

/**
  \brief Takes the tuning of a camera man event (its entry in the tuning table, else the default) as the
         current commentator tuning.
*/
// 0x828D27A8
void Sk8SpeechSystem::UpdateTuning(SPCHType_2_EventID eventid)
{
    Attrib::Gen::aud_cm_speechevent event_tuning;
    event_tuning.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mCMSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mCMSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            event_tuning.Change(mCMSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    mCurrentTuningParams[1] = event_tuning.Params();
    mCurrentTuningParams[1].eventId = eventid;
}

/**
  \brief Takes the tuning of a main cast event (its entry in the tuning table, else the default) as the
         current character tuning.
*/
// 0x828D29F0
void Sk8SpeechSystem::UpdateTuning(SPCHType_SK8_EventID eventid)
{
    Attrib::Gen::aud_mc_speechevent event_tuning;
    event_tuning.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mMCSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mMCSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            event_tuning.Change(mMCSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    mCurrentTuningParams[0] = event_tuning.Params();
    mCurrentTuningParams[0].eventId = eventid;
}

/**
  \brief Takes the tuning of a living world event (its entry in the tuning table, else the default) as the
         current character tuning.
*/
// 0x828D2C38
void Sk8SpeechSystem::UpdateTuning(SPCHType_LW_EventID eventid)
{
    Attrib::Gen::aud_lw_speechevent event_tuning;
    event_tuning.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mLWSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mLWSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            event_tuning.Change(mLWSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    mCurrentTuningParams[0] = event_tuning.Params();
    mCurrentTuningParams[0].eventId = eventid;
}

/**
  \brief SpeechInstance callback before a sample plays: takes the event's tuning for its channel.
*/
// 0x828D2E80
void Sk8SpeechSystem::UpdateTuningData(int channel, unsigned short eventid)
{
    switch (channel)
    {
        case eSpeechChannel_Main_Cast:
            UpdateTuning((SPCHType_SK8_EventID)eventid);
            break;
        case eSpeechChannel_Living_World:
            UpdateTuning((SPCHType_LW_EventID)eventid);
            break;
        case eSpeechChannel_CameraMan:
            UpdateTuning((SPCHType_2_EventID)eventid);
            break;
        case eSpeechChannel_Announcer:
            UpdateTuning((SPCHType_3_EventID)eventid);
            break;
    }
}

/**
  \brief The delay before a sample of a channel starts: the current tuning's delay (characters for the
         main cast and living world, commentators for the camera man and announcer).
*/
// 0x828C8C08
float Sk8SpeechSystem::GetEventStartTime(int channel) const
{
    float delay = 0.0f;
    switch (channel)
    {
        case eSpeechChannel_Main_Cast:
        case eSpeechChannel_Living_World:
            delay = mCurrentTuningParams[0].Delay;
            break;
        case eSpeechChannel_CameraMan:
        case eSpeechChannel_Announcer:
            delay = mCurrentTuningParams[1].Delay;
            break;
    }
    return delay;
}

/**
  \brief Gets what decides whether a new living world event interrupts the character speech: whether the
         current speech may be interrupted and its priority, whether the new event interrupts and its
         priority.
*/
// 0x828D2EF0
void Sk8SpeechSystem::CheckForInterruptLW(bool &cur_interruptable, int &cur_priority, bool &new_interrupt, int &new_priority, int eventid) const
{
    Attrib::Gen::aud_lw_speechevent lw_speech_new_event_attrib;
    lw_speech_new_event_attrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mLWSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mLWSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            lw_speech_new_event_attrib.Change(mLWSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    cur_interruptable = mCurrentTuningParams[0].Interruptable;
    cur_priority = mCurrentTuningParams[0].Priority;
    new_interrupt = lw_speech_new_event_attrib.Params().Interrupt;
    new_priority = lw_speech_new_event_attrib.Params().Priority;
}

/**
  \brief Gets what decides whether a new main cast event interrupts the character speech: whether the
         current speech may be interrupted and its priority, whether the new event interrupts and its
         priority.
*/
// 0x828D3150
void Sk8SpeechSystem::CheckForInterruptMC(bool &cur_interruptable, int &cur_priority, bool &new_interrupt, int &new_priority, int eventid) const
{
    Attrib::Gen::aud_mc_speechevent mc_speech_new_event_attrib;
    mc_speech_new_event_attrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mMCSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mMCSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            mc_speech_new_event_attrib.Change(mMCSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    cur_interruptable = mCurrentTuningParams[0].Interruptable;
    cur_priority = mCurrentTuningParams[0].Priority;
    new_interrupt = mc_speech_new_event_attrib.Params().Interrupt;
    new_priority = mc_speech_new_event_attrib.Params().Priority;
}

/**
  \brief Stops the speech an event of a channel interrupts: main cast and living world events interrupt
         the character speech when both tunings allow it and the new event's priority is not lower.
         (Announcer events never interrupt: nothing reads their tuning here.)
*/
// 0x828E48D8
void Sk8SpeechSystem::CheckForInterrupt(eSpeechChannels channel, int eventid) const
{
    bool current_interruptable = false;
    int current_priority = 0;
    bool new_interrupt = false;
    int new_priority = 0;

    int instance;
    if (channel == eSpeechChannel_Main_Cast)
    {
        if (!Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Characters))
            return;
        instance = eSpeechInstance_Characters;
        CheckForInterruptMC(current_interruptable, current_priority, new_interrupt, new_priority, eventid);
    }
    else if (channel == eSpeechChannel_Living_World)
    {
        if (!Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Characters))
            return;
        instance = eSpeechInstance_Characters;
        CheckForInterruptLW(current_interruptable, current_priority, new_interrupt, new_priority, eventid);
    }
    else if (channel == eSpeechChannel_Announcer)
    {
        if (!Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Voices))
            return;
        instance = eSpeechInstance_Voices;
    }
    else
    {
        return;
    }

    if (new_interrupt && current_interruptable && current_priority <= new_priority)
        Sk8SpeechSystemSingleton::Get().StopSpeech(instance);
}

/**
  \brief Stops the speech of every instance.
*/
// 0x828E4AC8
void Sk8SpeechSystem::StopAllSpeech()
{
    for (int instance = 0; instance < eSpeechInstance_Max; ++instance)
        StopSpeech(instance);
}

/**
  \brief Stops the speech of a channel: main cast and living world speech plays on the characters
         instance (or the voices one when the characters instance is idle), camera man and announcer
         speech on the voices instance.
*/
// 0x828E4BB8
void Sk8SpeechSystem::StopSpeechByChannel(eSpeechChannels channel) const
{
    switch (channel)
    {
        case eSpeechChannel_Main_Cast:
        case eSpeechChannel_Living_World:
            if (Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Characters))
            {
                Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Characters);
                break;
            }
            // Falls through: the line may be playing on the voices instance.
        case eSpeechChannel_CameraMan:
        case eSpeechChannel_Announcer:
            if (Sk8SpeechSystemSingleton::Get().SpeechPlaying(eSpeechInstance_Voices))
                Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Voices);
            break;
    }
}

/**
  \brief Rolls whether an event with a frequency (0 to 100) plays: in 0.1 steps, and always at 99.9.
*/
// 0x828C8C68
bool Sk8SpeechSystem::ShouldPlayEvent(float frequency)
{
    float roll = (rw::math::Random() % 1000) * 0.1f;
    if (roll < frequency)
        return true;
    if (roll >= 99.9f)
        return true;
    return false;
}

/**
  \brief Adds an announcer event to SPCH (unless online, if its tuning's frequency lets it play);
         leaderboard and round end events cut off the voices instance first, and the event interrupts
         the commentator speech when both tunings allow it and its priority is higher.
  \param id       The event.
  \param char_id  The character the event names (sick trick, pipe landing, new leader).
*/
// 0x828F3AC0
void Sk8SpeechSystem::PlayAnnouncerSpeech(SPCHType_3_EventID id, SPCH3Type_Char_ID char_id)
{
    if (!kEnableANSpeech || AudioSystemSingleton::Get().GetIsOnline())
        return;

    Attrib::Gen::aud_an_speechevent an_speech_new_event_attrib;
    an_speech_new_event_attrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mANSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mANSpeechAttrib.Event_Tuning(i).SpeechEvent == id)
        {
            an_speech_new_event_attrib.Change(mANSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    if (!ShouldPlayEvent(an_speech_new_event_attrib.Params().Frequency))
        return;

    switch (id)
    {
        case kSPCH3_EventID_A0105_47_Leaderboard_NewLeader:
        case kSPCH3_EventID_A0106_47_Leaderboard_NoNewLead:
        case kSPCH3_EventID_A0204_47_TimeUpLeaderbaord:
        case kSPCH3_EventID_A0111_47_Leaderboard:
        case kSPCH3_EventID_A0410_46_1stRoundTimeUp:
        case kSPCH3_EventID_A0411_46_RoundXTimeUp:
        case kSPCH3_EventID_A0412_46_LastRoundPlayerLose:
        case kSPCH3_EventID_A0413_46_LastRoundPlayerWin:
        case kSPCH3_EventID_A0415_46_Disqualified:
            Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Voices);
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_Announcer, 0, id), 0);
            break;
        case kSPCH3_EventID_A0210_47_ProSickTrick:
        case kSPCH3_EventID_A0350_47_PipeLand:
        case kSPCH3_EventID_A0401_46_NewLeader:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_Announcer, 0, id), 1, char_id);
            break;
        default:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_Announcer, 0, id), 0);
            break;
    }

    AnnouncerSpeechEventPlayed(id);

    float current_interruptable = mCurrentTuningParams[1].Interruptable;
    float current_priority = mCurrentTuningParams[1].Priority;
    float new_interrupt = an_speech_new_event_attrib.Params().Interrupt;
    if (new_interrupt != 0.0f && current_interruptable != 0.0f && current_priority < an_speech_new_event_attrib.Params().Priority)
        Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Voices);
}

/**
  \brief In the street skating, jam and best trick contests the announcer comments when the lead has
         not changed for a while: counts the time since the last such comment while timed comments
         may play.
*/
// 0x828F4100
void Sk8SpeechSystem::CheckForTimedEvents(float dt)
{
    bool timedEvents = false;
    Sk8::Challenge::eChallengeTypes challengeType = AudioSystemSingleton::Get().GetCurrentChallengeType();
    if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
    {
        timedEvents = true;
        if (mSpeechDeltaTime > mANSpeechAttrib.XGames_NoLeadChange_Time())
        {
            if (AudioSystemSingleton::Get().CanPlayTimedSpeechEvents())
                Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0208_47_NoLeadChange_Idle, kSPCH3_Invalid_Char_ID);
            mSpeechDeltaTime = 0.0f;
        }
    }
    else if (challengeType == Sk8::Challenge::eChallengeTypes_Jam || challengeType == Sk8::Challenge::eChallengeTypes_BestTrick)
    {
        timedEvents = true;
        if (mSpeechDeltaTime > mANSpeechAttrib.Contest_NoLeadChange_Time())
        {
            if (AudioSystemSingleton::Get().CanPlayTimedSpeechEvents())
                Sk8SpeechSystemSingleton::Get().PlayAnnouncerSpeech(kSPCH3_EventID_A0404_46_NoNewLeaderComments, kSPCH3_Invalid_Char_ID);
            mSpeechDeltaTime = 0.0f;
        }
    }

    if (timedEvents)
    {
        if (AudioSystemSingleton::Get().CanPlayTimedSpeechEvents())
            mSpeechDeltaTime += dt;
    }
    else
    {
        mSpeechDeltaTime = 0.0f;
    }
}

/**
  \brief Restarts the no-lead-change timer when the announcer has commented on the round or the
         leader in a contest.
*/
// 0x828E4D70
void Sk8SpeechSystem::AnnouncerSpeechEventPlayed(SPCHType_3_EventID id)
{
    Sk8::Challenge::eChallengeTypes challengeType = AudioSystemSingleton::Get().GetCurrentChallengeType();
    if (challengeType == Sk8::Challenge::eChallengeTypes_Jam || challengeType == Sk8::Challenge::eChallengeTypes_BestTrick)
    {
        if (id == kSPCH3_EventID_A0410_46_1stRoundTimeUp || id == kSPCH3_EventID_A0411_46_RoundXTimeUp
            || id == kSPCH3_EventID_A0400_46_RoundStarts || id == kSPCH3_EventID_A0401_46_NewLeader)
            mSpeechDeltaTime = 0.0f;
    }
    else if (challengeType == Sk8::Challenge::eChallengeTypes_StreetSkating)
    {
        if (id == kSPCH3_EventID_A0202_47_NewLeader || id == kSPCH3_EventID_A0207_47_FinalRoundStart
            || id == kSPCH3_EventID_A0111_47_Leaderboard || id == kSPCH3_EventID_A0105_47_Leaderboard_NewLeader
            || id == kSPCH3_EventID_A0106_47_Leaderboard_NoNewLead || id == kSPCH3_EventID_A0209_47_Street_PlyrWin
            || id == kSPCH3_EventID_A0304_47_PlayerFinalRoundStart)
            mSpeechDeltaTime = 0.0f;
    }
}

/**
  \brief Adds a camera man event to SPCH in career and tutorial games (if its tuning's frequency lets
         it play). A reminder that comes while the voices instance plays is cached and played when that
         speech ends; the event interrupts the commentator speech when both tunings allow it and its
         priority is higher.
  \param id     The event.
  \param param  The event's context: character, chaser, spot or follow bits (progression events take
                the player's rank instead).
*/
// 0x828E4E70
void Sk8SpeechSystem::PlayCameraManSpeech(SPCHType_2_EventID id, int param)
{
    if (!kEnableCMSpeech || AudioSystemSingleton::Get().GetIsOnline())
        return;
    if (!AudioSystemSingleton::Get().GetIsCareerMode() && !AudioSystemSingleton::Get().GetIsTutorialMode())
        return;

    if (SpeechPlaying(eSpeechInstance_Voices)
        && (id == kSPCH2_EventID_C2908_Regs_Go || id == kSPCH2_EventID_C2912_PoolMike || id == kSPCH2_EventID_C2937_Pool_Duff
            || id == kSPCH2_EventID_C2936_Pool_Ratt || id == kSPCH2_EventID_C2916_Pool_2 || id == kSPCH2_EventID_C2905_FilmRemind))
    {
        // Played once the voices instance is done (CheckForCachedEvent), unless it was cached already.
        if (!SetCachedEvent(tCachedSpeechEvent(eSk8Character_CameraMan, id, 0), eSpeechInstance_Voices))
            return;
    }

    Attrib::Gen::aud_cm_speechevent cm_speech_new_event_attrib;
    cm_speech_new_event_attrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mCMSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mCMSpeechAttrib.Event_Tuning(i).SpeechEvent == id)
        {
            cm_speech_new_event_attrib.Change(mCMSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    if (!ShouldPlayEvent(cm_speech_new_event_attrib.Params().Frequency))
        return;

    switch (id)
    {
        case kSPCH2_EventID_C0314_SKATE_PostWin:
            if (param == 0)
                param = kSPCH2_Char_ID__Shingo;
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, id), 1, param);
            break;
        case kSPCH2_EventID_C0315_SKATE_PostLose:
        case kSPCH2_EventID_C0605_Chase_Initiate:
        case kSPCH2_EventID_C0609_Chase_CatchPlayer:
        case kSPCH2_EventID_C1502_Pro_Greet:
        case kSPCH2_EventID_C0302_SKATE_Reveal:
        case kSPCH2_EventID_C1301_Photo_Success:
        case kSPCH2_EventID_C1302_photo_fail:
        case kSPCH2_EventID_C1501_Pro_Encounter:
        case kSPCH2_EventID_C2928_Leave_Photo_Chall:
        case kSPCH2_EventID_C0604_Chase_Warn:
        case kSPCH2_EventID_C1202_SpotOwned:
        case kSPCH2_EventID_C1401_Leader_Far:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, id), 1, param);
            break;
        case kSPCH2_EventID_C0702_LineIndicatorLow:
        case kSPCH2_EventID_C0705_TimeLimitWarning:
        case kSPCH2_EventID_C0816_Slam:
        case kSPCH2_EventID_C0817_HeadImpact:
        case kSPCH2_EventID_C0820_GroinImpact:
        case kSPCH2_EventID_C0835_ProlongedGameAbsence:
        case kSPCH2_EventID_C0708_FailTimeLimit:
        {
            // The player's progression (the higher of the hero and anti-hero ranks) selects the lines
            // of that progression and the ones below.
            Sk8::BE::ProfileBackEnd::eProgressionRank rank = AudioSystemSingleton::Get().GetAntiHeroRanking();
            if (AudioSystemSingleton::Get().GetHeroRanking() > rank)
                rank = AudioSystemSingleton::Get().GetHeroRanking();
            int progression = 1 << rank;
            if (progression >= kSPCH2_Cam_Progression_Pro)
                progression = kSPCH2_Cam_Progression_Unknown | kSPCH2_Cam_Progression_Amateur | kSPCH2_Cam_Progression_Pro;
            else if (progression == kSPCH2_Cam_Progression_Amateur)
                progression = kSPCH2_Cam_Progression_Unknown | kSPCH2_Cam_Progression_Amateur;
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, id), 1, progression);
            break;
        }
        default:
            if (id == kSPCH2_EventID_C0710_SuccessToss)
                Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Voices);
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_CameraMan, 0, id), 0);
            break;
    }

    float current_interruptable = mCurrentTuningParams[1].Interruptable;
    float current_priority = mCurrentTuningParams[1].Priority;
    float new_interrupt = cm_speech_new_event_attrib.Params().Interrupt;
    if (new_interrupt != 0.0f && current_interruptable != 0.0f && current_priority < cm_speech_new_event_attrib.Params().Priority)
        Sk8SpeechSystemSingleton::Get().StopSpeech(eSpeechInstance_Voices);
}

/**
  \brief Plays a main cast character's shop talk (with the default voice) and watches for its end.
*/
// 0x828F4368
void Sk8SpeechSystem::PlayShopTalkSpeech(SPCHSK8Type_Main_Cast_Context main_Cast_Context, SPCHSK8Type_ShopTalklevel_Context shopTalklevel_Context)
{
    SetMonitoredEvent(kSPCHSK8_EventID_P600_ShopTalk);
    AudioSystemSingleton::Get().SetUseDefaultVoiceInfo(true);
    mbShopTalkTriggered = true;
    PlayMainCastSpeech(kSPCHSK8_EventID_P600_ShopTalk, main_Cast_Context, kSPCHSK8_Invalid_Char_ID_Context, shopTalklevel_Context, false);
}

/**
  \brief A speech event has ended: reports the watched event (shop talk to the front end, mission
         speech to the challenges and the front end), clears the pro and shop talk flags of the
         characters instance, and plays or drops the event cached for the instance.
*/
// 0x828F4418
void Sk8SpeechSystem::EventFinished(unsigned short eventid, int instance)
{
    if (eventid == GetMonitoredEvent())
    {
        if (eventid == kSPCHSK8_EventID_P600_ShopTalk)
        {
            cMsgShopSpeechEnded msg;
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
        }
        else if (eventid != 0)
        {
            cMsgSpeechEnded message(mMissionSpeechCharacter, mMissionSpeechId);
            TheSimulation::Get().GetChallengeSys().GetBroadcaster().SendMsg(message);
            cMsgCallSpeechEnded feMsg(mScriptedMissionSpeechCharacter, mScriptedMissionSpeechId);
            FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(feMsg);
        }
        SetMonitoredEvent(0);
    }

    if (mbUsingProVO && instance == eSpeechInstance_Characters)
        mbUsingProVO = false;
    if (mbShopTalkTriggered && instance == eSpeechInstance_Characters)
        mbShopTalkTriggered = false;

    CheckForCachedEvent((eSpeechInstances)instance, eventid);
}

/**
  \brief A speech event was stopped: clears the pro and shop talk flags of the characters instance.
*/
// 0x828C8D18
void Sk8SpeechSystem::EventStopped(unsigned short eventid, int instance)
{
    if (mbUsingProVO && instance == eSpeechInstance_Characters)
        mbUsingProVO = false;
    if (mbShopTalkTriggered && instance == eSpeechInstance_Characters)
        mbShopTalkTriggered = false;
}

/**
  \brief Forgets the events cached for every instance.
*/
// 0x828C8D60
void Sk8SpeechSystem::ResetAllCachedEvents()
{
    for (int i = 0; i < eSpeechInstance_Max; ++i)
        mCachedEvents[i].Reset();
}

/**
  \brief An instance's speech has finished: drops the instance's cached event when it was that one,
         else plays a cached camera man event.
*/
// 0x828E5690
void Sk8SpeechSystem::CheckForCachedEvent(eSpeechInstances instance, int finishedSedEvent)
{
    if (mCachedEvents[instance].sedEventId == 0)
        return;

    if (mCachedEvents[instance].sedEventId == finishedSedEvent)
        mCachedEvents[instance].Reset();
    else if (mCachedEvents[instance].character == eSk8Character_CameraMan)
        PlayCameraManSpeech((SPCHType_2_EventID)mCachedEvents[instance].sedEventId, mCachedEvents[instance].param);
}

/**
  \brief Adds a main cast event to SPCH (if its tuning's frequency lets it play): with the character
         and id, or the shop talk level, some events with the default voice, some choosing one of two
         S.K.A.T.E. lines at random; then interrupts the character speech when the tuning allows.
  \param eventid                The event.
  \param char_type              The character.
  \param char_id_context        The character id.
  \param shopTalklevel_Context  The shop talk level (shop talk).
  \param mustPlaySpeech         Stop the character speech for it.
*/
// 0x828E5710
void Sk8SpeechSystem::PlayMainCastSpeech(SPCHType_SK8_EventID eventid, SPCHSK8Type_Main_Cast_Context char_type, SPCHSK8Type_Char_ID_Context char_id_context, SPCHSK8Type_ShopTalklevel_Context shopTalklevel_Context, bool mustPlaySpeech)
{
    if (!kEnableMCSpeech)
        return;

    Attrib::Gen::aud_mc_speechevent mc_speech_new_event_attrib;
    mc_speech_new_event_attrib.Change(SPEECH_TUNING_DEFAULT_KEY);
    for (unsigned int i = 0; i < mMCSpeechAttrib.Num_Event_Tuning(); ++i)
    {
        if (mMCSpeechAttrib.Event_Tuning(i).SpeechEvent == eventid)
        {
            mc_speech_new_event_attrib.Change(mMCSpeechAttrib.Event_Tuning(i).TuningParameters.GetCollectionKey());
            break;
        }
    }

    if (!ShouldPlayEvent(mc_speech_new_event_attrib.Params().Frequency))
        return;

    switch (eventid)
    {
        case kSPCHSK8_EventID_P311_RaceFinish:
            AudioSystemSingleton::Get().SetUseDefaultVoiceInfo(true);
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 2, char_type, char_id_context);
            break;
        case kSPCHSK8_EventID_P600_ShopTalk:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 2, char_type, shopTalklevel_Context);
            break;
        case kSPCHSK8_EventID_P312_UserPass:
        case kSPCHSK8_EventID_P313_IPPass:
            StopSpeech(eSpeechInstance_Characters);
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 2, char_type, char_id_context);
            break;
        case kSPCHSK8_EventID_P104_IPSpectateSlam:
            if (AudioSystemSingleton::Get().GetCurrentChallengeType() == Sk8::Challenge::eChallengeTypes_SKATE)
                StopSpeech(eSpeechInstance_Characters);
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 2, char_type, char_id_context);
            break;
        case kSPCHSK8_EventID_P310_RaceStart:
        case kSPCHSK8_EventID_P314_IPCrash:
        case kSPCHSK8_EventID_P319_JamIPLandPos:
        case kSPCHSK8_EventID_P320_JamIPLandNeg:
        case kSPCHSK8_EventID_P322_JamUserLandNeg:
        case kSPCHSK8_EventID_P202_IPImpactReaction:
        case kSPCHSK8_EventID_P101_SpectatePositive:
        case kSPCHSK8_EventID_P204_Gasp:
        case kSPCHSK8_EventID_P302_HeroAm:
        case kSPCHSK8_EventID_P303_HeroPro:
        case kSPCHSK8_EventID_P304_HeroIcon:
        case kSPCHSK8_EventID_P305_AntiAm:
        case kSPCHSK8_EventID_P306_AntiPro:
        case kSPCHSK8_EventID_P307_AntiIcon:
        case kSPCHSK8_EventID_P328_DRaceChat:
        case kSPCHSK8_EventID_P102_SpectateVeryPos:
        case kSPCHSK8_EventID_P210_HitGrunt:
            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 2, char_type, char_id_context);
            break;
        default:
            // The S.K.A.T.E. reactions pick one of two lines.
            if (eventid == kSPCHSK8_EventID_P415_SKATE_IPGenPos || eventid == kSPCHSK8_EventID_P417_SKATE_IPVeryPos)
                eventid = (rw::math::Random() & 1) ? kSPCHSK8_EventID_P415_SKATE_IPGenPos : kSPCHSK8_EventID_P417_SKATE_IPVeryPos;
            else if (eventid == kSPCHSK8_EventID_P411_SKATE_UserVeryPos || eventid == kSPCHSK8_EventID_P410_SKATE_UserTrkPos)
                eventid = (rw::math::Random() & 1) ? kSPCHSK8_EventID_P410_SKATE_UserTrkPos : kSPCHSK8_EventID_P411_SKATE_UserVeryPos;

            if (eventid == kSPCHSK8_EventID_P405_SKATE_UserWin || eventid == kSPCHSK8_EventID_P406_SKATE_UserLose
                || eventid == kSPCHSK8_EventID_P315_IPwin || eventid == kSPCHSK8_EventID_P316_UserWin
                || eventid == kSPCHSK8_EventID_P205_ProChallComplete)
                AudioSystemSingleton::Get().SetUseDefaultVoiceInfo(true);

            gSPCH_AddEvent(SPCH_MakeEventSpec(kSPCHProject_MainCast, 0, eventid), 1, char_type);
            break;
    }

    if (mustPlaySpeech)
        StopSpeech(eSpeechInstance_Characters);

    CheckForInterrupt(eSpeechChannel_Main_Cast, eventid);
}

/**
  \brief Loads the subtitle tables (.hla) of the current language for the living world, main cast,
         announcer and camera man speech: a value count, then the values.
*/
// 0x828E6080
void Sk8SpeechSystem::LoadHALData()
{
    if (Sk8::FE::LanguageManager::GetCurrentLanguage() == Sk8::FE::LanguageManager::eLANGUAGE_FRENCH)
    {
        mpLWHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/french/frenchSk8LWHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpMCHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/french/frenchSk8MCHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpAnnHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/french/frenchSk8AnnHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpCMHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/french/frenchSk8CMHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
    }
    else if (Sk8::FE::LanguageManager::GetCurrentLanguage() == Sk8::FE::LanguageManager::eLANGUAGE_GERMAN)
    {
        mpLWHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/german/germanSk8LWHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpMCHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/german/germanSk8MCHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpAnnHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/german/germanSk8AnnHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpCMHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/german/germanSk8CMHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
    }
    else
    {
        mpLWHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/english/englishSk8LWHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpMCHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/english/englishSk8MCHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpAnnHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/english/englishSk8AnnHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
        mpCMHALData = (char *)FileLoaderSingleton::Get().SyncLoad("data\\audio/english/englishSk8CMHals.hla", NULL, EA::Allocator::MEM_PERM, 16, AudioCoreSingleton::Get().GetAudioAllocator());
    }

    // The tables are words in the data's native order (little-endian on PC: the converter, fmt_aud_spch.cpp).

    mNumLWValues = *(unsigned int *)mpLWHALData;
    mpLWHALArray = (unsigned int *)mpLWHALData + 1;
    mNumMCValues = *(unsigned int *)mpMCHALData;
    mpMCHALArray = (unsigned int *)mpMCHALData + 1;
    mNumAnnValues = *(unsigned int *)mpAnnHALData;
    mpAnnHALArray = (unsigned int *)mpAnnHALData + 1;
    mNumCMValues = *(unsigned int *)mpCMHALData;
    mpCMHALArray = (unsigned int *)mpCMHALData + 1;
}

/**
  \brief Frees the subtitle tables.
*/
// 0x828C8DA0
void Sk8SpeechSystem::UnloadHALData()
{
    if (mpLWHALData != NULL)
    {
        delete[] mpLWHALData;
        mpLWHALData = NULL;
        mNumLWValues = 0;
        mpLWHALArray = NULL;
    }
    if (mpMCHALData != NULL)
    {
        delete[] mpMCHALData;
        mpMCHALData = NULL;
        mNumMCValues = 0;
        mpMCHALArray = NULL;
    }
    if (mpAnnHALData != NULL)
    {
        delete[] mpAnnHALData;
        mpAnnHALData = NULL;
        mNumAnnValues = 0;
        mpAnnHALArray = NULL;
    }
    if (mpCMHALData != NULL)
    {
        delete[] mpCMHALData;
        mpCMHALData = NULL;
        mNumCMValues = 0;
        mpCMHALArray = NULL;
    }
}

/**
  \brief Finds the subtitle of a sample in its channel's subtitle table, by the hash of the bank file
         name (without extension and "_eng") and the sample's index; living world banks have subtitles
         only when their name has "_SUB".
  \return true and subtitleID set when the sample has one.
*/
// 0x828C8E70
bool Sk8SpeechSystem::CheckForSubtitles(int channel, char *pFilename, int sampleIndex, unsigned int &subtitleID)
{
    if (channel == eSpeechChannel_Living_World && strstr(pFilename, "_SUB") == NULL)
        return false;

    char bank[256];
    strcpy(bank, pFilename);
    bank[strlen(bank) - 4] = '\0';
    char *language = strstr(bank, "_eng");
    if (language != NULL)
        *language = '\0';
    unsigned int bankHash = EA::Localizer::LocalizerManager::StringHash(bank);

    unsigned int *halArray = mpLWHALArray;
    unsigned int numValues = mNumLWValues;
    if (channel == eSpeechChannel_Main_Cast)
    {
        halArray = mpMCHALArray;
        numValues = mNumMCValues;
    }
    else if (channel == eSpeechChannel_Announcer)
    {
        halArray = mpAnnHALArray;
        numValues = mNumAnnValues;
    }
    else if (channel == eSpeechChannel_CameraMan)
    {
        halArray = mpCMHALArray;
        numValues = mNumCMValues;
    }

    // Each bank: its name hash, its sample count, a word, then three words per sample (the third
    // is the subtitle id).
    for (unsigned int i = 0; i < numValues; i += 3 * (halArray[i + 1] + 1))
    {
        if (halArray[i] == bankHash)
        {
            if (sampleIndex >= (int)halArray[i + 1])
                return false;
            subtitleID = halArray[i + 3 * sampleIndex + 5];
#line 2891
            XCORE_PRINT("AudioSpeech", "[AUDIOSPEECH] Speech Subtitle = %d\n", subtitleID);
            return true;
        }
    }
    return false;
}

/**
  \brief Tells the front end to show a subtitle.
*/
// 0x828F46A0
void Sk8SpeechSystem::ShowSubtitle(unsigned int subtitleID)
{
    cMsgSetSubtitle msg(subtitleID);
    FrontEndManagerSingleton::Instance().GetBroadcaster().SendMsg(msg);
}

/**
  \brief The post instance's voice is 6-channel, the others are stereo.
*/
// 0x828C9078
eVoiceStyle Sk8SpeechSystem::GetVoiceStyle(int instance)
{
    return instance == eSpeechInstance_Post ? eVoiceStyle_6Channel : eVoiceStyle_Stereo;
}

/**
  \brief Makes the announcer's arena voice: a sub mix the announcer speech is sent to (in the X Games
         arena), its gain, a delay (the arena echo), a panner turned to the rear and the send to the
         mastering sub mix.
*/
// 0x828E6728
void Sk8SpeechSystem::CreateSpecialAnnouncerVoice()
{
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    AudioCoreSingleton::Get().GetPlugInRegistry()->RegisterPlugInRunTime(rw::audio::core::Delay::GetPlugInDescRunTime());
    rw::audio::core::PlugInDescRunTime *subMixHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::SubMix::GUID);
    rw::audio::core::PlugInDescRunTime *gainHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Gain::GUID);
    rw::audio::core::PlugInDescRunTime *delayHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Delay::GUID);
    rw::audio::core::PlugInDescRunTime *panHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Pan2D1::GUID);
    rw::audio::core::PlugInDescRunTime *sendHandle = AudioCoreSingleton::Get().GetPlugInRegistry()->GetPlugInHandle(rw::audio::core::Send::GUID);

    rw::audio::core::SubMix::ConstructorParams subMixConstructorParams;
    subMixConstructorParams.pName = "Announcer";
    rw::audio::core::Delay::ConstructorParams delayConstructorParams;
    delayConstructorParams.maxDelaySeconds = ANNOUNCER_MAX_DELAY;

    rw::audio::core::PlugInConfig AnnouncerSubVoiceConfig[kAnnouncerNumPlugIns];
    AnnouncerSubVoiceConfig[kAnnouncerSubMix].plugInHandle = subMixHandle;
    AnnouncerSubVoiceConfig[kAnnouncerSubMix].pConstructorParams = &subMixConstructorParams;
    AnnouncerSubVoiceConfig[kAnnouncerSubMix].outputChannels = 2;
    AnnouncerSubVoiceConfig[kAnnouncerGain].plugInHandle = gainHandle;
    AnnouncerSubVoiceConfig[kAnnouncerGain].pConstructorParams = NULL;
    AnnouncerSubVoiceConfig[kAnnouncerGain].outputChannels = 2;
    AnnouncerSubVoiceConfig[kAnnouncerDelay].plugInHandle = delayHandle;
    AnnouncerSubVoiceConfig[kAnnouncerDelay].pConstructorParams = &delayConstructorParams;
    AnnouncerSubVoiceConfig[kAnnouncerDelay].outputChannels = 2;
    AnnouncerSubVoiceConfig[kAnnouncerPanner].plugInHandle = panHandle;
    AnnouncerSubVoiceConfig[kAnnouncerPanner].pConstructorParams = NULL;
    AnnouncerSubVoiceConfig[kAnnouncerPanner].outputChannels = 6;
    AnnouncerSubVoiceConfig[kAnnouncerSend].plugInHandle = sendHandle;
    AnnouncerSubVoiceConfig[kAnnouncerSend].pConstructorParams = NULL;
    AnnouncerSubVoiceConfig[kAnnouncerSend].outputChannels = 6;
    pAnnouncerVoice = rw::audio::core::Voice::CreateInstance(ANNOUNCER_PROCESSING_STAGE, kAnnouncerNumPlugIns, AnnouncerSubVoiceConfig, &pAnnouncerVoicePlugInPtrs, rw::audio::core::System::GetInstance());

    pAnnouncerVoicePlugInPtrs[kAnnouncerGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, GlobalAttributeCollectionSingleton::Get().aud_speech_default->Announcer_Rear_Volume());

    rw::audio::core::Send::ConnectByPointerParams connectByPointerParams;
    connectByPointerParams.pSubMix = AudioCoreSingleton::Get().GetMasterSubMix();
    pAnnouncerVoicePlugInPtrs[kAnnouncerSend]->Event(rw::audio::core::Send::EVENT_CONNECTBYPOINTER, &connectByPointerParams);

    // The delay time is in milliseconds.
    pAnnouncerVoicePlugInPtrs[kAnnouncerDelay]->SetAttribute(rw::audio::core::Delay::ATTRIBUTE_SETDELAYTIME, GlobalAttributeCollectionSingleton::Get().aud_speech_default->Announcer_Delay_Time() * 0.001f);
    pAnnouncerVoicePlugInPtrs[kAnnouncerPanner]->SetAttribute(rw::audio::core::Pan2D1::ATTRIBUTE_SETPANANGLE, ANNOUNCER_PAN_ANGLE);
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief Per frame: the arena voice's volume from the tuning.
*/
// 0x828E6BC0
void Sk8SpeechSystem::UpdateAnnouncerVoice()
{
    AudioCoreSingleton::Get().GetSystemPointer()->Lock();
    pAnnouncerVoicePlugInPtrs[kAnnouncerGain]->SetAttribute(rw::audio::core::Gain::ATTRIBUTE_SETGAIN, GlobalAttributeCollectionSingleton::Get().aud_speech_default->Announcer_Rear_Volume());
    AudioCoreSingleton::Get().GetSystemPointer()->Unlock();
}

/**
  \brief The voice a channel's speech is also sent to: the announcer's arena voice while the player is
         in the X Games arena.
*/
// 0x828F4740
rw::audio::core::PlugIn *Sk8SpeechSystem::GetSpecialVoice(int channel)
{
    if (channel != eSpeechChannel_Announcer)
        return NULL;

    EmitterSystem *pEmitterSystem = AudioSystemSingleton::Get().GetEmitterSystem();
    float distance;
    bool inArena = false;
    if (pEmitterSystem != NULL && pEmitterSystem->CheckForNotification(eNotifyType_XGamesArena, distance) == eNotifyType_XGamesArena)
        inArena = true;

    if (inArena)
        return pAnnouncerVoicePlugInPtrs[kAnnouncerSubMix];
    return NULL;
}

// 0x828C9090
bool Sk8SpeechSystem::ScriptedSpeechPlaying()
{
    return mMissionSpeechStatus == eMissionSpeechStatus_Playing;
}

/**
  \brief The character type of the speaking pedestrian (the characters instance's extra info).
*/
// 0x828C90B0
SPCHLWType_CharType_Context Sk8SpeechSystem::GetSpeakingLWCharacterType()
{
    if (IsPlayingSpeechOnChannel(eSpeechChannel_Living_World))
        return (SPCHLWType_CharType_Context)GetExtraInfo(eSpeechInstance_Characters);
    return kSPCHLW_Invalid_CharType_Context;
}

// 0x828C9120
bool Sk8SpeechSystem::PhotographerSpeaking()
{
    return GetSpeakingLWCharacterType() == kSPCHLW_CharType_Context_Photographer;
}

// 0x828C9198
bool Sk8SpeechSystem::SecuritySpeaking()
{
    return GetSpeakingLWCharacterType() == kSPCHLW_CharType_Context_SecurityGuard;
}

/**
  \brief Whether a pro is speaking as a pedestrian (the crowd context is the pros' voices).
*/
// 0x828C9210
bool Sk8SpeechSystem::LWProSpeaking()
{
    return GetSpeakingLWCharacterType() == kSPCHLW_CharType_Context_Crowd;
}

// 0x828C9290
bool Sk8SpeechSystem::IsProVoPlaying()
{
    return IsPlayingSpeechOnChannel(eSpeechChannel_Main_Cast) && mbUsingProVO;
}

// 0x828C9300
bool Sk8SpeechSystem::IsShopTalkSpeech()
{
    return IsProVoPlaying() && mbShopTalkTriggered;
}

/**
  \brief Whether the main cast speech playing uses the voice with the given id.
*/
// 0x828C9398
bool Sk8SpeechSystem::IsVoiceInfoWithIDPlaying(int id)
{
    if (!IsPlayingSpeechOnChannel(eSpeechChannel_Main_Cast))
        return false;
    VoiceInfo *pVoiceInfo = GetVoiceInfo(eSpeechInstance_Characters);
    return pVoiceInfo != NULL && pVoiceInfo->id == id;
}

} // namespace Audio
} // namespace Sk8

// No PDB source line; formerly in the generator's copy of the unit file (audio_lib.cpp).
/// The NIS (cutscene) entries with music and no instructions, by its name. Unreferenced: no code in
/// the binary reads its .rdata copy (0x82058E30).
static const int cNISWithMusicNonInstruct[1] = { 1 };
