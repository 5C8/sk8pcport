// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio music system tasks (MusicTask and its subclasses, MusicTaskBuilder) and the audio types
/// that have no other home: plug-in chain indexes, speech and sound-effect ids, tuning structs.

#ifndef AUDIO_MUSIC_MUSICTASKS_H
#define AUDIO_MUSIC_MUSICTASKS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "interfaces/itask.h"
#include "audio/splicer/types.h"
#include "audio/materialtypes.h"

/// Splicer speech system ids (global, as in the PDB): the speech event ids of each speech bank
/// (SPCHType_*_EventID), the character and context ids the events are spliced from (SPCH*Type_*).
enum SPCH2Type_Cam_Progression
{
    kSPCH2_Invalid_Cam_Progression = 0,
    kSPCH2_Cam_Progression_Unknown = 1,
    kSPCH2_Cam_Progression_Amateur = 2,
    kSPCH2_Cam_Progression_Pro = 4,
};

enum SPCH2Type_Char_ID_
{
    kSPCH2_Invalid_Char_ID_ = 0,
    kSPCH2_Char_ID__Ladd = 1,
    kSPCH2_Char_ID__Prod = 2,
    kSPCH2_Char_ID__Duff = 4,
    kSPCH2_Char_ID__Cole = 8,
    kSPCH2_Char_ID__Dill = 16,
    kSPCH2_Char_ID__Mcar = 32,
    kSPCH2_Char_ID__Gonz = 64,
    kSPCH2_Char_ID__Dway = 128,
    kSPCH2_Char_ID__Chas = 256,
    kSPCH2_Char_ID__Alex = 512,
    kSPCH2_Char_ID__Gall = 1024,
    kSPCH2_Char_ID__Cmac = 2048,
    kSPCH2_Char_ID__Smit = 4096,
    kSPCH2_Char_ID__Tken = 8192,
    kSPCH2_Char_ID__Jhsu = 16384,
    kSPCH2_Char_ID__Dyrd = 32768,
    kSPCH2_Char_ID__Big = 65536,
    kSPCH2_Char_ID__Ratt = 131072,
    kSPCH2_Char_ID__Ali = 262144,
    kSPCH2_Char_ID__Buse = 524288,
    kSPCH2_Char_ID__Joel = 1048576,
    kSPCH2_Char_ID__Fabio = 2097152,
    kSPCH2_Char_ID__Eric = 4194304,
    kSPCH2_Char_ID__Shingo = 8388608,
    kSPCH2_Char_ID__Slappy = 16777216,
    kSPCH2_Char_ID__Free = 33554432,
    kSPCH2_Char_ID__Sammi = 67108864,
    kSPCH2_Char_ID__Mike = 134217728,
    kSPCH2_Char_ID__Seb = 268435456,
};

enum SPCH2Type_Chaser_ID
{
    kSPCH2_Invalid_Chaser_ID = 0,
    kSPCH2_Chaser_ID_General = 1,
    kSPCH2_Chaser_ID_Granny = 2,
    kSPCH2_Chaser_ID_Security = 4,
    kSPCH2_Chaser_ID_Jock = 8,
};

enum SPCH2Type_Follow_ID
{
    kSPCH2_Invalid_Follow_ID = 0,
    kSPCH2_Follow_ID_Gen = 1,
    kSPCH2_Follow_ID_Gonz = 2,
    kSPCH2_Follow_ID_Free = 4,
};

enum SPCH2Type_Own_Spots
{
    kSPCH2_Invalid_Own_Spots = 0,
    kSPCH2_Own_Spots_General = 1,
    kSPCH2_Own_Spots_Gap = 2,
    kSPCH2_Own_Spots_Ledge = 4,
    kSPCH2_Own_Spots_Rail = 8,
};

enum SPCH3Type_Char_ID
{
    kSPCH3_Invalid_Char_ID = 0,
    kSPCH3_Char_ID_Ladd = 1,
    kSPCH3_Char_ID_Prod = 2,
    kSPCH3_Char_ID_Duff = 4,
    kSPCH3_Char_ID_Cole = 8,
    kSPCH3_Char_ID_Dill = 16,
    kSPCH3_Char_ID_MCar = 32,
    kSPCH3_Char_ID_Gonz = 64,
    kSPCH3_Char_ID_Dway = 128,
    kSPCH3_Char_ID_CHas = 256,
    kSPCH3_Char_ID_Alex = 512,
    kSPCH3_Char_ID_Gall = 1024,
    kSPCH3_Char_ID_CMac = 2048,
    kSPCH3_Char_ID_Smit = 4096,
    kSPCH3_Char_ID_TKen = 8192,
    kSPCH3_Char_ID_JHsu = 16384,
    kSPCH3_Char_ID_Dyrd = 32768,
    kSPCH3_Char_ID_Black = 65536,
    kSPCH3_Char_ID_Ratt = 131072,
    kSPCH3_Char_ID_Ali = 262144,
    kSPCH3_Char_ID_Buse = 524288,
    kSPCH3_Char_ID_Fab = 1048576,
    kSPCH3_Char_ID_Eric = 2097152,
    kSPCH3_Char_ID_Shin = 4194304,
    kSPCH3_Char_ID_Samm = 8388608,
    kSPCH3_Char_ID_Plyr = 16777216,
    kSPCH3_Char_ID_Mike = 33554432,
};

enum SPCHLWType_CharType_Context
{
    kSPCHLW_Invalid_CharType_Context = 0,
    kSPCHLW_CharType_Context_TeenageMale = 1,
    kSPCHLW_CharType_Context_TeenageFemale = 2,
    kSPCHLW_CharType_Context_BusinessMan = 4,
    kSPCHLW_CharType_Context_BusinessWoman = 8,
    kSPCHLW_CharType_Context_AudltMale = 16,
    kSPCHLW_CharType_Context_AdultFemale = 32,
    kSPCHLW_CharType_Context_BeautifulWoman = 64,
    kSPCHLW_CharType_Context_Granny = 128,
    kSPCHLW_CharType_Context_SkaterMale = 256,
    kSPCHLW_CharType_Context_Jock = 512,
    kSPCHLW_CharType_Context_Redneck = 1024,
    kSPCHLW_CharType_Context_SkaterFemale = 2048,
    kSPCHLW_CharType_Context_SecurityGuard = 4096,
    kSPCHLW_CharType_Context_RadioChat = 8192,
    kSPCHLW_CharType_Context_Click = 16384,
    kSPCHLW_CharType_Context_Crowd = 32768,
    kSPCHLW_CharType_Context_Photographer = 65536,
};

enum SPCHLWType_Char_ID_Context
{
    kSPCHLW_Invalid_Char_ID_Context = 0,
    kSPCHLW_Char_ID_Context_CharID_1 = 1,
    kSPCHLW_Char_ID_Context_CharID_2 = 2,
    kSPCHLW_Char_ID_Context_CharID_3 = 4,
    kSPCHLW_Char_ID_Context_CharID_4 = 8,
    kSPCHLW_Char_ID_Context_CharID_5 = 16,
    kSPCHLW_Char_ID_Context_CharID_6 = 32,
    kSPCHLW_Char_ID_Context_CharID_7 = 64,
    kSPCHLW_Char_ID_Context_CharID_8 = 128,
};

enum SPCHLWType_Distance
{
    kSPCHLW_Invalid_Distance = 0,
    kSPCHLW_Distance_Near = 1,
    kSPCHLW_Distance_Far = 2,
};

enum SPCHLWType_Pro_ID_
{
    kSPCHLW_Invalid_Pro_ID_ = 0,
    kSPCHLW_Pro_ID__01_Ladd = 1,
    kSPCHLW_Pro_ID__02_Prod = 2,
    kSPCHLW_Pro_ID__03_Duff = 4,
    kSPCHLW_Pro_ID__04_Cole = 8,
    kSPCHLW_Pro_ID__05_Dill = 16,
    kSPCHLW_Pro_ID__06_Mcar = 32,
    kSPCHLW_Pro_ID__07_Gonz = 64,
    kSPCHLW_Pro_ID__08_Dway = 128,
    kSPCHLW_Pro_ID__09_Chas = 256,
    kSPCHLW_Pro_ID__10_Alex = 512,
    kSPCHLW_Pro_ID__11_Gall = 1024,
    kSPCHLW_Pro_ID__12_Cmac = 2048,
    kSPCHLW_Pro_ID__13_Smit = 4096,
    kSPCHLW_Pro_ID__14_Tken = 8192,
    kSPCHLW_Pro_ID__15_Jhsu = 16384,
    kSPCHLW_Pro_ID__16_Dyrd = 32768,
    kSPCHLW_Pro_ID__17_Big = 65536,
    kSPCHLW_Pro_ID__18_Ratt = 131072,
    kSPCHLW_Pro_ID__19_Ali = 262144,
    kSPCHLW_Pro_ID__20_Buse = 524288,
    kSPCHLW_Pro_ID__IP30_Joel = 1048576,
    kSPCHLW_Pro_ID__IP31_Fabio = 2097152,
    kSPCHLW_Pro_ID__IP32_eric = 4194304,
    kSPCHLW_Pro_ID__IP33_Shingo = 8388608,
    kSPCHLW_Pro_ID__IP35_Slappy = 16777216,
    kSPCHLW_Pro_ID__IP36_Freeway = 33554432,
    kSPCHLW_Pro_ID__IP37_Sammi = 67108864,
    kSPCHLW_Pro_ID__IP38_Mike = 134217728,
    kSPCHLW_Pro_ID__IP39_Photog1 = 268435456,
};

enum SPCHSK8Type_Char_ID_Context
{
    kSPCHSK8_Invalid_Char_ID_Context = 0,
    kSPCHSK8_Char_ID_Context_1 = 1,
    kSPCHSK8_Char_ID_Context_2 = 2,
    kSPCHSK8_Char_ID_Context_3 = 4,
    kSPCHSK8_Char_ID_Context_4 = 8,
    kSPCHSK8_Char_ID_Context_5 = 16,
    kSPCHSK8_Char_ID_Context_6 = 32,
    kSPCHSK8_Char_ID_Context_7 = 64,
};

enum SPCHSK8Type_Main_Cast_Context
{
    kSPCHSK8_Invalid_Main_Cast_Context = 0,
    kSPCHSK8_Main_Cast_Context_01_Ladd = 1,
    kSPCHSK8_Main_Cast_Context_02_Prod = 2,
    kSPCHSK8_Main_Cast_Context_03_Duff = 4,
    kSPCHSK8_Main_Cast_Context_04_Cole = 8,
    kSPCHSK8_Main_Cast_Context_05_Dill = 16,
    kSPCHSK8_Main_Cast_Context_06_Mcar = 32,
    kSPCHSK8_Main_Cast_Context_07_Gonz = 64,
    kSPCHSK8_Main_Cast_Context_08_Dway = 128,
    kSPCHSK8_Main_Cast_Context_09_Chas = 256,
    kSPCHSK8_Main_Cast_Context_10_Alex = 512,
    kSPCHSK8_Main_Cast_Context_11_Gall = 1024,
    kSPCHSK8_Main_Cast_Context_12_Cmac = 2048,
    kSPCHSK8_Main_Cast_Context_13_Smit = 4096,
    kSPCHSK8_Main_Cast_Context_14_Tken = 8192,
    kSPCHSK8_Main_Cast_Context_15_Jhsu = 16384,
    kSPCHSK8_Main_Cast_Context_16_Dyrd = 32768,
    kSPCHSK8_Main_Cast_Context_17_Big = 65536,
    kSPCHSK8_Main_Cast_Context_18_Ratt = 131072,
    kSPCHSK8_Main_Cast_Context_19_Ali = 262144,
    kSPCHSK8_Main_Cast_Context_20_Buse = 524288,
    kSPCHSK8_Main_Cast_Context_IP30_Joel = 1048576,
    kSPCHSK8_Main_Cast_Context_IP31_Fabio = 2097152,
    kSPCHSK8_Main_Cast_Context_IP32_eric = 4194304,
    kSPCHSK8_Main_Cast_Context_IP33_Shingo = 8388608,
    kSPCHSK8_Main_Cast_Context_IP35_Slappy = 16777216,
    kSPCHSK8_Main_Cast_Context_IP36_Freeway = 33554432,
    kSPCHSK8_Main_Cast_Context_IP37_Sammi = 67108864,
    kSPCHSK8_Main_Cast_Context_IP38_Mike = 134217728,
    kSPCHSK8_Main_Cast_Context_IP39_Photg1 = 268435456,
    kSPCHSK8_Main_Cast_Context_SkaterFemale = 536870912,
    kSPCHSK8_Main_Cast_Context_SkaterMale = 1073741824,
};

enum SPCHSK8Type_ShopTalklevel_Context
{
    kSPCHSK8_Invalid_ShopTalklevel_Context = 0,
    kSPCHSK8_ShopTalklevel_Context_01_ShopTalk01 = 1,
    kSPCHSK8_ShopTalklevel_Context_02_ShopTalk02 = 2,
    kSPCHSK8_ShopTalklevel_Context_03_ShopTalk03 = 4,
    kSPCHSK8_ShopTalklevel_Context_04_ShopTalk04 = 8,
    kSPCHSK8_ShopTalklevel_Context_05_ShopTalk05 = 16,
    kSPCHSK8_ShopTalklevel_Context_06_ShopTalk06 = 32,
    kSPCHSK8_ShopTalklevel_Context_07_ShopTalk07 = 64,
    kSPCHSK8_ShopTalklevel_Context_08_ShopTalk08 = 128,
    kSPCHSK8_ShopTalklevel_Context_09_GenericShopTalk = 256,
    kSPCHSK8_ShopTalklevel_Context_10_SpecialShopTalk = 512,
};

enum SPCHType_2_EventID
{
    kSPCH2_EventID_C0204_PostRaceWin = 16391,
    kSPCH2_EventID_C0205_PostRaceLose = 16392,
    kSPCH2_EventID_C0208_DeathRace_MissGates = 16393,
    kSPCH2_EventID_C0314_SKATE_PostWin = 16398,
    kSPCH2_EventID_C0315_SKATE_PostLose = 16399,
    kSPCH2_EventID_C0600_GenChase_GettingAway = 16406,
    kSPCH2_EventID_C0601_GenChase_GettingClose = 16407,
    kSPCH2_EventID_C0602_GenChase_CatchAttempt = 16408,
    kSPCH2_EventID_C0603_GenChase_CatchFail = 16409,
    kSPCH2_EventID_C0605_Chase_Initiate = 16411,
    kSPCH2_EventID_C0606_Chase_Join = 16412,
    kSPCH2_EventID_C0607_Chase_TooLong = 16413,
    kSPCH2_EventID_C0609_Chase_CatchPlayer = 16414,
    kSPCH2_EventID_C0701_Start = 16416,
    kSPCH2_EventID_C0702_LineIndicatorLow = 16417,
    kSPCH2_EventID_C0704_LineIndicatorMaintain = 16418,
    kSPCH2_EventID_C0705_TimeLimitWarning = 16419,
    kSPCH2_EventID_C0710_SuccessToss = 16423,
    kSPCH2_EventID_C0711_SuccessKeep = 16424,
    kSPCH2_EventID_C0803_GenVehCollideWithPlayer = 16425,
    kSPCH2_EventID_C0810_NPCKnockdown_Skater = 16426,
    kSPCH2_EventID_C0811_NPCKnockdown_Guard = 16427,
    kSPCH2_EventID_C0812_NPCKnockdown_Jock = 16428,
    kSPCH2_EventID_C0814_NPCKnockdown_Granny = 16430,
    kSPCH2_EventID_C0816_Slam = 16431,
    kSPCH2_EventID_C0817_HeadImpact = 16432,
    kSPCH2_EventID_C0820_GroinImpact = 16433,
    kSPCH2_EventID_C0841_NewClothes = 16435,
    kSPCH2_EventID_C0907_EfficientPushing = 16440,
    kSPCH2_EventID_C0911_PlayerIsPoor = 16441,
    kSPCH2_EventID_C1502_Pro_Greet = 16468,
    kSPCH2_EventID_C0815_NPCKnockdown_General = 16480,
    kSPCH2_EventID_C0835_ProlongedGameAbsence = 16482,
    kSPCH2_EventID_C0838_NewBoardNotSponsor = 16483,
    kSPCH2_EventID_C0906_InefficientPushing = 16484,
    kSPCH2_EventID_C1404_LeaderLost = 16506,
    kSPCH2_EventID_C1905_Basic_Success = 16508,
    kSPCH2_EventID_C1203_SpotFound = 16509,
    kSPCH2_EventID_C1202_SpotOwned = 16510,
    kSPCH2_EventID_C1006_OutOfBounds = 16511,
    kSPCH2_EventID_C1003_Loss = 16512,
    kSPCH2_EventID_C1002_BigWin = 16513,
    kSPCH2_EventID_C1001_Win = 16514,
    kSPCH2_EventID_C0760_AllObjectivesComplete = 16516,
    kSPCH2_EventID_C0759_OneObjectiveLeft = 16517,
    kSPCH2_EventID_C0715_NoSkateZoneNotInside = 16534,
    kSPCH2_EventID_C0714_NoSkateZoneInside = 16535,
    kSPCH2_EventID_C0413_PostLoseJam = 16538,
    kSPCH2_EventID_C0706_Success = 16542,
    kSPCH2_EventID_C0707_FailLineIndicator = 16543,
    kSPCH2_EventID_C1902_Distracted = 16545,
    kSPCH2_EventID_C1907_Basics_HiOllie = 16550,
    kSPCH2_EventID_C1910_Basics_6to2Opposite = 16553,
    kSPCH2_EventID_C1911_Basics_6to2Bail = 16554,
    kSPCH2_EventID_C1915_Basics_ShuvitOpposite = 16558,
    kSPCH2_EventID_C1934_AirGrabs_WeakAir = 16576,
    kSPCH2_EventID_C1938_AirGrabs_AirGrabQuick = 16580,
    kSPCH2_EventID_C1942_AirGrabs_NotEnoughSpin = 16584,
    kSPCH2_EventID_C1944_AirGrabs_SpinGrabBail = 16586,
    kSPCH2_EventID_C1948_AirGrabs_AirTweakQuick = 16590,
    kSPCH2_EventID_C1949_AirGrabs_AirTweakBail = 16591,
    kSPCH2_EventID_C1952_Grinds_Ledge = 16594,
    kSPCH2_EventID_C1954_Grinds_ShortGrind = 16596,
    kSPCH2_EventID_C1956_Grinds_BailAfterGrind = 16598,
    kSPCH2_EventID_C0309_RepeatTrick = 16602,
    kSPCH2_EventID_C0404_PostWinBestTrick = 16603,
    kSPCH2_EventID_C0405_PostLoseBestTrick = 16604,
    kSPCH2_EventID_C0412_PostWinJam = 16605,
    kSPCH2_EventID_C0708_FailTimeLimit = 16606,
    kSPCH2_EventID_C0761_LeaveNoSk8 = 16635,
    kSPCH2_EventID_C0842_ChangeClothes = 16648,
    kSPCH2_EventID_C0943_GeneralAttaboys = 16652,
    kSPCH2_EventID_C0944_ReplayWorthy = 16653,
    kSPCH2_EventID_C1702_JDill_NoFlipIn = 16656,
    kSPCH2_EventID_C1703_JDill_ManualLost = 16657,
    kSPCH2_EventID_C1704_JDill_NoFlipOut = 16658,
    kSPCH2_EventID_C1706_PRod_GateMiss = 16659,
    kSPCH2_EventID_C1708_PRod_StayClose = 16660,
    kSPCH2_EventID_C1710_PRod_NoOllieWarning = 16661,
    kSPCH2_EventID_C1714_DWay_PushFail = 16663,
    kSPCH2_EventID_C1715_DWay_StoppedFail = 16664,
    kSPCH2_EventID_C1719_CHas_NoFlipIn = 16666,
    kSPCH2_EventID_C1720_CHas_InGrindComments = 16667,
    kSPCH2_EventID_C1721_CHas_NoFlipOut = 16668,
    kSPCH2_EventID_C1722_CHas_GrindLoss = 16669,
    kSPCH2_EventID_C1725_MCar_Line_Warning = 16671,
    kSPCH2_EventID_C1727_MCar_TimeWarning = 16672,
    kSPCH2_EventID_C1931_AdvFlips_6to10Opposite = 16673,
    kSPCH2_EventID_C0830_SlamFrequencyHigh = 16674,
    kSPCH2_EventID_C0929_PerBest_VLongManual = 16678,
    kSPCH2_EventID_C0930_PerBest_MaxSpeedDuring = 16679,
    kSPCH2_EventID_C0931_PerBest_MaxSpeedAfter = 16680,
    kSPCH2_EventID_C0932_PerBest_AirTimeLandOnBoar = 16681,
    kSPCH2_EventID_C0933_PerBest_VLongGrind = 16682,
    kSPCH2_EventID_C0934_PerBest_VLongLine = 16683,
    kSPCH2_EventID_C0928_PerBest_HugeDrop = 16684,
    kSPCH2_EventID_C0927_PerBest_HugeGap = 16685,
    kSPCH2_EventID_C1707_PRod_MissedGatesFail = 16686,
    kSPCH2_EventID_C1716_Dway_TrickCallout = 16687,
    kSPCH2_EventID_C1713_DWay_NoPushPrompt = 16688,
    kSPCH2_EventID_C0302_SKATE_Reveal = 16689,
    kSPCH2_EventID_C0201_FirstRace = 16690,
    kSPCH2_EventID_C210_45_WrongWay = 16691,
    kSPCH2_EventID_C0836_Gen_Idle = 16692,
    kSPCH2_EventID_C0914_ShopEntry = 16693,
    kSPCH2_EventID_C938_45_BestGen = 16695,
    kSPCH2_EventID_C1301_Photo_Success = 16696,
    kSPCH2_EventID_C1302_photo_fail = 16697,
    kSPCH2_EventID_C1501_Pro_Encounter = 16698,
    kSPCH2_EventID_C1705_JDill_Success = 16699,
    kSPCH2_EventID_C1709_Prod_Cya = 16700,
    kSPCH2_EventID_C1711_Prod_Success = 16701,
    kSPCH2_EventID_C1717_Dway_Success = 16702,
    kSPCH2_EventID_C1723_Chas_Success = 16703,
    kSPCH2_EventID_C1726_MCar_Time_Expire = 16704,
    kSPCH2_EventID_C1728_MCar_Succ = 16705,
    kSPCH2_EventID_C1729_MCar_Start = 16706,
    kSPCH2_EventID_C1901_Idle = 16707,
    kSPCH2_EventID_C1904_Basics_Start = 16709,
    kSPCH2_EventID_C1906_Basic_Ollie = 16710,
    kSPCH2_EventID_C1401_Leader_Far = 16711,
    kSPCH2_EventID_C1908_OllieKudo = 16712,
    kSPCH2_EventID_C1909_Basic_Flip = 16713,
    kSPCH2_EventID_C1912_Kick_Succ = 16714,
    kSPCH2_EventID_C1913_Flip_Succ = 16715,
    kSPCH2_EventID_C1914_Basic_Shuv = 16716,
    kSPCH2_EventID_C1917_ShuvSuccess = 16717,
    kSPCH2_EventID_C1918_Basic_Success = 16718,
    kSPCH2_EventID_C1919_Timimg_Start = 16719,
    kSPCH2_EventID_C1921_Timing_Success = 16720,
    kSPCH2_EventID_C1930_AdvStart = 16726,
    kSPCH2_EventID_C1933_GetAir = 16727,
    kSPCH2_EventID_C1935_Air_Success = 16728,
    kSPCH2_EventID_C1936_Air_Grab = 16729,
    kSPCH2_EventID_C1937_Air_GroundGrab = 16730,
    kSPCH2_EventID_C1939_Air_Slam = 16731,
    kSPCH2_EventID_C1940_Air_Succ = 16732,
    kSPCH2_EventID_C1941_Air_Spin = 16733,
    kSPCH2_EventID_C1946_Air_Tweak = 16735,
    kSPCH2_EventID_C1947_AirGrab = 16736,
    kSPCH2_EventID_C1950_AirGrab_Success = 16737,
    kSPCH2_EventID_C1951_Grind_Start = 16738,
    kSPCH2_EventID_C1958_BothRails = 16740,
    kSPCH2_EventID_C1959_Tut_Cmplt = 16741,
    kSPCH2_EventID_C2300_PersonalBest = 16742,
    kSPCH2_EventID_C2301_NewSpot = 16743,
    kSPCH2_EventID_C2302_NewTrick = 16744,
    kSPCH2_EventID_C2307_Sequence = 16748,
    kSPCH2_EventID_C2920_Pool_5 = 16799,
    kSPCH2_EventID_C2905_FilmRemind = 16802,
    kSPCH2_EventID_C2907_Best_Trick_Remind = 16803,
    kSPCH2_EventID_C2908_Regs_Go = 16804,
    kSPCH2_EventID_C2912_PoolMike = 16807,
    kSPCH2_EventID_C2914_Pros_in_World = 16809,
    kSPCH2_EventID_C2915_SponRemind = 16810,
    kSPCH2_EventID_C2916_Pool_2 = 16811,
    kSPCH2_EventID_C2917_PoolGall = 16812,
    kSPCH2_EventID_C2918_Pool_4 = 16813,
    kSPCH2_EventID_C2919_1st_Team_Vid = 16814,
    kSPCH2_EventID_C2921_Pool_5_alt = 16815,
    kSPCH2_EventID_C2922_2nd_Spon_Switch = 16816,
    kSPCH2_EventID_C2925_Pool_Gonz = 16819,
    kSPCH2_EventID_C2926_Gonz_remind = 16820,
    kSPCH2_EventID_C2927_Pool_7 = 16821,
    kSPCH2_EventID_C2928_Leave_Photo_Chall = 16822,
    kSPCH2_EventID_C2929_AntiHeroFilm = 16823,
    kSPCH2_EventID_C2930_Race_Remind = 16824,
    kSPCH2_EventID_C2931_Mike_Thrasher = 16825,
    kSPCH2_EventID_C2932_Shoe_Sponsor = 16826,
    kSPCH2_EventID_C2934_Poll_Chalm = 16827,
    kSPCH2_EventID_C2936_Pool_Ratt = 16829,
    kSPCH2_EventID_C2937_Pool_Duff = 16830,
    kSPCH2_EventID_C2938_Rob_Big = 16831,
    kSPCH2_EventID_C2989_XGame_Remind = 16832,
    kSPCH2_EventID_C2901_Shingo_Remind = 16833,
    kSPCH2_EventID_C2902_Mcar_Appear = 16834,
    kSPCH2_EventID_C1932_Adv6_10_Succ = 16836,
    kSPCH2_EventID_C0801_FirstSlam = 16837,
    kSPCH2_EventID_C2303_FirstChall = 16839,
    kSPCH2_EventID_C0604_Chase_Warn = 16840,
    kSPCH2_EventID_MaxEventID = 16841,
};

