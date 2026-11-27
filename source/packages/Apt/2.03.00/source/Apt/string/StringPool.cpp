// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StringPool: the constant reserved-name strings (static buffers set up by Initialize) and the
/// pool of string values that share one value per text (GetFromPool / RemoveFromPool, hashed by
/// the text), with the memory statistics of the debug build.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 string/StringPool.cpp is the model and gives the definition order.
/// The binary's asserts name this file "string\StringPool.cpp" (a relative path); the #line
/// directives give that name and the binary's lines. The constant texts are the binary's (class
/// names in lower case, "XML" in upper case). sStringPoolData's initializer (strlen) and the
/// saConstant array's construction and destruction are compiler-generated dynamic initializers.

#include <string.h>

#include "_Apt.h"
#include "DogmaAllocator.h"
#include "AptValue/aptstring.h"
#include "AptValue/AptValueVector.h"
#include "string/StringPool.h"
#include "string/StringPool.inl"

EAStringC StringPool::saConstant[SC_LAST];
AptString **StringPool::spPool = NULL;
int StringPool::spPoolSize = 0;
AptString *StringPool::spFirstFree = NULL;

// Memory statistics (debug build): what sharing the pooled strings saves against the old string
// layout, and the pool's counts.
int sMaxOccurences = 50;
int sCurrentMemorySaved = 0;
int sMaxMemorySaved = 0x80000000;
const int sAptStringOldSize = 8;            // type + native string
const int sStringOldBufferSize = 6;         // reference count + size + capacity
const int sStringNewBufferSize = 8;         // reference count + size + capacity + hash
int sMaxSingle = 0;
int sMaxTotal = 0;
int sCurrentSingle = 0;
int sCurrentTotal = 0;

// The static buffer of a constant string: a StringDataC header (one reference, the length, room 1
// so the size is greater than the room: constant) followed by the text.
#define BUILD_STATIC_STRING_DATA(_) {0x0001, (unsigned short)(strlen(_)), 0x0001, 0x0000}, _

