// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pedestrian speech helpers: the index of a living world speech event in the sorted event table.

#include "pedestrianaudio.hpp"

// Every living world speech event id, in ascending order (the enumerators of SPCHType_LW_EventID),
// searched by ConvertSpeechEventToIndex.
static const int gLWSortedSpeechEventArray[45] = {
    kSPCHLW_EventID_L101_SpectatePositive,
    kSPCHLW_EventID_L102_SpectateVeryPositive,
    kSPCHLW_EventID_L103_SpectateRepeat,
    kSPCHLW_EventID_L104_SpectateWipeout,
    kSPCHLW_EventID_L202_HeavyImpactReaction,
    kSPCHLW_EventID_L203_HeavyImpactConcern,
    kSPCHLW_EventID_L204_ColisionAvoidanceGasp,
    kSPCHLW_EventID_L302_RecognitionHeroAmateur,
    kSPCHLW_EventID_L303_RecognitionHeroPro,
    kSPCHLW_EventID_L304_RecognitionHeroIcon,
    kSPCHLW_EventID_L305_RecognitionAntiHeroAm,
    kSPCHLW_EventID_L306_RecognitionAnti_HeroPro,
    kSPCHLW_EventID_L401_GreetHelloGeneric,
    kSPCHLW_EventID_L406_GreetHelloColorful,
    kSPCHLW_EventID_L402__GreetHelloCellphone,
    kSPCHLW_EventID_L403_GreetGoodByeGeneric,
    kSPCHLW_EventID_L404_GreetGoodByeAngry,
    kSPCHLW_EventID_L405_GreetGoodByeCellPhone,
    kSPCHLW_EventID_L501_Warn,
    kSPCHLW_EventID_L801_ConversationGeneric,
    kSPCHLW_EventID_L802_ConversationHappy,
    kSPCHLW_EventID_L803_ConversationArgue,
    kSPCHLW_EventID_L804_ConversationLaugh,
    kSPCHLW_EventID_L805_ConversationCellPhone,
    kSPCHLW_EventID_L901_Shout,
    kSPCHLW_EventID_L307_RecognitionAnti_HeroIcon,
    kSPCHLW_EventID_L601_1stWarning,
    kSPCHLW_EventID_L603_StartChase,
    kSPCHLW_EventID_L604_HotPursuit,
    kSPCHLW_EventID_L605_ChaseTerminate,
    kSPCHLW_EventID_L606_ChaseCatch,
    kSPCHLW_EventID_L607_ChaseJoin,
    kSPCHLW_EventID_L902_ShoutB,
    kSPCHLW_EventID_L609_Lunge,
    kSPCHLW_EventID_L201_HitGrunt,
    kSPCHLW_EventID_L1001_Photo_Greet,
    kSPCHLW_EventID_L1002_Photo_Amb_Chat,
    kSPCHLW_EventID_L1003_Photo_Almost,
    kSPCHLW_EventID_R101_AmbientRadioChatter,
    kSPCHLW_EventID_L1004_Pro_Greet,
    kSPCHLW_EventID_Radio_Interrupt,
    kSPCHLW_EventID_L602_2ndWarning,
    kSPCHLW_EventID_L1007_Pro_Grunt,
    kSPCHLW_EventID_L1008_Pro_Hit_React,
    kSPCHLW_EventID_MaxEventID
};

namespace Sk8 {
namespace Audio {
namespace Utils {

/**
  \brief Finds a living world speech event in gLWSortedSpeechEventArray (binary search).
  \param eventid  Speech event id.
  \return         The event's index in the table, or 0 when it is not in the table.
*/
// 0x828C7D30
int ConvertSpeechEventToIndex(SPCHType_LW_EventID eventid)
{
    int low = 0;
    int high = 44;

    while (low <= high)
    {
        const int middle = (low + high) / 2;
        const int middleEvent = gLWSortedSpeechEventArray[middle];

        if (eventid > middleEvent)
            low = middle + 1;
        else if (eventid < middleEvent)
            high = middle - 1;
        else
            return middle;
    }

    return 0;
}

} // namespace Utils
} // namespace Audio
} // namespace Sk8