enum SPCHType_3_EventID
{
    kSPCH3_EventID_A0103_47_FEDisqualified = 24578,
    kSPCH3_EventID_A0104_47_OutOfBounds = 24579,
    kSPCH3_EventID_A0105_47_Leaderboard_NewLeader = 24580,
    kSPCH3_EventID_A0106_47_Leaderboard_NoNewLead = 24581,
    kSPCH3_EventID_A0108_47_PositiveTrickResponse = 24583,
    kSPCH3_EventID_A0109_47_SuperSlam = 24584,
    kSPCH3_EventID_A0201_47_NPCKnockdown = 24588,
    kSPCH3_EventID_A0202_47_NewLeader = 24589,
    kSPCH3_EventID_A0203_47_TimeWarning = 24590,
    kSPCH3_EventID_A0204_47_TimeUpLeaderbaord = 24591,
    kSPCH3_EventID_A0207_47_FinalRoundStart = 24594,
    kSPCH3_EventID_A0208_47_NoLeadChange_Idle = 24595,
    kSPCH3_EventID_A0210_47_ProSickTrick = 24597,
    kSPCH3_EventID_A0301_47_RamplLandGood = 24599,
    kSPCH3_EventID_A0304_47_PlayerFinalRoundStart = 24602,
    kSPCH3_EventID_A0306_47_GapLandGood = 24604,
    kSPCH3_EventID_A0350_47_PipeLand = 24609,
    kSPCH3_EventID_A0111_47_Leaderboard = 24610,
    kSPCH3_EventID_A0400_46_RoundStarts = 24611,
    kSPCH3_EventID_A0401_46_NewLeader = 24612,
    kSPCH3_EventID_A0402_46_BonusTrickNPC = 24613,
    kSPCH3_EventID_A0403_46_BonusTrickPlayer = 24614,
    kSPCH3_EventID_A0404_46_NoNewLeaderComments = 24615,
    kSPCH3_EventID_A0405_46_OutOfBounds = 24616,
    kSPCH3_EventID_A0406_46_Time_Best_Trick = 24617,
    kSPCH3_EventID_A0407_46_Slam = 24618,
    kSPCH3_EventID_A0408_46_SuperSlam = 24619,
    kSPCH3_EventID_A0409_46_PositiveReaction = 24620,
    kSPCH3_EventID_A0410_46_1stRoundTimeUp = 24621,
    kSPCH3_EventID_A0411_46_RoundXTimeUp = 24622,
    kSPCH3_EventID_A0412_46_LastRoundPlayerLose = 24623,
    kSPCH3_EventID_A0413_46_LastRoundPlayerWin = 24624,
    kSPCH3_EventID_A0414_46_Warning = 24625,
    kSPCH3_EventID_A0415_46_Disqualified = 24626,
    kSPCH3_EventID_A0107_47_Slam = 24629,
    kSPCH3_EventID_A0416_46_Time_Jam = 24630,
    kSPCH3_EventID_A0209_47_Street_PlyrWin = 24631,
    kSPCH3_EventID_A0307_47_MegaRamp_Plyr = 24632,
    kSPCH3_EventID_MaxEventID = 24633,
};

enum SPCHType_LW_EventID
{
    kSPCHLW_EventID_L101_SpectatePositive = 8192,
    kSPCHLW_EventID_L102_SpectateVeryPositive = 8193,
    kSPCHLW_EventID_L103_SpectateRepeat = 8194,
    kSPCHLW_EventID_L104_SpectateWipeout = 8195,
    kSPCHLW_EventID_L202_HeavyImpactReaction = 8197,
    kSPCHLW_EventID_L203_HeavyImpactConcern = 8198,
    kSPCHLW_EventID_L204_ColisionAvoidanceGasp = 8199,
    kSPCHLW_EventID_L302_RecognitionHeroAmateur = 8200,
    kSPCHLW_EventID_L303_RecognitionHeroPro = 8201,
    kSPCHLW_EventID_L304_RecognitionHeroIcon = 8202,
    kSPCHLW_EventID_L305_RecognitionAntiHeroAm = 8203,
    kSPCHLW_EventID_L306_RecognitionAnti_HeroPro = 8204,
    kSPCHLW_EventID_L401_GreetHelloGeneric = 8205,
    kSPCHLW_EventID_L406_GreetHelloColorful = 8206,
    kSPCHLW_EventID_L402__GreetHelloCellphone = 8207,
    kSPCHLW_EventID_L403_GreetGoodByeGeneric = 8208,
    kSPCHLW_EventID_L404_GreetGoodByeAngry = 8209,
    kSPCHLW_EventID_L405_GreetGoodByeCellPhone = 8210,
    kSPCHLW_EventID_L501_Warn = 8211,
    kSPCHLW_EventID_L801_ConversationGeneric = 8212,
    kSPCHLW_EventID_L802_ConversationHappy = 8213,
    kSPCHLW_EventID_L803_ConversationArgue = 8214,
    kSPCHLW_EventID_L804_ConversationLaugh = 8215,
    kSPCHLW_EventID_L805_ConversationCellPhone = 8216,
    kSPCHLW_EventID_L901_Shout = 8217,
    kSPCHLW_EventID_L307_RecognitionAnti_HeroIcon = 8218,
    kSPCHLW_EventID_L601_1stWarning = 8229,
    kSPCHLW_EventID_L603_StartChase = 8231,
    kSPCHLW_EventID_L604_HotPursuit = 8232,
    kSPCHLW_EventID_L605_ChaseTerminate = 8233,
    kSPCHLW_EventID_L606_ChaseCatch = 8234,
    kSPCHLW_EventID_L607_ChaseJoin = 8235,
    kSPCHLW_EventID_L902_ShoutB = 8243,
    kSPCHLW_EventID_L609_Lunge = 8244,
    kSPCHLW_EventID_L201_HitGrunt = 8251,
    kSPCHLW_EventID_L1001_Photo_Greet = 8258,
    kSPCHLW_EventID_L1002_Photo_Amb_Chat = 8259,
    kSPCHLW_EventID_L1003_Photo_Almost = 8260,
    kSPCHLW_EventID_R101_AmbientRadioChatter = 8261,
    kSPCHLW_EventID_L1004_Pro_Greet = 8268,
    kSPCHLW_EventID_Radio_Interrupt = 8269,
    kSPCHLW_EventID_L602_2ndWarning = 8270,
    kSPCHLW_EventID_L1007_Pro_Grunt = 8273,
    kSPCHLW_EventID_L1008_Pro_Hit_React = 8276,
    kSPCHLW_EventID_MaxEventID = 8277,
};

enum SPCHType_SK8_EventID
{
    kSPCHSK8_EventID_P205_ProChallComplete = 6,
    kSPCHSK8_EventID_P333_ProTutorialFail = 12,
    kSPCHSK8_EventID_P334_ProTutorialRepeat = 13,
    kSPCHSK8_EventID_P311_RaceFinish = 103,
    kSPCHSK8_EventID_P405_SKATE_UserWin = 112,
    kSPCHSK8_EventID_P406_SKATE_UserLose = 113,
    kSPCHSK8_EventID_P407_SKATE_UserSketch = 114,
    kSPCHSK8_EventID_P411_SKATE_UserVeryPos = 117,
    kSPCHSK8_EventID_P412_SKATE_IPSketch = 118,
    kSPCHSK8_EventID_P413_SKATE_IPMiss = 119,
    kSPCHSK8_EventID_P414_SKATE_IPSlam = 120,
    kSPCHSK8_EventID_P415_SKATE_IPGenPos = 121,
    kSPCHSK8_EventID_P417_SKATE_IPVeryPos = 122,
    kSPCHSK8_EventID_P600_ShopTalk = 124,
    kSPCHSK8_EventID_P337_FollowMeIntro = 125,
    kSPCHSK8_EventID_P308_FollowMeChatter = 126,
    kSPCHSK8_EventID_P309_RaceUserSlam = 127,
    kSPCHSK8_EventID_P310_RaceStart = 128,
    kSPCHSK8_EventID_P312_UserPass = 130,
    kSPCHSK8_EventID_P313_IPPass = 131,
    kSPCHSK8_EventID_P314_IPCrash = 132,
    kSPCHSK8_EventID_P315_IPwin = 133,
    kSPCHSK8_EventID_P316_UserWin = 134,
    kSPCHSK8_EventID_P318_JamTaunt = 161,
    kSPCHSK8_EventID_P319_JamIPLandPos = 162,
    kSPCHSK8_EventID_P320_JamIPLandNeg = 163,
    kSPCHSK8_EventID_P321_JamUserLandPos = 164,
    kSPCHSK8_EventID_P322_JamUserLandNeg = 165,
    kSPCHSK8_EventID_P323_JamUserWin = 166,
    kSPCHSK8_EventID_P324_JamUserLose = 167,
    kSPCHSK8_EventID_P409_SKATE_UserSlam = 169,
    kSPCHSK8_EventID_P202_IPImpactReaction = 188,
    kSPCHSK8_EventID_P104_IPSpectateSlam = 189,
    kSPCHSK8_EventID_P101_SpectatePositive = 190,
    kSPCHSK8_EventID_P204_Gasp = 200,
    kSPCHSK8_EventID_P302_HeroAm = 201,
    kSPCHSK8_EventID_P303_HeroPro = 202,
    kSPCHSK8_EventID_P304_HeroIcon = 203,
    kSPCHSK8_EventID_P305_AntiAm = 204,
    kSPCHSK8_EventID_P306_AntiPro = 205,
    kSPCHSK8_EventID_P307_AntiIcon = 206,
    kSPCHSK8_EventID_P328_DRaceChat = 211,
    kSPCHSK8_EventID_P408_SKATETrkMiss = 218,
    kSPCHSK8_EventID_P410_SKATE_UserTrkPos = 219,
    kSPCHSK8_EventID_P102_SpectateVeryPos = 220,
    kSPCHSK8_EventID_P210_HitGrunt = 256,
    kSPCHSK8_EventID_P603_Challenge_Not_Complete = 258,
    kSPCHSK8_EventID_P404_SKATETrick = 262,
    kSPCHSK8_EventID_P650_Gonz_Gallery = 264,
    kSPCHSK8_EventID_MaxEventID = 265,
};

/// Song ids of the music system (global, as in the PDB), one enum per music part (env3chan, env6chan, garage_band,
/// ipod: the songs of the in-game music player, quad); 0 is invalid, the other values are 32-bit name hashes.
enum ePart_env3chan
{
    ENV3CHAN_INVALID = 0,
    ENV3CHAN_AGENTORANGE = -1260518209,
    ENV3CHAN_AIRBOURNE = 2035594235,
    ENV3CHAN_BADBRAINS = 1446926106,
    ENV3CHAN_BEATBEATBEAT = 1557863240,
    ENV3CHAN_BLACKFLAG = -1745023861,
    ENV3CHAN_CHALLENGER = -2134388663,
    ENV3CHAN_CHEAPTRICK = -311110830,
    ENV3CHAN_CHILDRENOFBODOM = -1122335069,
    ENV3CHAN_DAVIDBOWIE = -1123791630,
    ENV3CHAN_DEADPREZ = 7052515,
    ENV3CHAN_DEVO = -432903614,
    ENV3CHAN_EDDIERAPLIFE = 576132690,
    ENV3CHAN_ERICB = -1399278759,
    ENV3CHAN_FILTHYTHIEVINGBASTARDS = -2077320842,
    ENV3CHAN_GANGSTARR = -1439098627,
    ENV3CHAN_MOTORHEAD = 824931991,
    ENV3CHAN_NIRVANA = -703729533,
    ENV3CHAN_NWA = 767796314,
    ENV3CHAN_RICKJAMES = -947418387,
    ENV3CHAN_RICKROSS = 622345924,
    ENV3CHAN_RIVERCITYTANLINES = -1861904621,
    ENV3CHAN_STREETS = 1888525982,
    ENV3CHAN_SICKERTHANOTHERS = 1639174197,
    ENV3CHAN_SISTERNANCY = -1981900537,
    ENV3CHAN_SLAYER = 1608957828,
    ENV3CHAN_THECOUP = -1600075988,
    ENV3CHAN_THEDWARVES = 672378673,
    ENV3CHAN_THEEXPLODINGHEARTS = 327692454,
    ENV3CHAN_THEFALCON = 1374439624,
    ENV3CHAN_THEMAGSEVEN = -379528885,
    ENV3CHAN_THERAMONES = 726196938,
    ENV3CHAN_THERETURNABLES = -1475037764,
    ENV3CHAN_THESEXPISTOLS = -2117824365,
    ENV3CHAN_STARSMISPLACED = -1443020877,
    ENV3CHAN_VALIENTTHORR = -345108586,
    ENV3CHAN_ZZTOP = -1374074533,
};

enum ePart_env6chan
{
    ENV6CHAN_INVALID = 0,
    ENV6CHAN_DAN_PA = -821844870,
    ENV6CHAN_TOMMYG_PA = 728067076,
    ENV6CHAN_XXXCHANGE_PA = 1436841525,
    ENV6CHAN_ZTRIP_PA = -1434416576,
};

enum ePart_garage_band
{
    GARAGE_BAND_INVALID = 0,
    GARAGE_BAND_GARAGE_BAND = -1839602284,
};

enum ePart_ipod
{
    IPOD_INVALID = 0,
    IPOD_AGENTORANGE_NOSUCHTHING = -2057081122,
    IPOD_AIRBOURNE_LETSRIDE = 1131638124,
    IPOD_BADBRAINS_IAGAINSTI = -1847722872,
    IPOD_BANDOFHORSES_THEFUNERAL = -800535755,
    IPOD_BEATBEATBEAT_SINKINGSLOW = -822339019,
    IPOD_BLACKFLAG_SIXPACK = -393638797,
    IPOD_BOOKERT_GREENONIONS = 1211891942,
    IPOD_BOOKERT_GREENONIONS_LOOPING = -1328822179,
    IPOD_CHALLENGER_INPUTTHEOUTPUT = 953811488,
    IPOD_CHEAPTRICK_SURRENDER = -2063064991,
    IPOD_CHILDRENOFBODOM_HATECREWDEATH = 601428913,
    IPOD_DAVIDBOWIE_QUEENBITCH = -2122408369,
    IPOD_DEADPREZ_HIPHOP = 1460418464,
    IPOD_DEVO_GUTFEELING = -892764319,
    IPOD_EDDIERAPLIFE_PUSHINWOOD = 1570035479,
    IPOD_ERICBRAKIM_JUICE = -277971406,
    IPOD_ERICBRAKIM_JUICEDANRMX = 538446812,
    IPOD_ESCALEDA_GOITALONE = -1207812643,
    IPOD_FILTHYTHIEVINGBASTARDS_DRUGLORD = 1047794542,
    IPOD_GANGSTARR_NOWYOUREMINE = 670986659,
    IPOD_GANGSTARR_NOWYOUREMINEREMIX = -270995384,
    IPOD_HIT_DRAMA = 1574560371,
    IPOD_MACMALL_PERFECTPOISON = 1177283457,
    IPOD_MOTORHEAD_WEAREMOTORHEAD = 1959289539,
    IPOD_NIRVANA_LOUNGEACT = 914262682,
    IPOD_NIRVANA_LOUNGEACTZTRIPRMX = 304255178,
    IPOD_NWA_EXPRESSYOURSELF = -1046821358,
    IPOD_RENEERENEE_STANDUPTALKENOUGH = -1822044488,
    IPOD_RICKJAMES_GIVEITTOME = -1149848481,
    IPOD_RICKROSS_HUSTLIN = 166385344,
    IPOD_RICKROSS_HUSTLINRMX = 795723223,
    IPOD_RIVERCITYTANLINES_BLACKKNIGHT = 1962638186,
    IPOD_STREETS_GEORGIASTREET = -52216824,
    IPOD_SICKERTHANOTHERS_FACEAWAY = 1222685931,
    IPOD_SISTERNANCY_BAMBAM = -866520260,
    IPOD_SLAYER_REIGNINBLOOD = 1347601845,
    IPOD_THEBRIEFS_POORANDWEIRD = 68170611,
    IPOD_THECOUP_RIDETHEFENCE = 660750055,
    IPOD_THEDWARVES_MASSACRE = -1468815563,
    IPOD_THEEXPLODINGHEARTS_YOURSHADOW = -1109410032,
    IPOD_THEFALCON_BLACKOUT = -1055536526,
    IPOD_THEMAGSEVEN_DICKCEMETERY = -238712647,
    IPOD_THERAMONES_PSYCHOTHERAPY = -449508238,
    IPOD_THERETURNABLES_TEENAGEIMPOSTER = 208229661,
    IPOD_THESEXPISTOLS_PRETTYVACANT = 979212109,
    IPOD_THESTARSMISPLACED_PROPHETSANDKINGS = -1468019507,
    IPOD_THEWHITESTRIPES_GIRLYOUHAVENOFAITH = -1514823891,
    IPOD_TOMMYG_CANIGETAPIECEOFPEACE = -1175978277,
    IPOD_TOMMYG_DIY = 1432363724,
    IPOD_TOMMYG_ELALTOELFUEGO = 1325465390,
    IPOD_TOMMYG_EVERYONEUNDERTHESUN = 1129747688,
    IPOD_TOMMYG_FALLRISE = 881718456,
    IPOD_TOMMYG_FOLLOWNONE = -391674647,
    IPOD_TROUBLEANDREW_CHASEMONEY = -1797631405,
    IPOD_VALIANTTHOR_MANBEHINDTHECURTAIN = 1638032722,
    IPOD_XXXCHANGE_EVERYTHINGSSPINNING = 867915829,
    IPOD_XXXCHANGE_GROWANEWBODY = -946619473,
    IPOD_XXXCHANGE_MAGICMAGNETIC = -1762518560,
    IPOD_XXXCHANGE_WOWDOUBLEWOW = -1065867604,
    IPOD_ZTRIP_3PIECE = -1273633189,
    IPOD_ZTRIP_808METHOD = -357398269,
    IPOD_ZTRIP_ADDISONFACEPLANT = -2131023054,
    IPOD_ZTRIP_DEVASTATION = -1084095292,
    IPOD_ZTRIP_DUBROCKS = 856224767,
    IPOD_ZTRIP_KINGTACO = 676625266,
    IPOD_ZTRIP_SNAKEEYES = -1818016406,
    IPOD_ZTRIP_TILLTHEWHEELSFALLOFF = -2059287494,
    IPOD_ZZTOP_JUSTGOTPAID = -1729838690,
};

