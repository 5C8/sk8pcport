// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueSet: fixed-size unordered sets of referenced Apt values (the animation target's
/// listener and input sets).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its asserts name
/// _AptSet.h and pass the lines the #line directives restore), the Skate 2 PDB (Apt 2.07.01) and
/// the Apt 3.02.02 _AptSet.h (which later added a highwater count and memory metrics).

#ifndef APT__APTSET_H
#define APT__APTSET_H

#if defined _MSC_VER
    #pragma once
#endif

#include <string.h>

#include "AptValue/AptValue.h"

/**
  \brief Set of up to mnMaxElements values (T is a pointer to AptValue or a class derived from it),
  allocated from the non-GC pool.

  The slots are not packed: an element goes into the first free slot after slot mnElements, and a
  removed one leaves a NULL hole. The set holds a reference to each element.
*/
template <class T>
class AptValueSet
{
public:
    unsigned short mnElements;
    unsigned short mnMaxElements;
    T *maElements;

    /**
      \brief Makes an empty set.
      \param nMaxElements  The most elements the set can hold (0: no storage).
    */
    // 0x83A00FE0: AptValueSet<AptValue *>
    // 0x83A01130: AptValueSet<AptCIH *>
    AptValueSet(int nMaxElements)
        : mnMaxElements((unsigned short)nMaxElements)
    {
        if (mnMaxElements == 0)
        {
            mnElements = 0;
            maElements = NULL;
        }
        else
        {
            maElements = (T *)gpNonGCPoolManager->SizeVerifyAllocate(mnMaxElements * sizeof(T));
            clear();
        }
    }

    /// Releases the elements and frees the storage.
    // 0x83A01058: AptValueSet<AptValue *>
    // 0x83A011A8: AptValueSet<AptCIH *>
    ~AptValueSet()
    {
        int nCount = mnElements;
        for (int i = 0; i < mnMaxElements; i++)
        {
            if (maElements[i])
            {
                maElements[i]->Release();
                nCount--;
                if (nCount == 0)
                {
                    break;
                }
            }
        }
        if (maElements != NULL)
        {
            gpNonGCPoolManager->SizeVerifyDeallocate(maElements, mnMaxElements * sizeof(T));
        }
    }

    /// Empties the set without releasing the elements.
    // 0x839F2270: AptValueSet<AptValue *>
    // 0x839F2290: AptValueSet<AptCIH *>
    void clear()
    {
        mnElements = 0;
        memset(maElements, 0, sizeof(T) * mnMaxElements);
    }

    // 0x839F1C28: AptValueSet<AptValue *>
    // 0x839F1E88: AptValueSet<AptCIH *>
    int capacity()
    {
        return mnMaxElements;
    }

    /**
      \brief Adds \a element (which must not be in the set yet) and a reference to it.
      \param element  The value to add.
    */
    // 0x839F1C30: AptValueSet<AptValue *>
    // 0x839F1E90: AptValueSet<AptCIH *>
    void add(T element)
    {
#line 46
        APT_ASSERT(mnElements < mnMaxElements);
        int i;

        // Don't add the same thing twice.
        for (i = 0; i < mnMaxElements; i++)
        {
#line 52
            APT_ASSERT(maElements[i] != element);
        }
        mnElements++;

        // Find an empty slot, wrapping around to the start of the array.
        for (i = mnElements; maElements[i] != NULL; i++)
        {
            if (i >= mnMaxElements)
            {
                i = -1;
            }
        }
        maElements[i] = element;
        element->AddRef();
    }

    /**
      \brief Removes \a element and releases it.
      \param element  The value to remove.
      \return         1 if it was in the set, else 0.
    */
    // 0x839F1D50: AptValueSet<AptValue *>
    // 0x839F1FB0: AptValueSet<AptCIH *>
    int remove(T element)
    {
        // Nothing to search.
        if (mnElements == 0)
        {
            return 0;
        }

#line 76
        APT_ASSERT(mnElements < mnMaxElements);
        int i;
        for (i = 0; (i < mnMaxElements) && (maElements[i] != element); i++)
        {
        }

        if (i < mnMaxElements)
        {
            mnElements--;
            maElements[i]->Release();
            maElements[i] = 0;
            return 1;
        }

        return 0;
    }

    // 0x839F1E48: AptValueSet<AptValue *>
    // 0x839F20A8: AptValueSet<AptCIH *>
    bool has(T element)
    {
        for (int i = 0; i < mnMaxElements; i++)
        {
            if (maElements[i] == element)
            {
                return true;
            }
        }
        return false;
    }
};

#endif // APT__APTSET_H
