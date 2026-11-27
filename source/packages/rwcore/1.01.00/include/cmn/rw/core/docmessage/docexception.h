// (c) Electronic Arts. All Rights Reserved.

/// \file
/// An exception that is internationalized and managed by the docs team.

#ifndef RW_CORE_DOCMESSAGE_DOCEXCEPTION_H
#define RW_CORE_DOCMESSAGE_DOCEXCEPTION_H
#include "rw/core/base/ostypes.h"
#include "rw/core/debug/debug.h"
#include "rw/core/debug/exception.h"
// (RenderWare includes rw/core/docmessage/docmessage.h here for RWENABLEDOCMESSAGE. The game has
// the doc message system, ThrowDocException::Throw and its handler, so those parts are written
// without the RWENABLEDOCMESSAGE conditionals.)

// ***********************************************************************************************************
// Includes

// ***********************************************************************************************************
// Defines + Enums + Consts

namespace rw
{

// ***********************************************************************************************************
//                                                DocException CLASS
// ***********************************************************************************************************

/// The function ThrowDocException::Throw hands a doc error to (see SetDocExceptionCallBack).
typedef void (*ThrowDocExceptionCallBack)(const char *file,
                                          const char *function,
                                          unsigned int line,
                                          unsigned int messageId,
                                          const char *format,
                                          va_list args);

/// A class that throws DocExceptions: rwDOCTHROWERROR makes one with the location of the error.
class ThrowDocException
{
private:

    static ThrowDocExceptionCallBack m_messageHandler;

    const char *m_file;
    const char *m_function;
    const unsigned int m_line;

    // default constructor is private to appease the compiler but force users
    // to use the appropriate constructor.
    ThrowDocException() : m_file(0), m_function(0), m_line(0) {}
    ThrowDocException & operator=(const ThrowDocException & /*other*/)
    {
        return *this;
    }

public:

    ThrowDocException(const char *file, const char *function, const unsigned int line)
        : m_file(file), m_function(function), m_line(line)
    {
    }


    void
    Throw(unsigned int messageId, const char *format, ...);

    static void
    SetCallBack(ThrowDocExceptionCallBack fn)
    {
        m_messageHandler = fn;
    }
};

/**
An exception that has an internationalized error
*/
class DocException : public Exception
{
public:

    // Construction
    DocException(unsigned int messageId,
                 const char *msg,
                 const char *file = "",
                 const unsigned int line = 0,
                 const char *func = "") throw();

    // Copy construction
    DocException(const DocException &source) throw();

    // assignment
    DocException& operator = (const DocException &other) throw();

    // \return The internationalized error message id.
    unsigned int GetMessageId() const throw()
    {
        return m_messageId;
    }

private:

    // ID of the internationalized error message.
    unsigned int m_messageId;
};

/**
Sets a callback that is used to throw a DocException in rwDOCTHROWERROR. This can be set to NULL. There is a default
implementation of this method that throws a DocException object.
*/
inline void
SetDocExceptionCallBack(ThrowDocExceptionCallBack fn)
{
    ThrowDocException::SetCallBack(fn);
}

/**
Throws an rw::DocException object with the passed in message. The file and line of the
exception are also shown. If exceptions are turned off, this will assert instead.

\param msgArgs a bracketed printf style statement in the form: (messageId, "Error in English %d", someNumber)
where: messageId is he localization identifier, and the rest is a printf style statement for a default error message.
\param "" A printf style statement of the message to display, e.g.
\note e.g. rwDOCTHROWERROR((messageId, "Error in English %d", someNumber));
*/
#ifdef RWEXCEPTION

    #ifdef __FUNCTION__
      #define rwDOCTHROWERROR(msgArgs) \
              rw::ThrowDocException(__FILE__, __FUNCTION__, __LINE__).Throw msgArgs;
    #else  /* __FUNCTION__ */
      #define rwDOCTHROWERROR(msgArgs) \
              rw::ThrowDocException(__FILE__, "", __LINE__).Throw msgArgs;
    #endif /* !__FUNCTION__ */

#else  /* !RWEXCEPTION */

  #define rwDOCTHROWERROR(msgArgs) \
                rwASSERT(FALSE)

#endif /* RWEXCEPTION */

/**
Similar to rwDOCTHROWERROR, but tests to see if the condition is FALSE (ZERO) before firing.
\param condition The condition to test.
\param msgArgs a bracketed printf style statement in the form: (messageId, "Error in English %d", someNumber)
where: messageId is he localization identifier, and the rest is a printf style statement for a default error message.
\note e.g. rwDOCENFORCE(condition, (messageId, "Error in English %d", someNumber));
*/
#ifdef RWEXCEPTION
#define rwDOCENFORCE(condition, msgArgs) if (!(condition)) \
                rwDOCTHROWERROR(msgArgs)
#else
#define rwDOCENFORCE(condition, msgArgs) \
                rwASSERT(condition)
#endif

} // namespace rw

#endif // RW_CORE_DOCMESSAGE_DOCEXCEPTION_H
