// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionConvert: converts an old-format Lion effect text into the current LION_EFFECT text.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (the
/// library-local classes, names of members, parameters, locals and constants are reconstructions).

#include "lionconvert.h"
#include "liontokeniser.h"
#include "ext-include/common/colour.h"
#include "ext-include/common/keytable.h"
#include "ext-include/coreallocator/itaggedallocator.h"
#include "ext-include/maths/inlinemathsutils.h"
#include "xcore/impl/util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Waveform slots of a behaviour (keys of gLionConvertBehWaveTable / gLionConvertBehWaveFlagTable).
enum
{
    kBEHWAVE_ALPHA = 0,
    kBEHWAVE_RGB = 1,
    kBEHWAVE_X = 2,
    kBEHWAVE_Y = 3,
    kBEHWAVE_Z = 4,
    kBEHWAVE_COUNT = 5
};

/// How a behaviour's RGBA variance is applied (BehLink).
enum
{
    kVARIANCE_NONE = 0,
    kVARIANCE_INDEPENDENT = 1,      ///< RGBA_VARIANCE given: RGBA1 = RGBA + variance per channel.
    kVARIANCE_LINEAR = 2            ///< RGBA_INTERPOLANT given: RGBA1 is the interpolant.
};

// The map puts the singleton in LionConvert.obj.
cLionConvert cLionConvert::mSingleton;

/// Descriptor members the old format kept in the descriptor that now belong to its behaviour.
char *gLionConvertDesToBeh[8] =
{
    "CELL_SIZE",
    "RGBA",
    "RGBA_INTERPOLANT",
    "RGBA_VARIANCE",
    "SCALE",
    "WAVEFORM_ALPHA",
    "WAVEFORM_RGB",
    NULL
};

/// Behaviour members the old format kept in the behaviour that now belong to its descriptor.
char *gLionConvertBehToDes[4] =
{
    "DO_CLONE",
    "DO_INHERIT_VEL",
    "SHAPE",
    NULL
};

/// Behaviour members naming a waveform, one per kBEHWAVE_* slot.
sKeyString gLionConvertBehWaveStrings[kBEHWAVE_COUNT] =
{
    { kBEHWAVE_ALPHA, "WAVEFORM_ALPHA", 0 },
    { kBEHWAVE_RGB, "WAVEFORM_RGB", 0 },
    { kBEHWAVE_X, "WAVEFORM_X", 0 },
    { kBEHWAVE_Y, "WAVEFORM_Y", 0 },
    { kBEHWAVE_Z, "WAVEFORM_Z", 0 }
};

/// The flag line written into a behaviour for each waveform slot it uses.
sKeyString gLionConvertBehWaveFlagStrings[kBEHWAVE_COUNT] =
{
    { kBEHWAVE_ALPHA, "DO_WAVEALPHA=1\n", 0 },
    { kBEHWAVE_RGB, "DO_RGB=1\n", 0 },
    { kBEHWAVE_X, "DO_X=1\n", 0 },
    { kBEHWAVE_Y, "DO_Y=1\n", 0 },
    { kBEHWAVE_Z, "DO_Z=1\n", 0 }
};

/// Chunk header names of the old format (cLionConvert::eCHUNK_*).
sKeyString gLionConvertChunkStrings[cLionConvert::eCHUNK_LIMIT] =
{
    { cLionConvert::eCHUNK_NONE, "null", 0 },
    { cLionConvert::eCHUNK_BEHAVIOUR, "BEHAVIOUR", 0 },
    { cLionConvert::eCHUNK_DESCRIPTOR, "DESCRIPTOR", 0 },
    { cLionConvert::eCHUNK_MATERIAL, "MATERIAL", 0 },
    { cLionConvert::eCHUNK_WAVEFORM, "WAVEFORM", 0 },
    { cLionConvert::eCHUNK_EFFECT, "EFFECT", 0 }
};

// Their tables (dynamic initializers 0x841F73E0, 0x841F7420, 0x841F7460).
cKeyStringTable gLionConvertChunkTable(gLionConvertChunkStrings, cLionConvert::eCHUNK_LIMIT);
cKeyStringTable gLionConvertBehWaveTable(gLionConvertBehWaveStrings, kBEHWAVE_COUNT);
cKeyStringTable gLionConvertBehWaveFlagTable(gLionConvertBehWaveFlagStrings, kBEHWAVE_COUNT);

/// One line of the text being converted (8 bytes): a copy ending in '\n', its length with the end of line.
class cLionLine
{
public:
    void Init();
    void DeInit();
    void Build(const char *apText, unsigned int aStart, unsigned int aEnd);

    unsigned int mLength;
    char *mpText;
};

/// One line of a chunk (8 bytes), in a singly linked list.
class cLionString
{
public:
    void Init(const char *apText);
    void DeInit();
    unsigned int GetSize();

    char *mpText;
    cLionString *mpNext;
};

/// Allocates and frees cLionStrings from the converter's allocator.
class cLionStringFactory
{
public:
    static cLionString *Create(const char *apText);
    static void Destroy(cLionString *apString);
};

/// A named list of lines (12 bytes): a chunk of the text, or the output being built.
class cLionStringCollection
{
public:
    void Init(const char *apName);
    void DeInit();
    cLionString *Add(const char *apText);
    void Add(const cLionStringCollection *apCollection);
    void Remove(cLionString *apString);
    cLionString *FindByKey(const char *apKey);
    cLionString *FindByKeyFirst(const char *apKey);
    cLionString *FindByKeyNext(cLionString *apString);
    unsigned int GetSize();
    char *Serialise();

