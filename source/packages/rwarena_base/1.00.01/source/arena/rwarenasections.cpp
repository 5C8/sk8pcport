// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Arena sections: the manifest of an arena's sections and the types, external arenas,
/// subreferences and atoms sections it lists, with their arena callbacks.

#include "rw/core/arena/arenasections.h"
#include "rw/core/arena/arena.h"

#include "rw/core/arena/arenabaseresources.h"
#include "rw/core/arena/typereg.h"
#include "rw/core/atom/staticatomtable.h"
#include "rw/core/debug/debug.h"
#include "rw/core/memory/memoryalignedfunctions.h"
#include "rw/core/objecttypes.h"

#include <string.h>

// The asserts and messages pass __LINE__: every function's opening brace and every such macro sit
// on the line of the original file (#line). The asserts that a value fits 32 bits
// (IsSmallEnoughForuint32_t) are always true and compile to nothing (their strings are in the
// binary, their lines are not known).

// While an arena is unfixed (written out), the type pointer of each section holds the section's
// type id, its dictionary pointer an offset from the section, and the types and external arenas
// sections hold type ids and arena ids instead of pointers; the fixup callbacks turn them back.

/// The number of sections the manifest of an arena lists (types, external arenas, subreferences,
/// atoms). Every section is aligned to rwTARGET_POINTERALIGNMENT.
enum
{
    kNumSections = 4
};

/// The first entries of an arena's types section: the null type (index 0), the base resource
/// types other than main memory (indices 1 to 4, BASERESOURCE_*), and the arena local atom table;
/// the types of the arena's objects follow.
enum
{
    kNullTypeIndex = 0,
    kArenaLocalAtomTableTypeIndex = 5,
    kNumReservedTypes = 6
};

/// The first entries of an arena's external arenas section: the arena itself, the null arena and
/// the arena's own subreferences; the external arenas proper follow.
enum
{
    kCurrentArenaEntry = 0,
    kNullArenaEntry = 1,
    kSubreferencesEntry = 2,
    kNumReservedExternalArenas = 3
};

namespace {

/**
  \brief Checks that a value fits the 32-bit fields of arenas: always so for an unsigned int.
         (Not called: inside rw::core::arena the asserts find arena.h's template.)
  \return  TRUE.
*/
// 0x833E0CE0
#line 100
unsigned int IsSmallEnoughForuint32_t(unsigned int)
{
    return TRUE;
}

} // namespace

