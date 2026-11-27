// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Exception handling class to help in passing exceptions up through try / catch blocks.

#include "rw/core/debug/exception.h"
#include "rw/core/memory/memoryfunctions.h"

#include <stdio.h>
#include <string.h>

namespace rw
{

// ***********************************************************************************************************
//                                              rw::Exception CLASS
// ***********************************************************************************************************

/**
Construct an instance of an Exception object with a "Message" pointer, a "File" pointer, a line number and a
"Function" pointer.
\param msg message describing the exceptional circumstance
\param file source file where exception occurred
\param line line in source file where exception occurred
\param func name of function in which exception occurred
*/
// 0x833BB6B8
#line 53
Exception::Exception(const char *msg, const char *file,
                     const unsigned int line, const char *func) throw()
    : m_pMsg(0), m_pFile(0), m_pFunc(0), m_Line((int)line), m_pWhere(0)
{
    // The exception keeps its own copies of the strings.

    m_pMsg = static_cast<char*>(RwMalloc(strlen(msg) + 1));
    strcpy(m_pMsg, msg);

    m_pFile = static_cast<char*>(RwMalloc(strlen(file) + 1));
    strcpy(m_pFile, file);

    m_pFunc = static_cast<char*>(RwMalloc(strlen(func) + 1));
    strcpy(m_pFunc, func);
}

/**
Destroy an instance of an exception object.
*/
// 0x833BB830
#line 74
Exception::~Exception() throw()
{
    if (m_pWhere != 0)
    {
        RwFree(m_pWhere);
    }

    if (m_pMsg != 0)
    {
        RwFree(m_pMsg);
    }

    if (m_pFile != 0)
    {
        RwFree(m_pFile);
    }

    if (m_pFunc != 0)
    {
        RwFree(m_pFunc);
    }
}

/**
Copy constructor for Exception class.

\param _Right Reference to an Exception.
*/
// 0x833BB8D8
#line 106
Exception::Exception(const Exception& _Right) throw() :
    m_pMsg(0), m_pFile(0), m_pFunc(0), m_Line(0), m_pWhere(0)
{
    // A deep copy: each string of _Right is duplicated (m_pWhere is built again by Where).

    m_pMsg = static_cast<char*>(RwMalloc(strlen(_Right.m_pMsg) + 1));
    strcpy(m_pMsg, _Right.m_pMsg);

    m_pFile = static_cast<char*>(RwMalloc(strlen(_Right.m_pFile) + 1));
    strcpy(m_pFile, _Right.m_pFile);

    m_pFunc = static_cast<char*>(RwMalloc(strlen(_Right.m_pFunc) + 1));
    strcpy(m_pFunc, _Right.m_pFunc);

    m_Line = _Right.m_Line;
}

/**
Copy operator for Exception class.

\param _Right Reference to an Exception.
\return A reference to an Exception.
*/
// 0x833BBA48
#line 131
Exception&
Exception::operator=(const Exception& _Right) throw()
{
    // Each old string is freed and replaced by a copy of _Right's; m_pWhere is kept.

    if (m_pMsg) RwFree(m_pMsg);

    m_pMsg = static_cast<char*>(RwMalloc(strlen(_Right.m_pMsg) + 1));
    strcpy(m_pMsg, _Right.m_pMsg);

    if (m_pFile) RwFree(m_pFile);

    m_pFile = static_cast<char*>(RwMalloc(strlen(_Right.m_pFile) + 1));
    strcpy(m_pFile, _Right.m_pFile);

    if (m_pFunc) RwFree(m_pFunc);

    m_pFunc = static_cast<char*>(RwMalloc(strlen(_Right.m_pFunc) + 1));
    strcpy(m_pFunc, _Right.m_pFunc);

    m_Line = _Right.m_Line;

    return *this;
}

/**
Return a string describing the "Message" associated with an Exception object.
*/
// 0x833BBBE0
#line 159
const char *
Exception::What() const throw()
{
    if (m_pMsg)
    {
        return m_pMsg;
    }

    return "Exception: Unknown Error.";
}

/**
Return a string describing whereabouts in the source code an Exception object was generated.
*/
// 0x833BBBF8
#line 175
const char *
Exception::Where() throw()
{
    unsigned int size;

    // "<file> (<line>) <function>": 32 characters leave room for the line number, the
    // separators and the terminator.
    size = strlen(m_pFile) + 32 + strlen(m_pFunc);

    if (m_pWhere != 0)
    {
        RwFree(m_pWhere);
    }

    m_pWhere = static_cast<char *> (RwMalloc(size));

    sprintf(m_pWhere, "%s (%d) %s", m_pFile, m_Line, m_pFunc);

    return m_pWhere;
}

} // namespace rw