/// The constant strings' static buffers, in StringCode order.
EAStringC::StaticStringHelperT sStringPoolData[SC_LAST] =
{
    {BUILD_STATIC_STRING_DATA("__proto__")},
    {BUILD_STATIC_STRING_DATA("_alpha")},
    {BUILD_STATIC_STRING_DATA("_currentframe")},
    {BUILD_STATIC_STRING_DATA("_down")},
    {BUILD_STATIC_STRING_DATA("_droptarget")},
    {BUILD_STATIC_STRING_DATA("_focusrect")},
    {BUILD_STATIC_STRING_DATA("_framesloaded")},
    {BUILD_STATIC_STRING_DATA("_global")},
    {BUILD_STATIC_STRING_DATA("_height")},
    {BUILD_STATIC_STRING_DATA("_highquality")},
    {BUILD_STATIC_STRING_DATA("_left")},
    {BUILD_STATIC_STRING_DATA("_name")},
    {BUILD_STATIC_STRING_DATA("_quality")},
    {BUILD_STATIC_STRING_DATA("_right")},
    {BUILD_STATIC_STRING_DATA("_rotation")},
    {BUILD_STATIC_STRING_DATA("_soundbuftime")},
    {BUILD_STATIC_STRING_DATA("_target")},
    {BUILD_STATIC_STRING_DATA("_totalframes")},
    {BUILD_STATIC_STRING_DATA("_type")},
    {BUILD_STATIC_STRING_DATA("_up")},
    {BUILD_STATIC_STRING_DATA("_url")},
    {BUILD_STATIC_STRING_DATA("_visible")},
    {BUILD_STATIC_STRING_DATA("_width")},
    {BUILD_STATIC_STRING_DATA("_x")},
    {BUILD_STATIC_STRING_DATA("_xmouse")},
    {BUILD_STATIC_STRING_DATA("_xscale")},
    {BUILD_STATIC_STRING_DATA("_y")},
    {BUILD_STATIC_STRING_DATA("_ymouse")},
    {BUILD_STATIC_STRING_DATA("_yscale")},
    {BUILD_STATIC_STRING_DATA("aa")},
    {BUILD_STATIC_STRING_DATA("ab")},
    {BUILD_STATIC_STRING_DATA("array")},
    {BUILD_STATIC_STRING_DATA("ba")},
    {BUILD_STATIC_STRING_DATA("bb")},
    {BUILD_STATIC_STRING_DATA("boolean")},
    {BUILD_STATIC_STRING_DATA("center")},
    {BUILD_STATIC_STRING_DATA("color")},
    {BUILD_STATIC_STRING_DATA("controller")},
    {BUILD_STATIC_STRING_DATA("date")},
    {BUILD_STATIC_STRING_DATA("error")},
    {BUILD_STATIC_STRING_DATA("false")},
    {BUILD_STATIC_STRING_DATA("function")},
    {BUILD_STATIC_STRING_DATA("ga")},
    {BUILD_STATIC_STRING_DATA("gb")},
    {BUILD_STATIC_STRING_DATA("getRGB")},
    {BUILD_STATIC_STRING_DATA("getTransform")},
    {BUILD_STATIC_STRING_DATA("left")},
    {BUILD_STATIC_STRING_DATA("loadvars")},
    {BUILD_STATIC_STRING_DATA("movieclip")},
    {BUILD_STATIC_STRING_DATA("none")},
    {BUILD_STATIC_STRING_DATA("null")},
    {BUILD_STATIC_STRING_DATA("number")},
    {BUILD_STATIC_STRING_DATA("object")},
    {BUILD_STATIC_STRING_DATA("onData")},
    {BUILD_STATIC_STRING_DATA("onDragOut")},
    {BUILD_STATIC_STRING_DATA("onDragOver")},
    {BUILD_STATIC_STRING_DATA("onEnterFrame")},
    {BUILD_STATIC_STRING_DATA("onKeyDown")},
    {BUILD_STATIC_STRING_DATA("onKeyUp")},
    {BUILD_STATIC_STRING_DATA("onLoad")},
    {BUILD_STATIC_STRING_DATA("onMouseDown")},
    {BUILD_STATIC_STRING_DATA("onMouseMove")},
    {BUILD_STATIC_STRING_DATA("onMouseUp")},
    {BUILD_STATIC_STRING_DATA("onMouseWheel")},
    {BUILD_STATIC_STRING_DATA("onPress")},
    {BUILD_STATIC_STRING_DATA("onRelease")},
    {BUILD_STATIC_STRING_DATA("onReleaseOutside")},
    {BUILD_STATIC_STRING_DATA("onRollOut")},
    {BUILD_STATIC_STRING_DATA("onRollOver")},
    {BUILD_STATIC_STRING_DATA("onUnload")},
    {BUILD_STATIC_STRING_DATA("prototype")},
    {BUILD_STATIC_STRING_DATA("ra")},
    {BUILD_STATIC_STRING_DATA("rb")},
    {BUILD_STATIC_STRING_DATA("right")},
    {BUILD_STATIC_STRING_DATA("setRGB")},
    {BUILD_STATIC_STRING_DATA("setTransform")},
    {BUILD_STATIC_STRING_DATA("sound")},
    {BUILD_STATIC_STRING_DATA("string")},
    {BUILD_STATIC_STRING_DATA("super")},
    {BUILD_STATIC_STRING_DATA("textformat")},
    {BUILD_STATIC_STRING_DATA("this")},
    {BUILD_STATIC_STRING_DATA("true")},
    {BUILD_STATIC_STRING_DATA("undefined")},
    {BUILD_STATIC_STRING_DATA("xMax")},
    {BUILD_STATIC_STRING_DATA("xMin")},
    {BUILD_STATIC_STRING_DATA("XML")},
    {BUILD_STATIC_STRING_DATA("yMax")},
    {BUILD_STATIC_STRING_DATA("yMin")},
};

/**
  \brief Points the constant strings at their static buffers and allocates the pool.
  \param iSize  The number of hash buckets of the pool.
*/
// 0x83A04DA8
void StringPool::Initialize(const int iSize)
{
    int i;
    for (i = 0; i < SC_LAST; ++i)
    {
        // the static initialization may not have run on some platforms: force it if needed
        if (saConstant[i].IsValid() == false)
        {
            saConstant[i].Validate();
        }

        saConstant[i] = sStringPoolData[i];     // the static string
    }
    spPool = (AptString **)gpNonGCPoolManager->SizeVerifyAllocate(sizeof(AptString *) * iSize);
    memset(spPool, 0, sizeof(AptString *) * iSize);
    spPoolSize = iSize;
}

