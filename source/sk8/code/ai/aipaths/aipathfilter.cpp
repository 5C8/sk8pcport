// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AI path filters: which path IDs a path query accepts (one ID, or any of a list of IDs).

#include "aipathfilter.h"

#include "aipathmanager.h"

namespace Sk8 {
namespace AIPath {

/**
    \brief Makes a filter of the universal filter ID (it matches every path).
*/
// 0x828126B8
#line 11
SingleFilter::SingleFilter()
{
    mAIPathID = ThePathManager::Get().GetUniversalFilterPathID();
}

/**
    \brief Makes a filter of one path ID.
    \param id  The ID (may have wildcards).
*/
// 0x82803598
#line 18
SingleFilter::SingleFilter(const AIPathID &id)
{
    mAIPathID = id;
}

// 0x827F5218
#line 23
SingleFilter::~SingleFilter()
{
}

// 0x827F5230
#line 27
void SingleFilter::SetPathID(const AIPathID &id)
{
    mAIPathID = id;
}

/**
    \brief Tests whether a path ID matches the filter's ID.
    \param id  The path ID.
    \return    True if the ID is included.
*/
// 0x82803668
#line 32
bool SingleFilter::IsPathIDIncluded(const AIPathID &id) const
{
    return id.CompareAgainstFilter(mAIPathID);
}

// 0x827F5240
#line 37
int SingleFilter::GetListSize() const
{
    return 1;
}

// 0x827F5250
#line 42
const AIPathID &SingleFilter::GetPathID(int index) const
{
    XCORE_ASSERT((index >= 0) && (index < GetListSize()));
    return mAIPathID;
}

// 0x82812760
#line 49
MultipleFilter::MultipleFilter()
{
}

// 0x82812798
#line 53
MultipleFilter::~MultipleFilter()
{
    ResetAllPaths();
}

/**
    \brief Tests whether a path ID matches any ID of the filter's list.
    \param id  The path ID.
    \return    True if the ID is included.
*/
// 0x82803680
#line 58
bool MultipleFilter::IsPathIDIncluded(const AIPathID &id) const
{
    const AIPathIDList::const_iterator end = mAIPathIDList.end();

    for (AIPathIDList::const_iterator it = mAIPathIDList.begin(); it != end; ++it)
    {
        if (id.CompareAgainstFilter(*it))
            return true;
    }

    return false;
}

// 0x828036F8
#line 72
int MultipleFilter::GetListSize() const
{
    return static_cast<int>(mAIPathIDList.size());
}

// 0x82803718
#line 77
const AIPathID &MultipleFilter::GetPathID(int index) const
{
    XCORE_ASSERT((index >= 0) && (index < GetListSize()));
    return mAIPathIDList[index];
}

// 0x82831B58
#line 84
void MultipleFilter::AddPathID(const AIPathID &id)
{
    mAIPathIDList.push_back(id);
}

// 0x82812808
#line 89
void MultipleFilter::ResetAllPaths()
{
    mAIPathIDList.clear();
}

} // namespace AIPath
} // namespace Sk8
