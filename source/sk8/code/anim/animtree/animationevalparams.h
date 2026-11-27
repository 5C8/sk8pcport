// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Parameters of an animation tree evaluation.

#ifndef ANIM_ANIMTREE_ANIMATIONEVALPARAMS_H
#define ANIM_ANIMTREE_ANIMATIONEVALPARAMS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "source/CmdLib/cmn/DataBuf.h"

namespace Anim {
namespace AnimCmd {

class FetchSys;

} // namespace AnimCmd
} // namespace Anim

namespace AnimCmdSys {

class AnimCommandSystem;

} // namespace AnimCmdSys

namespace Anim {
namespace AnimTree {

/// Parameters of an animation tree evaluation (20 bytes): the anim command system and fetch system it
/// issues commands to, whether the nodes' previous times are updated, which fetch commands are issued
/// (single frames, blends or both) and the weight below which blend inputs are culled.
struct tAnimationEvalParams
{
    AnimCmdSys::AnimCommandSystem *ACS;
    Anim::AnimCmd::FetchSys *FetchSystem;
    bool UpdateOldTime;
    AnimCmdSys::ACSFetchMode BlendFrames;
    float BlendCullThresh;

    // 0x82E8C708
    tAnimationEvalParams()
        : ACS(NULL),
          FetchSystem(NULL),
          UpdateOldTime(true),
          BlendFrames(AnimCmdSys::ALL_FETCHES),
          BlendCullThresh(0.0f)
    {
    }

    // 0x8283CF70
    tAnimationEvalParams(AnimCmdSys::AnimCommandSystem *acs, Anim::AnimCmd::FetchSys *fSys, bool updateOldTime, float blendCullThresh)
        : ACS(acs),
          FetchSystem(fSys),
          UpdateOldTime(updateOldTime),
          BlendFrames(AnimCmdSys::ALL_FETCHES),
          BlendCullThresh(blendCullThresh)
    {
    }

    // 0x82B20230
    tAnimationEvalParams(AnimCmdSys::AnimCommandSystem *acs, Anim::AnimCmd::FetchSys *fSys, bool updateOldTime, AnimCmdSys::ACSFetchMode blendFrames, float blendCullThresh)
        : ACS(acs),
          FetchSystem(fSys),
          UpdateOldTime(updateOldTime),
          BlendFrames(blendFrames),
          BlendCullThresh(blendCullThresh)
    {
    }
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_ANIMATIONEVALPARAMS_H