    cLionString *mpName;
    cLionString *mpStrings;
    cLionStringCollection *mpNext;
};

/// Allocates and frees cLionStringCollections from the converter's allocator.
class cLionStringCollectionFactory
{
public:
    static cLionStringCollection *Create(const char *apName);
    static void Destroy(cLionStringCollection *apCollection);
};

/// A BEHAVIOUR chunk (28 bytes): its lines and the WAVEFORM chunks its waveform members name.
class cLionConBeh
{
public:
    void Init();
    void DeInit();

    cLionStringCollection *mpCollection;
    cLionStringCollection *mpWaves[kBEHWAVE_COUNT];
    cLionConBeh *mpNext;
};

/// A DESCRIPTOR chunk (36 bytes): its lines, behaviour and material, and its place in the emitter tree
/// (EMITTER_PARENT).
class cLionConDes
{
public:
    void Init(const char *apName);
    void DeInit();

    unsigned int mOutput;                   ///< Set once written out (DesOutput).
    char *mpName;
    cLionConBeh *mpBeh;
    cLionStringCollection *mpCollection;
    cLionStringCollection *mpMaterial;
    cLionConDes *mpChild;                   ///< First child (EMITTER_PARENT naming this descriptor).
    cLionConDes *mpParent;
    cLionConDes *mpSibling;                 ///< Next child of mpParent.
    cLionConDes *mpNext;                    ///< Next descriptor of the group.
};

/// Every chunk of the text being converted (32 bytes): the chunk lists by cLionConvert::eCHUNK_*, and the
/// behaviours and descriptors made from the BEHAVIOUR and DESCRIPTOR chunks.
class cLionChunkGroup
{
public:
    void Init();
    void DeInit();
    cLionStringCollection *Add(unsigned int aType, const char *apName);
    void DesSort();
    cLionStringCollection *ColFind(unsigned int aType, const char *apName);
    cLionStringCollection *ColFind(unsigned int aType);
    cLionStringCollection *ColFindNext(cLionStringCollection *apCollection, unsigned int aType);
    cLionConBeh *BehFind(const char *apName);
    cLionConDes *DesFind(const char *apName);
    void DesOutput(cLionConDes *apDes, cLionStringCollection *apOutput);
    void BehLink();
    void DesLink();
    void MatLink();
    void ItemsSwap();
    void Output(cLionStringCollection *apOutput);

    cLionStringCollection *mpCollections[cLionConvert::eCHUNK_LIMIT];
    cLionConBeh *mpBehs;
    cLionConDes *mpDess;
};

// 0x831CD738
void cLionConvert::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x831CD740
void cLionConvert::AppDeInit()
{
}

/**
  \brief Frees a text TextConvert returned.
  \param apText  The text (may be NULL).
*/
// 0x831CD748
void cLionConvert::TextFree(char *apText)
{
    if (apText != NULL)
    {
        mpAllocator->Free(apText, 0);
    }
}

// 0x831CD770
void cLionLine::Init()
{
    mpText = NULL;
    mLength = 0;
}

// 0x831CD780
void cLionLine::DeInit()
{
    if (mpText != NULL)
    {
        cLionConvert::GetMe()->GetpAllocator()->Free(mpText, 0);
        mpText = NULL;
        mLength = 0;
    }
}

/**
  \brief Copies the line of a text that starts at an offset.

         The copy keeps the line's end (a '\0', '\n' or '\r' becomes '\n') and is '\0' terminated.

  \param apText  The text.
  \param aStart  Offset of the line.
  \param aEnd    End offset of the text.
*/
// 0x831CD7E0
void cLionLine::Build(const char *apText, unsigned int aStart, unsigned int aEnd)
{
    DeInit();

    for (mLength = 0; aStart + mLength < aEnd; mLength++)
    {
        const char c = apText[aStart + mLength];

        if (c == '\0' || c == '\n' || c == '\r')
        {
            mLength++;
            break;
        }
    }

    if (mLength != 0)
    {
#line 303 // the binary's allocation line (303)
        mpText = static_cast<char *>(cLionConvert::GetMe()->GetpAllocator()->Alloc(mLength + 1, __FILE__, __LINE__));

        if (mpText != NULL)
        {
            for (unsigned int i = 0; i < mLength; i++)
            {
                mpText[i] = apText[aStart + i];

                if (mpText[i] == '\0' || mpText[i] == '\n' || mpText[i] == '\r')
                {
                    mpText[i] = '\n';
                }
            }

            mpText[mLength] = '\0';
        }
    }
}

/**
  \brief Sets the string to a copy of a text.
  \param apText  The text (NULL for none).
*/
// 0x831CD930
void cLionString::Init(const char *apText)
{
    if (apText != NULL)
    {
#line 334 // the binary's allocation line (334)
        mpText = static_cast<char *>(cLionConvert::GetMe()->GetpAllocator()->Alloc(strlen(apText) + 1, __FILE__, __LINE__));
        strcpy(mpText, apText);
    }
    else
    {
        mpText = NULL;
    }

    mpNext = NULL;
}

