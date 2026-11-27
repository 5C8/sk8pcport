// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score debug names of the trick metric and trick type enums.

#include "scoredebug.h"

namespace Sk8 {
namespace Score {

/**
  \brief The enumerator name of a trick metric type.
  \param trickMetricType  The metric type.
  \return                 Its name, or "Undefined" for a value out of range.
*/
// 0x82F7FB20
const char *TrickMetricTypeToString(ETrickMetricType trickMetricType)
{
    // The PDB names this table sTrickStatusNames, although it holds the metric type names.
    static const char *sTrickStatusNames[] =
    {
        "eTrickMetricTypeNone",
        "eTrickMetricTypeDistanceAccumulated",
        "eTrickMetricTypeDistanceOverall",
        "eTrickMetricTypeHeight",
        "eTrickMetricTypeStepUp",
        "eTrickMetricTypeBoardRoll",
        "eTrickMetricTypePlayerYaw",
        "eTrickMetricTypePlayerPitch",
        "eTrickMetricTypeTime",
        "eTrickMetricTypeMax",
    };

    if (trickMetricType >= eTrickMetricTypeNone && trickMetricType <= eTrickMetricTypeMax)
    {
        return sTrickStatusNames[trickMetricType];
    }
    return "Undefined";
}

/**
  \brief The enumerator name of a trick type.
  \param trickType  The trick type.
  \return           Its name, or "Undefined" for a value out of range.
*/
// 0x82F7FB58
const char *TrickTypeToString(ETrickType trickType)
{
    static const char *sTrickTypeNames[] =
    {
        "eTrickTypeNone",
        "eTrickTypeAir",
        "eTrickTypeFlip",
        "eTrickTypeGap",
        "eTrickTypeGrab",
        "eTrickTypeGrind",
        "eTrickTypeInvert",
        "eTrickTypeLip",
        "eTrickTypeManual",
        "eTrickTypeSlide",
        "eTrickTypeSpin",
        "eTrickTypeRevert",
        "eTrickTypeMax",
    };

    if (trickType >= eTrickTypeNone && trickType <= eTrickTypeMax)
    {
        return sTrickTypeNames[trickType];
    }
    return "Undefined";
}

} // namespace Score
} // namespace Sk8
