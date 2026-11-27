// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cActivityStateManager: the saved state blocks of the challenge activities.
#include "activitystatemanager.h"

#include "challenge/lua/luamessagedeliveryinfo.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/assert.h"
#include <string.h>

namespace ChallengeRuntime {

/**
  \brief Creates an empty block map.
*/
// 0x83782080
cActivityStateManager::cActivityStateManager()
#line 9
{
}

/**
  \brief Frees every state block.
*/
// 0x83780ED0
cActivityStateManager::~cActivityStateManager()
#line 13
{
    for (tActivityBufferMap::iterator it = ActivityBufferMapping.begin(); it != ActivityBufferMapping.end(); ++it)
    {


        delete[] reinterpret_cast<unsigned char *>(it->second);
    }


#line 20
    ActivityBufferMapping.clear();
}

/**
  \brief Returns a state block of at least size bytes for an activity: its existing block when that is large enough,
         otherwise a new one (the old one is freed).
  \param activityKey  Collection key of the activity.
  \param size         Bytes wanted.
  \param persistent   Clear the new block.
  \return             The block's data, 16-byte aligned behind its tActivityStateBlockHeader.
*/
// 0x83784348
unsigned char *cActivityStateManager::AllocActivityStateBlock(unsigned __int64 activityKey, unsigned int size, bool persistent)
#line 25
{

    tActivityBufferMap::iterator it = ActivityBufferMapping.find(activityKey);

    if (it != ActivityBufferMapping.end())
    {
        tActivityStateBlockHeader *header = it->second;
        XCORE_ASSERT(header->Key == activityKey);

        if (size <= header->Size)
        {
            // The existing block is large enough: reuse it.
            header->Size = size;

            return reinterpret_cast<unsigned char *>(it->second + 1);
        }




#line 44
        ClearActivityStateBlock(activityKey);
    }

    // Header and data, rounded up to 16 bytes.




#line 51
    unsigned int blockSize = (sizeof(tActivityStateBlockHeader) + size + 15) & ~15u;
    tActivityStateBlockHeader *header = reinterpret_cast<tActivityStateBlockHeader *>(new ("cActivityStateManager::ActivityStateBlock", EA::Allocator::MEM_PERM) unsigned char[blockSize]);




#line 56
    if (persistent)
    {
        memset(header, 0, blockSize);
    }







    unsigned char *data = reinterpret_cast<unsigned char *>(header + 1);
#line 66
    XCORE_ASSERT_MSG(((unsigned int) header & 0xF) == 0, "Header alignment error allocating an object state block");
    XCORE_ASSERT_MSG(((unsigned int) data & 0x7) == 0, "Data alignment error allocating an object state block");





    header->Key = activityKey;
    header->Size = size;
    ActivityBufferMapping[activityKey] = header;
    return data;
}

/**
  \brief Finds the state block of an activity.
  \param activityKey  Collection key of the activity.
  \return             The block's data, or NULL.
*/
// 0x8377E990
unsigned char *cActivityStateManager::GetActivityStateBlock(unsigned __int64 activityKey)
#line 81
{

    tActivityBufferMap::iterator it = ActivityBufferMapping.find(activityKey);

    if (it != ActivityBufferMapping.end())
    {
        tActivityStateBlockHeader *header = it->second;
        XCORE_ASSERT(header->Key == activityKey);


        return reinterpret_cast<unsigned char *>(it->second + 1);
    }


    return NULL;
}

/**
  \brief Frees the state block of an activity, if it has one.
  \param activityKey  Collection key of the activity.
*/
// 0x83780310
void cActivityStateManager::ClearActivityStateBlock(unsigned __int64 activityKey)
#line 101
{

    tActivityBufferMap::iterator it = ActivityBufferMapping.find(activityKey);

    if (it != ActivityBufferMapping.end())
    {
        tActivityStateBlockHeader *header = it->second;
        XCORE_ASSERT(header->Key == activityKey);


        delete[] reinterpret_cast<unsigned char *>(it->second);

        ActivityBufferMapping.erase(it);
    }
}

} // namespace ChallengeRuntime
