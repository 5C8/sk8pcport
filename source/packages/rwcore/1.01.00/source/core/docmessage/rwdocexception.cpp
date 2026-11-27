// (c) Electronic Arts. All Rights Reserved.

/// \file
/// An exception that is internationalized and managed by the docs team.

#include "rw/core/docmessage/docexception.h"

#include "rw/core/docmessage/docexception.h"

namespace rw
{

// ***********************************************************************************************************
// Local Functions

namespace
{

/**
\internal The default 'throw' function. This build has no exceptions (RWEXCEPTION is not defined), so
it does nothing.
*/
// 0x833BC088
#line 46
void
DefaultThrow(const char * /*file*/,
             const char * /*function*/,
             unsigned int /*line*/,
             unsigned int /*messageId*/,
             const char * /*format*/,
             va_list /*args*/)
{
}

} // namespace

// ***********************************************************************************************************
// Statics

/*static*/ ThrowDocExceptionCallBack ThrowDocException::m_messageHandler = DefaultThrow;


// ***********************************************************************************************************
// Class Member Functions

/**
Passes the message to the current callback (DefaultThrow unless one was set), if there is one, with the
file, function and line this object was constructed with.

\param messageId Internationalized message identifier.
\param format printf style format of the default message, followed by its arguments.
*/
// 0x833BC090
#line 75
void
ThrowDocException::Throw(unsigned int messageId, const char *format, ...)
{
    va_list args;

    if((ThrowDocExceptionCallBack)NULL != m_messageHandler)
    {
        va_start(args, format);
        (*m_messageHandler)(m_file, m_function, m_line, messageId, format, args);
        va_end(args);
    }
}

/**
Construction

\param messageId Internationalized message identifier.
\param msg Default message. Used if no internationalizeable message is found.
\param file Source file that the exception was thrown from.
\param line Line number that the exception was thwown from.
\param func Function that the exception was thrown from.
*/
// 0x833BC100
#line 101
DocException::DocException(unsigned int messageId,
                           const char *msg,
                           const char *file,
                           const unsigned int line,
                           const char *func) throw()
            : Exception(msg, file, line, func), m_messageId(messageId)
{
}

/**
Copy construction
*/
// 0x833BC168
#line 116
DocException::DocException(const DocException &source) throw()
            : Exception(source), m_messageId(source.m_messageId)
{
}


/**
Assignment
*/
// 0x833BC1B8
#line 128
DocException&
DocException::operator = (const DocException &other) throw()
{
    // use the Exception class copy functionality
    *static_cast<Exception*>(this) = *static_cast<const Exception*>(&other);

    // copy my stuff
    m_messageId = other.m_messageId;

    return *this;
}

} // namespace rw
