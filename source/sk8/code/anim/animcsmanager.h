// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The animation command system manager and the job scheduler it gives the command systems.

#ifndef ANIM_ANIMCSMANAGER_H
#define ANIM_ANIMCSMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/vector_map.h"
#include "scaffold/util/FastString.h"
#include "user/acsuserinclude.h"
#include "xcore/impl/print.h"
#include "anim/animcmd/animsys.h"
namespace Anim {
namespace AnimCmd {

class FetchSys;
class AnimJobScheduler;

} // namespace AnimCmd

class DataBaseManager;
struct HierarchyData;

} // namespace Anim

namespace AnimCmdSys {

class AnimCommandSystem;

} // namespace AnimCmdSys

namespace Anim {
namespace AnimCmd {

/// The animation command systems (one per skeleton type and index), with the fetch system each one
/// reads its clips through; the first one created also creates the shared job scheduler.
class AnimCommandSystemManager
{
    typedef eastl::vector_map<eastl::pair<Util::FastString<36>,int>,eastl::pair<eastl::pair<AnimCmdSys::AnimCommandSystem *,FetchSys *>,Anim::HierarchyData const *>,eastl::less<eastl::pair<Util::FastString<36>,int> >,eastl::allocator,eastl::vector<eastl::pair<eastl::pair<Util::FastString<36>,int>,eastl::pair<eastl::pair<AnimCmdSys::AnimCommandSystem *,FetchSys *>,Anim::HierarchyData const *> >,eastl::allocator> > List;
    typedef eastl::pair<eastl::pair<Util::FastString<36>,int>,eastl::pair<eastl::pair<AnimCmdSys::AnimCommandSystem *,FetchSys *>,Anim::HierarchyData const *> > *ListIterator;
    eastl::vector_map<eastl::pair<Util::FastString<36>,int>,eastl::pair<eastl::pair<AnimCmdSys::AnimCommandSystem *,FetchSys *>,Anim::HierarchyData const *>,eastl::less<eastl::pair<Util::FastString<36>,int> >,eastl::allocator,eastl::vector<eastl::pair<eastl::pair<Util::FastString<36>,int>,eastl::pair<eastl::pair<AnimCmdSys::AnimCommandSystem *,FetchSys *>,Anim::HierarchyData const *> >,eastl::allocator> > mList;
    AnimJobScheduler *mAnimJS;

public:
    // 0x82E547F8 (#line: the print reports line 105, as in the binary)
    ~AnimCommandSystemManager()
    {
#line 105
        if (mList.size() != 0)
            XCORE_PRINT("Anim", "Deletion of a non empty AnimCommandSystemManager, please review the cleaning of ACSs\n");
    }

    AnimCmdSys::AnimCommandSystem *NewACS(Anim::DataBaseManager &dbm, const Util::FastString<36> &acsName, const Anim::HierarchyData *skel, FetchSys *&fSys, unsigned int numChars, AnimCmdSys::ACSParams params, float truncationOffset, bool hasTrajectoryNode, int index);

    AnimCmdSys::AnimCommandSystem *GetACS(const Util::FastString<36> &name, int index);

    bool DeleteACS(AnimCmdSys::AnimCommandSystem *acs);

    bool DeleteACS(const Util::FastString<36> &name);

    bool GetFetchSys(FetchSys **f, const Util::FastString<36> &name, int index);

    void DeleteAll();
};

/// The animation command system's job interface on top of the game's job manager (EA::Jobs).
class AnimJobScheduler : public AnimCmdSys::IJobScheduler
{
public:
    virtual void *CreateJob();

    virtual void DestroyJob(void *job);

    virtual void *LoadJobCode(const char *fileName);

    virtual void *LoadJobCode(void *codeptr, const char *jobName);

    virtual void UnLoadJobCode(void *jobCodeHandle);

    virtual bool ScheduleJobWithNoDep(void *job);

    virtual bool ScheduleTree(void *job);

    virtual void WaitForJob(void *job, AnimCmdSys::ACSJobCategory category);

    virtual void SetCodeForJob(void *job, void *codeptr);

    virtual void SetDataForJob(void *job, void *dataptr, unsigned int datasize);

    virtual void SetParamForJob(void *job, unsigned int idx, unsigned int param);

    virtual void SetDepForJob(void *job, void *depjob);

    virtual void SetCategoryForJob(void *job, AnimCmdSys::ACSJobCategory affinity);

    virtual void ClearJob(void *job);
};

} // namespace AnimCmd
} // namespace Anim

#endif // ANIM_ANIMCSMANAGER_H
