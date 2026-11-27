// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Messages that are internationalized and managed by the docs team: a DocMessage passes a message
/// id and its printf-style text, with the file and line that send it, to the handler set with
/// DocMessage::SetTarget.

#ifndef RW_CORE_DOCMESSAGE_DOCMESSAGE_H
#define RW_CORE_DOCMESSAGE_DOCMESSAGE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/core/base/ostypes.h"

#include <stdarg.h>

namespace rw {

/// The handler doc messages go to: the file and line that sent the message, its id, and the
/// printf-style format and arguments of its text.
typedef void (*DocMessageHandlerCallBack)(const char *file,
                                          unsigned int line,
                                          unsigned int messageId,
                                          const char *format,
                                          va_list args);

/// The doc message system's data, shared through rw::SharedGlobal (DocMessage::Data): the handler
/// the messages go to (none until SetTarget sets one).
class DocMessageData
{
public:
    DocMessageHandlerCallBack m_messageHandler;

    DocMessageData();
};

/// A doc message being sent: holds the file and line it comes from (rwDOCMESSAGE passes __FILE__
/// and __LINE__); Send hands the message to the handler.
class DocMessage
{
    const char *m_file;
    const unsigned int m_line;

public:
    DocMessage(const char *file, unsigned int line)
        : m_file(file),
          m_line(line)
    {
    }

private:
    // Not to be used: a doc message needs the file and line it comes from.
    DocMessage()
        : m_file(0),
          m_line(0)
    {
    }

    DocMessage &operator=(const DocMessage & /* other */)
    {
        return *this;
    }

public:
    void Send(unsigned int messageId, const char *format, ...);

    static void SetTarget(DocMessageHandlerCallBack callback);

    static DocMessageData &Data();
};

/// Sends a doc message from this file and line: rwDOCMESSAGE((messageId, format, ...)).
#define rwDOCMESSAGE(params)    rw::DocMessage(__FILE__, __LINE__).Send params

} // namespace rw

#endif // RW_CORE_DOCMESSAGE_DOCMESSAGE_H