// 0x831CD9F0
void cLionString::DeInit()
{
    if (mpText != NULL)
    {
        cLionConvert::GetMe()->GetpAllocator()->Free(mpText, 0);
        mpText = NULL;
    }
}

/**
  \brief Gets the length of the string's text.
  \return  strlen of the text, 0 for none.
*/
// 0x831CDA48
unsigned int cLionString::GetSize()
{
    if (mpText != NULL)
    {
        return strlen(mpText);
    }

    return 0;
}

/**
  \brief Allocates a string holding a copy of a text.
  \param apText  The text.
  \return        The string.
*/
// 0x831CDA80
cLionString *cLionStringFactory::Create(const char *apText)
{
#line 394 // the binary's allocation line (395)
    cLionString *pString = static_cast<cLionString *>(
        cLionConvert::GetMe()->GetpAllocator()->Alloc(sizeof(cLionString), __FILE__, __LINE__));

    pString->Init(apText);
    return pString;
}

/**
  \brief Frees a string Create made.
  \param apString  The string (may be NULL).
*/
// 0x831CDAE8
void cLionStringFactory::Destroy(cLionString *apString)
{
    if (apString != NULL)
    {
        apString->DeInit();
        cLionConvert::GetMe()->GetpAllocator()->Free(apString, 0);
    }
}

/**
  \brief Starts an empty collection.
  \param apName  The collection's name.
*/
// 0x831CDB70
void cLionStringCollection::Init(const char *apName)
{
    mpName = cLionStringFactory::Create(apName);
    mpStrings = NULL;
    mpNext = NULL;
}

// 0x831CDBD0
void cLionStringCollection::DeInit()
{
    cLionString *pString = mpStrings;

    while (pString != NULL)
    {
        cLionString *pNext = pString->mpNext;
        cLionStringFactory::Destroy(pString);
        pString = pNext;
    }

    mpStrings = NULL;

    cLionStringFactory::Destroy(mpName);
    mpName = NULL;
}

/**
  \brief Appends a copy of a text to the collection.
  \param apText  The text.
  \return        Its string.
*/
// 0x831CDC60
cLionString *cLionStringCollection::Add(const char *apText)
{
    cLionString *pString = cLionStringFactory::Create(apText);

    if (mpStrings != NULL)
    {
        cLionString *pLast = mpStrings;

        while (pLast->mpNext != NULL)
        {
            pLast = pLast->mpNext;
        }

        pLast->mpNext = pString;
    }
    else
    {
        pString->mpNext = NULL;
        mpStrings = pString;
    }

    return pString;
}

/**
  \brief Appends copies of every line of another collection.
  \param apCollection  The collection (may be NULL).
*/
// 0x831CDCF8
void cLionStringCollection::Add(const cLionStringCollection *apCollection)
{
    if (apCollection != NULL)
    {
        for (cLionString *pString = apCollection->mpStrings; pString != NULL; pString = pString->mpNext)
        {
            Add(pString->mpText);
        }
    }
}

/**
  \brief Unlinks a string from the collection and frees it.
  \param apString  The string (freed even when it is not in the collection).
*/
// 0x831CDD58
void cLionStringCollection::Remove(cLionString *apString)
{
    cLionString **ppLink = &mpStrings;
    cLionString *pString = *ppLink;

    while (pString != NULL && pString != apString)
    {
        ppLink = &pString->mpNext;
        pString = *ppLink;
    }

    if (pString != NULL)
    {
        *ppLink = pString->mpNext;
    }

    cLionStringFactory::Destroy(apString);
}

/**
  \brief Finds the first line whose first word is a key (case-insensitive).
  \param apKey  The key.
  \return       The line, or NULL.
*/
// 0x831CDDA0
cLionString *cLionStringCollection::FindByKey(const char *apKey)
{
    cLionArgsParser args;

    for (cLionString *pString = mpStrings; pString != NULL; pString = pString->mpNext)
    {
        args.BuildArgs(pString->mpText);

        if (args.GetArgCount() != 0 && xcore::stricmp(apKey, args.GetpArg(0)) == 0)
        {
            return pString;
        }
    }

    return NULL;
}

/**
  \brief Finds the first line whose first word is a key (case-insensitive); FindByKeyNext gives the others.
  \param apKey  The key.
  \return       The line, or NULL.
*/
// 0x831CDE20
cLionString *cLionStringCollection::FindByKeyFirst(const char *apKey)
{
    cLionArgsParser args;

    for (cLionString *pString = mpStrings; pString != NULL; pString = pString->mpNext)
    {
        args.BuildArgs(pString->mpText);

        if (args.GetArgCount() != 0 && xcore::stricmp(apKey, args.GetpArg(0)) == 0)
        {
            return pString;
        }
    }

    return NULL;
}

/**
  \brief Finds the next line after a line that has the same first word (case-insensitive).
  \param apString  The line FindByKeyFirst or FindByKeyNext returned.
  \return          The next such line, or NULL.
*/
// 0x831CDEA0
cLionString *cLionStringCollection::FindByKeyNext(cLionString *apString)
{
    cLionArgsParser args;
    cLionArgsParser keyArgs;
    cLionString *pString = apString->mpNext;

    keyArgs.BuildArgs(apString->mpText);

    for (; pString != NULL; pString = pString->mpNext)
    {
        args.BuildArgs(pString->mpText);

        if (xcore::stricmp(keyArgs.GetpArg(0), args.GetpArg(0)) == 0)
        {
            return pString;
        }
    }

    return NULL;
}

