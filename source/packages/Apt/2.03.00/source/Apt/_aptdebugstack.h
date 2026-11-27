// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptDebugStack: the fixed-capacity stack of owned pointers that holds the action interpreter's
/// debug call stack.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (its asserts name
/// _AptDebugStack.h and pass the lines the #line directives restore) and the Apt 3.02.02
/// _AptDebugStack.h, which has the same code on the same lines.

#ifndef APT__APTDEBUGSTACK_H
#define APT__APTDEBUGSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "AptValue/AptValue.h"

/**
  \brief Stack of T pointers with a fixed capacity, allocated through the game's pfnMemAlloc.

  The stack owns its elements: Pop deletes the top one. Only a debug aid (the action script call
  stack the debugger shows).
*/
template <class T>
class AptDebugStack
{
public:
    // 0x839F17B8: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    AptDebugStack()
        : m_nElements(0),
          m_nCapacity(0),
          m_aElements(NULL)
    {
    }

    // not in the binary
    AptDebugStack(const int nCapacity)
        : m_nElements(0),
          m_nCapacity(nCapacity)
    {
#line 48
        APT_ASSERT(nCapacity > 0);
        APT_ASSERT(gAptFuncs.pfnMemAlloc);
        m_aElements = (T **)gAptFuncs.pfnMemAlloc(nCapacity * sizeof(T *));
#line 55
        APT_ASSERT(m_aElements != NULL);
    }

    /// Frees the elements (the stack must be empty).
    // 0x839F17D0: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    ~AptDebugStack()
    {
#line 60
        APT_ASSERT(m_nElements == 0);
        if (m_aElements)
        {
#line 63
            APT_ASSERT(gAptFuncs.pfnMemFreeSize);
            gAptFuncs.pfnMemFreeSize(m_aElements, m_nCapacity * sizeof(T *));
        }
    }

    /**
      \brief Allocates the elements.
      \param nCapacity  The most elements the stack can hold.
    */
    // 0x839F1870: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    void Init(const int nCapacity)
    {
#line 70
        APT_ASSERT(m_nCapacity == 0);
        m_nCapacity = nCapacity;
#line 72
        APT_ASSERT(gAptFuncs.pfnMemAlloc);
        m_aElements = (T **)gAptFuncs.pfnMemAlloc(m_nCapacity * sizeof(T *));
#line 78
        APT_ASSERT(m_aElements != NULL);
    }

    /// Frees the elements (the stack must be empty); Init may be called again.
    // 0x839F1930: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    void Shutdown()
    {
#line 83
        APT_ASSERT(m_nElements == 0);
        if (m_aElements)
        {
#line 86
            APT_ASSERT(gAptFuncs.pfnMemFreeSize);
            gAptFuncs.pfnMemFreeSize(m_aElements, m_nCapacity * sizeof(T *));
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

    // 0x839F19E0: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    int GetSize() const
    {
        return m_nElements;
    }

    /// Pushes \a element; the stack owns it from now on.
    // 0x839F19E8: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    void Push(T *element)
    {
#line 106
        APT_ASSERT(m_nElements < m_nCapacity);
        m_aElements[m_nElements++] = element;
    }

    /// Pops and deletes the top element.
    // 0x83A14CF8: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    void Pop()
    {
        --m_nElements;
        delete m_aElements[m_nElements];
        m_aElements[m_nElements] = NULL;
    }

    // not in the binary
    void Pop(const int nItems)
    {
#line 119
        APT_ASSERT(GetSize() >= nItems);
        APT_ASSERT(nItems >= 0);
        for (int iLoop = 1; iLoop <= nItems; iLoop++)
        {
            Pop();
        }
    }

    // not in the binary
    T *Top()
    {
        return At(0);
    }

    /// \return  The element \a nPos below the top (0: the top).
    // 0x839F1A70: AptDebugStack<AptActionInterpreter::DebugCallStackInfo_t>
    T *At(const int nPos) const
    {
#line 134
        APT_ASSERT(m_nElements - nPos > 0);
        return m_aElements[m_nElements - nPos - 1];
    }

    // not in the binary
    T *GetPop()
    {
#line 140
        APT_ASSERT(GetSize() >= 1);
        return m_aElements[--m_nElements];
    }

private:
    int m_nElements;
    int m_nCapacity;
    T **m_aElements;
};

#endif // APT__APTDEBUGSTACK_H