enum ePart_quad
{
    QUAD_INVALID = 0,
    QUAD_AGENTORANGE = 686898708,
    QUAD_AIRBOURNE = 187667472,
    QUAD_BADBRAINS = -401000657,
    QUAD_BLACKFLAG = 702016672,
    QUAD_BOOKERT = -1340104193,
    QUAD_CHEAPTRICK = -1163151865,
    QUAD_CHILDRENOFBODOM = 270819960,
    QUAD_DAVIDBOWIE = -1975832665,
    QUAD_DEADPREZ = 1773162072,
    QUAD_DEVO = 2050402615,
    QUAD_EDDIERAPLIFE = 416381511,
    QUAD_ERICB = -1054551826,
    QUAD_GANGSTARR = 1007941906,
    QUAD_HIT = 2014395758,
    QUAD_MOTORHEAD = -1022994772,
    QUAD_NIRVANA = 1041745752,
    QUAD_NWA = 2014402735,
    QUAD_RICKJAMES = 1499622146,
    QUAD_RICKROSS = -1906511815,
    QUAD_RIVERCITYTANLINES = -839533528,
    QUAD_STREETS = -660966029,
    QUAD_SLAYER = 100044729,
    QUAD_THEBRIEFS = -609973979,
    QUAD_THECOUP = 145399297,
    QUAD_THEEXPLODINGHEARTS = -293799845,
    QUAD_THERAMONES = -125844097,
    QUAD_THESEXPISTOLS = 1200321320,
    QUAD_VALIENTTHORR = -504859765,
    QUAD_ZZTOP = -1029347600,
};

namespace rw {
namespace audio {
namespace core {

class PlugIn;

} // namespace core
} // namespace audio
} // namespace rw

namespace Sk8 {
namespace Audio {

class CSTATE_Emitter;
class MusicSystem;
class SFXObjBase;

} // namespace Audio

class IScheduler;

namespace Audio {

/// Ambience sample slot: sound resource (pSnr), file name and id.
struct AmbienceInfo
{
    char *pSnr;
    char filename[32];
    int id;

    void Reset();
};

/// Plug-in chain slots of the ambience (AmbiencePlugInIndex) and announcer (AnnouncerPlugInIndex) voices:
/// where each audio plug-in (sound player, gain, send, ...) sits in the chain; the last enumerator is the
/// chain length.
enum AmbiencePlugInIndex
{
    AMBIENCE_SNDPLAYER_INDEX = 0,
    AMBIENCE_RECHANNEL_INDEX = 1,
    AMBIENCE_RESAMPLE_INDEX = 2,
    AMBIENCE_GAIN_INDEX = 3,
    AMBIENCE_LPF_INDEX = 4,
    AMBIENCE_SEND_INDEX = 5,
    AMBIENCE_MAX_INDEX = 6,
};

enum AnnouncerPlugInIndex
{
    ANNOUNCER_SUBMIX_INDEX = 0,
    ANNOUNCER_GAIN_INDEX = 1,
    ANNOUNCER_DELAY_INDEX = 2,
    ANNOUNCER_PAN2D_INDEX = 3,
    ANNOUNCER_SEND_INDEX = 4,
    ANNOUNCER_MAX_INDEX = 5,
};

/// Song of the DJ music environment: part, volume and duration.
struct DJSongInfo
{
    ePart_env6chan song;
    float volume;
    float duration;
};

/// Plug-in chain slots of the delay, environment send, environment sub-mix and flange voices
/// (DelayPlugInIndex to FlangePluginIndex); FLANGESUBTYPES numbers the two flange sub-voices.
enum DelayPlugInIndex
{
    DELAY_SUBMIX_INDEX = 0,
    DELAY_DELAY_INDEX = 1,
    DELAY_GAIN_INDEX = 2,
    DELAY_SEND_INDEX = 3,
    DELAY_MAX_INDEX = 4,
};

enum EnvSendSubPluginIndex
{
    ENVSEND_SUBMIX_INDEX = 0,
    ENVSENDSUB_SEND1 = 1,
    ENVSENDSUB_SEND2 = 2,
    ENVSENDSUB_MAX_INDEXES = 3,
};

enum EnvSubPluginIndex
{
    ENVSUB_SUBMIX_INDEX = 0,
    ENVSUB_GAIN_INDEX = 1,
    ENVSUB_PEAKIIR_INDEX = 2,
    ENVSUB_SENDRVRB_INDEX = 3,
    ENVSUB_SENDDELAY1_INDEX = 4,
    ENVSUB_SENDDELAY2_INDEX = 5,
    ENVSUB_MAX_INDEX = 6,
};

enum FLANGESUBTYPES
{
    FLANGE_SUB_0 = 0,
    FLANGE_SUB_1 = 1,
    FLANGE_MAX_SUBS = 2,
};

enum FlangePluginIndex
{
    FLANGE_SUBMIX_IDX = 0,
    FLANGE_DELAY_IDX = 1,
    FLANGE_NOTCH_IDX = 2,
    FLANGE_RVRBSEND_IDX = 3,
    FLANGE_DRYGAIN_IDX = 4,
    FLANGE_PAN2D_IDX = 5,
    FLANGE_MASTERSEND_IDX = 6,
    FLANGE_MAX_IDX = 7,
};

/// Song of the garage band music environment: part, volume and duration.
struct GarageBandSongInfo
{
    ePart_garage_band song;
    float volume;
    float duration;
};

/// Song of the in-game iPod music player: part, volume, duration and replay start node.
struct IPodSongInfo
{
    ePart_ipod song;
    float volume;
    float duration;
    int replay_start_node;
};

/// State of one low-frequency oscillator (cycle time, depth, base value, range, output) that drives an
/// attribute of an audio plug-in.
struct LFOParms
{
    float cycletime;
    float curtime;
    float depth;
    float base;
    float maxrange;
    float out;
    rw::audio::core::PlugIn *pPlugIn;
    int attribute;
};

/// Living-world (pedestrian) speech: the characters (eLWSpeechCharacter) and the maps from a character to
/// its Splicer character type, id, SED value and grunt index (tLWSpeechMap, LWSpeechMap).
enum eLWSpeechCharacter
{
    eLWSpeechCharacter_Photographer2_Mike = 38,
    eLWSpeechCharacter_Photographer1_Seb = 39,
    eLWSpeechCharacter_Teenage_Male1 = 51,
    eLWSpeechCharacter_Teenage_Male2 = 52,
    eLWSpeechCharacter_Teenage_Male3 = 53,
    eLWSpeechCharacter_Teenage_Female1 = 54,
    eLWSpeechCharacter_Teenage_Female2 = 55,
    eLWSpeechCharacter_Teenage_Female3 = 56,
    eLWSpeechCharacter_Businessman1 = 57,
    eLWSpeechCharacter_Businessman2 = 58,
    eLWSpeechCharacter_Businesswoman1 = 60,
    eLWSpeechCharacter_Businesswoman2 = 61,
    eLWSpeechCharacter_Adult_Male1 = 63,
    eLWSpeechCharacter_Adult_Male2 = 64,
    eLWSpeechCharacter_Adult_Male3 = 65,
    eLWSpeechCharacter_Adult_Female1 = 66,
    eLWSpeechCharacter_Adult_Female2 = 67,
    eLWSpeechCharacter_Adult_Female3 = 68,
    eLWSpeechCharacter_Granny1 = 72,
    eLWSpeechCharacter_Granny2 = 73,
    eLWSpeechCharacter_Granny3 = 74,
    eLWSpeechCharacter_Jock1 = 78,
    eLWSpeechCharacter_Jock2 = 79,
    eLWSpeechCharacter_Security_Guard1 = 89,
    eLWSpeechCharacter_Security_Guard2 = 90,
    eLWSpeechCharacter_Security_Guard3 = 91,
    eLWSpeechCharacter_Security_Guard4 = 92,
    eLWSpeechCharacter_Security_Guard5 = 93,
    eLWSpeechCharacter_Count = 26,
};

struct tLWSpeechMap
{
    SPCHLWType_CharType_Context Char_Type;
    SPCHLWType_Char_ID_Context Char_ID;
    int Char_ValueFromSED;
    int Char_SplicerGruntIndex;
};

struct LWSpeechMap
{
    eLWSpeechCharacter Character;
    tLWSpeechMap Mapping;
};

/// Song of the location (3-channel) music environment: part, volume and duration.
struct LocationSongInfo
{
    ePart_env3chan song;
    float volume;
    float duration;
};

/// Location music tuning: gain ramp curves and rock star zones (eRampCurve, eRockStarZone) and the
/// LocationalTweaks block of transition delay and times, channel gains and ramp types.
enum eRampCurve
{
    LINEAR = 0,
    EQUAL_POWER = 1,
    EXPONENTIAL = 2,
};

enum eRockStarZone
{
    MID_SPHERE = 0,
    INNER_SPHERE = 1,
    POINT_SOURCE = 2,
};

struct LocationalTweaks
{
    float rockstarTransitionDelay;
    float rockstarTransitionTime;
    float rockstarExitTime;
    float gainMonoChannel;
    float gainSurroundChannels;
    float gainRockStarChannels;
    eRockStarZone rockStarZone;
    eRampCurve monoRampType;
    eRampCurve surroundRampType;
    eRampCurve rockstarTransitionType;
    eRockStarZone panFocus;
};

/// Main-cast speech: the characters (eMCSpeechCharacter) and the maps from a character to its Splicer
/// character type, id, SED value and grunt index (tMCSpeechMap, MCSpeechMap).
enum eMCSpeechCharacter
{
    eMCSpeechCharacter_P_J_Ladd = 1,
    eMCSpeechCharacter_Paul_Rodriguez = 2,
    eMCSpeechCharacter_Pat_Duffy = 3,
    eMCSpeechCharacter_Chris_Cole = 4,
    eMCSpeechCharacter_Jason_Dill = 5,
    eMCSpeechCharacter_Mike_Caroll = 6,
    eMCSpeechCharacter_Mark_Gonzales = 7,
    eMCSpeechCharacter_Danny_Way = 8,
    eMCSpeechCharacter_Chris_Haslam = 9,
    eMCSpeechCharacter_Alex_Chalmers = 10,
    eMCSpeechCharacter_Ryan_Gallant = 11,
    eMCSpeechCharacter_Colin_Mackay = 12,
    eMCSpeechCharacter_Ryan_Smith = 13,
    eMCSpeechCharacter_Terry_Kennedy = 14,
    eMCSpeechCharacter_Jerry_Hsu = 15,
    eMCSpeechCharacter_Rob_Dyrdek = 16,
    eMCSpeechCharacter_Chris_Boykin = 17,
    eMCSpeechCharacter_John_Rattray = 18,
    eMCSpeechCharacter_Ali_Boulala = 19,
    eMCSpeechCharacter_Dennis_Busenitz = 20,
    eMCSpeechCharacter_Joel = 30,
    eMCSpeechCharacter_Fabio = 31,
    eMCSpeechCharacter_Eric = 32,
    eMCSpeechCharacter_Shingo = 33,
    eMCSpeechCharacter_Slappy = 35,
    eMCSpeechCharacter_Freeway = 36,
    eMCSpeechCharacter_Sammi = 37,
    eMCSpeechCharacter_Mike_Hawk = 38,
    eMCSpeechCharacter_Photographer_1 = 39,
    eMCSpeechCharacter_Skater_Male1 = 75,
    eMCSpeechCharacter_Skater_Male2 = 76,
    eMCSpeechCharacter_Skater_Male3 = 77,
    eMCSpeechCharacter_Skater_Female1 = 82,
    eMCSpeechCharacter_Skater_Female2 = 83,
    eMCSpeechCharacter_Skater_Female3 = 84,
    eMCSpeechCharacter_Count = 35,
};

struct tMCSpeechMap
{
    SPCHSK8Type_Main_Cast_Context Char_Type;
    SPCHSK8Type_Char_ID_Context Char_ID;
    int Char_ValueFromSED;
    int Char_SplicerGruntIndex;
};

struct MCSpeechMap
{
    eMCSpeechCharacter Character;
    tMCSpeechMap Mapping;
};

/// Plug-in chain slots of the master bus: sub-mix, sample capture and DAC output.
enum MasterPlugInIndex
{
    MASTER_SUBMIX_INDEX = 0,
    MASTER_SAMPLECAPTURE_INDEX = 1,
    MASTER_DAC_INDEX = 2,
    MASTER_MAX_INDEX = 3,
};

/// Base of the music system tasks: a unit of work run by an IScheduler, with a status, follow tasks that
/// start once it is done, and the MusicSystem it works on.
class MusicTask : public Sk8::ITask
{
public:
    /// Where a task is in its life cycle.
    enum eTaskStatus
    {
        TASK_READY = 0,
        TASK_BUSY = 1,
        TASK_PENDING_SUBTASKS = 2,
        TASK_COMPLETE = 3,
        TASK_FAILED = 4,
        TASK_CANCELLED = 5,
    };

    static const int MAX_FOLLOW_TASKS;
protected:
    MusicSystem *mpMusicSystem;
private:
    eastl::vector<MusicTask *,eastl::allocator> mFollowTasks;
    MusicTask::eTaskStatus mStatus;
    float mTime;
    Sk8::IScheduler *mScheduler;
    unsigned int mTaskHandle;

public:
    MusicTask(MusicSystem *musicSystem);

    virtual ~MusicTask();

    virtual void OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle);

    virtual const char *GetTaskName() const;

    virtual MusicTask::eTaskStatus GetStatus();

    virtual bool Failed();

    virtual bool IsStarted();

    virtual bool IsDone();

    virtual void SetStatus(MusicTask::eTaskStatus status);

    virtual void AddFollowTask(MusicTask *followTask);
};

/// Switches the music system to a stream track (SwitchStreamTrack); done once that succeeds.
class MusicAcquireStreamTask : public MusicTask
{
    int mTrackID;

public:
    MusicAcquireStreamTask(MusicSystem *musicSystem, int trackID);

    virtual bool IsDone();
};

/// Ids of the audio sound banks (system, main, contacts, rail, skateboard, wheels, ambience, music, ...).
enum eBankID
{
    eBankID_System = 0,
    eBankID_Main = 1,
    eBankID_Contacts = 2,
    eBankID_Rail = 3,
    eBankID_SkateBoard = 4,
    eBankID_Wheels = 5,
    eBankID_Cracks = 6,
    eBankID_Ambience = 7,
    eBankID_Music = 8,
    eBankID_Tricks = 9,
    eBankID_TrafficEngine = 10,
    eBankID_TrafficSkids = 11,
    eBankID_TrafficHorn = 12,
    eBankID_TrafficWoosh = 13,
    eBankID_Pedestrian = 14,
    eBankID_Clothing = 15,
    eBankID_Crowd = 16,
    eBankID_Treatments = 17,
    eBankID_MaxBanks = 18,
};

/// Loads a file into a sound bank through the AudioAssetManager; done when the data has loaded.
class MusicSyncLoadTask : public MusicTask
{
protected:
    const char *mFileName;
    eBankID mBankID;
    int mSfxID;

public:
    MusicSyncLoadTask(MusicSystem *musicSystem, const char *fileName, eBankID bankID, int sfxID);

    virtual void OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle);

    virtual bool IsDone();
};

/// MusicSyncLoadTask for an SFX object that is loaded asynchronously.
class MusicAsyncLoadTask : public MusicSyncLoadTask
{
    SFXObjBase *mSfxObj;

public:
    MusicAsyncLoadTask(MusicSystem *musicSystem, const char *fileName, eBankID bankID, int sfxID, SFXObjBase *sfxObj);

    virtual void OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle);

    virtual bool IsDone();
};

/// Caches the data of a stream track (PATH_cachestreamdata), synchronously when asked to.
class MusicCacheStreamDataTask : public MusicTask
{
    const char *mFileName;
    int mTrackID;
    int mSubBank;
    bool mSynchronous;

public:
    MusicCacheStreamDataTask(MusicSystem *musicSystem, const char *fileName, int trackID, int subbank, bool synchronous);

    virtual void OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle);
};

/// Creates a stream track (CreateStreamTrack); fails when no track is created.
class MusicCreateStreamTask : public MusicTask
{
    int mTrackID;

public:
    MusicCreateStreamTask(MusicSystem *musicSystem, int trackID);

    virtual void OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle);
};

/// Sends an event to a stream track (PATH_event).
class MusicEventTask : public MusicTask
{
    int mTrackID;
    int mEventID;

public:
    MusicEventTask(MusicSystem *musicSystem, int trackID, int eventID);

    virtual void OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle);
};

/// Task that is done once its wait time has passed.
class MusicWaitTask : public MusicTask
{
protected:
    double mWaitTime;
private:
    double mStartTime;

public:
    MusicWaitTask(MusicSystem *musicSystem, double waitTime);

    virtual bool IsDone();
};

/// Fades a stream track to a volume over its wait time (PATH_volumefade).
class MusicFadeTask : public MusicWaitTask
{
    int mTrackID;
    int mFadeTo;

public:
    MusicFadeTask(MusicSystem *musicSystem, int trackID, int fadeTo, double fadeTime);

    virtual void OnTask(const float dT, Sk8::IScheduler *scheduler, unsigned int taskhandle);
};

/// Chains tasks: AddTask makes a task the follow task of the last one added, HeadTask is the first.
class MusicTaskBuilder
{
    MusicTask *mHeadTask;
    MusicTask *mTailTask;

public:
    MusicTaskBuilder();

    void AddTask(MusicTask *task);

    MusicTask *HeadTask();
};

/// Music tuning values: chase cool-down time, how close a race counts as close, and the look-ahead
/// times for interactive and licensed music.
struct MusicTweaks
{
    float chaseCoolDownTime;
    float raceIsClose;
    float lookAheadInteractive;
    float lookAheadLicensed;
};

/// Characters (the player, the pro skaters, ...) of the NIS speech samples (NISSample) and SED id mappings
/// (tSEDIDMapping).
enum eSk8Characters : int
{
    eSk8Character_Player = 0,
    eSk8Character_Ladd = 1,
    eSk8Character_Rodriquez = 2,
    eSk8Character_Duffy = 3,
    eSk8Character_Cole = 4,
    eSk8Character_Dill = 5,
    eSk8Character_Caroll = 6,
    eSk8Character_Gonzales = 7,
    eSk8Character_Way = 8,
    eSk8Character_Haslam = 9,
    eSk8Character_Chalmers = 10,
    eSk8Character_Gallant = 11,
    eSk8Character_Mackay = 12,
    eSk8Character_Smith = 13,
    eSk8Character_Kennedy = 14,
    eSk8Character_Hsu = 15,
    eSk8Character_Dyrdek = 16,
    eSk8Character_Boykin = 17,
    eSk8Character_Rattray = 18,
    eSk8Character_Boulala = 19,
    eSk8Character_Busenitz = 20,
    eSk8Character_Joel = 21,
    eSk8Character_Fabio = 22,
    eSk8Character_Eric = 23,
    eSk8Character_Shingo = 24,
    eSk8Character_Slappy = 25,
    eSk8Character_Freeway = 26,
    eSk8Character_Sammy = 27,
    eSk8Character_MikeHawk = 28,
    eSk8Character_Photographer1 = 29,
    eSk8Character_Photographer2 = 30,
    eSk8Character_CameraMan = 31,
    eSk8Character_Announcer = 32,
    eSk8Character_ESPN = 33,
    eSk8Character_Post = 34,
    eSk8Character_Unknown = 35,
    eSk8Character_TeenMale1 = 36,
    eSk8Character_TeenMale2 = 37,
    eSk8Character_TeenMale3 = 38,
    eSk8Character_TeenFemale1 = 39,
    eSk8Character_TeenFemale2 = 40,
    eSk8Character_TeenFemale3 = 41,
    eSk8Character_Max = 42,
};

