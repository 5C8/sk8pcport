// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cTriggerVolumeTemporaryGroup: a trigger volume group that challenges create at run time, with its
/// own debug render console variable.

#ifndef TRIGGER_TRIGGERVOLUMETEMPORARYGROUP_H
#define TRIGGER_TRIGGERVOLUMETEMPORARYGROUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "triggervolumegroup.h"

struct tVarBool;

namespace Sk8 {

/// Trigger volume group created at run time (cTriggerVolumeManager's temporary groups); each one owns a
/// "Show <name> Trigger Volumes" console variable that the trigger volume debug menu lists.
class cTriggerVolumeTemporaryGroup : public cTriggerVolumeGroup
{
    static const unsigned int kMaxConfmanVariableNameLength = 128;
    char LabelName[kMaxConfmanVariableNameLength + 1];
    tVarBool *RenderDebug;

public:
    cTriggerVolumeTemporaryGroup(const char *name);

    virtual ~cTriggerVolumeTemporaryGroup();

    bool IsRenderDebug() const;

    tVarBool &GetRenderConfigVar()
    {
        return *RenderDebug;
    }
};

} // namespace Sk8

#endif // TRIGGER_TRIGGERVOLUMETEMPORARYGROUP_H
