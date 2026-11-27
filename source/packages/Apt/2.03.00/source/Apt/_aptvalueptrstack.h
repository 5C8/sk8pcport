// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValuePtrStack: the small fixed-size value stacks of Apt's action interpreter (with, set
/// target, this and created-object stacks).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its asserts name
/// _AptValuePtrStack.h and pass the lines the #line directives restore), the Skate 2 PDB
/// (Apt 2.07.01) and the Apt 3.02.02 _AptValuePtrStack.h (which later moved it onto eastl).

#ifndef APT__APTVALUEPTRSTACK_H
#define APT__APTVALUEPTRSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"

/**
  \brief Stack of T pointers with a fixed size (m_nSize), allocated from the non-GC pool.

  T is the pointed-to type (AptValuePtrStack<AptValue> holds AptValue *); push adds a reference to
  the element, pop releases it.
*/
template <class T>
class AptValuePtrStack
{
    int m_nElements;
    int m_nSize;
    T **m_aElements;

public:
    /**
      \brief Makes the stack and allocates its elements.
      \param _nSize  The most elements the stack can hold.
    */
    // 0x83A00D80: AptValuePtrStack<AptValue>
    AptValuePtrStack(int _nSize)
        : m_nElements(0),
          m_nSize(_nSize),
          m_aElements(NULL)
    {
#line 66
        APT_ASSERT(_nSize > 0);
        m_aElements = (T **)gpNonGCPoolManager->SizeVerifyAllocate(_nSize * sizeof(T *));
#line 70
        APT_ASSERT(m_aElements != NULL);
    }

    // 0x839F1570: AptValuePtrStack<AptValue>
    AptValuePtrStack()
        : m_nElements(0),
          m_nSize(0),
          m_aElements(NULL)
    {
    }

    // 0x83A00E20: AptValuePtrStack<AptValue>
    ~AptValuePtrStack()
    {
        if (m_aElements)
        {
#line 82
            APT_ASSERT(gAptFuncs.pfnMemFreeSize);
            gpNonGCPoolManager->SizeVerifyDeallocate(m_aElements, m_nSize * sizeof(T *));
        }
    }

    /**
      \brief Allocates the elements.
      \param _nSize  The most elements the stack can hold.
    */
    // 0x83A00EC8: AptValuePtrStack<AptValue>
    void init(int _nSize)
    {
#line 89
        APT_ASSERT(m_nSize == 0);
        m_nSize = _nSize;
        m_aElements = (T **)gpNonGCPoolManager->SizeVerifyAllocate(m_nSize * sizeof(T *));
#line 94
        APT_ASSERT(m_aElements != NULL);
    }

    /// Frees the elements; init may be called again.
    // 0x83A00F58: AptValuePtrStack<AptValue>
    void shutdown()
    {
        if (m_aElements)
        {
            gpNonGCPoolManager->SizeVerifyDeallocate(m_aElements, m_nSize * sizeof(T *));
        }
        m_nSize = 0;
        m_nElements = 0;
        m_aElements = NULL;
    }

    // not in the binary
    int capacity()
    {
        return m_nSize;
    }

    // 0x839F1588: AptValuePtrStack<AptValue>
    int size()
    {
        return m_nElements;
    }

    /// Pushes \a element and adds a reference to it.
    // 0x839F1590: AptValuePtrStack<AptValue>
    void push(T *element)
    {
#line 118
        APT_ASSERT(m_nElements < m_nSize);
        m_aElements[m_nElements++] = element;
        ((AptValue *)element)->AddRef();
    }

    /// Pops the top element and releases it.
    // 0x839F1630: AptValuePtrStack<AptValue>
    void pop()
    {
#line 125
        APT_ASSERT(size() > 0);
        ((AptValue *)m_aElements[m_nElements - 1])->Release();
        --m_nElements;
    }

    // 0x839FC2A0: AptValuePtrStack<AptValue>
    T *top()
    {
        return at(0);
    }

    /// \return  The element \a nPos below the top (0: the top).
    // 0x839F16C0: AptValuePtrStack<AptValue>
    T *at(int nPos)
    {
#line 137
        APT_ASSERT(m_nElements - nPos > 0);
        return m_aElements[m_nElements - nPos - 1];
    }

    /// Replaces the element \a nPos below the top (reference counts are left alone).
    // 0x839F1740: AptValuePtrStack<AptValue>
    void SetAt(int nPos, T *element)
    {
#line 143
        APT_ASSERT(m_nElements - nPos > 0);
        if (element != m_aElements[m_nElements - nPos - 1])
        {
            m_aElements[m_nElements - nPos - 1] = element;
        }
    }
};

#endif // APT__APTVALUEPTRSTACK_H