namespace rw {
namespace core {
namespace arena {

/**
  \brief Fills the base resource entries of a types section's dictionary (1 to 4) with the
         registrations of the base resource types.
  \param types  The dictionary.
*/
// 0x833E2AE0
#line 135
void rw_BaseResourceSetupTypeRegPtrs(ArenaTypeReg **&types)
{
    for (unsigned int i = rw::BASERESOURCE_MAINMEMORY + 1; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        types[i] = rw_FindTypeReg(BaseResourceIndexToTypeId(i));
    }
}

/**
  \brief Fills the base resource entries of a types section's dictionary (1 to 4) with the type
         ids of the base resource types, as the dictionary holds them while the arena is unfixed.
  \param types  The dictionary.
*/
// 0x833E2B30
#line 152
void rw_BaseResourceSetupUnfixedTypeIndices(ArenaTypeReg **&types)
{
    for (unsigned int i = rw::BASERESOURCE_MAINMEMORY + 1; i < rw::BASERESOURCE_NUMBEROFBASERESOURCETYPES; ++i)
    {
        types[i] = rw::RwPtrFromOffset<ArenaTypeReg>(BaseResourceIndexToTypeId(i));
    }
}

/**
  \brief Gets the number of registered arena object types.
  \return  The number of types in the type registry.
*/
// 0x833E0CE8
#line 173
unsigned int rw_GetNumTypes()
{
    return ArenaManager().Data().TypeRegistry()->Size();
}

/**
  \brief Copies the ids of all registered arena object types.
  \param dest  Receives the ids (rw_GetNumTypes of them).
*/
// 0x833E2B78
#line 184
void rw_CopyTypeIds(unsigned int *dest)
{
    ArenaManager().Data().TypeRegistry()->CopyTypeIds(dest);
}

/**
  \brief Gets the number of arenas in the global arena id map.
  \return  The number of arenas.
*/
// 0x833E2C00
#line 197
unsigned int rw_GetNumArenas()
{
#line 203
    rwASSERT(ArenaManager().Data().GetArenaIdMap());
    return ArenaManager().Data().GetArenaIdMap()->Size();
}

/**
  \brief Copies the pointers of all arenas in the global arena id map.
  \param destArenas  Receives the arenas (rw_GetNumArenas of them).
*/
// 0x833E6A78
#line 214
void rw_CopyArenaPtrs(Arena **destArenas)
{
    rwASSERT(ArenaManager().Data().GetArenaIdMap());
    ArenaIdMap *arenaIdMap = ArenaManager().Data().GetArenaIdMap();

    for (ArenaIdMap::iterator it = arenaIdMap->Begin(); it != arenaIdMap->End(); ++it)
    {
        *destArenas++ = it->GetData();
    }
}

/**
  \brief Gets the size of the sections of an arena: the manifest and the four sections it lists,
         each aligned after the one before.
  \param numTypes      The number of entries of the types section.
  \param numExtArenas  The number of entries of the external arenas section.
  \return              The size in bytes.
*/
// 0x833E6BA0
#line 229
unsigned int rw_ArenaGetSectionsSize(unsigned int numTypes, unsigned int numExtArenas)
{
    const rw::ResourceDescriptor manifestDescriptor = ArenaSectionManifest::GetResourceDescriptor(kNumSections);
    const rw::ResourceDescriptor typesDescriptor = ArenaSectionTypes::GetResourceDescriptor(numTypes);
    const rw::ResourceDescriptor extArenasDescriptor = ArenaSectionExternalArenas::GetResourceDescriptor(numExtArenas);
    const rw::ResourceDescriptor subrefsDescriptor = ArenaSectionSubreferences::GetResourceDescriptor();
    const rw::ResourceDescriptor atomsDescriptor = ArenaSectionAtoms::GetResourceDescriptor();

    rw::BaseResourceDescriptor sections = manifestDescriptor.GetMemoryResourceDescriptor();
    sections += typesDescriptor.GetMemoryResourceDescriptor();
    sections += extArenasDescriptor.GetMemoryResourceDescriptor();
    sections += subrefsDescriptor.GetMemoryResourceDescriptor();
    sections += atomsDescriptor.GetMemoryResourceDescriptor();
    return sections.GetSize();
}

/**
  \brief Gets the size of the sections of an arena from its manifest.
  \param section  The manifest.
  \return         The size in bytes.
*/
// 0x833E6CC0
#line 254
unsigned int rw_ArenaGetSectionsSize(const ArenaSectionManifest &section)
{
    return rw_ArenaGetSectionsSize(section.Types().numEntries, section.ExternalArenas().numEntries);
}

/**
  \brief Builds the sections of the null arena in place: a manifest of the four sections, a types
         section of the reserved types only and an external arenas section of the reserved
         entries only.
  \param resource  The memory of the sections (a rw_NullSections).
  \return          The sections.
*/
// 0x833E6CD8
#line 271
rw_NullSections *rw_NullSections::Initialize(const rw::Resource &resource)
{
    rw_NullSections *nullSections = static_cast<rw_NullSections *>(resource.GetMemoryResource());

    ArenaSectionManifest::Initialize(rw::Resource(&nullSections->manifest), kNumSections);
    ArenaSectionTypes::Initialize(rw::Resource(&nullSections->types), kNumReservedTypes);
    ArenaSectionExternalArenas::Initialize(rw::Resource(&nullSections->extArenas), kNumReservedExternalArenas);
    ArenaSectionSubreferences::Initialize(rw::Resource(&nullSections->subrefs));
    ArenaSectionAtoms::Initialize(rw::Resource(&nullSections->atoms));

    // the manifest's dictionary (additionalSectionPtrs follows it)
    nullSections->additionalSectionPtrs[0] = &nullSections->types;
    nullSections->additionalSectionPtrs[1] = &nullSections->extArenas;
    nullSections->additionalSectionPtrs[2] = &nullSections->subrefs;
    nullSections->additionalSectionPtrs[3] = &nullSections->atoms;
    return nullSections;
}

/**
  \brief Releases a section: calls the destruct callback of its type, if it has one.
*/
// 0x833E0D28
#line 297
void ArenaSection::Release()
{
    if (typeReg != NULL && typeReg->destructCB != NULL)
    {
        typeReg->destructCB(this);
    }
}

/**
  \brief Gets the memory a manifest takes: the section and its dictionary of section pointers.
  \param numSections  The number of sections it lists.
  \return             The resource descriptor.
*/
// 0x833E4CD8
#line 318
rw::ResourceDescriptor ArenaSectionManifest::GetResourceDescriptor(unsigned int numSections)
{
    return rw::ResourceDescriptor(sizeof(ArenaSectionManifest) + numSections * sizeof(ArenaSection *), rwTARGET_POINTERALIGNMENT);
}

/**
  \brief Builds a manifest in place, with an empty dictionary (it follows the section).
  \param resource     The memory of the manifest.
  \param numSections  The number of sections it lists.
  \return             The manifest.
*/
// 0x833E4D18
#line 332
ArenaSectionManifest *ArenaSectionManifest::Initialize(const rw::Resource &resource, unsigned int numSections)
{
    ArenaSectionManifest *section = static_cast<ArenaSectionManifest *>(resource.GetMemoryResource());
    memset(section, 0, GetResourceDescriptor(numSections).GetMemoryResourceDescriptor().GetSize());
#line 338
    rwASSERT(section);

    ArenaTypeReg *typeReg_ = rw_FindTypeReg(RWOBJECTTYPE_SECTIONMANIFEST);
    rwASSERT(typeReg_);

    section->typeReg = typeReg_;
    section->numEntries = numSections;
    section->dict = reinterpret_cast<ArenaSection **>(section + 1);
    return section;
}

/**
  \brief Releases a manifest (nothing to do).
*/
// 0x833E0D50
#line 368
void ArenaSectionManifest::Release()
{
}

/**
  \brief Unfix callback of manifests: adds the manifest's size to the extra size of the unfixed
         arena, then calls the unfix callback of each section it lists.
  \param obj     The manifest.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x833E4E08
#line 379
SizeAndAlignment *ArenaSectionManifest::Unfix(void *obj, SizeAndAlignment *offset)
{
    ArenaSectionManifest &section = *static_cast<ArenaSectionManifest *>(obj);
    rwASSERT(offset);

    offset->extraSize += GetResourceDescriptor(section.numEntries).GetMemoryResourceDescriptor().GetSize();

    for (unsigned int i = 0; i < section.numEntries; ++i)
    {
        ArenaSection &listedSection = *section.dict[i];
#line 392
        rwASSERT(listedSection.typeReg);
        listedSection.typeReg->unfixCB(&listedSection, offset);
    }

    return offset;
}

/**
  \brief Refix callback of manifests: writes the manifest in its unfixed form (type id, dictionary
         offset and section offsets, relative to the manifest), then calls the refix callback of
         each section it lists.
  \param obj       The manifest.
  \param offset    Passed on to the sections' refix callbacks.
  \param iterator  The refix context.
*/
// 0x833E6DD8
#line 403
void ArenaSectionManifest::Refix(void *obj, void *offset, ArenaIterator *iterator)
{
    ArenaSectionManifest &section = *static_cast<ArenaSectionManifest *>(obj);
    rwASSERT(obj);
    rwASSERT(iterator);
    iterator->DebugCheckWritten();

    ArenaSectionManifest strSection = section;
#line 417
    rwASSERT(section.typeReg);
    strSection.typeReg = rw::RwPtrFromOffset<ArenaTypeReg>(section.typeReg->GetId());
    strSection.dict = rw::RwPtrSubtractBasePtr(section.dict, obj);
    iterator->WriteCallback(&strSection, sizeof(strSection), 0);
    iterator->AddOffset(sizeof(strSection));

    for (unsigned int i = 0; i < section.numEntries; ++i)
    {
        ArenaSection *sectionPtr = rw::RwPtrSubtractBasePtr(section.dict[i], obj);
        iterator->WriteCallback(&sectionPtr, sizeof(sectionPtr), 0);
        iterator->AddOffset(sizeof(sectionPtr));
    }

    for (unsigned int i = 0; i < section.numEntries; ++i)
    {
        ArenaSection *listedSection = section.dict[i];
        ArenaTypeReg *typeReg_ = listedSection->typeReg;
#line 444
        rwASSERT(typeReg_);
        typeReg_->refixCB(listedSection, offset, iterator);
    }
}

/**
  \brief Fixup callback of manifests: turns the dictionary and section offsets back into
         pointers, and for each section listed looks its type up, calls its fixup callback and
         sets its type pointer.
  \param obj       The manifest.
  \param iterator  The fixup context.
  \return          TRUE.
*/
// 0x833E7090
#line 456
unsigned int ArenaSectionManifest::Fixup(void *obj, ArenaIterator *iterator)
{
    ArenaSectionManifest &section = *static_cast<ArenaSectionManifest *>(obj);
    rwASSERT(obj);
    rwASSERT(iterator);

    section.dict = rw::RwPtrAddBasePtr(section.dict, obj);

    for (unsigned int i = 0; i < section.numEntries; ++i)
    {
        section.dict[i] = rw::RwPtrAddBasePtr(section.dict[i], obj);
        ArenaSection &listedSection = *section.dict[i];

        rwASSERT(IsSmallEnoughForuint32_t(RwPtrToOffset(listedSection.typeReg)));
        ArenaTypeReg *typeReg_ = rw_FindTypeReg(RwPtrToOffset(listedSection.typeReg));
#line 478
        rwASSERT(typeReg_);
        typeReg_->fixupCB(&listedSection, iterator);
        listedSection.typeReg = typeReg_;
    }

    return TRUE;
}

/**
  \brief Gets the types section (the first section the manifest lists).
  \return  The section.
*/
// 0x833E0D58
#line 492
ArenaSectionTypes &ArenaSectionManifest::Types()
{
    return *static_cast<ArenaSectionTypes *>(dict[0]);
}

/**
  \brief Gets the types section (the first section the manifest lists).
  \return  The section.
*/
// 0x833E0D68
#line 502
const ArenaSectionTypes &ArenaSectionManifest::Types() const
{
    return *static_cast<const ArenaSectionTypes *>(dict[0]);
}

/**
  \brief Gets the external arenas section (the second section the manifest lists).
  \return  The section.
*/
// 0x833E0D78
#line 512
ArenaSectionExternalArenas &ArenaSectionManifest::ExternalArenas()
{
    return *static_cast<ArenaSectionExternalArenas *>(dict[1]);
}

/**
  \brief Gets the external arenas section (the second section the manifest lists).
  \return  The section.
*/
// 0x833E0D88
#line 522
const ArenaSectionExternalArenas &ArenaSectionManifest::ExternalArenas() const
{
    return *static_cast<const ArenaSectionExternalArenas *>(dict[1]);
}

/**
  \brief Gets the subreferences section (the third section the manifest lists).
  \return  The section.
*/
// 0x833E0D98
#line 532
ArenaSectionSubreferences &ArenaSectionManifest::Subreferences()
{
    return *static_cast<ArenaSectionSubreferences *>(dict[2]);
}

/**
  \brief Gets the subreferences section (the third section the manifest lists).
  \return  The section.
*/
// 0x833E0DA8
#line 542
const ArenaSectionSubreferences &ArenaSectionManifest::Subreferences() const
{
    return *static_cast<const ArenaSectionSubreferences *>(dict[2]);
}

/**
  \brief Gets the atoms section (the fourth section the manifest lists).
  \return  The section.
*/
// 0x833E0DB8
#line 552
ArenaSectionAtoms &ArenaSectionManifest::Atoms()
{
    return *static_cast<ArenaSectionAtoms *>(dict[3]);
}

/**
  \brief Gets the atoms section (the fourth section the manifest lists).
  \return  The section.
*/
// 0x833E0DC8
#line 562
const ArenaSectionAtoms &ArenaSectionManifest::Atoms() const
{
    return *static_cast<const ArenaSectionAtoms *>(dict[3]);
}

/**
  \brief Gets the memory a types section takes: the section and its dictionary of types.
  \param numTypes  The number of types (the reserved types included).
  \return          The resource descriptor.
*/
// 0x833E4F28
#line 575
rw::ResourceDescriptor ArenaSectionTypes::GetResourceDescriptor(unsigned int numTypes)
{
    return rw::ResourceDescriptor(sizeof(ArenaSectionTypes) + numTypes * sizeof(ArenaTypeReg *), rwTARGET_POINTERALIGNMENT);
}

/**
  \brief Builds a types section in place, its dictionary (it follows the section) holding only
         the reserved types.
  \param resource  The memory of the section.
  \param numTypes  The number of types (the reserved types included).
  \return          The section.
*/
// 0x833E4F68
#line 590
ArenaSectionTypes *ArenaSectionTypes::Initialize(const rw::Resource &resource, unsigned int numTypes)
{
    ArenaSectionTypes *section = static_cast<ArenaSectionTypes *>(resource.GetMemoryResource());

#line 595
    rwASSERT(section);
    rwASSERTM(numTypes>0, ("Must be space for the null type"));
    memset(section, 0, GetResourceDescriptor(numTypes).GetMemoryResourceDescriptor().GetSize());

    ArenaTypeReg *typeReg_ = rw_FindTypeReg(RWOBJECTTYPE_SECTIONTYPES);
#line 601
    rwASSERT(typeReg_);

    section->typeReg = typeReg_;
    section->numEntries = numTypes;
    section->dict = rw::RwPtrReinterpretCast<ArenaTypeReg *>(section + 1);
    section->dict[kNullTypeIndex] = rw_FindTypeReg(RWOBJECTTYPE_NULL);
    section->dict[kArenaLocalAtomTableTypeIndex] = rw_FindTypeReg(RWOBJECTTYPE_ARENALOCALATOMTABLE);
    rw_BaseResourceSetupTypeRegPtrs(section->dict);
    return section;
}

/**
  \brief Releases a types section (nothing to do).
*/
// 0x833E0DD8
#line 633
void ArenaSectionTypes::Release()
{
}

/**
  \brief Unfix callback of types sections: adds the section's size to the extra size of the
         unfixed arena.
  \param obj     The section.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x833E50E0
#line 644
SizeAndAlignment *ArenaSectionTypes::Unfix(void *obj, SizeAndAlignment *offset)
{
    ArenaSectionTypes &section = *static_cast<ArenaSectionTypes *>(obj);
#line 649
    rwASSERT(obj);
    rwASSERT(offset);

    offset->extraSize += GetResourceDescriptor(section.numEntries).GetMemoryResourceDescriptor().GetSize();
    return offset;
}

/**
  \brief Refix callback of types sections: writes the section in its unfixed form (type id and
         dictionary offset), then the type id of each type of the dictionary.
  \param obj       The section.
  \param iterator  The refix context.
*/
// 0x833E71E8
#line 661
void ArenaSectionTypes::Refix(void *obj, void *, ArenaIterator *iterator)
{
    ArenaSectionTypes &section = *static_cast<ArenaSectionTypes *>(obj);
    rwASSERT(obj);
    rwASSERT(iterator);
    iterator->DebugCheckWritten();

    ArenaSectionTypes strSection = section;
#line 674
    rwASSERT(strSection.typeReg);
    strSection.typeReg = rw::RwPtrFromOffset<ArenaTypeReg>(section.typeReg->GetId());
    strSection.dict = rw::RwPtrSubtractBasePtr(section.dict, obj);
    iterator->WriteCallback(&strSection, sizeof(strSection), 0);
    iterator->AddOffset(sizeof(strSection));

    for (unsigned int i = 0; i < section.numEntries; ++i)
    {
        // entries of types that are not registered are written as the null type
        unsigned int id = 0;
        ArenaTypeReg *typeReg = section.dict[i];
        if (typeReg != NULL)
        {
            id = typeReg->GetId();
        }
        iterator->WriteCallback(&id, sizeof(id), 0);
        iterator->AddOffset(sizeof(id));
    }
}

/**
  \brief Fixup callback of types sections: turns the dictionary offset back into a pointer, puts
         back the type ids of the null type and the base resource types, checks that the type
         of every object of the arena is registered and has a fixup callback, then replaces each
         type id of the dictionary with the type's registration.
  \param obj       The section.
  \param iterator  The fixup context.
  \return          TRUE.
*/
// 0x833E7420
#line 710
unsigned int ArenaSectionTypes::Fixup(void *obj, ArenaIterator *iterator)
{
    ArenaSectionTypes &section = *static_cast<ArenaSectionTypes *>(obj);
    rwASSERT(obj);

    section.dict = rw::RwPtrAddBasePtr(section.dict, obj);

    // The null type and the base resource types are the same in every arena: their entries are set
    // again rather than taken from the file.
    section.dict[kNullTypeIndex] = rw::RwPtrFromOffset<ArenaTypeReg>(RWOBJECTTYPE_NULL);
    rw_BaseResourceSetupUnfixedTypeIndices(section.dict);

    Arena *arena = iterator->GetArena();
    ArenaDictEntry *const dictEnd = arena->dictStart + arena->numEntries;
    for (ArenaDictEntry *entry = arena->dictStart; entry != dictEnd; ++entry)
    {
        ArenaTypeReg *type = section.dict[entry->typeIndex];
        rwASSERT(IsSmallEnoughForuint32_t(RwPtrToOffset(type)));
        ArenaTypeReg *typeReg = rw_FindTypeReg(RwPtrToOffset(type));
        if (typeReg == NULL)
        {
            rw_AssertObjectTypeIdNotFound(RwPtrToOffset(type), " in arena dictionary");
        }
        if (typeReg->fixupCB == rw_DefaultFixupCB)
        {
            rw_AssertObjectTypeIdNotFound(RwPtrToOffset(type), " - no fixup function has been registered");
        }
    }

    for (unsigned int i = 0; i < section.numEntries; ++i)
    {
        rwASSERT(IsSmallEnoughForuint32_t(RwPtrToOffset(section.dict[i])));
        const unsigned int typeId = RwPtrToOffset(section.dict[i]);
        ArenaTypeReg *typeReg = rw_FindTypeReg(typeId);
        if (typeReg == NULL)
        {
#line 764
            rwMESSAGE(("Type %u not registered.", typeId));
        }
        section.dict[i] = typeReg;
    }

    return TRUE;
}

/**
  \brief Gets the memory an external arenas section takes: the section, its records (the arenas)
         and its dictionary (the dictionaries of the arenas).
  \param numArenas  The number of external arenas (the reserved entries included).
  \return           The resource descriptor.
*/
// 0x833E51B0
#line 780
rw::ResourceDescriptor ArenaSectionExternalArenas::GetResourceDescriptor(unsigned int numArenas)
{
    return rw::ResourceDescriptor(sizeof(ArenaSectionExternalArenas) + numArenas * (sizeof(ArenaSectionExternalArenasRecord) + sizeof(ArenaDictEntry *)),
                                  rwTARGET_POINTERALIGNMENT);
}

/**
  \brief Builds an external arenas section in place: the records follow the section and the
         dictionary follows the records; of the reserved entries only the null arena is set, the
         arena itself and its subreferences are set when the arena is built or fixed up.
  \param resource   The memory of the section.
  \param numArenas  The number of external arenas (the reserved entries included).
  \return           The section.
*/
// 0x833E51F0
#line 796
ArenaSectionExternalArenas *ArenaSectionExternalArenas::Initialize(const rw::Resource &resource, unsigned int numArenas)
{
    ArenaSectionExternalArenas *section = static_cast<ArenaSectionExternalArenas *>(resource.GetMemoryResource());
#line 802
    rwASSERT(section);
    memset(section, 0, GetResourceDescriptor(numArenas).GetMemoryResourceDescriptor().GetSize());

    ArenaTypeReg *typeReg_ = rw_FindTypeReg(RWOBJECTTYPE_SECTIONEXTERNALARENAS);
    rwASSERT(typeReg_);

    section->typeReg = typeReg_;
    section->numEntries = numArenas;
    section->dict = reinterpret_cast<ArenaDictEntry **>(&section->Record(numArenas));

    rw_NullArenaHolderType *nullArena = ArenaManager().Data().NullArenaHolder();
    section->dict[kCurrentArenaEntry] = NULL;
    section->Record(kCurrentArenaEntry) = NULL;
    section->dict[kNullArenaEntry] = nullArena->arena.dictStart;
    section->Record(kNullArenaEntry) = &nullArena->arena;
    section->dict[kSubreferencesEntry] = NULL;
    section->Record(kSubreferencesEntry) = NULL;
    return section;
}

/**
  \brief Releases an external arenas section (nothing to do).
*/
// 0x833E0DE0
#line 850
void ArenaSectionExternalArenas::Release()
{
}

/**
  \brief Unfix callback of external arenas sections: adds the section's size to the extra size
         of the unfixed arena.
  \param obj     The section.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x833E5338
#line 861
SizeAndAlignment *ArenaSectionExternalArenas::Unfix(void *obj, SizeAndAlignment *offset)
{
    ArenaSectionExternalArenas &section = *static_cast<ArenaSectionExternalArenas *>(obj);
    rwASSERT(obj);
    rwASSERT(offset);

    offset->extraSize += GetResourceDescriptor(section.numEntries).GetMemoryResourceDescriptor().GetSize();
    return offset;
}

/**
  \brief Refix callback of external arenas sections: writes the section in its unfixed form (type
         id and dictionary offset), the id of each arena, and zeros for the dictionary (the
         fixup callback finds the arenas again by id).
  \param obj       The section.
  \param iterator  The refix context.
*/
// 0x833E75C8
#line 878
void ArenaSectionExternalArenas::Refix(void *obj, void *, ArenaIterator *iterator)
{
    ArenaSectionExternalArenas &section = *static_cast<ArenaSectionExternalArenas *>(obj);
    rwASSERT(obj);
    rwASSERT(iterator);
    iterator->DebugCheckWritten();

    ArenaSectionExternalArenas strSection = section;
#line 891
    rwASSERT(section.typeReg);
    strSection.typeReg = rw::RwPtrFromOffset<ArenaTypeReg>(section.typeReg->GetId());
    strSection.dict = rw::RwPtrSubtractBasePtr(section.dict, obj);
    iterator->WriteCallback(&strSection, sizeof(strSection), 0);
    iterator->AddOffset(sizeof(strSection));

    for (unsigned int i = 0; i < section.numEntries; ++i)
    {
        unsigned int id = section.Record(i)->id;
        iterator->WriteCallback(&id, sizeof(id), 0);
        iterator->AddOffset(sizeof(id));
    }

    const unsigned int dictSize = section.numEntries * sizeof(ArenaDictEntry *);
    iterator->WriteCallback(NULL, 0, dictSize);
    iterator->AddOffset(dictSize);
}

/**
  \brief Fixup callback of external arenas sections: turns the dictionary offset back into a
         pointer, sets the reserved entries (the arena being fixed up, the null arena, the
         arena's subreferences) and finds each external arena by its id in the arena's group.
  \param obj       The section.
  \param iterator  The fixup context.
  \return          TRUE.
*/
// 0x833E7858
#line 927
unsigned int ArenaSectionExternalArenas::Fixup(void *obj, ArenaIterator *iterator)
{
    ArenaSectionExternalArenas &section = *static_cast<ArenaSectionExternalArenas *>(obj);
    rwASSERT(obj);
    rwASSERT(iterator);

    section.dict = rw::RwPtrAddBasePtr(section.dict, obj);

    section.dict[kCurrentArenaEntry] = iterator->GetArena()->dictStart;
    section.Record(kCurrentArenaEntry) = iterator->GetArena();

    rw_NullArenaHolderType *nullArena = ArenaManager().Data().NullArenaHolder();
    section.dict[kNullArenaEntry] = nullArena->arena.dictStart;
    section.Record(kNullArenaEntry) = &nullArena->arena;

    // The manifest fixes its sections up in order: the subreferences section, after this one, is
    // still an offset from the manifest, and its dictionary an offset from the section.
    ArenaSectionManifest *sections = iterator->GetArena()->sections;
    ArenaSectionSubreferences *subrefs = rw::MemAddBasePtr(&sections->Subreferences(), sections);
    section.dict[kSubreferencesEntry] = rw::RwPtrAddBasePtr(subrefs->dict, subrefs);
    section.Record(kSubreferencesEntry) = iterator->GetArena();

    // the records of the other entries hold the arena ids
    for (unsigned int i = kNumReservedExternalArenas; i < section.numEntries; ++i)
    {
        rwASSERT(IsSmallEnoughForuint32_t(RwPtrToOffset(section.Record(i))));
        Arena *arena = iterator->GetArena()->GetArenaGroup()->FindArena(RwPtrToOffset(section.Record(i)));
#line 968
        rwASSERTM(arena, ("External arena id 0x%x not found", section.Record(i)));
        if (arena != NULL)
        {
            section.dict[i] = arena->dictStart;
        }
        else
        {
            section.dict[i] = NULL;
        }
        section.Record(i) = arena;
    }

    return TRUE;
}

/**
  \brief Sets the reserved entries that refer to the arena itself: the arena and the
         dictionary of its subreferences.
  \param current        The arena.
  \param subreferences  Its subreferences section.
*/
// 0x833E0DE8
#line 989
void ArenaSectionExternalArenas::SynchronizeInternalArenas(Arena &current, ArenaSectionSubreferences &subreferences)
{
    dict[kCurrentArenaEntry] = current.dictStart;
    Record(kCurrentArenaEntry) = &current;
    dict[kSubreferencesEntry] = subreferences.dict;
    Record(kSubreferencesEntry) = &current;
}

/**
  \brief Gets the memory a subreferences section takes (its records and dictionary are kept
         elsewhere).
  \return  The resource descriptor.
*/
// 0x833E5408
#line 1009
rw::ResourceDescriptor ArenaSectionSubreferences::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(sizeof(ArenaSectionSubreferences), rwTARGET_POINTERALIGNMENT);
}

/**
  \brief Deprecated: use GetResourceDescriptor().
  \return  The resource descriptor.
*/
// 0x833E5440
#line 1025
rw::ResourceDescriptor ArenaSectionSubreferences::GetResourceDescriptor(unsigned int)
{
#line 1028
    rwDEPRECATEDM("Use ArenaSectionSubreferences::GetResourceDescriptor()");
    return GetResourceDescriptor();
}

/**
  \brief Builds an empty subreferences section in place.
  \param resource  The memory of the section.
  \return          The section.
*/
// 0x833E2CA8
#line 1040
ArenaSectionSubreferences *ArenaSectionSubreferences::Initialize(const rw::Resource &resource)
{
    ArenaSectionSubreferences *section = static_cast<ArenaSectionSubreferences *>(resource.GetMemoryResource());
#line 1046
    rwASSERT(section);

    ArenaTypeReg *typeReg_ = rw_FindTypeReg(RWOBJECTTYPE_SECTIONSUBREFERENCES);
    rwASSERT(typeReg_);

    section->typeReg = typeReg_;
    section->numEntries = 0;
    section->numUsed = 0;
    section->dict = NULL;
    section->records = NULL;
    section->m_dictAfterRefix = NULL;
    section->m_recordsAfterRefix = NULL;
    return section;
}

/**
  \brief Deprecated: use Initialize(resource).
  \param resource  The memory of the section.
  \return          The section.
*/
// 0x833E2D80
#line 1086
ArenaSectionSubreferences *ArenaSectionSubreferences::Initialize(const rw::Resource &resource, unsigned int)
{
#line 1089
    rwDEPRECATEDM("Use ArenaSectionSubreferences::Initialize()");
    return Initialize(resource);
}

/**
  \brief Releases a subreferences section (nothing to do).
*/
// 0x833E0E10
#line 1097
void ArenaSectionSubreferences::Release()
{
}

/**
  \brief Unfix callback of subreferences sections: adds the section's size to the extra size of
         the unfixed arena (UnfixData reserves the room of the records and the dictionary).
  \param obj     The section.
  \param offset  The unfix context.
  \return        The unfix context.
*/
// 0x833E0E18
#line 1108
SizeAndAlignment *ArenaSectionSubreferences::Unfix(void *obj, SizeAndAlignment *offset)
{
#line 1111
    rwASSERT(obj);
    rwASSERT(offset);

    offset->extraSize += sizeof(ArenaSectionSubreferences);
    return offset;
}

/**
  \brief Refix callback of subreferences sections: writes the section in its unfixed form: type
         id, numUsed entries, and the offsets UnfixData gave the records and the dictionary.
  \param obj       The section.
  \param offset    The refix offset.
  \param iterator  The refix context.
*/
// 0x833E2DC8
#line 1126
void ArenaSectionSubreferences::Refix(void *obj, void *offset, ArenaIterator *iterator)
{
    ArenaSectionSubreferences &section = *static_cast<ArenaSectionSubreferences *>(obj);
    rwASSERT(obj);
    rwASSERT(offset);
    rwASSERT(iterator);
    iterator->DebugCheckWritten();

    ArenaSectionSubreferences strSection = section;
#line 1140
    rwASSERT(section.typeReg);
    strSection.typeReg = rw::RwPtrFromOffset<ArenaTypeReg>(section.typeReg->GetId());
    strSection.numEntries = strSection.numUsed;
    strSection.m_dictAfterRefix = NULL;
    strSection.m_recordsAfterRefix = NULL;
    strSection.dict = section.m_dictAfterRefix;
    strSection.records = section.m_recordsAfterRefix;
    iterator->WriteCallback(&strSection, sizeof(strSection), 0);
    iterator->AddOffset(sizeof(strSection));
}

/**
  \brief Fixup callback of subreferences sections: turns the dictionary and record offsets (from
         the arena) back into pointers, points each dictionary entry at its subreference (the
         object a record names, plus the record's offset), and makes the dictionary the arena's
         subreferences entry of its external arenas.
  \param obj       The section.
  \param iterator  The fixup context.
  \return          TRUE.
*/
// 0x833E7AC8
#line 1163
unsigned int ArenaSectionSubreferences::Fixup(void *obj, ArenaIterator *iterator)
{
    ArenaSectionSubreferences &section = *static_cast<ArenaSectionSubreferences *>(obj);

#line 1168
    rwASSERT(obj);
    rwASSERT(iterator);

    section.dict = rw::RwPtrAddBasePtr(section.dict, iterator->GetArena());
    section.records = rw::RwPtrAddBasePtr(section.records, iterator->GetArena());

    for (unsigned int i = 0; i < section.numUsed; ++i)
    {
        ArenaSectionSubreferencesRecord &record = section.Record(i);
        section.dict[i].ptr = rw::MemAddOffset(iterator->GetArena()->IdToObject(record.objectId), record.offset);
    }

    iterator->GetArena()->sections->ExternalArenas().dict[kSubreferencesEntry] = section.dict;
    return TRUE;
}

/**
  \brief Reserves the room of the records and the dictionary of the subreferences at the end of
         the unfixed arena (each aligned to 4 bytes), and keeps their offsets for Refix.
  \param iterator  The unfix iterator.
*/
// 0x833E2FB8
#line 1201
void ArenaSectionSubreferences::UnfixData(ArenaIterator *iterator)
{
#line 1204
    rwASSERT(iterator);

    iterator->Align(rwTARGET_POINTERALIGNMENT);
    m_recordsAfterRefix = static_cast<ArenaSectionSubreferencesRecord *>(iterator->offset);
    iterator->AddOffset(numUsed * sizeof(ArenaSectionSubreferencesRecord));

    iterator->Align(rwTARGET_POINTERALIGNMENT);
    m_dictAfterRefix = static_cast<ArenaDictEntry *>(iterator->offset);
    iterator->AddOffset(numUsed * sizeof(ArenaDictEntry));
}

/**
  \brief Writes the records of the subreferences, each aligned to 4 bytes, then zeros for the
         dictionary (the fixup callback rebuilds it from the records).
  \param iterator  The refix iterator.
*/
// 0x833E30C0
#line 1234
void ArenaSectionSubreferences::RefixData(ArenaIterator *iterator)
{
#line 1237
    rwASSERT(iterator);
    iterator->DebugCheckWritten();

    for (unsigned int i = 0; i < numUsed; ++i)
    {
        ArenaSectionSubreferencesRecord &record = Record(i);
        rwASSERT(IsSmallEnoughForuint32_t(MemCalculateOffset(MemAlign(iterator->offset, rwTARGET_POINTERALIGNMENT), iterator->offset)));
        const unsigned int prePad = MemCalculateOffset(MemAlign(iterator->offset, rwTARGET_POINTERALIGNMENT), iterator->offset);
        iterator->WriteCallback(&record, sizeof(record), prePad);
        iterator->AddOffset(prePad + sizeof(record));
    }

    rwASSERT(IsSmallEnoughForuint32_t(MemCalculateOffset(MemAlign(iterator->offset, rwTARGET_POINTERALIGNMENT), iterator->offset)));
    const unsigned int dictPad = MemCalculateOffset(MemAlign(iterator->offset, rwTARGET_POINTERALIGNMENT), iterator->offset) + numUsed * sizeof(ArenaDictEntry);
    iterator->WriteCallback(NULL, 0, dictPad);
    iterator->AddOffset(dictPad);
}

/**
  \brief Builds an atoms section in place, without an atom table.
  \param resource  The memory of the section.
  \return          The section.
*/
// 0x833E3260
#line 1288
ArenaSectionAtoms *ArenaSectionAtoms::Initialize(const rw::Resource &resource)
{
    ArenaSectionAtoms *atomsSection = static_cast<ArenaSectionAtoms *>(resource.GetMemoryResource());
#line 1293
    rwASSERT(atomsSection);

    ArenaTypeReg *foundTypeReg = rw_FindTypeReg(RWOBJECTTYPE_SECTIONATOMS);
    rwASSERT(foundTypeReg);

    atomsSection->typeReg = foundTypeReg;
    atomsSection->numEntries = 0;
    atomsSection->atomTable = NULL;
    return atomsSection;
}

/**
  \brief Gets the memory an atoms section takes.
  \return  The resource descriptor.
*/
// 0x833E5498
#line 1318
rw::ResourceDescriptor ArenaSectionAtoms::GetResourceDescriptor()
{
    return rw::ResourceDescriptor(sizeof(ArenaSectionAtoms), rwTARGET_POINTERALIGNMENT);
}

/**
  \brief Unfix callback of atoms sections: clears the atom table pointer and adds the section's
         size, aligned, to the extra size of the unfixed arena.
  \param obj           The section.
  \param unfixContext  The unfix context.
  \return              The unfix context.
*/
// 0x833E54D0
#line 1327
SizeAndAlignment *ArenaSectionAtoms::Unfix(void *obj, SizeAndAlignment *unfixContext)
{
    ArenaSectionAtoms *atomsSection = static_cast<ArenaSectionAtoms *>(obj);
#line 1331
    rwASSERT(obj);
    rwASSERT(unfixContext);

    atomsSection->atomTable = NULL;
    unfixContext->extraSize = rw::SizeAlign(unfixContext->extraSize, GetResourceDescriptor().GetMemoryResourceDescriptor().GetAlignment());
    unfixContext->extraSize += GetResourceDescriptor().GetMemoryResourceDescriptor().GetSize();
    return unfixContext;
}

/**
  \brief Refix callback of atoms sections: writes the section with its type id, then turns the
         atom table's id back into a pointer.
  \param obj           The section.
  \param refixContext  The refix context.
*/
// 0x833E55D0
#line 1346
void ArenaSectionAtoms::Refix(void *obj, void *, ArenaIterator *refixContext)
{
    ArenaSectionAtoms *atomsSection = static_cast<ArenaSectionAtoms *>(obj);
#line 1350
    rwASSERT(obj && refixContext);

    ArenaSectionAtoms sectionCopy = *atomsSection;
#line 1358
    rwASSERT(sectionCopy.typeReg);
    sectionCopy.typeReg = rw::RwPtrFromOffset<ArenaTypeReg>(atomsSection->typeReg->GetId());
    refixContext->WriteCallback(&sectionCopy, sizeof(sectionCopy), 0);
    refixContext->AddOffset(sizeof(sectionCopy));

    if (atomsSection->atomTable != NULL)
    {
        refixContext->GetArena()->ReplaceIdWithObject(atomsSection->atomTable);
    }
}

/**
  \brief Fixup callback of atoms sections: turns the atom table's id into a pointer, fixes the
         table up and makes it the arena local atom table of the fixup context.
  \param obj           The section.
  \param fixupContext  The fixup context.
  \return              TRUE.
*/
// 0x833E5750
#line 1391
unsigned int ArenaSectionAtoms::Fixup(void *obj, ArenaIterator *fixupContext)
{
    ArenaSectionAtoms *atomsSection = static_cast<ArenaSectionAtoms *>(obj);
#line 1395
    rwASSERT(obj);

    if (atomsSection->atomTable != NULL)
    {
        fixupContext->GetArena()->ReplaceIdWithObject(atomsSection->atomTable);
        atomsSection->atomTable->Fixup(fixupContext);
        fixupContext->SetArenaLocalAtomTable(*atomsSection->atomTable);
    }

    return TRUE;
}

/**
  \brief Sets the atom table of an unfixed arena: keeps the table's id instead of its address.
  \param newAtomTable  The atom table, or NULL.
  \param arena         The arena being unfixed.
*/
// 0x833EA5E8
#line 1421
void ArenaSectionAtoms::SetAtomTableAndUnfixIt(rw::core::atom::StaticAtomTable *newAtomTable, Arena &arena)
{
    atomTable = newAtomTable;
    if (atomTable != NULL)
    {
        arena.ReplaceObjectWithId(atomTable);
    }
}

/**
  \brief Registers the fixup callbacks of the section types.
*/
// 0x833E7C28
#line 1442
void ArenaSectionRegisterArenaReadCallbacks()
{
    ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONMANIFEST)->fixupCB = ArenaSectionManifest::Fixup;
    ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONTYPES)->fixupCB = ArenaSectionTypes::Fixup;
    ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONEXTERNALARENAS)->fixupCB = ArenaSectionExternalArenas::Fixup;
    ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONSUBREFERENCES)->fixupCB = ArenaSectionSubreferences::Fixup;
    ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONATOMS)->fixupCB = ArenaSectionAtoms::Fixup;
}