/**
  \brief Gets the length of the collection's lines put together.
  \return  The total of their lengths (no terminator).
*/
// 0x831CDF28
unsigned int cLionStringCollection::GetSize()
{
    unsigned int size = 0;

    for (cLionString *pString = mpStrings; pString != NULL; pString = pString->mpNext)
    {
        size += pString->GetSize();
    }

    return size;
}

/**
  \brief Puts the collection's lines together into one text.
  \return  The text, from the converter's allocator (cLionConvert::TextFree), or NULL.
*/
// 0x831CDF80
char *cLionStringCollection::Serialise()
{
    const unsigned int size = GetSize() + 1;
#line 665 // the binary's allocation line (665)
    char *pText = static_cast<char *>(cLionConvert::GetMe()->GetpAllocator()->Alloc(size, __FILE__, __LINE__));

    if (pText != NULL)
    {
        for (unsigned int i = 0; i < size; i++)
        {
            pText[i] = '\0';
        }

        for (cLionString *pString = mpStrings; pString != NULL; pString = pString->mpNext)
        {
            strcat(pText, pString->mpText);
        }
    }

    return pText;
}

/**
  \brief Allocates an empty collection.
  \param apName  The collection's name.
  \return        The collection.
*/
// 0x831CE058
cLionStringCollection *cLionStringCollectionFactory::Create(const char *apName)
{
#line 696 // the binary's allocation line (697)
    cLionStringCollection *pCollection = static_cast<cLionStringCollection *>(
        cLionConvert::GetMe()->GetpAllocator()->Alloc(sizeof(cLionStringCollection), __FILE__, __LINE__));

    pCollection->Init(apName);
    return pCollection;
}

/**
  \brief Frees a collection Create made, with its lines.
  \param apCollection  The collection (may be NULL).
*/
// 0x831CE0E8
void cLionStringCollectionFactory::Destroy(cLionStringCollection *apCollection)
{
    if (apCollection != NULL)
    {
        apCollection->DeInit();
        cLionConvert::GetMe()->GetpAllocator()->Free(apCollection, 0);
    }
}

// 0x831CE140
void cLionConBeh::Init()
{
    for (unsigned int wave = 0; wave < kBEHWAVE_COUNT; wave++)
    {
        mpWaves[wave] = NULL;
    }

    mpCollection = NULL;
    mpNext = NULL;
}

// 0x831CE168
void cLionConBeh::DeInit()
{
}

/**
  \brief Starts an unlinked descriptor.
  \param apName  The descriptor's name (copied).
*/
// 0x831CE170
void cLionConDes::Init(const char *apName)
{
    mpBeh = NULL;
    mpChild = NULL;
    mpSibling = NULL;
    mpMaterial = NULL;
    mpNext = NULL;
    mpParent = NULL;
    mOutput = 0;

#line 767 // the binary's allocation line (767)
    mpName = static_cast<char *>(cLionConvert::GetMe()->GetpAllocator()->Alloc(strlen(apName) + 1, __FILE__, __LINE__));

    if (mpName != NULL)
    {
        strcpy(mpName, apName);
    }
}

// 0x831CE238
void cLionConDes::DeInit()
{
    if (mpName != NULL)
    {
        cLionConvert::GetMe()->GetpAllocator()->Free(mpName, 0);
        mpName = NULL;
    }
}

// 0x831CE290
void cLionChunkGroup::Init()
{
    for (unsigned int type = 0; type < cLionConvert::eCHUNK_LIMIT; type++)
    {
        mpCollections[type] = NULL;
    }

    mpBehs = NULL;
    mpDess = NULL;
}

// 0x831CE2B8
void cLionChunkGroup::DeInit()
{
    cLionConBeh *pBeh = mpBehs;

    while (pBeh != NULL)
    {
        cLionConBeh *pNext = pBeh->mpNext;
        pBeh->DeInit();
        cLionConvert::GetMe()->GetpAllocator()->Free(pBeh, 0);
        pBeh = pNext;
    }

    mpBehs = NULL;

    cLionConDes *pDes = mpDess;

    while (pDes != NULL)
    {
        cLionConDes *pNext = pDes->mpNext;
        pDes->DeInit();
        cLionConvert::GetMe()->GetpAllocator()->Free(pDes, 0);
        pDes = pNext;
    }

    mpDess = NULL;

    for (unsigned int type = 0; type < cLionConvert::eCHUNK_LIMIT; type++)
    {
        cLionStringCollection *pCollection = mpCollections[type];

        while (pCollection != NULL)
        {
            cLionStringCollection *pNext = pCollection->mpNext;
            cLionStringCollectionFactory::Destroy(pCollection);
            pCollection = pNext;
        }
    }
}