/**
  \brief Releases the pooled strings (each must hold only the pool's reference), frees the pool
         and points the constant strings back at the empty string.
*/
// 0x83A04EA0
void StringPool::Teardown()
{
    int i;
    AptString *pString;
    AptString *pNextString;
    bool bRemoved;

    // Check all the clamped strings.
    for (i = 0; i < spPoolSize; ++i)
    {
        bRemoved = false;
        pString = spPool[i];
        while (pString != NULL)
        {
#line 235 "string\\StringPool.cpp"
            APT_ASSERT(pString->getGCRoot()   == AptValue::MAX_GCROOT); // a clamped counter
            APT_ASSERT(pString->getRefCount() == 1);                    // the last reference
            pNextString = pString->GetNext();
            // It was counted as duplicated: count it as erased.
            sCurrentMemorySaved += GetDeltaDuplicated(pString);
            sCurrentMemorySaved -= GetDeltaCreated(pString);
            _APT_DEC(pString);
            pString = pNextString;
            bRemoved = true;
        }
        if (bRemoved)
        {
            // collect the strings released from this bucket
            gpValuesToRelease->ReleaseValues();
        }
    }
#line 261 "string\\StringPool.cpp"
    APT_ASSERT(sCurrentMemorySaved == 0);       // every string is removed

    gpNonGCPoolManager->SizeVerifyDeallocate(spPool, sizeof(AptString *) * spPoolSize);
    spPoolSize = 0;

    for (i = 0; i < SC_LAST; ++i)
    {
        // one reference only (not important, but it helps to find leaks)
#line 270 "string\\StringPool.cpp"
        APT_ASSERT(saConstant[i].GetInternalRefCount() == 1);
        saConstant[i].ClearConstantValue();
    }
}

/**
  \brief The pooled string value of a text: an existing one gets one more pool reference (GC
         root count, clamped at MAX_GCROOT), else a new one is added.
  \param pText  The text.
  \return       The string value.
*/
// 0x83A19AE0
AptString *StringPool::GetFromPool(const char *const pText)
{
    unsigned short uHash = EAStringC::CalculateHashValue(pText);
    unsigned short uIndex = uHash % spPoolSize;
    AptString *pString;

    ++sCurrentTotal;
    if (sCurrentTotal > sMaxTotal)
    {
        sMaxTotal = sCurrentTotal;
    }

    pString = spPool[uIndex];
    while (pString != NULL)
    {
        EAStringC *pNativeString;
        pNativeString = pString->GetInternalString();
        if (pNativeString->GetHashValue() == uHash)
        {
            // the text could be the same
            if (pNativeString->Equal(pText))
            {
                // Found it. The counter is clamped at MAX_GCROOT: past that the real count is
                // unknown.
                unsigned int iCurrentGCRoot;
                iCurrentGCRoot = pString->getGCRoot();
                if (iCurrentGCRoot != AptValue::MAX_GCROOT)
                {
                    pString->incGCRoot();
                }
                sCurrentMemorySaved += GetDeltaDuplicated(pString);
                if (sCurrentMemorySaved > sMaxMemorySaved)
                {
                    sMaxMemorySaved = sCurrentMemorySaved;
                }
                return (pString);
            }
        }
        pString = pString->GetNext();
    }

    // Not found: make a new one (AptString::Create, never new).
    pString = AptString::Create();
    pString->str = pText;
    pString->str.CalculateHashValue();
#line 403 "string\\StringPool.cpp"
    APT_ASSERT(uHash == pString->str.GetHashValue());       // the hash is still the same

    // add it to the bucket
    pString->SetNext(spPool[uIndex]);
    spPool[uIndex] = pString;
    _APT_INC(pString);              // the pool's reference keeps it alive
#line 410 "string\\StringPool.cpp"
    APT_ASSERT(pString->getGCRoot() == 0);      // the GC root count is not used for strings
    pString->incGCRoot();

    sCurrentMemorySaved += GetDeltaCreated(pString);
    if (sCurrentMemorySaved > sMaxMemorySaved)
    {
        sMaxMemorySaved = sCurrentMemorySaved;
    }
    ++sCurrentSingle;
    if (sCurrentSingle > sMaxSingle)
    {
        sMaxSingle = sCurrentSingle;
    }
    return (pString);
}