/// NIS (cutscene) speech sample slot: sound resource (pSnr), file name, character and event.
struct NISSample
{
    char *pSnr;
    char filename[32];
    eSk8Characters character;
    int event;

    void Reset();
};

/// Plug-in attribute each LFO drives: notch, delay and pan of the two reverbs, delay and notch of the two
/// flangers; LFO_MAX is the count.
enum PLUGINLFOTYPES
{
    LFO_RVRB0_NOTCH = 0,
    LFO_RVRB0_DELAY0 = 1,
    LFO_RVRB0_DELAY1 = 2,
    LFO_RVRB0_PANLEFT = 3,
    LFO_RVRB0_PANRIGHT = 4,
    LFO_RVRB1_NOTCH = 5,
    LFO_RVRB1_DELAY0 = 6,
    LFO_RVRB1_DELAY1 = 7,
    LFO_RVRB1_PANLEFT = 8,
    LFO_RVRB1_PANRIGHT = 9,
    LFO_FLNG0_DELAY = 10,
    LFO_FLNG0_NOTCH = 11,
    LFO_FLNG1_DELAY = 12,
    LFO_FLNG1_NOTCH = 13,
    LFO_MAX = 14,
};

/// Play list order (ordered, shuffled, shuffled from the start) and the play history of a list
/// (PlayListHistory).
enum ePlayListMode
{
    PLAYLIST_ORDERED = 0,
    PLAYLIST_SHUFFLE = 1,
    PLAYLIST_SHUFFLESTART = 2,
    PLAYLIST_MAX = 3,
};

struct PlayListHistory
{
    unsigned __int64 playListKey;
    int current;
    int playedFlags;
    float playListDuration;
    ePlayListMode playListMode;
};

/// Plug-in chain slots of the generic voice: sound player, rechannel, resample, gain, filters, limiter, sends.
enum PlugInIndex
{
    SNDPLAYER_INDEX = 0,
    RECHANNEL_INDEX = 1,
    RESAMPLE_INDEX = 2,
    GAIN_INDEX = 3,
    SEND_TO_REVERB_INDEX = 4,
    HIGHFIR64_INDEX = 5,
    HIGHIIR2_INDEX = 6,
    LOWFIR64_INDEX = 7,
    LOWIIR2_INDEX = 8,
    BANDPASSFIR64_INDEX = 9,
    BANDPASSIIR2_INDEX = 10,
    LOWSHELF_INDEX = 11,
    HIGHSHELF_INDEX = 12,
    PEAKING_INDEX = 13,
    LIMITER_INDEX = 14,
    SEND_TO_DELAY_INDEX = 15,
    SEND_INDEX = 16,
    MAX_INDEX = 17,
};

/// Song of the quad (4-channel) music environment: part, volume and duration.
struct QuadSongInfo
{
    ePart_quad song;
    float volume;
    float duration;
};

/// Plug-in chain slots of the reverb (delay stage, filter stage, whole reverb), skateboard, speech, test
/// reverb and wheels voices.
enum ReverbDelayStagePluginIndex
{
    RVRBDELAY_SUBMIX_INDEX = 0,
    RVRBDELAY_DELAY_INDEX = 1,
    RVRBDELAY_HPF_INDEX = 2,
    RVRBDELAY_LPF_INDEX = 3,
    RVRBDELAY_GAIN_INDEX = 4,
    RVRBDELAY_2DPAN_INDEX = 5,
    RVRBDELAY_SEND_INDEX = 6,
    RVRBDELAY_MAX_INDEX = 7,
};

enum ReverbFilterStagePluginIndex
{
    RVRBFILT_SUBMIX_INDEX = 0,
    RVRBFILT_HPF_INDEX = 1,
    RVRBFILT_LPF_INDEX = 2,
    RVRBFILT_GAIN_INDEX = 3,
    RVRBFILT_PAN2D_INDEX = 4,
    RVRBFILT_SEND_INDEX = 5,
    RVRBFILT_MAX_INDEX = 6,
};

enum ReverbPlugInIndex
{
    REVERB_SUBMIX_INDEX = 0,
    REVERB_DELAY_INDEX = 1,
    REVERB_MODEL1_INDEX = 2,
    REVERB_GAIN_INDEX = 3,
    REVERB_ROUTELEFT_INDEX = 4,
    REVERB_ROUTERIGHT_INDEX = 5,
    REVERB_MAX_INDEX = 6,
};

enum SkateboardPlugInIndex
{
    SKATEBOARD_SUBMIX_INDEX = 0,
    SKATEBOARD_HIGHPASS_INDEX = 1,
    SKATEBOARD_LOWPASS_INDEX = 2,
    SKATEBOARD_HILBERT_INDEX = 3,
    SKATEBOARD_RINGMOD_INDEX = 4,
    SKATEBOARD_SEND_FLANGE_INDEX = 5,
    SKATEBOARD_SEND_WET_INDEX = 6,
    SKATEBOARD_PAN_INDEX = 7,
    SKATEBOARD_SEND_INDEX = 8,
    SKATEBOARD_MAX_INDEX = 9,
};

enum SpeechPlugInIndex
{
    SPEECH_SNDPLAYER_INDEX = 0,
    SPEECH_RECHANNEL_INDEX = 1,
    SPEECH_RESAMPLE_INDEX = 2,
    SPEECH_GAIN_INDEX = 3,
    SPEECH_HIGHPASS_INDEX = 4,
    SPEECH_LOWPASS_INDEX = 5,
    SPEECH_SEND_WET_INDEX = 6,
    SPEECH_SEND_SPECIAL_INDEX = 7,
    SPEECH_PAN_INDEX = 8,
    SPEECH_SEND_INDEX = 9,
    SPEECH_MAX_INDEX = 10,
};

enum TestReverbPlugInIndex
{
    TEST_REVERB_SUBMIX_INDEX = 0,
    TEST_REVERB_MODEL1_INDEX = 1,
    TEST_REVERB_GAIN_INDEX = 2,
    TEST_REVERB_SEND_INDEX = 3,
    TEST_REVERB_MAX_INDEX = 4,
};

enum WheelsPlugInIndex
{
    WHEELS_SUBMIX_INDEX = 0,
    WHEELS_NOTCH_INDEX = 1,
    WHEELS_SHELF_INDEX = 2,
    WHEELS_SEND_FLANGE = 3,
    WHEELS_SEND_WET_INDEX = 4,
    WHEELS_PAN_INDEX = 5,
    WHEELS_SEND_INDEX = 6,
    WHEELS_MAX_INDEX = 7,
};

/// Announcer speech (AN): the announcer characters and the speech sample ids.
enum eANSpeech_Char
{
    eANSpeech_Char_kSPCH3_Invalid_Char_ID = 0,
    eANSpeech_Char_kSPCH3_Char_ID_Ladd = 1,
    eANSpeech_Char_kSPCH3_Char_ID_Prod = 2,
    eANSpeech_Char_kSPCH3_Char_ID_Duff = 3,
    eANSpeech_Char_kSPCH3_Char_ID_Cole = 4,
    eANSpeech_Char_kSPCH3_Char_ID_Dill = 5,
    eANSpeech_Char_kSPCH3_Char_ID_MCar = 6,
    eANSpeech_Char_kSPCH3_Char_ID_Gonz = 7,
    eANSpeech_Char_kSPCH3_Char_ID_Dway = 8,
    eANSpeech_Char_kSPCH3_Char_ID_CHas = 9,
    eANSpeech_Char_kSPCH3_Char_ID_Alex = 10,
    eANSpeech_Char_kSPCH3_Char_ID_Gall = 11,
    eANSpeech_Char_kSPCH3_Char_ID_CMac = 12,
    eANSpeech_Char_kSPCH3_Char_ID_Smit = 13,
    eANSpeech_Char_kSPCH3_Char_ID_TKen = 14,
    eANSpeech_Char_kSPCH3_Char_ID_JHsu = 15,
    eANSpeech_Char_kSPCH3_Char_ID_Dyrd = 16,
    eANSpeech_Char_kSPCH3_Char_ID_Black = 17,
    eANSpeech_Char_kSPCH3_Char_ID_Ratt = 18,
    eANSpeech_Char_kSPCH3_Char_ID_Ali = 19,
    eANSpeech_Char_kSPCH3_Char_ID_Buse = 20,
    eANSpeech_Char_kSPCH3_Char_ID_Fab = 21,
    eANSpeech_Char_kSPCH3_Char_ID_Eric = 22,
    eANSpeech_Char_kSPCH3_Char_ID_Shin = 23,
    eANSpeech_Char_kSPCH3_Char_ID_Samm = 24,
    eANSpeech_Char_kSPCH3_Char_ID_Plyr = 25,
    eANSpeech_Char_kSPCH3_Char_ID_Mike = 26,
    eANSpeech_Char_Count = 27,
};

enum eAN_SpeechSample
{
    eAN_SpeechSample_A0103_47_FEDisqualified = 24578,
    eAN_SpeechSample_A0104_47_OutOfBounds = 24579,
    eAN_SpeechSample_A0105_47_Leaderboard_NewLeader = 24580,
    eAN_SpeechSample_A0106_47_Leaderboard_NoNewLead = 24581,
    eAN_SpeechSample_A0108_47_PositiveTrickResponse = 24583,
    eAN_SpeechSample_A0109_47_SuperSlam = 24584,
    eAN_SpeechSample_A0201_47_NPCKnockdown = 24588,
    eAN_SpeechSample_A0202_47_NewLeader = 24589,
    eAN_SpeechSample_A0203_47_TimeWarning = 24590,
    eAN_SpeechSample_A0204_47_TimeUpLeaderbaord = 24591,
    eAN_SpeechSample_A0207_47_FinalRoundStart = 24594,
    eAN_SpeechSample_A0208_47_NoLeadChange_Idle = 24595,
    eAN_SpeechSample_A0210_47_ProSickTrick = 24597,
    eAN_SpeechSample_A0301_47_RamplLandGood = 24599,
    eAN_SpeechSample_A0304_47_PlayerFinalRoundStart = 24602,
    eAN_SpeechSample_A0306_47_GapLandGood = 24604,
    eAN_SpeechSample_A0350_47_PipeLand = 24609,
    eAN_SpeechSample_A0111_47_Leaderboard = 24610,
    eAN_SpeechSample_A0400_46_RoundStarts = 24611,
    eAN_SpeechSample_A0401_46_NewLeader = 24612,
    eAN_SpeechSample_A0402_46_BonusTrickNPC = 24613,
    eAN_SpeechSample_A0403_46_BonusTrickPlayer = 24614,
    eAN_SpeechSample_A0404_46_NoNewLeaderComments = 24615,
    eAN_SpeechSample_A0405_46_OutOfBounds = 24616,
    eAN_SpeechSample_A0406_46_Time_Best_Trick = 24617,
    eAN_SpeechSample_A0407_46_Slam = 24618,
    eAN_SpeechSample_A0408_46_SuperSlam = 24619,
    eAN_SpeechSample_A0409_46_PositiveReaction = 24620,
    eAN_SpeechSample_A0410_46_1stRoundTimeUp = 24621,
    eAN_SpeechSample_A0411_46_RoundXTimeUp = 24622,
    eAN_SpeechSample_A0412_46_LastRoundPlayerLose = 24623,
    eAN_SpeechSample_A0413_46_LastRoundPlayerWin = 24624,
    eAN_SpeechSample_A0414_46_Warning = 24625,
    eAN_SpeechSample_A0415_46_Disqualified = 24626,
    eAN_SpeechSample_A0107_47_Slam = 24629,
    eAN_SpeechSample_A0416_46_Time_Jam = 24630,
    eAN_SpeechSample_A0209_47_Street_PlyrWin = 24631,
    eAN_SpeechSample_A0307_47_MegaRamp_Plyr = 24632,
    eAN_SpeechSample_Count = 38,
};

/// Messages of the ambience system: dynamic mode, positions, and creating, updating, deleting and finding
/// volumes.
enum eAmbienceMessages
{
    eAmbienceMessages_DynamicMode = 0,
    eAmbienceMessages_RequestPosition = 1,
    eAmbienceMessages_CurrentPosition = 2,
    eAmbienceMessages_CreateVolume = 3,
    eAmbienceMessages_UpdateVolume = 4,
    eAmbienceMessages_DeleteVolume = 5,
    eAmbienceMessages_GetCurrentVolume = 6,
    eAmbienceMessages_CurrentVolume = 7,
    eAmbienceMessages_FindVolume = 8,
    eAmbienceMessages_Done = 9,
    eAmbienceMessages_Invalid = 10,
    eAmbienceMessages_Count = 11,
};

/// Playback state of an ambience: none, playing, fading out, fading in.
enum eAmbienceState
{
    eAmbienceState_None = 0,
    eAmbienceState_Playing = 1,
    eAmbienceState_FadeOut = 2,
    eAmbienceState_FadeIn = 3,
};

/// Asset loading: status of an asset (empty, loaded, loading, unloading), kind of asset (data, AEMS bank,
/// Splicer data) and status of the asynchronous loader.
enum eAssetStatus
{
    eAssetStatus_Empty = 0,
    eAssetStatus_Loaded = 1,
    eAssetStatus_Loading = 2,
    eAssetStatus_Unloading = 3,
};

enum eAssetType
{
    eAssetType_Data = 0,
    eAssetType_AEMSBank = 1,
    eAssetType_SplicerData = 2,
    eAssetType_Max = 3,
};

enum eAsyncStatus
{
    eAsyncStatus_Idle = 0,
    eAsyncStatus_Loading = 1,
    eAsyncStatus_Disabled = 2,
};

/// Azimuth source of a voice: Nicotine or external.
enum eAzimState
{
    eAzimState_Nicotine = 0,
    eAzimState_External = 1,
};

/// Cameraman speech (CM): chaser, follow, progression and spot categories, the cameraman characters and the
/// speech sample ids.
enum eCMChaser
{
    eCMChaser_Invalid = 0,
    eCMChaser_General = 1,
    eCMChaser_Granny = 2,
    eCMChaser_Security = 3,
    eCMChaser_Jock = 4,
    eCMChaser_Count = 5,
};

enum eCMFollows
{
    eCMFollows_Invalid = 0,
    eCMFollows_Gen = 1,
    eCMFollows_Gonz = 2,
    eCMFollows_Free = 3,
    eCMFollows_Count = 4,
};

enum eCMProgression
{
    eCMProgression_Invalid = 0,
    eCMProgression_Unknown = 1,
    eCMProgression_Amateur = 2,
    eCMProgression_Pro = 3,
    eCMProgression_Count = 4,
};

enum eCMSpeech_Char
{
    eCMSpeech_Char_Invalid = 0,
    eCMSpeech_Char_Ladd = 1,
    eCMSpeech_Char_Prod = 2,
    eCMSpeech_Char_Duff = 3,
    eCMSpeech_Char_Cole = 4,
    eCMSpeech_Char_Dill = 5,
    eCMSpeech_Char_Mcar = 6,
    eCMSpeech_Char_Gonz = 7,
    eCMSpeech_Char_Dway = 8,
    eCMSpeech_Char_Chas = 9,
    eCMSpeech_Char_Alex = 10,
    eCMSpeech_Char_Gall = 11,
    eCMSpeech_Char_Cmac = 12,
    eCMSpeech_Char_Smit = 13,
    eCMSpeech_Char_Tken = 14,
    eCMSpeech_Char_Jhsu = 15,
    eCMSpeech_Char_Dyrd = 16,
    eCMSpeech_Char_Big = 17,
    eCMSpeech_Char_Ratt = 18,
    eCMSpeech_Char_Ali = 19,
    eCMSpeech_Char_Buse = 20,
    eCMSpeech_Char_Joel = 21,
    eCMSpeech_Char_Fabio = 22,
    eCMSpeech_Char_Eric = 23,
    eCMSpeech_Char_Shingo = 24,
    eCMSpeech_Char_Slappy = 25,
    eCMSpeech_Char_Free = 26,
    eCMSpeech_Char_Sammi = 27,
    eCMSpeech_Char_Mike = 28,
    eCMSpeech_Char_Seb = 29,
    eCMSpeech_Char_Count = 30,
};

enum eCMSpots
{
    eCMSpots_Invalid = 0,
    eCMSpots_General = 1,
    eCMSpots_Gap = 2,
    eCMSpots_Ledge = 3,
    eCMSpots_Rail = 4,
    eCMSpots_Count = 5,
};

