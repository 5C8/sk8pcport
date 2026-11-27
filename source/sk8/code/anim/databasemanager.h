// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim database manager: the registry of the loaded animation databases.

#ifndef ANIM_DATABASEMANAGER_H
#define ANIM_DATABASEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "eathread/eathread_rwmutex.h"
#include "xcore/impl/print.h"
#include "scaffold/singletons/thefileloader.h"
namespace Anim {

class DataBase;
struct DataHeaderSt;

/// Registry of the loaded animation databases: up to mMaxDatabases DataBase slots addressed by an
/// 8-bit index, the part names they use, and pose and clip header lookups by animation GUID across
/// them, guarded by a reader/writer mutex.
class DataBaseManager
{
    mutable EA::Thread::RWMutex mAccessMutex;   // locked by the const lookups too
    const int mMaxDatabases;
    const DataBase *mDataBases[32];
    Util::FastString<36> mPartNames[31];
    int mNbPartNames;

public:
    DataBaseManager();

    // The message reports line 22 of the original header (#line).
    // 0x82BEC400
#line 15
    ~DataBaseManager()
    {
        // Every database should have been removed (RemoveDataBase) by now.
        for (int i = 0; i < mMaxDatabases; ++i)
        {
            if (mDataBases[i] != NULL)
            {
                XCORE_PRINT("Anim", "Deleting a DataBase manager that is not empty, please check the cleaning of databases");
                break;
            }
        }
    }

    unsigned char AddDataBase(DataBase *db);

    void UpdateDatabase(DataBase *db);

    void RemoveDataBase(unsigned char index);

    const DataBase *GetDataBase(const Util::FastString<36> &name) const;

    const DataHeaderSt *GetPoseHeader(unsigned int animGUID) const;

    const DataHeaderSt *GetClipHeader(unsigned int animGUID) const;

private:
    unsigned char FindFreeSlot();

    void ReleaseSlot(unsigned char slotNum);

    int GetPartNameIndex(const Util::FastString<36> &partName);
};

} // namespace Anim

#endif // ANIM_DATABASEMANAGER_H