/**
  \brief Registers the unfix and refix callbacks of the section types.
*/
// 0x833E7CD0
#line 1462
void ArenaSectionRegisterArenaWriteCallbacks()
{
    ArenaTypeReg *typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONMANIFEST);
    typeReg->unfixCB = ArenaSectionManifest::Unfix;
    typeReg->refixCB = ArenaSectionManifest::Refix;

    typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONTYPES);
    typeReg->unfixCB = ArenaSectionTypes::Unfix;
    typeReg->refixCB = ArenaSectionTypes::Refix;

    typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONEXTERNALARENAS);
    typeReg->unfixCB = ArenaSectionExternalArenas::Unfix;
    typeReg->refixCB = ArenaSectionExternalArenas::Refix;

    typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONSUBREFERENCES);
    typeReg->unfixCB = ArenaSectionSubreferences::Unfix;
    typeReg->refixCB = ArenaSectionSubreferences::Refix;

    typeReg = ArenaTypeRegGetType(RWOBJECTTYPE_SECTIONATOMS);
    typeReg->unfixCB = ArenaSectionAtoms::Unfix;
    typeReg->refixCB = ArenaSectionAtoms::Refix;
}

/**
  \brief Gets the memory the sections of an arena take: the manifest and the four sections, with
         room for the reserved types and external arenas.
  \param numTypes           The number of types of the arena's objects.
  \param typeIds            Their type ids (not used).
  \param numExternalArenas  The number of external arenas.
  \param externalArenas     The external arenas (not used).
  \return                   The resource descriptor.
*/
// 0x833E5828
#line 1508
rw::ResourceDescriptor ArenaSectionsGetResourceDescriptor(unsigned int numTypes, const unsigned int *, unsigned int numExternalArenas, Arena *const *)
{
    // the sections are packed: each size is a multiple of the alignment
    return rw::ResourceDescriptor(ArenaSectionManifest::GetResourceDescriptor(kNumSections).GetMemoryResourceDescriptor().GetSize() +
                                  ArenaSectionTypes::GetResourceDescriptor(numTypes + kNumReservedTypes).GetMemoryResourceDescriptor().GetSize() +
                                  ArenaSectionExternalArenas::GetResourceDescriptor(numExternalArenas + kNumReservedExternalArenas).GetMemoryResourceDescriptor().GetSize() +
                                  ArenaSectionSubreferences::GetResourceDescriptor().GetMemoryResourceDescriptor().GetSize() +
                                  ArenaSectionAtoms::GetResourceDescriptor().GetMemoryResourceDescriptor().GetSize(),
                                  rwTARGET_POINTERALIGNMENT);
}

