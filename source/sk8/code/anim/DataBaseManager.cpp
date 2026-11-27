// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DataBaseManager: the loaded animation databases (one slot each) and the global part-name table
/// their hierarchies' parts are mapped to.

#include "databasemanager.h"

#include "database.h"
#include "anim/shared/animformats.h"
#include "scaffold/util/singletonholder.h"

/// The singleton's debug name (its allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x8445C5BC
template <>
const char *SingletonHolder<Anim::DataBaseManager, DynamicMemorySingletonTypeTraits<Anim::DataBaseManager> >::sName = "Anim::TheDataBaseManager";

namespace Anim {

enum
{
    /// An animation or pose GUID: database slot in the low bits, index in the database above them.
    kGUIDSlotMask = 0x1F
};

/**
  \brief Creates an empty manager (32 database slots, no part names).
*/
// 0x8285A3F8
DataBaseManager::DataBaseManager()
: mAccessMutex(NULL, true),
  mMaxDatabases(32)
{
    mNbPartNames = 0;
    for (int slot = 0; slot < mMaxDatabases; ++slot)
        mDataBases[slot] = NULL;
}

/**
  \brief Finds the first free database slot.
  \return The slot (asserts when there is none).
*/
// 0x8283D988 (#line: the assert reports line 28, as in the binary)
unsigned char DataBaseManager::FindFreeSlot()
{
    unsigned char freeSlot = (unsigned char)mMaxDatabases;
    for (unsigned char slot = 0; slot < mMaxDatabases; ++slot)
    {
        if (mDataBases[slot] == NULL)
        {
            freeSlot = slot;
            break;
        }
    }

#line 28
    XCORE_ASSERT_MSG(freeSlot != mMaxDatabases, "DataBaseManager has run out of DBIndexes\n");
    return freeSlot;
}

/**
  \brief Empties a database slot.
  \param slotNum  The slot.
*/
// 0x8283DA58 (#line: the assert reports line 34)
void DataBaseManager::ReleaseSlot(unsigned char slotNum)
{
#line 34
    XCORE_ASSERT_MSG(slotNum < mMaxDatabases, "DataBaseManager asked to release invalid slot %d\n", slotNum);
    mDataBases[slotNum] = NULL;
}

/**
  \brief Finds a part name in the global part-name table.
  \param partName  The part name.
  \return          Its index, or -1.
*/
// 0x8285A4F8
int DataBaseManager::GetPartNameIndex(const Util::FastString<36> &partName)
{
    for (int index = 0; index < mNbPartNames; ++index)
    {
        if (mPartNames[index] == partName)
            return index;
    }

    return -1;
}

/**
  \brief Puts a database into the first free slot.
  \param db  The database.
  \return    Its slot.
*/
// 0x8283DAD0
unsigned char DataBaseManager::AddDataBase(DataBase *db)
{
    mAccessMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);
    unsigned char slot = FindFreeSlot();
    mDataBases[slot] = db;
    mAccessMutex.Unlock();
    return slot;
}

/**
  \brief Maps the parts of a database's hierarchy to the global part-name table (adding the names
         not in it yet), then lets the database update its animations' part indexes.
  \param db  The database.
*/
// 0x8285A608 (#line: the assert reports line 74)
void DataBaseManager::UpdateDatabase(DataBase *db)
{
    mAccessMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);

    const HierarchyData *hierarchy = db->GetHierarchy();
    const int nbParts = hierarchy->GetNbParts();
    for (int part = 0; part < nbParts; ++part)
    {
        const Util::FastString<36> &partName = hierarchy->GetPartName(part);
        int index = GetPartNameIndex(partName);
        if (index == -1)
        {
#line 74
            XCORE_ASSERT_MSG(mNbPartNames < 31, "Anim::DataBaseManager: number of part names exceeded, game can't run further");
            index = mNbPartNames++;
            mPartNames[index] = partName;
        }

        db->SetPartNameIndex(part, index);
    }

    db->UpdatePartNames();
    mAccessMutex.Unlock();
}

/**
  \brief Empties a database's slot.
  \param index  The slot.
*/
// 0x8283DB40
void DataBaseManager::RemoveDataBase(unsigned char index)
{
    mAccessMutex.Lock(EA::Thread::RWMutex::kLockTypeWrite);
    ReleaseSlot(index);
    mAccessMutex.Unlock();
}

/**
  \brief Finds a database by name.
  \param name  The database's name.
  \return      The database (the last slot with that name), or NULL.
*/
// 0x8285A790
const DataBase *DataBaseManager::GetDataBase(const Util::FastString<36> &name) const
{
    const DataBase *found = NULL;
    mAccessMutex.Lock(EA::Thread::RWMutex::kLockTypeRead);

    for (int slot = 0; slot < mMaxDatabases; ++slot)
    {
        if (mDataBases[slot] != NULL && mDataBases[slot]->GetName() == name)
            found = mDataBases[slot];
    }

    mAccessMutex.Unlock();
    return found;
}

/**
  \brief The header of an animation.
  \param animGUID  The animation's GUID (database slot and index).
  \return          The header, or NULL.
*/
// 0x82845188 (#line: the assert reports line 125)
const DataHeaderSt *DataBaseManager::GetClipHeader(unsigned int animGUID) const
{
    const DataHeaderSt *header = NULL;
    mAccessMutex.Lock(EA::Thread::RWMutex::kLockTypeRead);

    const DataBase *db = mDataBases[animGUID & kGUIDSlotMask];
    if (db == NULL)
    {
#line 125
        XCORE_ASSERT_MSG(false, "DataBaseManager::GetHeader : the animGUID is not valid (anymore?)");
    }
    else
    {
        header = db->GetClipHeaderByIndex(animGUID);
    }

    mAccessMutex.Unlock();
    return header;
}

/**
  \brief The header of a pose.
  \param animGUID  The pose's GUID (database slot and index).
  \return          The header, or NULL.
*/
// 0x82845278 (#line: the assert reports line 143)
const DataHeaderSt *DataBaseManager::GetPoseHeader(unsigned int animGUID) const
{
    const DataHeaderSt *header = NULL;
    mAccessMutex.Lock(EA::Thread::RWMutex::kLockTypeRead);

    const DataBase *db = mDataBases[animGUID & kGUIDSlotMask];
    if (db == NULL)
    {
#line 143
        XCORE_ASSERT_MSG(false, "DataBaseManager::GetHeader : the animGUID is not valid (anymore?)");
    }
    else
    {
        header = db->GetPoseHeaderByIndex(animGUID);
    }

    mAccessMutex.Unlock();
    return header;
}

} // namespace Anim
