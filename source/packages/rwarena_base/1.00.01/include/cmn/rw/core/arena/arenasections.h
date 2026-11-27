// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Arena sections: the blocks stored with an arena that describe it (the manifest listing the
/// sections, the arena types, the external arenas, the subreferences and the atom table).

#ifndef RW_CORE_ARENA_ARENASECTIONS_H
#define RW_CORE_ARENA_ARENASECTIONS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/arena/arena.h"
#include "rw/core/debug/debug.h"
#include "rw/core/resource/resourcetarget.h"

namespace rw {
namespace core {

namespace atom {

class StaticAtomTable;

} // namespace atom

namespace arena {

class Arena;
struct ArenaDictEntry;
class ArenaIterator;
struct ArenaSectionSubreferencesRecord;
class ArenaTypeReg;
struct SizeAndAlignment;

class ArenaSectionTypes;
class ArenaSectionExternalArenas;
class ArenaSectionSubreferences;
class ArenaSectionAtoms;

/// The header every arena section starts with: the registered arena type of the section and its
/// number of entries.
class ArenaSection
{
public:
    ArenaTypeReg *typeReg;
    unsigned int numEntries;

    void Release();
};

/// The first section of an arena: the list (dict) of its sections, the types, external arenas,
/// subreferences and atoms sections first.
class ArenaSectionManifest : public ArenaSection
{
public:
    ArenaSection **dict;

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int numSections);

    static ArenaSectionManifest *Initialize(const rw::Resource &resource, unsigned int numSections);

    const ArenaSectionTypes &Types() const;

    ArenaSectionTypes &Types();

    const ArenaSectionExternalArenas &ExternalArenas() const;

    ArenaSectionExternalArenas &ExternalArenas();

    const ArenaSectionSubreferences &Subreferences() const;

    ArenaSectionSubreferences &Subreferences();

    const ArenaSectionAtoms &Atoms() const;

    ArenaSectionAtoms &Atoms();

    void Release();

    static SizeAndAlignment *Unfix(void *obj, SizeAndAlignment *offset);

    static void Refix(void *obj, void *offset, ArenaIterator *iterator);

    static unsigned int Fixup(void *obj, ArenaIterator *iterator);
};

/// The section listing the arena types (ArenaTypeReg) of the arena's objects.
class ArenaSectionTypes : public ArenaSection
{
public:
    ArenaTypeReg **dict;

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int numTypes);

    static ArenaSectionTypes *Initialize(const rw::Resource &resource, unsigned int numTypes);

    void Release();

    static SizeAndAlignment *Unfix(void *obj, SizeAndAlignment *offset);

    static void Refix(void *obj, void *formal, ArenaIterator *iterator);

    static unsigned int Fixup(void *obj, ArenaIterator *iterator);
};

/// The section listing the other arenas the arena's objects point into; its records (one Arena
/// pointer per external arena) follow the section in memory.
class ArenaSectionExternalArenas : public ArenaSection
{
    typedef Arena *ArenaSectionExternalArenasRecord;
public:
    ArenaDictEntry **dict;

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int numArenas);

    static ArenaSectionExternalArenas *Initialize(const rw::Resource &resource, unsigned int numArenas);

    void Release();

    static SizeAndAlignment *Unfix(void *obj, SizeAndAlignment *offset);

    static void Refix(void *obj, void *formal, ArenaIterator *iterator);

    static unsigned int Fixup(void *obj, ArenaIterator *iterator);

    Arena *&Record(unsigned int i);

    Arena *const &Record(unsigned int) const;

    void SynchronizeInternalArenas(Arena &current, ArenaSectionSubreferences &subreferences);
};

/// The section of subreferences: records (object id, offset) of places inside the arena's
/// objects that other arenas may point to.
class ArenaSectionSubreferences : public ArenaSection
{
    ArenaDictEntry *m_dictAfterRefix;
    ArenaSectionSubreferencesRecord *m_recordsAfterRefix;
public:
    ArenaDictEntry *dict;
    ArenaSectionSubreferencesRecord *records;
    unsigned int numUsed;

    static rw::ResourceDescriptor GetResourceDescriptor(unsigned int);

    static rw::ResourceDescriptor GetResourceDescriptor();

    static ArenaSectionSubreferences *Initialize(const rw::Resource &resource, unsigned int);

    static ArenaSectionSubreferences *Initialize(const rw::Resource &resource);

    void Release();

    static SizeAndAlignment *Unfix(void *obj, SizeAndAlignment *offset);

    static void Refix(void *obj, void *offset, ArenaIterator *iterator);