/**
  \brief Deprecated: use ArenaSectionsGetResourceDescriptor(numTypes, typeIds, numExternalArenas,
         externalArenas).
  \return  The resource descriptor.
*/
// 0x833E58D8
#line 1536
rw::ResourceDescriptor ArenaSectionsGetResourceDescriptor(unsigned int numTypes, const unsigned int *typeIds, unsigned int numExternalArenas, Arena *const *externalArenas, unsigned int)
{
#line 1542
    rwDEPRECATEDM("Use ArenaSectionsGetResourceDescriptor(uint32_t numTypes, const uint32_t* typeIds, uint32_t numExternalArenas, Arena* const * externalArenas)");
    return ArenaSectionsGetResourceDescriptor(numTypes, typeIds, numExternalArenas, externalArenas);
}

/**
  \brief Builds the sections of an arena in place, one after the other: the manifest, the types
         section (the reserved types, then the registrations of the given types), the external
         arenas section (the reserved entries, then the given arenas), and the subreferences and
         atoms sections.
  \param resource           The memory of the sections.
  \param numTypes           The number of types of the arena's objects.
  \param typeIds            Their type ids, all registered.
  \param numExternalArenas  The number of external arenas.
  \param externalArenas     The external arenas.
  \return                   The manifest.
*/
// 0x833E5938
#line 1560
ArenaSection *ArenaSectionsInitialize(const rw::Resource &resource, unsigned int numTypes, const unsigned int *typeIds, unsigned int numExternalArenas, Arena *const *externalArenas)
{
    ArenaSectionManifest *manifest = ArenaSectionManifest::Initialize(resource, kNumSections);

    rw::Resource typesResource(rw::MemAddOffset(manifest, ArenaSectionManifest::GetResourceDescriptor(kNumSections).GetMemoryResourceDescriptor().GetSize()));
    const unsigned int numTypeEntries = numTypes + kNumReservedTypes;
    ArenaSectionTypes *types = ArenaSectionTypes::Initialize(typesResource, numTypeEntries);
    manifest->dict[0] = types;
    for (unsigned int i = 0; i < numTypes; ++i)
    {
        ArenaTypeReg *typeReg = rw_FindTypeReg(typeIds[i]);
        if (typeReg == NULL)
        {
            rw_AssertObjectTypeIdNotFound(typeIds[i], " in type registry. All types present in Arena types section must have been previously registered. Check that one of InitializeArenaCallbacks, RegisterReadCallbacks or RegisterWriteCallbacks has been called.");
        }
        types->dict[kNumReservedTypes + i] = typeReg;
    }

    rw::Resource extArenasResource(rw::MemAddOffset(types, ArenaSectionTypes::GetResourceDescriptor(numTypeEntries).GetMemoryResourceDescriptor().GetSize()));
    const unsigned int numExtArenaEntries = numExternalArenas + kNumReservedExternalArenas;
    ArenaSectionExternalArenas *extArenas = ArenaSectionExternalArenas::Initialize(extArenasResource, numExtArenaEntries);
    manifest->dict[1] = extArenas;
    for (unsigned int i = 0; i < numExternalArenas; ++i)
    {
        extArenas->dict[kNumReservedExternalArenas + i] = externalArenas[i]->dictStart;
        extArenas->Record(kNumReservedExternalArenas + i) = externalArenas[i];
    }

    rw::Resource subrefResource(rw::MemAddOffset(extArenas, ArenaSectionExternalArenas::GetResourceDescriptor(numExtArenaEntries).GetMemoryResourceDescriptor().GetSize()));
    ArenaSectionSubreferences *subrefs = ArenaSectionSubreferences::Initialize(subrefResource);
    manifest->dict[2] = subrefs;

    rw::Resource atomsResource(rw::MemAddOffset(subrefs, ArenaSectionSubreferences::GetResourceDescriptor().GetMemoryResourceDescriptor().GetSize()));
    manifest->dict[3] = ArenaSectionAtoms::Initialize(atomsResource);
    return manifest;
}