enum eCM_SpeechSample
{
    eCM_SpeechSample_C0204_PostRaceWin = 16391,
    eCM_SpeechSample_C0205_PostRaceLose = 16392,
    eCM_SpeechSample_C0208_DeathRace_MissGates = 16393,
    eCM_SpeechSample_C0314_SKATE_PostWin = 16398,
    eCM_SpeechSample_C0315_SKATE_PostLose = 16399,
    eCM_SpeechSample_C0600_GenChase_GettingAway = 16406,
    eCM_SpeechSample_C0601_GenChase_GettingClose = 16407,
    eCM_SpeechSample_C0602_GenChase_CatchAttempt = 16408,
    eCM_SpeechSample_C0603_GenChase_CatchFail = 16409,
    eCM_SpeechSample_C0605_Chase_Initiate = 16411,
    eCM_SpeechSample_C0606_Chase_Join = 16412,
    eCM_SpeechSample_C0607_Chase_TooLong = 16413,
    eCM_SpeechSample_C0609_Chase_CatchPlayer = 16414,
    eCM_SpeechSample_C0701_Start = 16416,
    eCM_SpeechSample_C0702_LineIndicatorLow = 16417,
    eCM_SpeechSample_C0704_LineIndicatorMaintain = 16418,
    eCM_SpeechSample_C0705_TimeLimitWarning = 16419,
    eCM_SpeechSample_C0710_SuccessToss = 16423,
    eCM_SpeechSample_C0711_SuccessKeep = 16424,
    eCM_SpeechSample_C0803_GenVehCollideWithPlayer = 16425,
    eCM_SpeechSample_C0810_NPCKnockdown_Skater = 16426,
    eCM_SpeechSample_C0811_NPCKnockdown_Guard = 16427,
    eCM_SpeechSample_C0812_NPCKnockdown_Jock = 16428,
    eCM_SpeechSample_C0814_NPCKnockdown_Granny = 16430,
    eCM_SpeechSample_C0816_Slam = 16431,
    eCM_SpeechSample_C0817_HeadImpact = 16432,
    eCM_SpeechSample_C0820_GroinImpact = 16433,
    eCM_SpeechSample_C0841_NewClothes = 16435,
    eCM_SpeechSample_C0907_EfficientPushing = 16440,
    eCM_SpeechSample_C0911_PlayerIsPoor = 16441,
    eCM_SpeechSample_C1502_Pro_Greet = 16468,
    eCM_SpeechSample_C0815_NPCKnockdown_General = 16480,
    eCM_SpeechSample_C0835_ProlongedGameAbsence = 16482,
    eCM_SpeechSample_C0838_NewBoardNotSponsor = 16483,
    eCM_SpeechSample_C0906_InefficientPushing = 16484,
    eCM_SpeechSample_C1404_LeaderLost = 16506,
    eCM_SpeechSample_C1905_Basic_Success = 16508,
    eCM_SpeechSample_C1203_SpotFound = 16509,
    eCM_SpeechSample_C1202_SpotOwned = 16510,
    eCM_SpeechSample_C1006_OutOfBounds = 16511,
    eCM_SpeechSample_C1003_Loss = 16512,
    eCM_SpeechSample_C1002_BigWin = 16513,
    eCM_SpeechSample_C1001_Win = 16514,
    eCM_SpeechSample_C0760_AllObjectivesComplete = 16516,
    eCM_SpeechSample_C0759_OneObjectiveLeft = 16517,
    eCM_SpeechSample_C0715_NoSkateZoneNotInside = 16534,
    eCM_SpeechSample_C0714_NoSkateZoneInside = 16535,
    eCM_SpeechSample_C0413_PostLoseJam = 16538,
    eCM_SpeechSample_C0706_Success = 16542,
    eCM_SpeechSample_C0707_FailLineIndicator = 16543,
    eCM_SpeechSample_C1902_Distracted = 16545,
    eCM_SpeechSample_C1907_Basics_HiOllie = 16550,
    eCM_SpeechSample_C1910_Basics_6to2Opposite = 16553,
    eCM_SpeechSample_C1911_Basics_6to2Bail = 16554,
    eCM_SpeechSample_C1915_Basics_ShuvitOpposite = 16558,
    eCM_SpeechSample_C1934_AirGrabs_WeakAir = 16576,
    eCM_SpeechSample_C1938_AirGrabs_AirGrabQuick = 16580,
    eCM_SpeechSample_C1942_AirGrabs_NotEnoughSpin = 16584,
    eCM_SpeechSample_C1944_AirGrabs_SpinGrabBail = 16586,
    eCM_SpeechSample_C1948_AirGrabs_AirTweakQuick = 16590,
    eCM_SpeechSample_C1949_AirGrabs_AirTweakBail = 16591,
    eCM_SpeechSample_C1952_Grinds_Ledge = 16594,
    eCM_SpeechSample_C1954_Grinds_ShortGrind = 16596,
    eCM_SpeechSample_C1956_Grinds_BailAfterGrind = 16598,
    eCM_SpeechSample_C0309_RepeatTrick = 16602,
    eCM_SpeechSample_C0404_PostWinBestTrick = 16603,
    eCM_SpeechSample_C0405_PostLoseBestTrick = 16604,
    eCM_SpeechSample_C0412_PostWinJam = 16605,
    eCM_SpeechSample_C0708_FailTimeLimit = 16606,
    eCM_SpeechSample_C0761_LeaveNoSk8 = 16635,
    eCM_SpeechSample_C0842_ChangeClothes = 16648,
    eCM_SpeechSample_C0943_GeneralAttaboys = 16652,
    eCM_SpeechSample_C0944_ReplayWorthy = 16653,
    eCM_SpeechSample_C1702_JDill_NoFlipIn = 16656,
    eCM_SpeechSample_C1703_JDill_ManualLost = 16657,
    eCM_SpeechSample_C1704_JDill_NoFlipOut = 16658,
    eCM_SpeechSample_C1706_PRod_GateMiss = 16659,
    eCM_SpeechSample_C1708_PRod_StayClose = 16660,
    eCM_SpeechSample_C1710_PRod_NoOllieWarning = 16661,
    eCM_SpeechSample_C1714_DWay_PushFail = 16663,
    eCM_SpeechSample_C1715_DWay_StoppedFail = 16664,
    eCM_SpeechSample_C1719_CHas_NoFlipIn = 16666,
    eCM_SpeechSample_C1720_CHas_InGrindComments = 16667,
    eCM_SpeechSample_C1721_CHas_NoFlipOut = 16668,
    eCM_SpeechSample_C1722_CHas_GrindLoss = 16669,
    eCM_SpeechSample_C1725_MCar_Line_Warning = 16671,
    eCM_SpeechSample_C1727_MCar_TimeWarning = 16672,
    eCM_SpeechSample_C1931_AdvFlips_6to10Opposite = 16673,
    eCM_SpeechSample_C0830_SlamFrequencyHigh = 16674,
    eCM_SpeechSample_C0929_PerBest_VLongManual = 16678,
    eCM_SpeechSample_C0930_PerBest_MaxSpeedDuring = 16679,
    eCM_SpeechSample_C0931_PerBest_MaxSpeedAfter = 16680,
    eCM_SpeechSample_C0932_PerBest_AirTimeLandOnBoar = 16681,
    eCM_SpeechSample_C0933_PerBest_VLongGrind = 16682,
    eCM_SpeechSample_C0934_PerBest_VLongLine = 16683,
    eCM_SpeechSample_C0928_PerBest_HugeDrop = 16684,
    eCM_SpeechSample_C0927_PerBest_HugeGap = 16685,
    eCM_SpeechSample_C1707_PRod_MissedGatesFail = 16686,
    eCM_SpeechSample_C1716_Dway_TrickCallout = 16687,
    eCM_SpeechSample_C1713_DWay_NoPushPrompt = 16688,
    eCM_SpeechSample_C0302_SKATE_Reveal = 16689,
    eCM_SpeechSample_C0201_FirstRace = 16690,
    eCM_SpeechSample_C210_45_WrongWay = 16691,
    eCM_SpeechSample_C0836_Gen_Idle = 16692,
    eCM_SpeechSample_C0914_ShopEntry = 16693,
    eCM_SpeechSample_C938_45_BestGen = 16695,
    eCM_SpeechSample_C1301_Photo_Success = 16696,
    eCM_SpeechSample_C1302_photo_fail = 16697,
    eCM_SpeechSample_C1501_Pro_Encounter = 16698,
    eCM_SpeechSample_C1705_JDill_Success = 16699,
    eCM_SpeechSample_C1709_Prod_Cya = 16700,
    eCM_SpeechSample_C1711_Prod_Success = 16701,
    eCM_SpeechSample_C1717_Dway_Success = 16702,
    eCM_SpeechSample_C1723_Chas_Success = 16703,
    eCM_SpeechSample_C1726_MCar_Time_Expire = 16704,
    eCM_SpeechSample_C1728_MCar_Succ = 16705,
    eCM_SpeechSample_C1729_MCar_Start = 16706,
    eCM_SpeechSample_C1901_Idle = 16707,
    eCM_SpeechSample_C1904_Basics_Start = 16709,
    eCM_SpeechSample_C1906_Basic_Ollie = 16710,
    eCM_SpeechSample_C1401_Leader_Far = 16711,
    eCM_SpeechSample_C1908_OllieKudo = 16712,
    eCM_SpeechSample_C1909_Basic_Flip = 16713,
    eCM_SpeechSample_C1912_Kick_Succ = 16714,
    eCM_SpeechSample_C1913_Flip_Succ = 16715,
    eCM_SpeechSample_C1914_Basic_Shuv = 16716,
    eCM_SpeechSample_C1917_ShuvSuccess = 16717,
    eCM_SpeechSample_C1918_Basic_Success = 16718,
    eCM_SpeechSample_C1919_Timimg_Start = 16719,
    eCM_SpeechSample_C1921_Timing_Success = 16720,
    eCM_SpeechSample_C1930_AdvStart = 16726,
    eCM_SpeechSample_C1933_GetAir = 16727,
    eCM_SpeechSample_C1935_Air_Success = 16728,
    eCM_SpeechSample_C1936_Air_Grab = 16729,
    eCM_SpeechSample_C1937_Air_GroundGrab = 16730,
    eCM_SpeechSample_C1939_Air_Slam = 16731,
    eCM_SpeechSample_C1940_Air_Succ = 16732,
    eCM_SpeechSample_C1941_Air_Spin = 16733,
    eCM_SpeechSample_C1946_Air_Tweak = 16735,
    eCM_SpeechSample_C1947_AirGrab = 16736,
    eCM_SpeechSample_C1950_AirGrab_Success = 16737,
    eCM_SpeechSample_C1951_Grind_Start = 16738,
    eCM_SpeechSample_C1958_BothRails = 16740,
    eCM_SpeechSample_C1959_Tut_Cmplt = 16741,
    eCM_SpeechSample_C2300_PersonalBest = 16742,
    eCM_SpeechSample_C2301_NewSpot = 16743,
    eCM_SpeechSample_C2302_NewTrick = 16744,
    eCM_SpeechSample_C2307_Sequence = 16748,
    eCM_SpeechSample_C2920_Pool_5 = 16799,
    eCM_SpeechSample_C2905_FilmRemind = 16802,
    eCM_SpeechSample_C2907_Best_Trick_Remind = 16803,
    eCM_SpeechSample_C2908_Regs_Go = 16804,
    eCM_SpeechSample_C2912_PoolMike = 16807,
    eCM_SpeechSample_C2914_Pros_in_World = 16809,
    eCM_SpeechSample_C2915_SponRemind = 16810,
    eCM_SpeechSample_C2916_Pool_2 = 16811,
    eCM_SpeechSample_C2917_PoolGall = 16812,
    eCM_SpeechSample_C2918_Pool_4 = 16813,
    eCM_SpeechSample_C2919_1st_Team_Vid = 16814,
    eCM_SpeechSample_C2921_Pool_5_alt = 16815,
    eCM_SpeechSample_C2922_2nd_Spon_Switch = 16816,
    eCM_SpeechSample_C2925_Pool_Gonz = 16819,
    eCM_SpeechSample_C2926_Gonz_remind = 16820,
    eCM_SpeechSample_C2927_Pool_7 = 16821,
    eCM_SpeechSample_C2928_Leave_Photo_Chall = 16822,
    eCM_SpeechSample_C2929_AntiHeroFilm = 16823,
    eCM_SpeechSample_C2930_Race_Remind = 16824,
    eCM_SpeechSample_C2931_Mike_Thrasher = 16825,
    eCM_SpeechSample_C2932_Shoe_Sponsor = 16826,
    eCM_SpeechSample_C2934_Poll_Chalm = 16827,
    eCM_SpeechSample_C2936_Pool_Ratt = 16829,
    eCM_SpeechSample_C2937_Pool_Duff = 16830,
    eCM_SpeechSample_C2938_Rob_Big = 16831,
    eCM_SpeechSample_C2989_XGame_Remind = 16832,
    eCM_SpeechSample_C2901_Shingo_Remind = 16833,
    eCM_SpeechSample_C2902_Mcar_Appear = 16834,
    eCM_SpeechSample_C1932_Adv6_10_Succ = 16836,
    eCM_SpeechSample_C0801_FirstSlam = 16837,
    eCM_SpeechSample_C2303_FirstChall = 16839,
    eCM_SpeechSample_C0604_Chase_Warn = 16840,
    eCM_SpeechSample_Count = 180,
};

/// Channel map presets for music playback (stereo, quad, location mono, DJ location 2, 3 and 6 channels).
enum eChannelMapPreset
{
    STEREO_NORMAL = 0,
    STEREO_PAIRS = 1,
    QUAD_NORMAL = 2,
    QUAD_FAKESURROUND = 3,
    QUAD_FROMIPOD = 4,
    LOCATION_MONO = 5,
    DJLOCATION_3CHAN = 6,
    DJLOCATION_6CHAN = 7,
    DJLOCATION_2CHAN = 8,
    CHANNELMAP_MAX = 9,
};

/// Clothing sound effects: flapping, body slide.
enum eClothingSFX
{
    eClothingSFX_Flapping = 0,
    eClothingSFX_BodySlide = 1,
};

/// Collision strength levels.
enum eCollisionLevel : int
{
    eCollisionLevel_L1 = 0,
    eCollisionLevel_L3 = 1,
    eCollisionLevel_L4 = 2,
    eCollisionLevel_Num = 3,
};

/// Contact sound effects: pushes, stops and landings by surface material.
enum eContactSFX
{
    eContactSFX_Push_Dirt = 0,
    eContactSFX_Push_Grass = 1,
    eContactSFX_Push_RoughCnc = 2,
    eContactSFX_Push_SmoothCnc = 3,
    eContactSFX_Push_Wood = 4,
    eContactSFX_Stops = 5,
    eContactSFX_Lands_Concrete_Hard = 6,
    eContactSFX_Lands_Wood_Hard = 7,
    eContactSFX_Lands_Concrete_Soft = 8,
    eContactSFX_Lands_Wood_Soft = 9,
    eContactSFX_Ollies_Concrete = 10,
    eContactSFX_Ollies_Wood = 11,
    eContactSFX_Ollies_Scrapes = 12,
    eContactSFX_Foot_Catches = 13,
    eContactSFX_Foot_Scrapes = 14,
    eContactSFX_Hand_Grabs = 15,
    eContactSFX_L4 = 16,
};

/// Crowd sound effects (ambience, cheers, ohhs, negative reaction, applause, anticipation) and crowd types.
enum eCrowdSFX
{
    eCrowdAmbience = 0,
    eCrowdCheers = 1,
    eCrowdOhhs = 2,
    eCrowdNegativeReax = 3,
    eCrowdApplause = 4,
    eCrowdAnticipation = 5,
};

enum eCrowdType
{
    eNoCrowd = 0,
    eSmallCrowd = 1,
    eLargeCrowd = 2,
    eArenaCrowd = 3,
};

/// Menu that is open: none, pause, backpack.
enum eCurrentMenu
{
    eCurrentMenu_None = 0,
    eCurrentMenu_Pause = 1,
    eCurrentMenu_Backpack = 2,
};

/// Distance tracking selectors: reference (player car or camera) and which distance (current or previous).
enum eDISTREFTYPE
{
    DR_PLAYER_CAR = 0,
    DR_PLAYER_CAM = 1,
};

enum eDISTTOREF
{
    DR_CURR_DIST = 0,
    DR_PREV_DIST = 1,
};

/// Load and swap states of an ambience emitter.
enum eEmitterLoadStatus
{
    eEmitterLoadStatus_NotLoaded = 0,
    eEmitterLoadStatus_Loaded = 1,
    eEmitterLoadStatus_Unloading = 2,
};

enum eEmitterSwapStatus
{
    eEmitterSwapStatus_Disabled = 0,
    eEmitterSwapStatus_Unloading = 1,
    eEmitterSwapStatus_Unresolving = 2,
    eEmitterSwapStatus_Enabled = 3,
};

/// Environment cross-fade sound effect and environment types (DJ, ambience, quad).
enum eEnvironmentSFX
{
    eEnvironmentSFX_CrossFade = 0,
};

enum eEnvironmentType
{
    ENV_INVALID = 0,
    ENV_DJ = 1,
    ENV_AMBIENCE = 2,
    ENV_QUAD = 3,
    ENV_MAX = 4,
};

/// Surfaces that foot drags and foot steps sound by.
enum eFootDragSurface
{
    eFootDragSurface_Ruff_Cnc = 0,
    eFootDragSurface_Smooth_Cnc = 1,
    eFootDragSurface_Wood = 2,
    eFootDragSurface_Dirt = 3,
    eFootDragSurface_Grass = 4,
};

enum eFootStepSurface : int
{
    eFootStepSurface_SmoothConcrete = 0,
    eFootStepSurface_Wood = 1,
    eFootStepSurface_RoughConcrete = 2,
    eFootStepSurface_Dirt = 3,
};

/// Materials a grind sounds by.
enum eGrindMaterial : int
{
    eGrindMaterial_RoughConcrete = 0,
    eGrindMaterial_SmoothConcrete = 1,
    eGrindMaterial_RoughWood = 2,
    eGrindMaterial_SmoothWood = 3,
    eGrindMaterial_Rail1 = 4,
    eGrindMaterial_Rail2 = 5,
    eGrindMaterial_Rail3 = 6,
    eGrindMaterial_Rail4 = 7,
    eGrindMaterial_Coping = 8,
    eGrindMaterial_Car = 9,
    eGrindMaterial_Plastic = 10,
    eGrindMaterial_BraidedBnch = 11,
    eGrindMaterial_PerforatedBnch = 12,
    eGrindMaterial_Rail5 = 13,
    eGrindMaterial_Untagged = 14,
};

/// Living-world speech ids: character ids, character types, distances, pro ids, speech samples and the
/// living-world events that trigger them.
enum eLW_CharIds
{
    eLW_CharIds_Invalid_Char_ID_Context = 0,
    eLW_CharIds_Context_CharID_1 = 1,
    eLW_CharIds_Context_CharID_2 = 2,
    eLW_CharIds_Context_CharID_3 = 3,
    eLW_CharIds_Context_CharID_4 = 4,
    eLW_CharIds_Context_CharID_5 = 5,
    eLW_CharIds_Context_CharID_6 = 6,
    eLW_CharIds_Context_CharID_7 = 7,
    eLW_CharIds_Context_CharID_8 = 8,
    eLW_CharIds_Count = 9,
};

enum eLW_CharTypes
{
    eLW_CharTypes_Invalid_CharType_Context = 0,
    eLW_CharTypes_Context_TeenageMale = 1,
    eLW_CharTypes_Context_TeenageFemale = 2,
    eLW_CharTypes_Context_BusinessMan = 3,
    eLW_CharTypes_Context_BusinessWoman = 4,
    eLW_CharTypes_Context_AudltMale = 5,
    eLW_CharTypes_Context_AdultFemale = 6,
    eLW_CharTypes_Context_BeautifulWoman = 7,
    eLW_CharTypes_Context_Granny = 8,
    eLW_CharTypes_Context_SkaterMale = 9,
    eLW_CharTypes_Context_Jock = 10,
    eLW_CharTypes_Context_Redneck = 11,
    eLW_CharTypes_Context_SkaterFemale = 12,
    eLW_CharTypes_Context_SecurityGuard = 13,
    eLW_CharTypes_Context_RadioChat = 14,
    eLW_CharTypes_Context_Click = 15,
    eLW_CharTypes_Context_Crowd = 16,
    eLW_CharTypes_Context_Photographer = 17,
    eLW_CharTypes_Count = 18,
};

enum eLW_Distances
{
    eLW_Distances_Invalid = 0,
    eLW_Distances_Near = 1,
    eLW_Distances_Far = 2,
    eLW_Distances_Count = 3,
};

enum eLW_ProIDs
{
    eLW_ProIDs_Invalid = 0,
    eLW_ProIDs_Ladd = 1,
    eLW_ProIDs_Prod = 2,
    eLW_ProIDs_Duff = 3,
    eLW_ProIDs_Cole = 4,
    eLW_ProIDs_Dill = 5,
    eLW_ProIDs_Mcar = 6,
    eLW_ProIDs_Gonz = 7,
    eLW_ProIDs_Dway = 8,
    eLW_ProIDs_Chas = 9,
    eLW_ProIDs_Alex = 10,
    eLW_ProIDs_Gall = 11,
    eLW_ProIDs_Cmac = 12,
    eLW_ProIDs_Smit = 13,
    eLW_ProIDs_Tken = 14,
    eLW_ProIDs_JHsu = 15,
    eLW_ProIDs_Dyrd = 16,
    eLW_ProIDs_Big = 17,
    eLW_ProIDs_Ratt = 18,
    eLW_ProIDs_Ali = 19,
    eLW_ProIDs_Buse = 20,
    eLW_ProIDs_Count = 21,
};

enum eLW_SpeechSample
{
    eLW_SpeechSample_L101_SpectatePositive = 8192,
    eLW_SpeechSample_L102_SpectateVeryPositive = 8193,
    eLW_SpeechSample_L103_SpectateRepeat = 8194,
    eLW_SpeechSample_L104_SpectateWipeout = 8195,
    eLW_SpeechSample_L202_HeavyImpactReaction = 8197,
    eLW_SpeechSample_L203_HeavyImpactConcern = 8198,
    eLW_SpeechSample_L204_ColisionAvoidanceGasp = 8199,
    eLW_SpeechSample_L302_RecognitionHeroAmateur = 8200,
    eLW_SpeechSample_L303_RecognitionHeroPro = 8201,
    eLW_SpeechSample_L304_RecognitionHeroIcon = 8202,
    eLW_SpeechSample_L305_RecognitionAntiHeroAm = 8203,
    eLW_SpeechSample_L306_RecognitionAnti_HeroPro = 8204,
    eLW_SpeechSample_L401_GreetHelloGeneric = 8205,
    eLW_SpeechSample_L406_GreetHelloColorful = 8206,
    eLW_SpeechSample_L402__GreetHelloCellphone = 8207,
    eLW_SpeechSample_L403_GreetGoodByeGeneric = 8208,
    eLW_SpeechSample_L404_GreetGoodByeAngry = 8209,
    eLW_SpeechSample_L405_GreetGoodByeCellPhone = 8210,
    eLW_SpeechSample_L501_Warn = 8211,
    eLW_SpeechSample_L801_ConversationGeneric = 8212,
    eLW_SpeechSample_L802_ConversationHappy = 8213,
    eLW_SpeechSample_L803_ConversationArgue = 8214,
    eLW_SpeechSample_L804_ConversationLaugh = 8215,
    eLW_SpeechSample_L805_ConversationCellPhone = 8216,
    eLW_SpeechSample_L901_Shout = 8217,
    eLW_SpeechSample_L307_RecognitionAnti_HeroIcon = 8218,
    eLW_SpeechSample_L601_1stWarning = 8229,
    eLW_SpeechSample_L603_StartChase = 8231,
    eLW_SpeechSample_L604_HotPursuit = 8232,
    eLW_SpeechSample_L605_ChaseTerminate = 8233,
    eLW_SpeechSample_L606_ChaseCatch = 8234,
    eLW_SpeechSample_L607_ChaseJoin = 8235,
    eLW_SpeechSample_L902_ShoutB = 8243,
    eLW_SpeechSample_L609_Lunge = 8244,
    eLW_SpeechSample_L201_HitGrunt = 8251,
    eLW_SpeechSample_L1001_Photo_Greet = 8258,
    eLW_SpeechSample_L1002_Photo_Amb_Chat = 8259,
    eLW_SpeechSample_L1003_Photo_Almost = 8260,
    eLW_SpeechSample_R101_AmbientRadioChatter = 8261,
    eLW_SpeechSample_L1004_Pro_Greet = 8268,
    eLW_SpeechSample_Radio_Interrupt = 8269,
    eLW_SpeechSample_L602_2ndWarning = 8270,
    eLW_SpeechSample_L1007_Pro_Grunt = 8273,
    eLW_SpeechSample_L1008_Pro_Hit_React = 8276,
    eLW_SpeechSample_Count = 44,
};

enum eLivingWorldEvent
{
    eLivingWorldEvent_L101_SpectatePositive = 8192,
    eLivingWorldEvent_L102_SpectateVeryPositive = 8193,
    eLivingWorldEvent_L103_SpectateRepeat = 8194,
    eLivingWorldEvent_L104_SpectateWipeout = 8195,
    eLivingWorldEvent_L202_HeavyImpactReaction = 8197,
    eLivingWorldEvent_L203_HeavyImpactConcern = 8198,
    eLivingWorldEvent_L204_ColisionAvoidanceGasp = 8199,
    eLivingWorldEvent_L302_RecognitionHeroAmateur = 8200,
    eLivingWorldEvent_L303_RecognitionHeroPro = 8201,
    eLivingWorldEvent_L304_RecognitionHeroIcon = 8202,
    eLivingWorldEvent_L305_RecognitionAntiHeroAm = 8203,
    eLivingWorldEvent_L306_RecognitionAnti_HeroPro = 8204,
    eLivingWorldEvent_L401_GreetHelloGeneric = 8205,
    eLivingWorldEvent_L406_GreetHelloColorful = 8206,
    eLivingWorldEvent_L402__GreetHelloCellphone = 8207,
    eLivingWorldEvent_L403_GreetGoodByeGeneric = 8208,
    eLivingWorldEvent_L404_GreetGoodByeAngry = 8209,
    eLivingWorldEvent_L405_GreetGoodByeCellPhone = 8210,
    eLivingWorldEvent_L501_Warn = 8211,
    eLivingWorldEvent_L801_ConversationGeneric = 8212,
    eLivingWorldEvent_L802_ConversationHappy = 8213,
    eLivingWorldEvent_L803_ConversationArgue = 8214,
    eLivingWorldEvent_L804_ConversationLaugh = 8215,
    eLivingWorldEvent_L805_ConversationCellPhone = 8216,
    eLivingWorldEvent_L901_Shout = 8217,
    eLivingWorldEvent_L307_RecognitionAnti_HeroIcon = 8218,
    eLivingWorldEvent_L601_1stWarning = 8229,
    eLivingWorldEvent_L603_StartChase = 8231,
    eLivingWorldEvent_L604_HotPursuit = 8232,
    eLivingWorldEvent_L605_ChaseTerminate = 8233,
    eLivingWorldEvent_L606_ChaseCatch = 8234,
    eLivingWorldEvent_L607_ChaseJoin = 8235,
    eLivingWorldEvent_L902_ShoutB = 8243,
    eLivingWorldEvent_L609_Lunge = 8244,
    eLivingWorldEvent_L201_HitGrunt = 8251,
    eLivingWorldEvent_L1001_Photo_Greet = 8258,
    eLivingWorldEvent_L1002_Photo_Amb_Chat = 8259,
    eLivingWorldEvent_L1003_Photo_Almost = 8260,
    eLivingWorldEvent_R101_AmbientRadioChatter = 8261,
    eLivingWorldEvent_L1004_Pro_Greet = 8268,
    eLivingWorldEvent_Radio_Interrupt = 8269,
    eLivingWorldEvent_L602_2ndWarning = 8270,
    eLivingWorldEvent_L1007_Pro_Grunt = 8273,
    eLivingWorldEvent_L1008_Pro_Hit_React = 8276,
    eLivingWorldEvent_MaxEventID = 8277,
    eLivingWorldEvent_Count = 45,
};

