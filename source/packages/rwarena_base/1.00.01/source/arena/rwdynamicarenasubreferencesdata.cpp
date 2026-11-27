// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The subreferences gathered while an arena is unfixed: a record (object id and offset) and a
/// dictionary entry for each address inside an object that is pointed at.

#include "rw/core/arena/arena.h"

#include "rw/core/arena/arena.h"

namespace rw {
namespace core {
namespace arena {

// The functions are on the lines of the original source (the asserts pass __LINE__), which has
// them close together: the briefs below are one line each.

/**
  \brief Constructs empty subreference data.
  \param allocator  The allocator of the records and dictionary entries.
*/
































































// 0x833E94A0
DynamicArenaSubreferencesData::DynamicArenaSubreferencesData(rw::IResourceAllocator &allocator)
    : m_records(allocator, 0),
      m_dict(allocator, 0)
{
}

/// \brief Frees the records and dictionary entries.
// 0x833E3328
DynamicArenaSubreferencesData::~DynamicArenaSubreferencesData()
{
}

/// \brief Removes every subreference.


// 0x833E94F0
void DynamicArenaSubreferencesData::Clear()
{
    m_records.clear();
    m_dict.clear();
}

/// \brief Gets the records of the subreferences (the first one).


// 0x833E3360
ArenaSectionSubreferencesRecord *DynamicArenaSubreferencesData::GetRecords()
{
    return m_records.data();
}

/// \brief Gets the dictionary entries of the subreferences (the first one).

// 0x833E3368
ArenaDictEntry *DynamicArenaSubreferencesData::GetDict()
{
    return m_dict.data();
}

/// \brief Gets the number of subreferences.

// 0x833E3370
unsigned int DynamicArenaSubreferencesData::Size()
{

    rwASSERT(m_records.size() == m_dict.size());
    return m_records.size();
}

/// \brief Adds a subreference with an empty record and dictionary entry; returns its index.
// 0x833E9530
unsigned int DynamicArenaSubreferencesData::AddNewSubreference()
{
    const unsigned int subrefIndex = Size();

    rwASSERT(m_records.size() == m_dict.size());

    // UnfixContextImpl::AddSubref fills them in.
    const ArenaSectionSubreferencesRecord record = { 0, 0 };
    m_records.push_back(record);
    const ArenaDictEntry entry = { NULL, NULL, 0, 0, 0, 0 };
    m_dict.push_back(entry);

    return subrefIndex;
}

} // namespace arena
} // namespace core
} // namespace rw