/**
  \brief Deprecated: use ArenaSectionsInitialize(resource, numTypes, typeIds, numExternalArenas,
         externalArenas).
  \return  The manifest.
*/
// 0x833E5B68
#line 1635
ArenaSection *ArenaSectionsInitialize(const rw::Resource &resource, unsigned int numTypes, const unsigned int *typeIds, unsigned int numExternalArenas, Arena *const *externalArenas, unsigned int)
{
#line 1641
    rwDEPRECATEDM("Use ArenaSectionsInitialize(uint32_t numTypes, const uint32_t* typeIds, uint32_t numExternalArenas, Arena* const * externalArenas)");
    return ArenaSectionsInitialize(resource, numTypes, typeIds, numExternalArenas, externalArenas);
}

/**
  \brief Temporary: only reports that it was called.
*/
// 0x833E0EE0
#line 1652
void ArenaSectionsRelease(ArenaSection *)
{
#line 1656
    rwMESSAGE(("Temporary function ArenaSectionsRelease called"));
}

/**
  \brief Deprecated: gets the size of sections for every registered type and every arena.
  \return  The size in bytes.
*/
// 0x833E5BC0
#line 1673
unsigned int ArenaSectionsDefaultGetSize(unsigned int)
{
#line 1677
    rwDEPRECATED();
    return ArenaSectionsGetResourceDescriptor(rw_GetNumTypes(), NULL, rw_GetNumArenas(), NULL).GetMemoryResourceDescriptor().GetSize();
}