/**
  \brief Drops one pool reference of a string value; the last one removes it from the pool.
         A clamped string stays until Teardown.
  \param pString  The string value.
*/
// 0x839F5A38
void StringPool::RemoveFromPool(AptString *const pString)
{
    {
        // A string changed without a new hash lands in another bucket: the search finds that.
        unsigned short uHash = pString->str.GetHashValue();
        unsigned short uIndex = uHash % spPoolSize;
        AptString *pLocalString = spPool[uIndex];
        bool bFound = false;
        while (pLocalString != NULL)
        {
            if (pLocalString == pString)
            {
                bFound = true;
                break;
            }
            pLocalString = pLocalString->GetNext();
        }
#line 469 "string\\StringPool.cpp"
        APT_ASSERT(bFound);     // a string the pool added (and not changed since)
    }
    --sCurrentTotal;

    unsigned int iCurrentGCRoot = pString->getGCRoot();
    if (iCurrentGCRoot == AptValue::MAX_GCROOT)
    {
        // Clamped ("this", "_global" ...): the real count is unknown, so it stays until
        // Teardown.
        sCurrentMemorySaved -= GetDeltaDuplicated(pString);
        if (sCurrentMemorySaved > sMaxMemorySaved)
        {
            sMaxMemorySaved = sCurrentMemorySaved;
        }
        return;
    }

    pString->decGCRoot();
    if (iCurrentGCRoot != 1)
    {
        // other references remain: keep it
        sCurrentMemorySaved -= GetDeltaDuplicated(pString);
        if (sCurrentMemorySaved > sMaxMemorySaved)
        {
            sMaxMemorySaved = sCurrentMemorySaved;
        }
        return;
    }

    // The last pool reference: take it out of its bucket.
    unsigned short uHash = pString->str.GetHashValue();
    unsigned short uIndex = uHash % spPoolSize;
    AptString *pLocalString = spPool[uIndex];

    sCurrentMemorySaved -= GetDeltaCreated(pString);
    if (sCurrentMemorySaved > sMaxMemorySaved)
    {
        sMaxMemorySaved = sCurrentMemorySaved;
    }
    --sCurrentSingle;

    if (pLocalString == pString)
    {
        spPool[uIndex] = pString->GetNext();
        _APT_DEC(pString);
        return;
    }

    while (pLocalString->GetNext() != pString)
    {
        pLocalString = pLocalString->GetNext();
#line 539 "string\\StringPool.cpp"
        APT_ASSERT(pLocalString != NULL);
    }
    pLocalString->SetNext(pString->GetNext());
    _APT_DEC(pString);
}

/**
  \brief Destroys the released string values on the free list (the only real destruction of
         AptString).
*/
// 0x839EB440
void StringPool::ClearTemporaryPool()
{
    while (spFirstFree != NULL)
    {
        AptString *pNext = spFirstFree->mpNext;
        spFirstFree->DestroyGCPointers();
        delete spFirstFree;
        spFirstFree = pNext;
    }
}

/**
  \brief Checks the constant strings: none empty, no two neighbours equal.
  \return  True if they are consistent.
*/
// 0x839EB4C0
bool StringPool::CheckContent()
{
    int i;
    for (i = 0; i < SC_LAST; ++i)
    {
        if (saConstant[i].IsEmpty())
        {
            return (false);
        }
        if (i + 1 < SC_LAST)
        {
            if (saConstant[i].CompareNoCase(saConstant[i + 1]) == 0)
            {
                return (false);
            }
        }
    }
    return (true);
}

/**
  \brief The memory a newly pooled string saves against the old string layout (negative: the
         new value and buffer are bigger).
  \param pString  The string value.
  \return         The saving in bytes.
*/
// 0x839EB550
int StringPool::GetDeltaCreated(AptString *const pString)
{
    int iSize = 0;
    iSize -= sizeof(AptString) - sAptStringOldSize;
    int iNewBufferSize = sStringNewBufferSize + pString->str.GetLength() + 1;
    iNewBufferSize = (iNewBufferSize + 3) & -4;
    int iOldBufferSize = sStringOldBufferSize + pString->str.GetLength() + 1;
    iOldBufferSize = (iOldBufferSize + 3) & -4;
    iSize -= iNewBufferSize - iOldBufferSize;
    return (iSize);
}

/**
  \brief The memory sharing a pooled string saves against a copy in the old string layout.
  \param pString  The string value.
  \return         The saving in bytes.
*/
// 0x839EB578
int StringPool::GetDeltaDuplicated(AptString *const pString)
{
    int iSize = 0;
    iSize += sAptStringOldSize;
    int iBufferSize = sStringOldBufferSize + pString->str.GetLength() + 1;
    iBufferSize = (iBufferSize + 3) & -4;
    iSize += iBufferSize;
    return (iSize);
}