/**
  \brief Adds a chunk: a collection at the head of its type's list, and for a DESCRIPTOR a descriptor at
         the end of the descriptor list, for a BEHAVIOUR a behaviour at the head of the behaviour list.
  \param aType   The chunk's type (cLionConvert::eCHUNK_*).
  \param apName  The chunk's name.
  \return        The chunk's collection, to add its lines to.
*/
// 0x831CE3C8
cLionStringCollection *cLionChunkGroup::Add(unsigned int aType, const char *apName)
{
    cLionStringCollection *pCollection = cLionStringCollectionFactory::Create(apName);

    pCollection->mpNext = mpCollections[aType];
    mpCollections[aType] = pCollection;

    if (aType == cLionConvert::eCHUNK_DESCRIPTOR)
    {
#line 877 // the binary's allocation line (878)
        cLionConDes *pDes = static_cast<cLionConDes *>(
            cLionConvert::GetMe()->GetpAllocator()->Alloc(sizeof(cLionConDes), __FILE__, __LINE__));

        pDes->Init(apName);
        pDes->mpCollection = pCollection;

        cLionConDes **ppLink = &mpDess;

        for (cLionConDes *pLast = mpDess; pLast != NULL; pLast = pLast->mpNext)
        {
            ppLink = &pLast->mpNext;
        }

        *ppLink = pDes;
    }
    else if (aType == cLionConvert::eCHUNK_BEHAVIOUR)
    {
#line 887 // the binary's allocation line (888)
        cLionConBeh *pBeh = static_cast<cLionConBeh *>(
            cLionConvert::GetMe()->GetpAllocator()->Alloc(sizeof(cLionConBeh), __FILE__, __LINE__));

        pBeh->Init();
        pBeh->mpCollection = pCollection;
        pBeh->mpNext = mpBehs;
        mpBehs = pBeh;
    }

    return pCollection;
}

/**
  \brief Puts the descriptors the EFFECT chunk lists ("descriptor = <name>" lines) first, in the order it
         lists them; the others follow in their order.
*/
// 0x831CE4E0
void cLionChunkGroup::DesSort()
{
    cLionConDes *pSortedHead = NULL;
    cLionConDes *pSortedTail = NULL;
    cLionStringCollection *pEffect = mpCollections[cLionConvert::eCHUNK_EFFECT];
    cLionArgsParser args;

    if (pEffect == NULL)
    {
        return;
    }

    for (cLionString *pLine = pEffect->FindByKeyFirst("descriptor"); pLine != NULL; pLine = pEffect->FindByKeyNext(pLine))
    {
        cLionConDes *pDes = mpDess;

        args.BuildArgs(pLine->mpText);

        if (args.GetArgCount() < 3)
        {
            continue;
        }

        while (pDes != NULL && xcore::stricmp(pDes->mpName, args.GetpArg(2)) != 0)
        {
            pDes = pDes->mpNext;
        }

        if (pDes == NULL)
        {
            continue;
        }

        // Unlink it from the descriptor list (the search also stops at a descriptor linked to itself, as the
        // binary does).
        if (mpDess != NULL)
        {
            cLionConDes **ppLink = &mpDess;
            cLionConDes *pLinked = *ppLink;

            while (pLinked != NULL && pLinked != pDes && pLinked->mpNext != pLinked)
            {
                ppLink = &pLinked->mpNext;
                pLinked = *ppLink;
            }

            if (pLinked != NULL)
            {
                *ppLink = pLinked->mpNext;
                pLinked->mpNext = NULL;
            }
        }

        if (pSortedTail != NULL)
        {
            pSortedTail->mpNext = pDes;
        }
        else
        {
            pSortedHead = pDes;
        }

        pSortedTail = pDes;
        pDes->mpNext = NULL;
    }

    if (pSortedHead != NULL)
    {
        pSortedTail->mpNext = mpDess;
        mpDess = pSortedHead;
    }
}

/**
  \brief Finds a chunk by type and name (case-insensitive).
  \param aType   The chunk's type (cLionConvert::eCHUNK_*).
  \param apName  The chunk's name.
  \return        Its collection, or NULL.
*/
// 0x831CE620
cLionStringCollection *cLionChunkGroup::ColFind(unsigned int aType, const char *apName)
{
    cLionStringCollection *pCollection;

    for (pCollection = mpCollections[aType]; pCollection != NULL; pCollection = pCollection->mpNext)
    {
        if (xcore::stricmp(pCollection->mpName->mpText, apName) == 0)
        {
            break;
        }
    }

    return pCollection;
}

// 0x831CE688
cLionStringCollection *cLionChunkGroup::ColFind(unsigned int aType)
{
    return mpCollections[aType];
}

// 0x831CE698
cLionStringCollection *cLionChunkGroup::ColFindNext(cLionStringCollection *apCollection, unsigned int aType)
{
    return apCollection->mpNext;
}

/**
  \brief Finds a behaviour by name (case-insensitive).
  \param apName  The behaviour's name.
  \return        The behaviour, or NULL.
*/
// 0x831CE6A0
cLionConBeh *cLionChunkGroup::BehFind(const char *apName)
{
    cLionConBeh *pBeh;

    for (pBeh = mpBehs; pBeh != NULL; pBeh = pBeh->mpNext)
    {
        if (xcore::stricmp(pBeh->mpCollection->mpName->mpText, apName) == 0)
        {
            break;
        }
    }

    return pBeh;
}

/**
  \brief Finds a descriptor by its chunk's name (case-insensitive).
  \param apName  The descriptor's name.
  \return        The descriptor, or NULL.
*/
// 0x831CE708
cLionConDes *cLionChunkGroup::DesFind(const char *apName)
{
    cLionConDes *pDes;

    for (pDes = mpDess; pDes != NULL; pDes = pDes->mpNext)
    {
        if (xcore::stricmp(pDes->mpCollection->mpName->mpText, apName) == 0)
        {
            break;
        }
    }

    return pDes;
}