/**
  \brief Deprecated: gets the alignment of sections.
  \return  The alignment.
*/
// 0x833E0F28
#line 1690
unsigned int ArenaSectionsDefaultGetAlign(unsigned int)
{
#line 1694
    rwDEPRECATED();
    return rwTARGET_POINTERALIGNMENT;
}

/**
  \brief Deprecated: builds sections in place for every registered type and every arena.
  \param ptr  The memory of the sections.
  \return     The manifest.
*/
// 0x833E7DB0
#line 1706
ArenaSection *ArenaSectionsDefaultInitialize(void *ptr, unsigned int)
{
    const unsigned int numTypes = rw_GetNumTypes();
#line 1710
    unsigned int *typeIds = static_cast<unsigned int *>(RwMallocAligned(numTypes * sizeof(unsigned int), sizeof(unsigned int)));
    const unsigned int numArenas = rw_GetNumArenas();
    Arena **arenas = static_cast<Arena **>(RwMallocAligned(numArenas * sizeof(Arena *), sizeof(Arena *)));

#line 1716
    rwDEPRECATED();

    rwASSERT(typeIds);
    rwASSERT(arenas);
    rw_CopyTypeIds(typeIds);
    rw_CopyArenaPtrs(arenas);
    ArenaSection *sections = ArenaSectionsInitialize(rw::Resource(ptr), numTypes, typeIds, numArenas, arenas);

    RwFreeAligned(typeIds);
    RwFreeAligned(arenas);
    return sections;
}

/**
  \brief Deprecated: does nothing.
*/
// 0x833E0F60
#line 1743
void ArenaSectionsDefaultRelease(ArenaSection *)
{
#line 1747
    rwDEPRECATED();
}

} // namespace arena
} // namespace core
} // namespace rw