    static unsigned int Fixup(void *obj, ArenaIterator *iterator);

    void UnfixData(ArenaIterator *iterator);

    void RefixData(ArenaIterator *iterator);

    ArenaSectionSubreferencesRecord &Record(unsigned int i);

    const ArenaSectionSubreferencesRecord &Record(unsigned int) const;
};

/// The section holding the atom table of the arena (the atoms its objects use).
class ArenaSectionAtoms : public ArenaSection
{
public:
    rw::core::atom::StaticAtomTable *atomTable;

    static ArenaSectionAtoms *Initialize(const rw::Resource &resource);

    static rw::ResourceDescriptor GetResourceDescriptor();

    static SizeAndAlignment *Unfix(void *obj, SizeAndAlignment *unfixContext);

    static void Refix(void *obj, void *formal, ArenaIterator *refixContext);

    static unsigned int Fixup(void *obj, ArenaIterator *fixupContext);

    void SetAtomTableAndUnfixIt(rw::core::atom::StaticAtomTable *newAtomTable, Arena &arena);
};

unsigned int rw_ArenaGetSectionsSize(unsigned int numTypes, unsigned int numExtArenas);

unsigned int rw_ArenaGetSectionsSize(const ArenaSectionManifest &section);

void ArenaSectionRegisterArenaReadCallbacks();

void ArenaSectionRegisterArenaWriteCallbacks();

rw::ResourceDescriptor ArenaSectionsGetResourceDescriptor(unsigned int numTypes, const unsigned int *typeIds, unsigned int numExternalArenas, Arena *const *externalArenas);

rw::ResourceDescriptor ArenaSectionsGetResourceDescriptor(unsigned int numTypes, const unsigned int *typeIds, unsigned int numExternalArenas, Arena *const *externalArenas, unsigned int);

ArenaSection *ArenaSectionsInitialize(const rw::Resource &resource, unsigned int numTypes, const unsigned int *typeIds, unsigned int numExternalArenas, Arena *const *externalArenas);

ArenaSection *ArenaSectionsInitialize(const rw::Resource &resource, unsigned int numTypes, const unsigned int *typeIds, unsigned int numExternalArenas, Arena *const *externalArenas, unsigned int);

void ArenaSectionsRelease(ArenaSection *);

unsigned int ArenaSectionsDefaultGetSize(unsigned int);

unsigned int ArenaSectionsDefaultGetAlign(unsigned int);

ArenaSection *ArenaSectionsDefaultInitialize(void *ptr, unsigned int);

void ArenaSectionsDefaultRelease(ArenaSection *);

// ***********************************************************************************************************
// Inline Functions
//
// The original header has these bodies on lines 230 and 283 (the second asserts with __LINE__):
// #line puts them there. They come last, so the line numbers after them do not matter.

/**
  \brief Gets an external arena record.
  \param i  The index of the external arena.
  \return   A reference to its Arena pointer.
*/
// 0x833E04B8
inline Arena *&ArenaSectionExternalArenas::Record(unsigned int i)
#line 230
{
    // the records follow the section in memory
    return reinterpret_cast<ArenaSectionExternalArenasRecord *>(this + 1)[i];
}

/**
  \brief Gets a subreference record.
  \param i  The index of the record, at most numUsed.
  \return   A reference to the record.
*/
// 0x833E04C8
inline ArenaSectionSubreferencesRecord &ArenaSectionSubreferences::Record(unsigned int i)
#line 283
{
    rwASSERTM(i <= numUsed, ("Subreference record %u does not exist (only %u used).", i, numUsed));
    return records[i];
}

/// The sections of the null arena (an empty arena), laid out in one block: each section followed
/// by its dictionary or records.
class rw_NullSections
{
public:
    ArenaSectionManifest manifest;
    ArenaSection *additionalSectionPtrs[4];
    ArenaSectionTypes types;
    ArenaTypeReg *typesPtrs[6];
    ArenaSectionExternalArenas extArenas;
    Arena *extArenaRecord[3];
    Arena *extArenaPtrs[3];
    ArenaSectionSubreferences subrefs;
    ArenaSectionAtoms atoms;

    static rw_NullSections *Initialize(const rw::Resource &resource);
};

/// The null arena: an empty arena with its own sections and one dictionary entry, built in the
/// storage of ArenaManagerData (ArenaManagerData::NullArena).
struct rw_NullArenaHolderType
{
    Arena arena;
    rw_NullSections sections;
    ArenaDictEntry entry;
};

} // namespace arena
} // namespace core
} // namespace rw

#endif // RW_CORE_ARENA_ARENASECTIONS_H