/// Load state of a loop: not loaded, waiting to load, loading, loaded, fading, unloading.
enum eLoadLoopStatus
{
    eLoadLoopStatus_NotLoaded = 0,
    eLoadLoopStatus_WaitingToLoad = 1,
    eLoadLoopStatus_Loading = 2,
    eLoadLoopStatus_Loaded = 3,
    eLoadLoopStatus_Fading = 4,
    eLoadLoopStatus_Unloading = 5,
};

/// Main-cast speech ids: characters, character ids, shop talk and speech samples.
enum eMCSpeech_Char
{
    eMCSpeech_Char_Invalid = 0,
    eMCSpeech_Char_01_Ladd = 1,
    eMCSpeech_Char_02_Prod = 2,
    eMCSpeech_Char_03_Duff = 3,
    eMCSpeech_Char_04_Cole = 4,
    eMCSpeech_Char_05_Dill = 5,
    eMCSpeech_Char_06_Mcar = 6,
    eMCSpeech_Char_07_Gonz = 7,
    eMCSpeech_Char_08_Dway = 8,
    eMCSpeech_Char_09_Chas = 9,
    eMCSpeech_Char_10_Alex = 10,
    eMCSpeech_Char_11_Gall = 11,
    eMCSpeech_Char_12_Cmac = 12,
    eMCSpeech_Char_13_Smit = 13,
    eMCSpeech_Char_14_Tken = 14,
    eMCSpeech_Char_15_Jhsu = 15,
    eMCSpeech_Char_16_Dyrd = 16,
    eMCSpeech_Char_17_Big = 17,
    eMCSpeech_Char_18_Ratt = 18,
    eMCSpeech_Char_19_Ali = 19,
    eMCSpeech_Char_20_Buse = 20,
    eMCSpeech_Char_IP30_Joel = 21,
    eMCSpeech_Char_IP31_Fabio = 22,
    eMCSpeech_Char_IP32_eric = 23,
    eMCSpeech_Char_IP33_Shingo = 24,
    eMCSpeech_Char_IP35_Slappy = 25,
    eMCSpeech_Char_IP36_Freeway = 26,
    eMCSpeech_Char_IP37_Sammi = 27,
    eMCSpeech_Char_IP38_Mike = 28,
    eMCSpeech_Char_IP39_Photg1 = 29,
    eMCSpeech_Char_SkaterFemale = 30,
    eMCSpeech_Char_SkaterMale = 31,
    eMCSpeech_Char_Count = 32,
};

enum eMCSpeech_CharId
{
    eMCSpeech_CharId_Invalid_Context = 0,
    eMCSpeech_CharId_Char_ID_Context_1 = 1,
    eMCSpeech_CharId_Char_ID_Context_2 = 2,
    eMCSpeech_CharId_Char_ID_Context_3 = 3,
    eMCSpeech_CharId_Char_ID_Context_4 = 4,
    eMCSpeech_CharId_Char_ID_Context_5 = 5,
    eMCSpeech_CharId_Char_ID_Context_6 = 6,
    eMCSpeech_CharId_Char_ID_Context_7 = 7,
    eMCSpeech_CharId_Count = 8,
};

enum eMCSpeech_ShopTalk
{
    eMCSpeech_ShopTalk_Invalid = 0,
    eMCSpeech_ShopTalk_One = 1,
    eMCSpeech_ShopTalk_Two = 2,
    eMCSpeech_ShopTalk_Three = 3,
    eMCSpeech_ShopTalk_Four = 4,
    eMCSpeech_ShopTalk_Five = 5,
    eMCSpeech_ShopTalk_Six = 6,
    eMCSpeech_ShopTalk_Seven = 7,
    eMCSpeech_ShopTalk_Eight = 8,
    eMCSpeech_ShopTalk_Gerneric = 9,
    eMCSpeech_ShopTalk_Special = 10,
    eMCSpeech_ShopTalk_Count = 11,
};

enum eMC_SpeechSample
{
    eMC_SpeechSample_P205_ProChallComplete = 6,
    eMC_SpeechSample_P333_ProTutorialFail = 12,
    eMC_SpeechSample_P334_ProTutorialRepeat = 13,
    eMC_SpeechSample_P311_RaceFinish = 103,
    eMC_SpeechSample_P405_SKATE_UserWin = 112,
    eMC_SpeechSample_P406_SKATE_UserLose = 113,
    eMC_SpeechSample_P407_SKATE_UserSketch = 114,
    eMC_SpeechSample_P411_SKATE_UserVeryPos = 117,
    eMC_SpeechSample_P412_SKATE_IPSketch = 118,
    eMC_SpeechSample_P413_SKATE_IPMiss = 119,
    eMC_SpeechSample_P414_SKATE_IPSlam = 120,
    eMC_SpeechSample_P415_SKATE_IPGenPos = 121,
    eMC_SpeechSample_P417_SKATE_IPVeryPos = 122,
    eMC_SpeechSample_P600_ShopTalk = 124,
    eMC_SpeechSample_P337_FollowMeIntro = 125,
    eMC_SpeechSample_P308_FollowMeChatter = 126,
    eMC_SpeechSample_P309_RaceUserSlam = 127,
    eMC_SpeechSample_P310_RaceStart = 128,
    eMC_SpeechSample_P312_UserPass = 130,
    eMC_SpeechSample_P313_IPPass = 131,
    eMC_SpeechSample_P314_IPCrash = 132,
    eMC_SpeechSample_P315_IPwin = 133,
    eMC_SpeechSample_P316_UserWin = 134,
    eMC_SpeechSample_P318_JamTaunt = 161,
    eMC_SpeechSample_P319_JamIPLandPos = 162,
    eMC_SpeechSample_P320_JamIPLandNeg = 163,
    eMC_SpeechSample_P321_JamUserLandPos = 164,
    eMC_SpeechSample_P322_JamUserLandNeg = 165,
    eMC_SpeechSample_P323_JamUserWin = 166,
    eMC_SpeechSample_P324_JamUserLose = 167,
    eMC_SpeechSample_P409_SKATE_UserSlam = 169,
    eMC_SpeechSample_P202_IPImpactReaction = 188,
    eMC_SpeechSample_P104_IPSpectateSlam = 189,
    eMC_SpeechSample_P101_SpectatePositive = 190,
    eMC_SpeechSample_P204_Gasp = 200,
    eMC_SpeechSample_P302_HeroAm = 201,
    eMC_SpeechSample_P303_HeroPro = 202,
    eMC_SpeechSample_P304_HeroIcon = 203,
    eMC_SpeechSample_P305_AntiAm = 204,
    eMC_SpeechSample_P306_AntiPro = 205,
    eMC_SpeechSample_P307_AntiIcon = 206,
    eMC_SpeechSample_P328_DRaceChat = 211,
    eMC_SpeechSample_P408_SKATETrkMiss = 218,
    eMC_SpeechSample_P410_SKATE_UserTrkPos = 219,
    eMC_SpeechSample_P102_SpectateVeryPos = 220,
    eMC_SpeechSample_P210_HitGrunt = 256,
    eMC_SpeechSample_P603_Challenge_Not_Complete = 258,
    eMC_SpeechSample_P404_SKATETrick = 262,
    eMC_SpeechSample_P650_Gonz_Gallery = 264,
    eMC_SpeechSample_Count = 49,
};

/// Microphone positions: camera and player.
enum eMIC_POSITIONS
{
    eMIC_CAMERA = 0,
    eMIC_PLAYER = 1,
    eMIC_MAX_NUM_POSITIONS = 2,
};

/// Main bank sound effects (the plug-in test).
enum eMainSFX
{
    eMainSFX_PlugInTest = 0,
};

/// Hardness of a surface material.
enum eMaterialHardness
{
    eMaterialHardness_Soft = 0,
    eMaterialHardness_Medium = 1,
    eMaterialHardness_Hard = 2,
    eMaterialHardness_Num = 3,
};

/// Ids of the front-end and menu sounds.
enum eMenuSound
{
    eMenuSound_Not_Set = 0,
    eMenuSound_FE_MM_Transition_In = 1,
    eMenuSound_FE_main_intro = 2,
    eMenuSound_FE_BootFlow_Xtra_1 = 3,
    eMenuSound_FE_BootFlow_Xtra_2 = 4,
    eMenuSound_FE_BootFlow_Xtra_3 = 5,
    eMenuSound_FE_MM_to_Xtra = 6,
    eMenuSound_FE_Xtra_to_Creds = 7,
    eMenuSound_FE_Back_To_Xtra = 8,
    eMenuSound_FE_Xtra_Xtra_1 = 9,
    eMenuSound_FE_Xtra_Xtra_2 = 10,
    eMenuSound_FE_MM_to_New_Sktr = 11,
    eMenuSound_FE_CAC_in = 12,
    eMenuSound_FE_CAC_Xtra_1 = 13,
    eMenuSound_FE_CAC_Xtra_2 = 14,
    eMenuSound_FE_MM_to_GM = 15,
    eMenuSound_FE_GM_to_PS = 16,
    eMenuSound_FE_GM_to_LP = 17,
    eMenuSound_FE_LP_to_PP = 18,
    eMenuSound_FE_LP_to_PS = 19,
    eMenuSound_FE_Tmobile_in = 20,
    eMenuSound_FE_Transition_Xtra_1 = 21,
    eMenuSound_FE_Transition_Xtra_2 = 22,
    eMenuSound_FE_Transition_Xtra_3 = 23,
    eMenuSound_FE_Transition_Xtra_4 = 24,
    eMenuSound_FE_outro_transition = 25,
    eMenuSound_FE_Xtra_1 = 26,
    eMenuSound_FE_Xtra_2 = 27,
    eMenuSound_FE_Xtra_3 = 28,
    eMenuSound_FE_Xtra_4 = 29,
    eMenuSound_FE_Xtra_5 = 30,
    eMenuSound_FE_Xtra_6 = 31,
    eMenuSound_FE_Xtra_7 = 32,
    eMenuSound_FE_Xtra_8 = 33,
    eMenuSound_FE_Xtra_9 = 34,
    eMenuSound_FE_Xtra_10 = 35,
    eMenuSound_FE_Xtra_11 = 36,
    eMenuSound_FE_Start_Screen_Begin = 37,
    eMenuSound_FE_Start_Screen_End = 38,
    eMenuSound_Menu_BP_transition_in = 1000,
    eMenuSound_Menu_BP_transition_Out = 1001,
    eMenuSound_Menu_BP_Left = 1002,
    eMenuSound_Menu_BP_Right = 1003,
    eMenuSound_Menu_BP_Up = 1004,
    eMenuSound_Menu_BP_Down = 1005,
    eMenuSound_Menu_BP_Map = 1006,
    eMenuSound_Menu_BP_Map_Left = 1007,
    eMenuSound_Menu_BP_Map_Right = 1008,
    eMenuSound_Menu_BP_Map_Up = 1009,
    eMenuSound_Menu_BP_Map_Down = 1010,
    eMenuSound_Menu_BP_Map_Zoom_In = 1011,
    eMenuSound_Menu_BP_Map_Zoom_out = 1012,
    eMenuSound_Menu_BP_Map_Arrow_Left = 1013,
    eMenuSound_Menu_BP_Map_Arrow_Right = 1014,
    eMenuSound_Menu_BP_Map_Arrow_Up = 1015,
    eMenuSound_Menu_BP_Map_Arrow_Down = 1016,
    eMenuSound_Menu_BP_Map_Error = 1017,
    eMenuSound_Menu_BP_Map_Select = 1018,
    eMenuSound_Menu_BP_Map_Xtra_1 = 1019,
    eMenuSound_Menu_BP_Map_Xtra_2 = 1020,
    eMenuSound_Menu_BP_LogBook = 1021,
    eMenuSound_Menu_BP_LgBk_Page_Lft = 1022,
    eMenuSound_Menu_BP_LgBk_Page_Rght = 1023,
    eMenuSound_Menu_BP_LgBk_Scroll = 1024,
    eMenuSound_Menu_BP_LgBk_Stats_Scroll = 1025,
    eMenuSound_Menu_BP_LgBk_Error = 1026,
    eMenuSound_Menu_BP_LgBk_Select = 1027,
    eMenuSound_Menu_BP_LgBk_Xtra_1 = 1028,
    eMenuSound_Menu_BP_LgBk_Xtra_2 = 1029,
    eMenuSound_Menu_BP_SpotBible = 1030,
    eMenuSound_Menu_BP_SpotBible_Page_Lft = 1031,
    eMenuSound_Menu_BP_SpotBible_Page_Rght = 1032,
    eMenuSound_Menu_BP_SpotBible_Scroll = 1033,
    eMenuSound_Menu_BP_SpotBible_Error = 1034,
    eMenuSound_Menu_BP_SpotBible_Select = 1035,
    eMenuSound_Menu_BP_SpotBible_Xtra_1 = 1036,
    eMenuSound_Menu_BP_SpotBible_Xtra_2 = 1037,
    eMenuSound_Menu_BP_CAC_Gen_Buy = 1038,
    eMenuSound_Menu_BP_CAC_Gen_Trans = 1039,
    eMenuSound_Menu_BP_CAC_Gen_Ring_Scroll = 1040,
    eMenuSound_Menu_BP_CAC_Gen_Scroll_Lft = 1041,
    eMenuSound_Menu_BP_CAC_Gen_Scroll_Rght = 1042,
    eMenuSound_Menu_BP_CAC_Gen_Scroll_Up = 1043,
    eMenuSound_Menu_BP_CAC_Gen_Scroll_Dwn = 1044,
    eMenuSound_Menu_BP_CAC_Gen_Error = 1045,
    eMenuSound_Menu_BP_CAC_Gen_Select = 1046,
    eMenuSound_Menu_BP_CAC_Gen_Xtra_1 = 1047,
    eMenuSound_Menu_BP_CAC_Gen_Xtra_2 = 1048,
    eMenuSound_Menu_BP_Accessories = 1049,
    eMenuSound_Menu_BP_Accessories_Xtra_1 = 1050,
    eMenuSound_Menu_BP_Accessories_Xtra_2 = 1051,
    eMenuSound_Menu_BP_Accessories_Xtra_3 = 1052,
    eMenuSound_Menu_BP_Accessories_Xtra_4 = 1053,
    eMenuSound_Menu_BP_Boards = 1054,
    eMenuSound_Menu_BP_Boards_Trcks = 1055,
    eMenuSound_Menu_BP_Boards_Wheels = 1056,
    eMenuSound_Menu_BP_Boards_Xtra_1 = 1057,
    eMenuSound_Menu_BP_Boards_Xtra_2 = 1058,
    eMenuSound_Menu_BP_Boards_Xtra_3 = 1059,
    eMenuSound_Menu_BP_Boards_Xtra_4 = 1060,
    eMenuSound_Menu_BP_Boards_Xtra_6 = 1061,
    eMenuSound_Menu_BP_Clothing = 1062,
    eMenuSound_Menu_BP_Clothing_Head_More = 1063,
    eMenuSound_Menu_BP_Clothing_Head_Less = 1064,
    eMenuSound_Menu_BP_Clothing_Body_More = 1065,
    eMenuSound_Menu_BP_Clothing_Body_Less = 1066,
    eMenuSound_Menu_BP_Clothing_Xtra_1 = 1067,
    eMenuSound_Menu_BP_Clothing_Xtra_2 = 1068,
    eMenuSound_Menu_BP_Clothing_Xtra_3 = 1069,
    eMenuSound_Menu_BP_Clothing_Xtra_4 = 1070,
    eMenuSound_Menu_BP_Tmob_Flip = 1071,
    eMenuSound_Menu_BP_Tmob_Error = 1072,
    eMenuSound_Menu_BP_Tmob_Select = 1073,
    eMenuSound_Menu_BP_Tmob_Scroll_Up = 1074,
    eMenuSound_Menu_BP_Tmob_Scroll_Dwn = 1075,
    eMenuSound_Menu_BP_Tmob_Xtra_1 = 1076,
    eMenuSound_Menu_BP_Tmob_Xtra_2 = 1077,
    eMenuSound_Menu_BP_Tmob_Xtra_3 = 1078,
    eMenuSound_Menu_BP_Tmob_Xtra_4 = 1079,
    eMenuSound_Menu_BP_Tmob_Xtra_5 = 1080,
    eMenuSound_Menu_BP_Tmob_Xtra_6 = 1081,
    eMenuSound_Menu_BP_Tmob_Xtra_7 = 1082,
    eMenuSound_Menu_BP_Tmob_Xtra_8 = 1083,
    eMenuSound_Menu_BP_Tmob_Call_In = 1084,
    eMenuSound_Menu_BP_Tmob_Online = 1085,
    eMenuSound_Menu_BP_Tmob_Online_Xtra_1 = 1086,
    eMenuSound_Menu_BP_Tmob_Online_Xtra_2 = 1087,
    eMenuSound_Menu_BP_Tmob_Online_Xtra_3 = 1088,
    eMenuSound_Menu_BP_Tmob_Online_Xtra_4 = 1089,
    eMenuSound_Menu_BP_Tmob_Music = 1090,
    eMenuSound_Menu_BP_Tmob_Music_Vol_Up = 1091,
    eMenuSound_Menu_BP_Tmob_Music_Vol_Dwn = 1092,
    eMenuSound_Menu_BP_Tmob_Music_Scrl_Lft = 1093,
    eMenuSound_Menu_BP_Tmob_Music_Scrl_Rght = 1094,
    eMenuSound_Menu_BP_Tmob_Music_Scrl_Up = 1095,
    eMenuSound_Menu_BP_Tmob_Music_Scrl_Dwn = 1096,
    eMenuSound_Menu_BP_Tmob_Music_Modes = 1097,
    eMenuSound_Menu_BP_Tmob_Music_Skp_Trk = 1098,
    eMenuSound_Menu_BP_Tmob_Music_Xtra_1 = 1099,
    eMenuSound_Menu_BP_Tmob_Music_Xtra_2 = 1100,
    eMenuSound_Menu_BP_Tmob_Music_Xtra_3 = 1101,
    eMenuSound_Menu_BP_Tmob_Music_Xtra_4 = 1102,
    eMenuSound_Menu_BP_Tmob_Media = 1103,
    eMenuSound_Menu_BP_Tmob_Media_Up = 1104,
    eMenuSound_Menu_BP_Tmob_Media_Dwn = 1105,
    eMenuSound_Menu_BP_Tmob_Media_Lft = 1106,
    eMenuSound_Menu_BP_Tmob_Media_Rght = 1107,
    eMenuSound_Menu_BP_Tmob_Media_Xtra_1 = 1108,
    eMenuSound_Menu_BP_Tmob_Media_Xtra_2 = 1109,
    eMenuSound_Menu_BP_TrickTutorials = 1110,
    eMenuSound_Menu_BP_TrickTut_Scroll_Lft = 1111,
    eMenuSound_Menu_BP_TrickTut_Scroll_Rght = 1112,
    eMenuSound_Menu_BP_TrickTut_Scroll_Up = 1113,
    eMenuSound_Menu_BP_TrickTut_Scroll_Dwn = 1114,
    eMenuSound_Menu_BP_TrickTut_Select = 1115,
    eMenuSound_Menu_BP_TrickTut_Error = 1116,
    eMenuSound_Menu_BP_TrickTut_Xtra_1 = 1117,
    eMenuSound_Menu_BP_TrickTut_Xtra_2 = 1118,
    eMenuSound_Menu_Appear = 1119,
    eMenuSound_Menu_Exit = 1120,
    eMenuSound_Menu_Scroll_Up = 1121,
    eMenuSound_Menu_Scroll_Down = 1122,
    eMenuSound_Menu_Select = 1123,
    eMenuSound_Menu_Return = 1124,
    eMenuSound_Menu_Error = 1125,
    eMenuSound_Menu_On = 1126,
    eMenuSound_Menu_Off = 1127,
    eMenuSound_Menu_Xtra_1 = 1128,
    eMenuSound_Menu_Xtra_2 = 1129,
    eMenuSound_Menu_Xtra_3 = 1130,
    eMenuSound_Menu_Xtra_4 = 1131,
    eMenuSound_Menu_Replay_Cntrl_Hide = 1132,
    eMenuSound_Menu_Replay_Cntrl_Show = 1133,
    eMenuSound_Menu_Replay_Cntrl_Mark_In = 1134,
    eMenuSound_Menu_Replay_Cntrl_Mark_Out = 1135,
    eMenuSound_Menu_Replay_Cntrl_Play = 1136,
    eMenuSound_Menu_Replay_Cntrl_Pause = 1137,
    eMenuSound_Menu_Replay_Cntrl_Xtra_1 = 1138,
    eMenuSound_Menu_Replay_Cntrl_Xtra_2 = 1139,
    eMenuSound_Menu_Replay_Opt = 1140,
    eMenuSound_Menu_Replay_Pic = 1141,
    eMenuSound_Menu_Replay_Save = 1142,
    eMenuSound_Menu_Replay_Submit = 1143,
    eMenuSound_Menu_Replay_Render = 1144,
    eMenuSound_Menu_Replay_Xtra_1 = 1145,
    eMenuSound_Menu_Replay_Xtra_2 = 1146,
    eMenuSound_Menu_Replay_Xtra_3 = 1147,
    eMenuSound_Menu_Replay_Xtra_4 = 1148,
    eMenuSound_Menu_Audio_Slider_Music_Up = 1149,
    eMenuSound_Menu_Audio_Slider_Music_Dwn = 1150,
    eMenuSound_Menu_Audio_Slider_Ollie_Up = 1151,
    eMenuSound_Menu_Audio_Slider_Ollie_Dwn = 1152,
    eMenuSound_Menu_Audio_Slider_Dialog_Up = 1153,
    eMenuSound_Menu_Audio_Slider_Dialog_Dwn = 1154,
    eMenuSound_Menu_Audio_Slider_Xtra_1 = 1155,
    eMenuSound_Menu_Audio_Slider_Xtra_2 = 1156,
    eMenuSound_Menu_Screen_Slider_Tick_Up = 1157,
    eMenuSound_Menu_Screen_Slider_Tick_Dwn = 1158,
    eMenuSound_Menu_Screen_Slider_Xtra_1 = 1159,
    eMenuSound_Menu_Screen_Slider_Xtra_2 = 1160,
    eMenuSound_Menu_Screen_Slider_Xtra_3 = 1161,
    eMenuSound_Menu_Screen_Slider_Xtra_4 = 1162,
    eMenuSound_Menu_Screen_Slider_Xtra_5 = 1163,
    eMenuSound_Menu_Skt_Shp_Hero_C_to_L = 1164,
    eMenuSound_Menu_Skt_Shp_Hero_L_to_S = 1165,
    eMenuSound_Menu_Skt_Shp_Hero_S_to_C = 1166,
    eMenuSound_Menu_Skt_Shp_Hero_Shopping = 1167,
    eMenuSound_Menu_Skt_Shp_Hero_Coffee_Tbl = 1168,
    eMenuSound_Menu_Skt_Shp_Hero_Spons_Brows = 1169,
    eMenuSound_Menu_Skt_Shp_Hero_Cov_Brows = 1170,
    eMenuSound_Menu_Skt_Shp_Hero_Xtra_1 = 1171,
    eMenuSound_Menu_Skt_Shp_Hero_Xtra_2 = 1172,
    eMenuSound_Menu_Skt_Shp_Anti_C_to_L = 1173,
    eMenuSound_Menu_Skt_Shp_Anti_L_to_S = 1174,
    eMenuSound_Menu_Skt_Shp_Anti_S_to_C = 1175,
    eMenuSound_Menu_Skt_Shp_Anti_Shopping = 1176,
    eMenuSound_Menu_Skt_Shp_Anti_Coffee_Tbl = 1177,
    eMenuSound_Menu_Skt_Shp_Anti_Spons_Brows = 1178,
    eMenuSound_Menu_Skt_Shp_Anti_Cov_Brows = 1179,
    eMenuSound_Menu_Skt_Shp_Anti_Xtra_1 = 1180,
    eMenuSound_Menu_Skt_Shp_Anti_Xtra_2 = 1181,
    eMenuSound_Menu_Adidas_Shp_Xtra_1 = 1182,
    eMenuSound_Menu_Adidas_Shp_Xtra_2 = 1183,
    eMenuSound_Menu_Adidas_Shp_Xtra_3 = 1184,
    eMenuSound_Menu_Adidas_Shp_Xtra_4 = 1185,
    eMenuSound_Menu_Adidas_Shp_Xtra_5 = 1186,
    eMenuSound_Menu_Train_in = 1187,
    eMenuSound_Menu_Train_Scroll_Lft = 1188,
    eMenuSound_Menu_Train_Scroll_Rght = 1189,
    eMenuSound_Menu_Train_Scroll_Up = 1190,
    eMenuSound_Menu_Train_Scroll_Dwn = 1191,
    eMenuSound_Menu_Train_Select = 1192,
    eMenuSound_Menu_Train_Error = 1193,
    eMenuSound_Menu_Train_Confirm = 1194,
    eMenuSound_Menu_Train_Out = 1195,
    eMenuSound_Menu_Train_Xtra_1 = 1196,
    eMenuSound_Menu_Train_Xtra_2 = 1197,
    eMenuSound_Menu_Train_Xtra_3 = 1198,
    eMenuSound_Menu_Train_Xtra_4 = 1199,
    eMenuSound_Menu_Train_Xtra_5 = 1200,
    eMenuSound_HUD_Personal_Best = 2000,
    eMenuSound_HUD_Trick_Unlocked = 2001,
    eMenuSound_HUD_Milestone = 2002,
    eMenuSound_HUD_Action_Overlay = 2003,
    eMenuSound_HUD_Activate_Action_Overlay = 2004,
    eMenuSound_HUD_Tmob_Incoming_Call = 2005,
    eMenuSound_HUD_Tmob_Incoming_ring = 2006,
    eMenuSound_HUD_Mini_Map_Trans = 2007,
    eMenuSound_HUD_Challenge_Complete = 2008,
    eMenuSound_HUD_Challenge_Failed = 2009,
    eMenuSound_HUD_Challenge_Killed = 2010,
    eMenuSound_HUD_Gen_Central_Msge = 2011,
    eMenuSound_HUD_Leaving_Challenge = 2012,
    eMenuSound_HUD_Left_Bumper_Popup = 2013,
    eMenuSound_HUD_Left_Bumper_Select = 2014,
    eMenuSound_HUD_Left_Bumper_Set = 2015,
    eMenuSound_HUD_Left_Bumper_Go = 2016,
    eMenuSound_HUD_Enable_MM = 2017,
    eMenuSound_HUD_Disable_MM = 2018,
    eMenuSound_HUD_Unlock_Overlay_In = 2019,
    eMenuSound_HUD_Unlock_Overlay_Out = 2020,
    eMenuSound_HUD_Medical_Bill_In = 2021,
    eMenuSound_HUD_Medical_Bill_Out = 2022,
    eMenuSound_HUD_Medical_Bill_Scroll = 2023,
    eMenuSound_HUD_Medical_Bill_Select = 2024,
    eMenuSound_HUD_Medical_Bill_Error = 2025,
    eMenuSound_HUD_Medical_Bill_back = 2026,
    eMenuSound_HUD_101_Overlay_In = 2027,
    eMenuSound_HUD_101_Overlay_Out = 2028,
    eMenuSound_HUD_101_Overlay_Scroll = 2029,
    eMenuSound_HUD_101_Overlay_Select = 2030,
    eMenuSound_HUD_101_Overlay_Back = 2031,
    eMenuSound_HUD_101_Overlay_Error = 2032,
    eMenuSound_HUD_Signup_In = 2033,
    eMenuSound_HUD_Signup_Out = 2034,
    eMenuSound_HUD_Signup_Scroll = 2035,
    eMenuSound_HUD_Signup_Select = 2036,
    eMenuSound_HUD_Signup_Back = 2037,
    eMenuSound_HUD_Signup_Error = 2038,
    eMenuSound_HUD_ABD_Overlay_In = 2039,
    eMenuSound_HUD_ABD_Overlay_Out = 2040,
    eMenuSound_HUD_Leaderboard_In = 2041,
    eMenuSound_HUD_Leaderboard_Out = 2042,
    eMenuSound_HUD_Leaderboard_Shuffle = 2043,
    eMenuSound_HUD_Interface_Overlay_In = 2044,
    eMenuSound_HUD_Interface_Overlay_Out = 2045,
    eMenuSound_HUD_Chlng_Complete_In = 2046,
    eMenuSound_HUD_Chlng_Complete_Out = 2047,
    eMenuSound_HUD_Chlng_Complete_Cont = 2048,
    eMenuSound_HUD_Chlng_Complete_View = 2049,
    eMenuSound_HUD_Chlng_Complete_Retry = 2050,
    eMenuSound_HUD_Objective_Complete = 2051,
    eMenuSound_HUD_Objective_Failed = 2052,
    eMenuSound_HUD_First_Place_In = 2053,
    eMenuSound_HUD_Out_of_First = 2054,
    eMenuSound_HUD_Follow_Me = 2055,
    eMenuSound_HUD_Reposition = 2056,
    eMenuSound_HUD_Knockout = 2057,
    eMenuSound_HUD_1_5X_Multiplayer = 2058,
    eMenuSound_HUD_2X_Multiplayer = 2059,
    eMenuSound_HUD_3X_Multiplayer = 2060,
    eMenuSound_HUD_Filming_Cntdwn = 2061,
    eMenuSound_HUD_Photo_Celeb = 2062,
    eMenuSound_HUD_Photos_Scroll = 2063,
    eMenuSound_HUD_Pro_Challenge = 2064,
    eMenuSound_HUD_Spot_Found = 2065,
    eMenuSound_HUD_Spot_Owned = 2066,
    eMenuSound_HUD_DeathRace = 2067,
    eMenuSound_HUD_Demo = 2068,
    eMenuSound_HUD_Best_Trick = 2069,
    eMenuSound_HUD_Jam = 2070,
    eMenuSound_HUD_Get_Letter = 2071,
    eMenuSound_HUD_Player_Eliminated = 2072,
    eMenuSound_HUD_Follow_Leader_In = 2073,
    eMenuSound_HUD_Follow_Leader_Out = 2074,
    eMenuSound_HUD_Tutorial = 2075,
    eMenuSound_HUD_X_Games_Intro = 2076,
    eMenuSound_HUD_X_Games_Comp = 2077,
    eMenuSound_HUD_X_Games_Ldrbrd_Smll = 2078,
    eMenuSound_HUD_X_Games_Ldrbrd_Lrg = 2079,
    eMenuSound_Load_Enter1 = 3000,
    eMenuSound_Load_Enter2 = 3001,
    eMenuSound_Load_Enter3 = 3002,
    eMenuSound_Load_Enter4 = 3003,
    eMenuSound_Load_Enter5 = 3004,
    eMenuSound_Load_Exit = 3005,
    eMenuSound_Max = 3006,
};