/**
  \brief Writes a descriptor and its siblings out as DESCRIPTOR chunks in the new format, each with its
         BEHAVIOUR (and the behaviour's WAVEFORMs) and MATERIAL inside, and its children nested in it.
  \param apDes     The first descriptor; its mpSibling chain is written too.
  \param apOutput  The output (nothing is written when NULL).
*/
// 0x831CE770
void cLionChunkGroup::DesOutput(cLionConDes *apDes, cLionStringCollection *apOutput)
{
    for (cLionConDes *pDes = apDes; pDes != NULL; pDes = pDes->mpSibling)
    {
        if (apOutput == NULL || pDes->mOutput != 0)
        {
            break;
        }

        apOutput->Add("<DESCRIPTOR name=\"");
        apOutput->Add(pDes->mpCollection->mpName->mpText);
        apOutput->Add("\">\n");
        apOutput->Add("{\n");

        pDes->mOutput = 1;

        apOutput->Add("NAME = ");
        apOutput->Add(pDes->mpCollection->mpName->mpText);
        apOutput->Add("\n");
        apOutput->Add(pDes->mpCollection);

        if (pDes->mpBeh != NULL)
        {
            apOutput->Add("<BEHAVIOUR name=\"");
            apOutput->Add(pDes->mpBeh->mpCollection->mpName->mpText);
            apOutput->Add("\">\n");
            apOutput->Add("{\n");
            apOutput->Add(pDes->mpBeh->mpCollection);

            for (unsigned int wave = 0; wave < kBEHWAVE_COUNT; wave++)
            {
                if (pDes->mpBeh->mpWaves[wave] != NULL)
                {
                    apOutput->Add(gLionConvertBehWaveFlagTable.GetpString(wave));
                    apOutput->Add("<WAVEFORM name=\"");
                    apOutput->Add(gLionConvertBehWaveTable.GetpString(wave));
                    apOutput->Add("\">\n");
                    apOutput->Add("{\n");
                    apOutput->Add(pDes->mpBeh->mpWaves[wave]);
                    apOutput->Add("}\n");
                }
            }

            apOutput->Add("}\n");
        }

        if (pDes->mpMaterial != NULL)
        {
            apOutput->Add("<MATERIAL name=\"");
            apOutput->Add(pDes->mpMaterial->mpName->mpText);
            apOutput->Add("\">\n");
            apOutput->Add("{\n");
            apOutput->Add(pDes->mpMaterial);
            apOutput->Add("}\n");
        }

        if (pDes->mpChild != NULL)
        {
            DesOutput(pDes->mpChild, apOutput);
        }

        apOutput->Add("}\n");
    }
}

