// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BigFileMan: mounts and unmounts the game's data big files by group.

#ifndef MAIN_BIGFILEMAN_H
#define MAIN_BIGFILEMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/bigfile.h"
#include "sim/unlockable/simunlockablemanager.h"

namespace Sk8 {

/// Manager of the 18 data big files (72 bytes: one xcore::BigFile each). The static table mBigFileInfo gives every file its
/// mount group, big-head flag and file name; MountBigFileGroup mounts the files of a group that are not mounted yet
/// (logging "BigFileMan Mount %s"), UnmountBigFileGroup unmounts them.
class BigFileMan
{
public:
    /// Files that are mounted together: boot, one per language, load, game, characters and create-a-character.
    enum eMountGroup
    {
        kMount_Group_Boot = 0,
        kMount_Group_EnglishLanguage = 1,
        kMount_Group_FrenchLanguage = 2,
        kMount_Group_GermanLanguage = 3,
        kMount_Group_ItalianLanguage = 4,
        kMount_Group_SpanishLanguage = 5,
        kMount_Group_Load = 6,
        kMount_Group_Game = 7,
        kMount_Group_Characters = 8,
        kMount_Group_CreateACharacter = 9,
        kMount_Group_NUM = 10,
    };

    /// Index of each data big file (render, miscboot, the five languages, scene, asset TOC, misc load/game, anim, ...).
    enum eDataBigFile
    {
        kDataBigFile_big_render = 0,
        kDataBigFile_big_miscboot = 1,
        kDataBigFile_big_english = 2,
        kDataBigFile_big_french = 3,
        kDataBigFile_big_german = 4,
        kDataBigFile_big_italian = 5,
        kDataBigFile_big_spanish = 6,
        kDataBigFile_big_scene = 7,
        kDataBigFile_content_assettoc = 8,
        kDataBigFile_big_miscload = 9,
        kDataBigFile_big_anim = 10,
        kDataBigFile_big_miscgame = 11,
        kDataBigFile_big_missions = 12,
        kDataBigFile_big_aipaths = 13,
        kDataBigFile_content_livingworld = 14,
        kDataBigFile_content_marquee = 15,
        kDataBigFile_big_ropa2 = 16,
        kDataBigFile_content_createacharacter = 17,
        kDataBigFile_Count = 18,
    };

    /// Mount group, big-head flag (given to BigFile::Mount) and file name of one big file.
    struct tBigFileInfo
    {
        BigFileMan::eMountGroup mMountGroup;
        bool mUseBigHead;
        char mFileName[256];
    };

private:
    xcore::BigFile mBigFiles[18];
    static BigFileMan::tBigFileInfo mBigFileInfo[18];

public:
    BigFileMan();

    ~BigFileMan();

    void MountBigFileGroup(BigFileMan::eMountGroup group);

    void UnmountBigFileGroup(BigFileMan::eMountGroup group);
};

} // namespace Sk8

#endif // MAIN_BIGFILEMAN_H
