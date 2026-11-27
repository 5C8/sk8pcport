// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cTriggerVolumeTemporaryGroup: trigger volume group created at run time, with its debug render switch.
#include "triggervolumetemporarygroup.h"

#include "scaffold/core/confman/consolevarman.h"

namespace Sk8 {
static cVarBoolRef kDefaultTemporaryTriggerRenderState("Challenge_TriggerVolumes", "kDefaultTemporaryTriggerRenderState", "Default Temporary Trigger Group Render State", false, NULL);

/**
  \brief Constructs an empty group and its "Show <name> Trigger Volumes" console variable, which
         starts at kDefaultTemporaryTriggerRenderState.
  \param name  Name of the group, used in the variable's title.
*/
// 0x83095190
cTriggerVolumeTemporaryGroup::cTriggerVolumeTemporaryGroup(const char *name)
{
    rw::core::stdc::Snprintf(LabelName, kMaxConfmanVariableNameLength, "Show %s Trigger Volumes", name);
    RenderDebug = new (kMemCategory_Challenge, "cTriggerVolumeTemporaryGroup::RenderDebug", 1) tVarBool("TriggerVolumeTemporaryGroup", LabelName, kDefaultTemporaryTriggerRenderState, NULL);
}

/**
  \brief Destroys the group's console variable.
*/
// 0x83094288
cTriggerVolumeTemporaryGroup::~cTriggerVolumeTemporaryGroup()
{
    delete RenderDebug;
}

/**
  \brief Tells whether the group's volumes are drawn.
  \return  The value of the group's render console variable.
*/
// 0x8308F8E0
bool cTriggerVolumeTemporaryGroup::IsRenderDebug() const
{
    return RenderDebug->mValue;
}

} // namespace Sk8