/**
  \brief Converts each behaviour's colour members to the new format and links its waveforms.

         COLOUR and COLOUR_TIME lines get numbered copies (COLOURn, COLOUR_TIMEn with DO_COLOURSTEPn); RGBA
         becomes RGBA0; RGBA_VARIANCE becomes RGBA1 = RGBA + variance (INDEPENDENT variance), or
         RGBA_INTERPOLANT becomes RGBA1 (LINEAR variance); the WAVEFORM_* lines are replaced by links to
         their WAVEFORM chunks.
*/
// 0x831CE9E0
void cLionChunkGroup::BehLink()
{
    cLionArgsParser args;
    char line[128];

    for (cLionConBeh *pBeh = mpBehs; pBeh != NULL; pBeh = pBeh->mpNext)
    {
        cLionString *pString;
        unsigned int index;

        index = 0;

        for (pString = pBeh->mpCollection->FindByKeyFirst("COLOUR"); pString != NULL;
             pString = pBeh->mpCollection->FindByKeyNext(pString))
        {
            args.BuildArgs(pString->mpText);
            sprintf(line, "COLOUR%d = %d, %d, %d, %d\n", index, atoi(args.GetpArg(2)), atoi(args.GetpArg(3)),
                    atoi(args.GetpArg(4)), atoi(args.GetpArg(5)));
            pBeh->mpCollection->Add(line);
            index++;
        }

        index = 0;

        for (pString = pBeh->mpCollection->FindByKeyFirst("COLOUR_TIME"); pString != NULL;
             pString = pBeh->mpCollection->FindByKeyNext(pString))
        {
            args.BuildArgs(pString->mpText);
            sprintf(line, "COLOUR_TIME%d = %f\n", index, atof(args.GetpArg(2)));
            pBeh->mpCollection->Add(line);
            sprintf(line, "DO_COLOURSTEP%d = 1\n", index);
            pBeh->mpCollection->Add(line);
            index++;
        }

        unsigned int varianceMode = kVARIANCE_NONE;
        cColour8 colour;

        pString = pBeh->mpCollection->FindByKeyFirst("RGBA");

        if (pString != NULL)
        {
            args.BuildArgs(pString->mpText);

            if (args.GetArgCount() >= 6)
            {
                colour.SetRGBA(atoi(args.GetpArg(2)), atoi(args.GetpArg(3)), atoi(args.GetpArg(4)),
                               atoi(args.GetpArg(5)));
                sprintf(line, "RGBA0 = %d, %d, %d, %d\n", atoi(args.GetpArg(2)), atoi(args.GetpArg(3)),
                        atoi(args.GetpArg(4)), atoi(args.GetpArg(5)));
                pBeh->mpCollection->Remove(pString);
                pBeh->mpCollection->Add(line);
            }
        }

        pString = pBeh->mpCollection->FindByKeyFirst("RGBA_VARIANCE");

        if (pString != NULL)
        {
            cColour8 variance(0, 0, 0, 0);

            args.BuildArgs(pString->mpText);

            if (args.GetArgCount() >= 6)
            {
                variance.SetRGBA(atoi(args.GetpArg(2)), atoi(args.GetpArg(3)), atoi(args.GetpArg(4)),
                                 atoi(args.GetpArg(5)));
            }

            variance += colour;
            pBeh->mpCollection->Remove(pString);
            sprintf(line, "RGBA1 = %d, %d, %d, %d\n", variance.GetR(), variance.GetG(), variance.GetB(),
                    variance.GetA());
            pBeh->mpCollection->Add(line);
            varianceMode = kVARIANCE_INDEPENDENT;
        }

        pString = pBeh->mpCollection->FindByKeyFirst("RGBA_INTERPOLANT");

        if (pString != NULL)
        {
            args.BuildArgs(pString->mpText);

            if (args.GetArgCount() >= 6)
            {
                // Built and never used (the binary still makes the four atoi calls).
                cColour8 interpolant(atoi(args.GetpArg(2)), atoi(args.GetpArg(3)), atoi(args.GetpArg(4)),
                                     atoi(args.GetpArg(5)));

                sprintf(line, "RGBA1 = %d, %d, %d, %d\n", atoi(args.GetpArg(2)), atoi(args.GetpArg(3)),
                        atoi(args.GetpArg(4)), atoi(args.GetpArg(5)));
                pBeh->mpCollection->Remove(pString);
                pBeh->mpCollection->Add(line);
            }

            varianceMode = kVARIANCE_LINEAR;
        }

        if (varianceMode == kVARIANCE_INDEPENDENT)
        {
            pBeh->mpCollection->Add("RGBA_VARIANCE_MODE = INDEPENDENT\n");
        }
        else if (varianceMode == kVARIANCE_LINEAR)
        {
            pBeh->mpCollection->Add("RGBA_VARIANCE_MODE = LINEAR\n");
        }

        for (unsigned int wave = 0; wave < kBEHWAVE_COUNT; wave++)
        {
            pString = pBeh->mpCollection->FindByKey(gLionConvertBehWaveTable.GetpString(wave));

            if (pString != NULL)
            {
                args.BuildArgs(pString->mpText);

                if (args.GetArgCount() >= 3)
                {
                    pBeh->mpWaves[wave] = ColFind(cLionConvert::eCHUNK_WAVEFORM, args.GetpArg(2));
                    pBeh->mpCollection->Remove(pString);
                }
            }
        }
    }
}

/// Links each descriptor to the parent its EMITTER_PARENT line names (as that parent's first child).
// 0x831CF010
void cLionChunkGroup::DesLink()
{
    cLionArgsParser args;

    for (cLionConDes *pDes = mpDess; pDes != NULL; pDes = pDes->mpNext)
    {
        cLionString *pParentLine = pDes->mpCollection->FindByKey("EMITTER_PARENT");

        if (pParentLine != NULL)
        {
            args.BuildArgs(pParentLine->mpText);

            if (args.GetArgCount() >= 3)
            {
                pDes->mpParent = DesFind(args.GetpArg(2));

                if (pDes->mpParent != NULL)
                {
                    pDes->mpSibling = pDes->mpParent->mpChild;
                    pDes->mpParent->mpChild = pDes;
                }
            }
        }
    }
}

/**
  \brief Converts the MATERIAL chunks: the texture name loses its extension, and a material with more than
         one frame (XFRAMES, YFRAMES) gets FLAG_MULTIFRAME.
*/
// 0x831CF0A0
void cLionChunkGroup::MatLink()
{
    cLionArgsParser args;
    char line[320];

    for (cLionStringCollection *pMaterial = mpCollections[cLionConvert::eCHUNK_MATERIAL]; pMaterial != NULL;
         pMaterial = pMaterial->mpNext)
    {
        cLionString *pTexture = pMaterial->FindByKey("TEXTURE");

        if (pTexture != NULL)
        {
            args.BuildArgs(pTexture->mpText);

            if (args.GetArgCount() >= 3)
            {
                char *pName = args.GetpArg(2);
                unsigned int length;

                for (length = 0; pName[length] != '\0' && pName[length] != '.'; length++)
                {
                }

                pName[length] = '\0';
                sprintf(line, "TEXTURE = %s\n", pName);
                pMaterial->Remove(pTexture);
                pMaterial->Add(line);
            }
        }

        if (pMaterial->FindByKey("FLAG_MULTIFRAME") == NULL)
        {
            int xFrames = 0;
            int yFrames = 0;
            cLionString *pFrames;

            pFrames = pMaterial->FindByKey("XFRAMES");

            if (pFrames != NULL)
            {
                args.BuildArgs(pFrames->mpText);

                if (args.GetArgCount() >= 3)
                {
                    xFrames = atoi(args.GetpArg(2));
                }
            }

            pFrames = pMaterial->FindByKey("YFRAMES");

            if (pFrames != NULL)
            {
                args.BuildArgs(pFrames->mpText);

                if (args.GetArgCount() >= 3)
                {
                    yFrames = atoi(args.GetpArg(2));
                }
            }

            if (xFrames != 0 && yFrames != 0 && (xFrames > 1 || yFrames > 1))
            {
                pMaterial->Add("FLAG_MULTIFRAME = 1\n");
            }
        }
    }
}