/// State of mission speech: none, loading, playing.
enum eMissionSpeechStatus
{
    eMissionSpeechStatus_None = 0,
    eMissionSpeechStatus_Loading = 1,
    eMissionSpeechStatus_Playing = 2,
};

/// Load state of a sound module: no header, empty, waiting to load, loading, loaded, unloading.
enum eModuleLoadStatus
{
    eModuleStatus_NoHeader = 0,
    eModuleStatus_Empty = 1,
    eModuleStatus_WaitingToLoad = 2,
    eModuleStatus_Loading = 3,
    eModuleStatus_Loaded = 4,
    eModuleStatus_Unloading = 5,
};

/// Music data files: world, game and iPod MPF.
enum eMusicData
{
    eWorldMusicData_MPF = 0,
    eGameMusicData_MPF = 1,
    eIPodMusicData_MPF = 2,
};

/// Kinds of music volumes: chase, race, contest, DJ, skate park, garage band, front end, music player,
/// skate shop, film replay.
enum eMusicVolType
{
    eMusicVolType_Chase = 0,
    eMusicVolType_Race = 1,
    eMusicVolType_Contest = 2,
    eMusicVolType_DJ = 3,
    eMusicVolType_SkatePark = 4,
    eMusicVolType_GarageBand = 5,
    eMusicVolType_FrontEnd = 6,
    eMusicVolType_MusicPlayer = 7,
    eMusicVolType_SkateShop = 8,
    eMusicVolType_FilmReplay = 9,
    eMusicVolType_Max = 10,
};

/// Notification zones: X Games arena, warehouse, Gonz gallery.
enum eNotifyType
{
    eNotifyType_None = 0,
    eNotifyType_XGamesArena = 1,
    eNotifyType_Warehouse = 2,
    eNotifyType_GonzGallery = 4,
};

/// Wheel combinations of the rolling sounds: four, first two, last two, one, tick.
enum eNumWheels
{
    eNumWheels_Four = 0,
    eNumWheels_TwoFirst = 1,
    eNumWheels_TwoLast = 2,
    eNumWheels_One = 3,
    eNumWheels_Tick = 4,
    eNumWheels_Max = 5,
};

/// Ollie and land materials (eOLMaterial: concrete, wood) and landing types (eOllieLandType: concrete or
/// wood, hard or soft).
enum eOLMaterial
{
    eOLMaterial_Concrete = 0,
    eOLMaterial_Wood = 1,
};

enum eOllieLandType
{
    eOllieLandType_Concrete_Hard = 0,
    eOllieLandType_Concrete_Soft = 1,
    eOllieLandType_Wood_Hard = 2,
    eOllieLandType_Wood_Soft = 3,
};

/// Clothing types of the player character (skin, ...).
enum ePCClothingType
{
    ePCClothingType_Skin = 0,
    ePCClothingType_Denim = 1,
    ePCClothingType_Leather = 2,
    ePCClothingType_Cotton = 3,
    ePCClothingType_MAX = 4,
};

/// Listener position mixing: single player, or an average of the camera and/or the car (TPMIX_*).
enum ePOSMIXTYPE : int
{
    SINGLE_PLAYER = 0,
    TPMIX_AVE_CAM = 1,
    TPMIX_AVE_CAR = 2,
    TPMIX_AVE_CAM_CAR = 3,
};

/// Power slide materials.
enum ePSMaterial
{
    ePSMaterial_Asphalt = 0,
    ePSMaterial_Wood = 1,
    ePSMaterial_Concrete = 2,
    ePSMaterial_Grass = 3,
    ePSMaterial_Dirt = 4,
};

/// Pedestrian audio: the behaviour states that drive pedestrian sounds (ePedestrianAudioState), their cloth and
/// shoe types, sound effects and step types.
enum ePedestrianAudioState
{
    ePedestrianAudioState_PedestrianWandering = 0,
    ePedestrianAudioState_PedestrianAvoidJump = 1,
    ePedestrianAudioState_PedestrianAvoidSkater = 2,
    ePedestrianAudioState_PedestrianChooseAvoidancePath = 3,
    ePedestrianAudioState_PedestrianCollisionKnockdown = 4,
    ePedestrianAudioState_PedestrianCollisionStanding = 5,
    ePedestrianAudioState_PedestrianRecoveringFromCollision = 6,
    ePedestrianAudioState_PedestrianColliding = 7,
    ePedestrianAudioState_PedestrianDoWarning = 8,
    ePedestrianAudioState_PedestrianWitnessCollision = 9,
    ePedestrianAudioState_PedestrianLongCheer = 10,
    ePedestrianAudioState_PedestrianShortCheer = 11,
    ePedestrianAudioState_PedestrianStopCheer = 12,
    ePedestrianAudioState_PedestrianBored = 13,
    ePedestrianAudioState_PedestrianShout = 14,
    ePedestrianAudioState_GreetPlayer = 15,
    ePedestrianAudioState_PictureTaking = 16,
    ePedestrianAudioState_BumpedWhileTakingPictures = 17,
    ePedestrianAudioState_PhotographerGreetsPlayer = 18,
    ePedestrianAudioState_GreetingProcess = 19,
    ePedestrianAudioState_SecurityInvestigating = 20,
    ePedestrianAudioState_SecurityWatchWarnedSkater = 21,
    ePedestrianAudioState_SecurityGuardIssueWarning = 22,
    ePedestrianAudioState_SecurityGuardIssueWarningOne = 23,
    ePedestrianAudioState_SecurityGuardIssueWarningTwo = 24,
    ePedestrianAudioState_SecurityAttemptTakeDown = 25,
    ePedestrianAudioState_PedestrianPissedOff = 26,
    ePedestrianAudioState_SecurityChaseStarted = 27,
    ePedestrianAudioState_SecurityAlmostCaught = 28,
    ePedestrianAudioState_SecurityChaseCaught = 29,
    ePedestrianAudioState_SecurityChaseEscape = 30,
    ePedestrianAudioState_SecurityChaseResting = 31,
    ePedestrianAudioState_SecurityReturnToGuardArea = 32,
    ePedestrianAudioState_SecurityGuardArea = 33,
    ePedestrianAudioState_SecurityWaitingForSkaterToLeaveArea = 34,
    ePedestrianAudioState_PedestrianRestFromChase = 35,
    ePedestrianAudioState_PedestrianConverseNeutral = 36,
    ePedestrianAudioState_PedestrianConversePositive = 37,
    ePedestrianAudioState_PedestrianConverseNegative = 38,
    ePedestrianAudioState_PedestrianConverseNeutralBye = 39,
    ePedestrianAudioState_PedestrianConversePositiveBye = 40,
    ePedestrianAudioState_PedestrianConverseNegativeBye = 41,
    ePedestrianAudioState_PedestrianConverseNeutralGreet = 42,
    ePedestrianAudioState_PedestrianConversePositiveGreet = 43,
    ePedestrianAudioState_PedestrianConverseNegativeGreet = 44,
    ePedestrianAudioState_PedestrianStern = 45,
    ePedestrianAudioState_PedestrianWarnDefault = 46,
    ePedestrianAudioState_PedestrianRunMedDefault = 47,
    ePedestrianAudioState_PedestrianRunDefault = 48,
    ePedestrianAudioState_PedestrianFleeDefault = 49,
    ePedestrianAudioState_PedestrianRunFromHonker = 50,
    ePedestrianAudioState_PedestrianRunFastDefault = 51,
    ePedestrianAudioState_RecognitionHeroOne = 52,
    ePedestrianAudioState_RecognitionHeroTwo = 53,
    ePedestrianAudioState_RecognitionHeroThree = 54,
    ePedestrianAudioState_RecognitionAntiHeroOne = 55,
    ePedestrianAudioState_RecognitionAntiHeroTwo = 56,
    ePedestrianAudioState_RecognitionAntiHeroThree = 57,
    ePedestrianAudioState_PedestrianOnCellPhone = 58,
    ePedestrianAudioState_PedestrianCellHello = 59,
    ePedestrianAudioState_PedestrianCellGoodBye = 60,
    ePedestrianAudioState_PedestrianStopped = 61,
    ePedestrianAudioState_PedestrianBriskWalk = 62,
    ePedestrianAudioState_PedestrianIdle = 63,
    ePedestrianAudioState_PedestrianWalk = 64,
    ePedestrianAudioState_PedGrunt = 65,
    ePedestrianAudioState_Max = 66,
};

enum ePedestrianClothType
{
    ePedestrianClothType_Skin = 0,
    ePedestrianClothType_Denim = 1,
    ePedestrianClothType_Leather = 2,
    ePedestrianClothType_Cotton = 3,
};

enum ePedestrianSFX
{
    ePedestrianSFX_Footsteps = 0,
    ePedestrianSFX_CellPhone = 1,
};

enum ePedestrianShoeType
{
    eShoeType_MaleSoftOne = 0,
    eShoeType_MaleSoftTwo = 1,
    eShoeType_MaleHard = 2,
    eShoeType_MaleBoot = 3,
    eShoeType_FemaleSoft = 4,
    eShoeType_FemaleHard = 5,
};

enum ePedestrianStepType
{
    ePedestrianStepType_Walk = 0,
    ePedestrianStepType_Run = 1,
    ePedestrianStepType_Turn = 2,
    ePedestrianStepType_Upstairs = 3,
    ePedestrianStepType_NumTypes = 4,
};

/// Surfaces a rattle sounds by.
enum eRattleSurface
{
    eRattleSurface_RoughAsphalt = 0,
    eRattleSurface_SmoothAsphalt = 1,
    eRattleSurface_RoughConcrete = 2,
    eRattleSurface_SmoothConcrete = 3,
    eRattleSurface_Wood = 4,
    eRattleSurface_Aggregate = 5,
};

/// Music rendering presets by place or source: normal, backyard, boom box, Danny Way, DIY park, ice cream
/// truck, PA, parked car, skate shop, subway, warehouse, X Games.
enum eRendering
{
    RENDERING_NORMAL = 0,
    RENDERING_BACKYARD = 1,
    RENDERING_BOOMBOX = 2,
    RENDERING_DANNYWAY = 3,
    RENDERING_DIYPARK = 4,
    RENDERING_ICECREAMTRUCK = 5,
    RENDERING_PA = 6,
    RENDERING_PARKEDCAR = 7,
    RENDERING_SKATESHOP = 8,
    RENDERING_SUBWAY = 9,
    RENDERING_WAREHOUSE = 10,
    RENDERING_XGAMES = 11,
};

/// Rolling sounds: kind (eRollingType: AEMS or grain) and wheel (eRollingWheel).
enum eRollingType
{
    eRollingType_AEMS = 0,
    eRollingType_Grain = 1,
};

enum eRollingWheel
{
    eRollingWheel_First = 0,
    eRollingWheel_Second = 1,
    eRollingWheel_Max = 2,
};

/// Seam types in the ground that the wheels roll over (small, ..., wood).
enum eSeamType
{
    eSeamType_Small = 0,
    eSeamType_Medium = 1,
    eSeamType_Large = 2,
    eSeamType_Wood = 3,
};

