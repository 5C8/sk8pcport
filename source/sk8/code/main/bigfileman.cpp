// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BigFileMan: the table of the game's data big files and their mounting by group.

#include "bigfileman.h"

#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/memory.h"
#include "xcore/impl/print.h"

namespace Sk8 {

/// \brief Constructs the manager with no file mounted and creates the big file system.
// 0x82BFA0A8
BigFileMan::BigFileMan()
{
    typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;
    xcore::BigFile::Create(&XAllocatorSingleton::Get().GetCoreAllocator(kMemCategory_BigFile));
}

/// \brief Unmounts every group (each file of the table, group by group) and destroys the big file
/// system.
// 0x82BF4520
BigFileMan::~BigFileMan()
{
    for (unsigned int group = kMount_Group_Boot; group < kMount_Group_NUM; ++group)
    {
        UnmountBigFileGroup(eMountGroup(group));
    }

    // Every file is unmounted now.
    xcore::BigFile::Destroy();
}

/// \brief Mounts the big files of a group that are not mounted yet.
/// \param group  The mount group.
// 0x82BED1D0
void BigFileMan::MountBigFileGroup(BigFileMan::eMountGroup group)
{
    // mBigFiles[i] is the file of the table's entry i.
    for (unsigned int i = 0; i < kDataBigFile_Count; ++i)
    {
        if (mBigFileInfo[i].mMountGroup == group)
        {
            if (!mBigFiles[i].IsMounted())
            {
                XCORE_SPAM("BigFileMan Mount %s\n", mBigFileInfo[i].mFileName);
                mBigFiles[i].Mount(mBigFileInfo[i].mFileName, mBigFileInfo[i].mUseBigHead);
            }
        }
    }
}

/**
  \brief Unmounts the big files of a group (UnMount of a file that is not mounted does nothing).
*/
// 0x82BED290
void BigFileMan::UnmountBigFileGroup(BigFileMan::eMountGroup group)
{
    // mBigFiles[i] is the file of the table's entry i.
    for (unsigned int i = 0; i < kDataBigFile_Count; ++i)
    {
        if (mBigFileInfo[i].mMountGroup == group)
        {
            mBigFiles[i].UnMount();
        }
    }
}

// The data big files, in eDataBigFile order: mount group, whether the file has a big header
// (passed to BigFile::Mount) and path.
BigFileMan::tBigFileInfo BigFileMan::mBigFileInfo[18] = {
    { BigFileMan::kMount_Group_Boot, false, "data\\big\\render.big" },
    { BigFileMan::kMount_Group_Boot, false, "data\\big\\miscboot.big" },
    { BigFileMan::kMount_Group_EnglishLanguage, false, "data\\big\\english.big" },
    { BigFileMan::kMount_Group_FrenchLanguage, false, "data\\big\\french.big" },
    { BigFileMan::kMount_Group_GermanLanguage, false, "data\\big\\german.big" },
    { BigFileMan::kMount_Group_ItalianLanguage, false, "data\\big\\italian.big" },
    { BigFileMan::kMount_Group_SpanishLanguage, false, "data\\big\\spanish.big" },
    { BigFileMan::kMount_Group_Boot, true, "data\\big\\scene.big" },
    { BigFileMan::kMount_Group_Boot, false, "data\\content\\assettoc.big" },
    { BigFileMan::kMount_Group_Load, false, "data\\big\\miscload.big" },
    { BigFileMan::kMount_Group_Load, true, "data\\big\\anim.big" },
    { BigFileMan::kMount_Group_Game, false, "data\\big\\miscgame.big" },
    { BigFileMan::kMount_Group_Game, true, "data\\big\\missions.big" },
    { BigFileMan::kMount_Group_Game, true, "data\\big\\aipaths.big" },
    { BigFileMan::kMount_Group_Characters, true, "data\\content\\livingworld.big" },
    { BigFileMan::kMount_Group_Characters, false, "data\\content\\marquee.big" },
    { BigFileMan::kMount_Group_Characters, true, "data\\big\\ropa2.big" },
    { BigFileMan::kMount_Group_CreateACharacter, true, "data\\content\\createacharacter.big" }
};

} // namespace Sk8
