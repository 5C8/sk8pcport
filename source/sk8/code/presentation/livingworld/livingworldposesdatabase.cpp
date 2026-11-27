// (c) Electronic Arts. All Rights Reserved.
/// \file livingworldposesdatabase.cpp
/// Sk8::cLivingWorldPoseDatabase: loading and releasing the living world pedestrians' poses database.

#include "livingworldposesdatabase.h"

#include "anim/animtree/clip.h"
#include "anim/database.h"
#include "anim/databasemanager.h"
#include "anim/shared/animformats.h"

namespace Sk8 {

/**
  \brief An empty pose database with an animation tree pool for the poses clip.
*/
// 0x82E968B8
cLivingWorldPoseDatabase::cLivingWorldPoseDatabase()
    : OwnsPosesDBBuffer(false), PosesDBBuffer(NULL), PosesDB(NULL), PosesHierarchy(NULL), PosesClip(NULL)
{
    PosesTree.Resize(1000, 3, kMemCategory_Anim, EA::Allocator::MEM_PERM, "cLivingWorldPoseDatabase::PosesTree");
}

/**
  \brief The database must have been released (DeinitPosesDatabase) first.
*/
// 0x82E969D0 (#line: the asserts report lines 25-28, as in the binary)
cLivingWorldPoseDatabase::~cLivingWorldPoseDatabase()
#line 24
{
    XCORE_ASSERT(this->PosesDB == 0);
    XCORE_ASSERT(this->PosesDBBuffer == 0);
    XCORE_ASSERT(this->PosesHierarchy == 0);
    XCORE_ASSERT(this->PosesClip == 0);
}

/**
  \brief Loads the poses database file (the database then owns the buffer) and initializes from it.
  \param fileName       The database file.
  \param posesClipName  The name of the poses clip in the database.
*/
// 0x82E96AF8
void cLivingWorldPoseDatabase::InitPosesDatabaseFromFile(const char *fileName, const Util::FastString<36> &posesClipName)
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    PosesDBBuffer = static_cast<char *>(fileLoader.SyncLoad(fileName, NULL, 1, 16, &xallocator.GetCoreAllocator(kMemCategory_Anim)));
    OwnsPosesDBBuffer = true;
    InitPosesDatabaseFromBuffer(PosesDBBuffer, posesClipName);
}

/**
  \brief Builds the database on a buffer (not taking it over), and the poses clip in the tree.
  \param dbBuffer       The database content.
  \param posesClipName  The name of the poses clip in the database.
*/
// 0x82E941F8 (#line: the assert reports line 48, as in the binary)
void cLivingWorldPoseDatabase::InitPosesDatabaseFromBuffer(char *dbBuffer, const Util::FastString<36> &posesClipName)
#line 47
{
    XCORE_ASSERT(dbBuffer != 0);
    PosesDBBuffer = dbBuffer;
    PosesDB = new (kMemCategory_Anim, "cLivingWorldPoseDatabase::PosesDB", EA::Allocator::MEM_PERM)
        Anim::DataBase(SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> >::Get());
    PosesDB->SetDBContent(PosesDBBuffer, Anim::DataBase::E_DONT_DELETE);
    PosesHierarchy = PosesDB->GetHierarchy();

    const Anim::DataHeaderSt *clipHeader = PosesDB->GetClipByName(posesClipName);
    PosesClip = PosesTree.Push<Anim::AnimTree::Clip>();
    PosesClip->Init(clipHeader, 1.0f, 0.0f);
}

/**
  \brief Releases the database, and its buffer when the database loaded it.
*/
// 0x82E8D150
void cLivingWorldPoseDatabase::DeinitPosesDatabase()
{
    if (PosesDB != NULL)
    {
        delete PosesDB;
        PosesDB = NULL;
    }

    if (OwnsPosesDBBuffer)
    {
        if (PosesDBBuffer != NULL)
        {
            delete[] PosesDBBuffer;
            PosesDBBuffer = NULL;
        }
        OwnsPosesDBBuffer = false;
    }
    else
    {
        PosesDBBuffer = NULL;
    }

    PosesClip = NULL;
    PosesHierarchy = NULL;
}

/**
  \brief The header of a clip of the poses database.
  \param clipName  The clip's name.
  \return          Its header (NULL when the database has no such clip).
*/
// 0x82E8D1F0 (#line: the assert reports line 96, as in the binary)
const Anim::DataHeaderSt *cLivingWorldPoseDatabase::GetDatabaseClipHeader(const Util::FastString<36> &clipName)
#line 95
{
    XCORE_ASSERT(this->PosesDB);
    return PosesDB->GetClipByName(clipName);
}

} // namespace Sk8
