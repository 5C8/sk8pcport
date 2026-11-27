// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptBasePtrStack: the fixed-capacity stack of AptValue pointers of Apt's action interpreter.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its asserts name
/// _AptBasePtrStack.h and pass the lines the #line directives restore), the Skate 2 PDB
/// (Apt 2.07.01) and the Apt 3.02.02 _AptBasePtrStack.h (which later moved it onto eastl::stack).

#ifndef APT__APTBASEPTRSTACK_H
#define APT__APTBASEPTRSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"

/**
  \brief Stack of T pointers with a fixed capacity, allocated from the non-GC pool by Init.

  T is the pointed-to type (AptBasePtrStack<AptValue> holds AptValue *). Push and the pops keep
  the reference counts: Push adds a reference, Pop releases it; PushNoInc, PopNoDec and GetPop
  leave the count alone. Popping more elements than the stack holds asserts and does nothing.
*/
template <class T>
class AptBasePtrStack
{
    int m_nElements;
    int m_nCapacity;
    T **m_aElements;

public:
    AptBasePtrStack(const int nCapacity);

    // 0x839F0FE8: AptBasePtrStack<AptValue>
    AptBasePtrStack()
        : m_nElements(0),
          m_nCapacity(0),
          m_aElements(NULL)
    {
    }

    /// Frees the elements (the stack must be empty).
    // 0x83A00B08: AptBasePtrStack<AptValue>
    ~AptBasePtrStack()
    {
#line 78
        APT_ASSERT(m_nElements == 0);
        if (m_aElements)
        {
#line 84
            APT_ASSERT(gAptFuncs.pfnMemFreeSize);
            gpNonGCPoolManager->SizeVerifyDeallocate(m_aElements, m_nCapacity * sizeof(T *));
        }
    }

    /**
      \brief Allocates the elements.
      \param nCapacity  The most elements the stack can hold.
    */
    // 0x83A00BE0: AptBasePtrStack<AptValue>
    void Init(const int nCapacity)
    {
#line 92
        APT_ASSERT(m_nCapacity == 0);
        m_nCapacity = nCapacity;
#line 95
        APT_ASSERT(gAptFuncs.pfnMemAlloc);
        m_aElements = (T **)gpNonGCPoolManager->SizeVerifyAllocate(nCapacity * sizeof(T *));
#line 99
        APT_ASSERT(m_aElements != NULL);
    }

    /// Frees the elements (the stack must be empty); Init may be called again.
    // 0x83A00C98: AptBasePtrStack<AptValue>
    void Shutdown()
    {
#line 104
        APT_ASSERT(m_nElements == 0);
        if (m_aElements)
        {
#line 107
            APT_ASSERT(gAptFuncs.pfnMemFreeSize);
            gpNonGCPoolManager->SizeVerifyDeallocate(m_aElements, m_nCapacity * sizeof(T *));
        }
        m_nCapacity = 0;
        m_nElements = 0;
        m_aElements = NULL;
    }

    // not in the binary
    int GetCapacity() const
    {
        return m_nCapacity;
    }

    // 0x839F1000: AptBasePtrStack<AptValue>
    int GetSize() const
    {
        return m_nElements;
    }

    /// Pushes \a element and adds a reference to it.
    // 0x839F1008: AptBasePtrStack<AptValue>
    void Push(T *element)
    {
#line 128
        APT_ASSERT(m_nElements < m_nCapacity);
        m_aElements[m_nElements++] = element;
        ((AptValue *)element)->AddRef();
    }

    /// Pushes \a element without adding a reference (the stack takes over the caller's).
    // 0x839F10A8: AptBasePtrStack<AptValue>
    void PushNoInc(T *element)
    {
#line 144
        APT_ASSERT(m_nElements < m_nCapacity);
        m_aElements[m_nElements++] = element;
    }

    /// Pops the top element and releases it.
    // 0x839F1130: AptBasePtrStack<AptValue>
    void Pop()
    {
        if (m_nElements <= 0)
        {
#line 152
            APT_ASSERT(false && "[APT] Error, Popping from Stack with 0 elements. Please contact the Apt Team for Support.");
        }
        else
        {
            ((AptValue *)m_aElements[m_nElements - 1])->Release();
            --m_nElements;
        }
    }

    /// Pops \a nItems elements and releases them.
    // 0x839F11D0: AptBasePtrStack<AptValue>
    void Pop(const int nItems)
    {
#line 167
        APT_ASSERT(nItems >= 0);
        if (m_nElements < nItems)
        {
#line 170
            APT_ASSERT(false && "[APT] Error, Popping more elements than the stack contains. Please contact the Apt Team for Support.");
        }
        else
        {
            for (int iLoop = 1; iLoop <= nItems; iLoop++)
            {
                ((AptValue *)m_aElements[m_nElements - iLoop])->Release();
            }
            m_nElements -= nItems;
        }
    }

    /// Pops the top element without releasing it.
    // 0x839F1298: AptBasePtrStack<AptValue>
    void PopNoDec()
    {
        if (m_nElements <= 0)
        {
#line 191
            APT_ASSERT(false && "[APT] Error, Popping from Stack with 0 elements. Please contact the Apt Team for Support.");
        }
        else
        {
            --m_nElements;
        }
    }

    /// Pops \a nItems elements (releasing them) and pushes \a element (adding a reference).
    // 0x839F12D8: AptBasePtrStack<AptValue>
    void PopAndPush(const int nItems, T *element)
    {
#line 201
        APT_ASSERT(nItems >= 0);
        if (m_nElements < nItems)
        {
#line 205
            APT_ASSERT(false && "[APT] Error, Popping more elements than the stack contains. Please contact the Apt Team for Support.");
        }
        else
        {
            // Add the reference first: the element may be one of those popped.
            ((AptValue *)element)->AddRef();
            for (int iLoop = 1; iLoop <= nItems; iLoop++)
            {
                ((AptValue *)m_aElements[m_nElements - iLoop])->Release();
            }
            m_aElements[m_nElements - nItems] = element;
            m_nElements = m_nElements - nItems + 1;
        }
    }

    /// Pops and releases \a nItems elements; nothing for zero or a negative count.
    // 0x839F13D0: AptBasePtrStack<AptValue>
    void SafePop(const int nItems)
    {
        if (nItems <= 0)
        {
            return;
        }

        if (m_nElements < nItems)
        {
#line 240
            APT_ASSERT(false && "[APT] Error, Popping more elements than the stack contains. Please contact the Apt Team for Support.");
        }
        else
        {
            for (int iLoop = 1; iLoop <= nItems; iLoop++)
            {
                ((AptValue *)m_aElements[m_nElements - iLoop])->Release();
            }
            m_nElements -= nItems;
        }
    }

    // 0x839FC298: AptBasePtrStack<AptValue>
    T *Top()
    {
        return At(0);
    }

    /// \return  The element \a nPos below the top (0: the top).
    // 0x839F1478: AptBasePtrStack<AptValue>
    T *At(const int nPos) const
    {
#line 266
        APT_ASSERT(m_nElements - nPos > 0);
        return m_aElements[m_nElements - nPos - 1];
    }

    /// Pops the top element and returns it, without releasing it (the caller takes the reference).
    // 0x839F14F8: AptBasePtrStack<AptValue>
    T *GetPop()
    {
#line 272
        APT_ASSERT(GetSize() >= 1);
        return m_aElements[--m_nElements];
    }
};

#endif // APT__APTBASEPTRSTACK_H