/**
  \brief Links each descriptor to its BEHAVIOUR and MATERIAL chunks, and moves the members the old format
         kept on the other side between descriptor and behaviour (gLionConvertBehToDes,
         gLionConvertDesToBeh).
*/
// 0x831CF2A0
void cLionChunkGroup::ItemsSwap()
{
    cLionArgsParser args;

    for (cLionConDes *pDes = mpDess; pDes != NULL; pDes = pDes->mpNext)
    {
        cLionString *pBehLine = pDes->mpCollection->FindByKey("BEHAVIOUR");

        if (pBehLine != NULL)
        {
            args.BuildArgs(pBehLine->mpText);

            if (args.GetArgCount() >= 3)
            {
                cLionConBeh *pBeh = BehFind(args.GetpArg(2));

                pDes->mpBeh = pBeh;

                if (pBeh != NULL && pBeh->mpCollection != NULL)
                {
                    cLionStringCollection *pBehCollection = pBeh->mpCollection;
                    unsigned int i;

                    for (i = 0; gLionConvertBehToDes[i] != NULL; i++)
                    {
                        cLionString *pString = pBehCollection->FindByKey(gLionConvertBehToDes[i]);

                        if (pString != NULL)
                        {
                            pDes->mpCollection->Add(pString->mpText);
                            pBehCollection->Remove(pString);
                        }
                    }

                    for (i = 0; gLionConvertDesToBeh[i] != NULL; i++)
                    {
                        cLionString *pString = pDes->mpCollection->FindByKey(gLionConvertDesToBeh[i]);

                        if (pString != NULL)
                        {
                            pBehCollection->Add(pString->mpText);
                            pDes->mpCollection->Remove(pString);
                        }
                    }
                }
            }

            pDes->mpCollection->Remove(pBehLine);
        }

        cLionString *pMaterialLine = pDes->mpCollection->FindByKey("MATERIAL");

        if (pMaterialLine != NULL)
        {
            args.BuildArgs(pMaterialLine->mpText);

            if (args.GetArgCount() >= 3)
            {
                pDes->mpMaterial = ColFind(cLionConvert::eCHUNK_MATERIAL, args.GetpArg(2));
            }

            pDes->mpCollection->Remove(pMaterialLine);
        }
    }
}

/**
  \brief Writes every root descriptor (no EMITTER_PARENT) out with its children.
  \param apOutput  The output.
*/
// 0x831CF638
void cLionChunkGroup::Output(cLionStringCollection *apOutput)
{
    for (cLionConDes *pDes = mpDess; pDes != NULL; pDes = pDes->mpNext)
    {
        if (pDes->mpParent == NULL)
        {
            DesOutput(pDes, apOutput);
        }
    }
}

/**
  \brief Converts an old-format effect text (BEHAVIOUR, DESCRIPTOR, MATERIAL, WAVEFORM and EFFECT chunks)
         into a LION_EFFECT text with one LION_PARTICLES block.

         Every chunk's lines are collected by chunk type, the descriptors are ordered by the EFFECT chunk,
         linked into their emitter tree, to their behaviours and materials, and written out nested.

  \param apText  The old-format text.
  \param aSize   Its length.
  \return        The converted text (free it with TextFree), or NULL.
*/
// 0x831CF688
char *cLionConvert::TextConvert(const char *apText, const unsigned int aSize)
{
    unsigned int pos = 0;
    unsigned int inChunk = 0;
    cLionStringCollection *pCollection = NULL;
    cLionLine line;
    cLionChunkGroup group;
    cLionArgsParser args;

    group.Init();
    line.Init();

    while (pos < aSize)
    {
        line.Build(apText, pos, aSize);
        pos = args.BuildArgs(apText, pos, aSize);

        if (inChunk == 0)
        {
            if (args.IsChunkHeader())
            {
                // <TYPE name = "NAME">
                const unsigned int type = gLionConvertChunkTable.GetKey(args.GetpArg(1));

                inChunk = 1;
                pCollection = group.Add(type, args.GetpArg(4));
            }
        }
        else
        {
            // Lines of three words or more ("NAME = value") belong to the chunk; '}' ends it.
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    inChunk = 0;
                }
                else if (args.GetArgCount() > 2)
                {
                    pCollection->Add(line.mpText);
                }
            }
        }
    }

    line.DeInit();

    group.DesSort();
    group.DesLink();
    group.ItemsSwap();
    group.BehLink();
    group.MatLink();

    cLionStringCollection *pOutput = cLionStringCollectionFactory::Create("OUTPUT");

    pOutput->Add("<LION_EFFECT name=\"tool.lef\">\n");
    pOutput->Add("{\n");
    pOutput->Add("<LION_PARTICLES name=\"tool.lef\">\n");
    pOutput->Add("{\n");
    group.Output(pOutput);
    pOutput->Add("}\n");
    pOutput->Add("}\n");

    char *pResult = pOutput->Serialise();

    cLionStringCollectionFactory::Destroy(pOutput);
    group.DeInit();

    return pResult;
}