/// Search direction: forwards or backwards.
enum eSearchDirection
{
    eSearchDirection_Forwards = 0,
    eSearchDirection_Backwards = 1,
};

/// Character ids (the player, the pro skaters, ...) with a trailing count.
enum eSk8CharacterIDs
{
    eSk8CharacterIDs_Player = 0,
    eSk8CharacterIDs_Ladd = 1,
    eSk8CharacterIDs_Rodriquez = 2,
    eSk8CharacterIDs_Duffy = 3,
    eSk8CharacterIDs_Cole = 4,
    eSk8CharacterIDs_Dill = 5,
    eSk8CharacterIDs_Caroll = 6,
    eSk8CharacterIDs_Gonzales = 7,
    eSk8CharacterIDs_Way = 8,
    eSk8CharacterIDs_Haslam = 9,
    eSk8CharacterIDs_Chalmers = 10,
    eSk8CharacterIDs_Gallant = 11,
    eSk8CharacterIDs_Mackay = 12,
    eSk8CharacterIDs_Smith = 13,
    eSk8CharacterIDs_Kennedy = 14,
    eSk8CharacterIDs_Hsu = 15,
    eSk8CharacterIDs_Dyrdek = 16,
    eSk8CharacterIDs_Boykin = 17,
    eSk8CharacterIDs_Rattray = 18,
    eSk8CharacterIDs_Boulala = 19,
    eSk8CharacterIDs_Busenitz = 20,
    eSk8CharacterIDs_Joel = 30,
    eSk8CharacterIDs_Fabio = 31,
    eSk8CharacterIDs_Eric = 32,
    eSk8CharacterIDs_Shingo = 33,
    eSk8CharacterIDs_Slappy = 35,
    eSk8CharacterIDs_Freeway = 36,
    eSk8CharacterIDs_Sammy = 37,
    eSk8CharacterIDs_MikeHawk = 38,
    eSk8CharacterIDs_Photographer1 = 39,
    eSk8CharacterIDs_Photographer2 = 38,
    eSk8CharacterIDs_CameraMan = 45,
    eSk8CharacterIDs_Announcer = 46,
    eSk8CharacterIDs_ESPN = 47,
    eSk8CharacterIDs_Post = 48,
    eSk8CharacterIDs_Unknown = 49,
    eSk8CharacterIDs_TeenMale1 = 75,
    eSk8CharacterIDs_TeenMale2 = 76,
    eSk8CharacterIDs_TeenMale3 = 77,
    eSk8CharacterIDs_TeenFemale1 = 82,
    eSk8CharacterIDs_TeenFemale2 = 83,
    eSk8CharacterIDs_TeenFemale3 = 84,
    eSk8CharacterIDs_Count = 42,
};

/// Triggers of the music system: licensed music (start, pause, unpause, stop) and mission music (countdown,
/// start, abort, almost over, over, win, lose).
enum eSk8LicensedMusicTrigger
{
    eSk8LicensedMusicTrigger_Start = 0,
    eSk8LicensedMusicTrigger_Pause = 1,
    eSk8LicensedMusicTrigger_Unpause = 2,
    eSk8LicensedMusicTrigger_Stop = 3,
    eSk8LicensedMusicTrigger_Max = 4,
};

enum eSk8MissionMusicTrigger
{
    eSk8MissionMusicTrigger_Countdown = 0,
    eSk8MissionMusicTrigger_Start = 1,
    eSk8MissionMusicTrigger_Abort = 2,
    eSk8MissionMusicTrigger_AlmostOver = 3,
    eSk8MissionMusicTrigger_Over = 4,
    eSk8MissionMusicTrigger_Win = 5,
    eSk8MissionMusicTrigger_Lose = 6,
    eSk8MissionMusicTrigger_Max = 7,
};

/// Mission sound effects: camera shutter, own spot, contest load, start, end and unload.
enum eSk8MissionSFX
{
    eSk8MissionSFX_CameraShutter = 0,
    eSk8MissionSFX_OwnSpot = 1,
    eSk8MissionSFX_ContestLoad = 2,
    eSk8MissionSFX_ContestStart = 3,
    eSk8MissionSFX_ContestEnd = 4,
    eSk8MissionSFX_ContestUnload = 5,
    eSk8MissionSFX_Max = 6,
};

/// Skate speech ids: announcer ids, character ids, follow ids and own spots.
enum eSk8Spch_Announcer_ID
{
    eSk8Spch_Announcer_ID_Invalid = 0,
    eSk8Spch_Announcer_ID_Ladd = 1,
    eSk8Spch_Announcer_ID_Prod = 2,
    eSk8Spch_Announcer_ID_Duff = 4,
    eSk8Spch_Announcer_ID_Cole = 8,
    eSk8Spch_Announcer_ID_Dill = 16,
    eSk8Spch_Announcer_ID_MCar = 32,
    eSk8Spch_Announcer_ID_Gonz = 64,
    eSk8Spch_Announcer_ID_Dway = 128,
    eSk8Spch_Announcer_ID_CHas = 256,
    eSk8Spch_Announcer_ID_Alex = 512,
    eSk8Spch_Announcer_ID_Gall = 1024,
    eSk8Spch_Announcer_ID_CMac = 2048,
    eSk8Spch_Announcer_ID_Smit = 4096,
    eSk8Spch_Announcer_ID_TKen = 8192,
    eSk8Spch_Announcer_ID_JHsu = 16384,
    eSk8Spch_Announcer_ID_Dyrd = 32768,
    eSk8Spch_Announcer_ID_Black = 65536,
    eSk8Spch_Announcer_ID_Ratt = 131072,
    eSk8Spch_Announcer_ID_Ali = 262144,
    eSk8Spch_Announcer_ID_Buse = 524288,
    eSk8Spch_Announcer_ID_Fabio = 1048576,
    eSk8Spch_Announcer_ID_Eric = 2097152,
    eSk8Spch_Announcer_ID_Shin = 4194304,
    eSk8Spch_Announcer_ID_Samm = 8388608,
    eSk8Spch_Announcer_ID_Player = 16777216,
    eSk8Spch_Announcer_ID_Mike = 33554432,
    eSk8Spch_Announcer_ID_Count = 27,
};

enum eSk8Spch_CharID
{
    eSk8Spch_CharID_Invalid = 0,
    eSk8Spch_CharID_Ladd = 1,
    eSk8Spch_CharID_Prod = 2,
    eSk8Spch_CharID_Duff = 4,
    eSk8Spch_CharID_Cole = 8,
    eSk8Spch_CharID_Dill = 16,
    eSk8Spch_CharID_Mcar = 32,
    eSk8Spch_CharID_Gonz = 64,
    eSk8Spch_CharID_Dway = 128,
    eSk8Spch_CharID_Chas = 256,
    eSk8Spch_CharID_Alex = 512,
    eSk8Spch_CharID_Gall = 1024,
    eSk8Spch_CharID_Cmac = 2048,
    eSk8Spch_CharID_Smit = 4096,
    eSk8Spch_CharID_Tken = 8192,
    eSk8Spch_CharID_Jhsu = 16384,
    eSk8Spch_CharID_Dyrd = 32768,
    eSk8Spch_CharID_Big = 65536,
    eSk8Spch_CharID_Ratt = 131072,
    eSk8Spch_CharID_Ali = 262144,
    eSk8Spch_CharID_Buse = 524288,
    eSk8Spch_CharID_Joel = 1048576,
    eSk8Spch_CharID_Fabio = 2097152,
    eSk8Spch_CharID_Eric = 4194304,
    eSk8Spch_CharID_Shingo = 8388608,
    eSk8Spch_CharID_Slappy = 16777216,
    eSk8Spch_CharID_Free = 33554432,
    eSk8Spch_CharID_Sammi = 67108864,
    eSk8Spch_CharID_Mike = 134217728,
    eSk8Spch_CharID_Seb = 268435456,
    eSk8Spch_CharID_Count = 30,
};

enum eSk8Spch_Follow_ID
{
    eSk8Spch_Follow_ID_Invalid = 0,
    eSk8Spch_Follow_ID_Gen = 1,
    eSk8Spch_Follow_ID_Gonz = 2,
    eSk8Spch_Follow_ID_Free = 4,
    eSk8Spch_Follow_ID_Count = 4,
};

enum eSk8Spch_Own_Spots
{
    eSk8Spch_Own_Spots_Invalid = 0,
    eSk8Spch_Own_Spots_General = 1,
    eSk8Spch_Own_Spots_Gap = 2,
    eSk8Spch_Own_Spots_Ledge = 4,
    eSk8Spch_Own_Spots_Rail = 8,
    eSk8Spch_Own_Spots_Count = 5,
};

/// Skateboard sound effects.
enum eSkateBoardSFX
{
    eSkateBoard_Plywood_Hard_Load = 0,
    eSkateBoard_Plywood_Hard_NoLoad = 1,
    eSkateBoard_RoughAsphalt_Hard_Load = 2,
    eSkateBoard_RoughAsphalt_Hard_NoLoad = 3,
    eSkateBoard_RoughConcrete_Hard_Load = 4,
    eSkateBoard_RoughConcrete_Hard_NoLoad = 5,
    eSkateBoard_SmoothAsphalt_Hard_Load = 6,
    eSkateBoard_SmoothAsphalt_Hard_NoLoad = 7,
    eSkateBoard_SmoothConcrete_Hard_Load = 8,
    eSkateBoard_SmoothConcrete_Hard_NoLoad = 9,
    eSkateBoard_WoodRamp_Hard_Load = 10,
    eSkateBoard_WoodRamp_Hard_NoLoad = 11,
    eSkateBoard_Aggregate_Hard_Load = 12,
    eSkateBoard_Aggregate_Hard_NoLoad = 13,
    eSkateBoard_Plywood_Soft_Load = 14,
    eSkateBoard_Plywood_Soft_NoLoad = 15,
    eSkateBoard_RoughAsphalt_Soft_Load = 16,
    eSkateBoard_RoughAsphalt_Soft_NoLoad = 17,
    eSkateBoard_RoughConcrete_Soft_Load = 18,
    eSkateBoard_RoughConcrete_Soft_NoLoad = 19,
    eSkateBoard_SmoothAsphalt_Soft_Load = 20,
    eSkateBoard_SmoothAsphalt_Soft_NoLoad = 21,
    eSkateBoard_SmoothConcrete_Soft_Load = 22,
    eSkateBoard_SmoothConcrete_Soft_NoLoad = 23,
    eSkateBoard_WoodRamp_Soft_Load = 24,
    eSkateBoard_WoodRamp_Soft_NoLoad = 25,
    eSkateBoard_Aggregate_Soft_Load = 26,
    eSkateBoard_Aggregate_Soft_NoLoad = 27,
    eSkateBoard_Skids = 28,
    eSkateBoard_Squeaks = 29,
    eSkateBoard_Rattle = 30,
    eSkateBoard_Objects = 31,
    eSkateBoard_Rocks = 32,
    eSkateBoard_Surfaces = 33,
    eSkateBoard_SpiderCracks = 34,
    eSkateBoard_Max = 35,
};

/// Speech channels (main cast, living world, cameraman, announcer) and speech instances (characters,
/// voices, post).
enum eSpeechChannels
{
    eSpeechChannel_Main_Cast = 0,
    eSpeechChannel_Living_World = 1,
    eSpeechChannel_CameraMan = 2,
    eSpeechChannel_Announcer = 3,
    eSpeechChannel_Max = 4,
};

enum eSpeechInstances
{
    eSpeechInstance_Characters = 0,
    eSpeechInstance_Voices = 1,
    eSpeechInstance_Post = 2,
    eSpeechInstance_Max = 3,
};

/// State of the audio state manager: not initialized, unload, initialized.
enum eStateManagerState
{
    eStateManagerState_NotInitialized = 0,
    eStateManagerState_Unload = 1,
    eStateManagerState_Initialized = 2,
};

/// Surface patterns: none, square, slats, irregular, random.
enum eSurfacePatternStyle
{
    eSurfacePatternStyle_None = 0,
    eSurfacePatternStyle_Square = 1,
    eSurfacePatternStyle_Slats = 2,
    eSurfacePatternStyle_Irregular = 3,
    eSurfacePatternStyle_Random = 4,
};

/// Surface types the audio system tells apart (plywood, ...).
enum eSurfaceTypes
{
    eSurfaceType_Plywood = 0,
    eSurfaceType_RoughAsphalt = 1,
    eSurfaceType_RoughConcrete = 2,
    eSurfaceType_SmoothAsphalt = 3,
    eSurfaceType_SmoothConcrete = 4,
    eSurfaceType_WoodRamp = 5,
    eSurfaceType_Aggregate = 6,
    eSurfaceType_Grass = 7,
    eSurfaceType_Dirt = 8,
    eSurfaceType_Metal = 9,
    eSurfaceType_Manhole = 10,
    eSurfaceType_Drain = 11,
    eSurfaceType_Grate = 12,
    eSurfaceType_Vehicle = 13,
    eSurfaceType_Max = 14,
};

/// Whether a swap bank is empty or used.
enum eSwapBankStatus
{
    eSwapBankStatus_Empty = 0,
    eSwapBankStatus_Used = 1,
};

/// System sound effects (front end, HUD, pause, load screen, collisions, whooshes, ...).
enum eSystemSFX
{
    eSystemSFX_FE = 0,
    eSystemSFX_FE2 = 1,
    eSystemSFX_StartScreen = 2,
    eSystemSFX_HUD = 3,
    eSystemSFX_Pause = 4,
    eSystemSFX_LoadScreenQuick = 5,
    eSystemSFX_Collision_Board = 6,
    eSystemSFX_Collision_Metal = 7,
    eSystemSFX_Collision_Body = 8,
    eSystemSFX_Collision_Concrete = 9,
    eSystemSFX_Collision_Wood = 10,
    eSystemSFX_Collision_Plastic = 11,
    eSystemSFX_Collision_Glass = 12,
    eSystemSFX_Collision_Misc = 13,
    eSystemSFX_Collision_Foliage = 14,
    eSystemSFX_Collision_Grunts = 15,
    eSystemSFX_Emitter_Utility = 16,
    eSystemSFX_Foley = 17,
    eSystemSFX_Whooshes = 18,
};

/// Traffic car sound effects: engine, horn and skid sounds.
enum eTrafficCarEngineSFX
{
    eC00_heavy01 = 0,
    eC01_family01 = 1,
    eC02_minivan01 = 2,
    eC03_sports01 = 3,
    eC04_taxi01 = 4,
    eC05_truck01 = 5,
    eC06_sports02 = 6,
    eC07_family02 = 7,
    eC08_family03 = 8,
};

enum eTrafficCarHornSFX
{
    eTrafficCar_Horn = 0,
    eTrafficCar_Alarm = 1,
};

enum eTrafficCarSkidsSFX
{
    eTrafficCar_Skids = 0,
};

/// Types of surface transition the wheels roll over (regular, ..., metal).
enum eTransitionType
{
    eTransitionType_Regular = 0,
    eTransitionType_Wood = 1,
    eTransitionType_Metal = 2,
};

/// Trick sound effects (board flips).
enum eTrickSFX
{
    eTrickSFX_BoardFlips = 0,
};

/// Voice output styles: stereo or 6 channel.
enum eVoiceStyle
{
    eVoiceStyle_Stereo = 0,
    eVoiceStyle_6Channel = 1,
};

/// Properties of the 3D sound volumes placed in the world: state (random or volume), colour, falloff
/// (quadratic, linear) and type (AEMS, notify, custom, music, reverb).
enum eVolState
{
    eVolState_Random = 0,
    eVolState_Volume = 1,
};

enum eVolumeColor
{
    eVolumeColor_Red = 0,
    eVolumeColor_Blue = 1,
    eVolumeColor_Yellow = 2,
    eVolumeColor_Purple = 3,
    eVolumeColor_Green = 4,
    eVolumeColor_Orange = 5,
    eVolumeColor_Black = 6,
};

enum eVolumeFalloffType
{
    eVolumeFalloff_Quadratic = 0,
    eVolumeFalloff_Linear = 1,
};

enum eVolumeType
{
    eVolumeType_AEMS = 0,
    eVolumeType_Notify = 1,
    eVolumeType_Custom = 2,
    eVolumeType_Music = 3,
    eVolumeType_Reverb = 4,
};

/// Wheel hit levels and wheel types (hard, soft).
enum eWheelHitLevel
{
    eWheelHitLevel_One = 0,
    eWheelHitLevel_Two = 1,
    eWheelHitLevel_Three = 2,
    eWheelHitLevel_MAX = 3,
};

enum eWheelType : int
{
    eWheelType_Hard = 0,
    eWheelType_Soft = 1,
};

/// Speech tuning of the announcer: delay, interruptability, priority, pan, dead air, importance, frequency
/// and the follow-up and interrupt events.
struct tANSpeechTuning
{
    float Delay;
    bool Interruptable;
    bool Interrupt;
    int Priority;
    bool Pan;
    float EnforceDeadAir;
    int Importance;
    float Frequency;
    SPCHType_3_EventID FollowUpEvent;
    float FollowUpEventDelay;
    SPCHType_3_EventID InterruptEvent;
};

/// Request for the asynchronous asset loader: bank, SFX id, asset type, file name, SFX object and buffer.
struct tAsyncInfo
{
    int bankID;
    int sfxID;
    eAssetType assetType;
    char filename[256];
    int typeData;
    SFXObjBase *pSFXObj;
    void *pBuffer;
    int bufferSize;
};

/// Sound materials of the surface under a skater, one per sound (rolling, ollie and land, power slide,
/// grind, ...).
struct tAudioReflectedSurfaces
{
    eSurfaceTypes vRollingMaterial;
    eOLMaterial vOllieAndLandMaterial;
    ePSMaterial vPowerSlideMaterial;
    eGrindMaterial vGrindMaterial;
    eFootDragSurface vStoppingMaterial;
    eFootStepSurface vFootStepMaterial;
    eMaterialHardness vMaterialHardness;
    eSeamType vSeamType;
    eTransitionType vTransitionType;
};

/// Maps a Splicer type and key to a surface sound, with its soft, low and land flags.
struct tAudioSurfaceMapping
{
    SPLICE_TYPE splice;
    unsigned __int64 key;
    bool onlySoft;
    bool onlyLow;
    bool playLand;
};

/// Speech tuning of the cameraman (same fields as tANSpeechTuning).
struct tCMSpeechTuning
{
    float Delay;
    bool Interruptable;
    bool Interrupt;
    int Priority;
    bool Pan;
    float EnforceDeadAir;
    int Importance;
    float Frequency;
    SPCHType_2_EventID FollowUpEvent;
    float FollowUpEventDelay;
    SPCHType_2_EventID InterruptEvent;
};

/// Maps an id to a cameraman speech event; tContestMapping does the same for the announcer contest events.
struct tCameraManMapping
{
    int id;
    SPCHType_2_EventID sedEvent;
};

struct tContestMapping
{
    int id;
    SPCHType_3_EventID sedEvent;
};

/// Ambience emitter volume: identifier, position, size, inner radius, orientation and key.
struct tEmitterVolume
{
    unsigned int identifier;
    float pos[3];
    float size[3];
    float innerRadius;
    float orientation[3];
    float pad;
    unsigned __int64 key;
};

/// Run-time state of an emitter volume: load status, slot, distance and its emitter state.
struct tEmitterVolumeStatus
{
    const tEmitterVolume *pVolume;
    eEmitterLoadStatus loadStatus;
    int slot;
    float distance;
    bool touched;
    CSTATE_Emitter *pState;
    unsigned __int64 key;
    float distanceNoInner;

    void Reset();
};

/// Flange preset: delay time and feedback, notch frequency, gain and Q, wet and dry depth, and the delay
/// and notch LFOs.
struct tFlangePresetParms
{
    unsigned int patchid;
    float delaytime;
    float delayfeedback;
    float notchfreq;
    float notchgain;
    float notchQ;
    float wetdepth;
    float drydepth;
    LFOParms delaylfo;
    LFOParms notchlfo;
};

/// Flange run-time parameters: pan, wet and dry depth, with the attributes and plug-ins that apply them.
struct tFlangeRuntimeParms
{
    float pan;
    float wetdepth;
    float drydepth;
    int setpan_attribute;
    int setwetdepth_attribute;
    int setdrydepth_attribute;
    rw::audio::core::PlugIn *pPanPlugin;
    rw::audio::core::PlugIn *pWetSendPlugin;
    rw::audio::core::PlugIn *pDrySendPlugin;
};

/// Speech tuning of the living world (same fields as tANSpeechTuning).
struct tLWSpeechTuning
{
    float Delay;
    bool Interruptable;
    bool Interrupt;
    int Priority;
    bool Pan;
    float EnforceDeadAir;
    int Importance;
    float Frequency;
    SPCHType_LW_EventID FollowUpEvent;
    int FollowUpEventDelay;
    SPCHType_LW_EventID InterruptEvent;
};

/// Speech tuning of the main cast (same fields as tANSpeechTuning).
struct tMCSpeechTuning
{
    float Delay;
    bool Interruptable;
    bool Interrupt;
    int Priority;
    bool Pan;
    float EnforceDeadAir;
    int Importance;
    float Frequency;
    SPCHType_SK8_EventID FollowUpEvent;
    int FollowUpEventDelay;
    SPCHType_SK8_EventID InterruptEvent;
};

/// Maps an id to a main cast speech event; tPhotoMapping does the same for the photographer events.
struct tMainCastMapping
{
    int id;
    SPCHType_SK8_EventID sedEvent;
};

struct tPhotoMapping
{
    int id;
    SPCHType_LW_EventID sedEvent;
};

/// Maps a SED id to a character.
struct tSEDIDMapping
{
    int SED_id;
    eSk8Characters character;
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_MUSIC_MUSICTASKS_H
