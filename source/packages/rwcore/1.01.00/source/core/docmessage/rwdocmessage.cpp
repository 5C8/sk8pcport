// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Messages that are internationalized and managed by the docs team: DocMessage::Send hands a
/// message to the handler set with DocMessage::SetTarget, which the doc message data holds.

#include "rw/core/docmessage/docmessage.h"

#include "rw/core/sharedglobal/sharedglobal.h"

// The doc message system is always compiled in here (RenderWare's RWENABLEDOCMESSAGE conditionals
// are left out).

/// The doc message handler a host may supply; this platform has none, so messages go nowhere until
/// DocMessage::SetTarget sets one.
#ifndef rwHOSTSPECIFICDOCMESSAGEHANDLERFN
    #define rwHOSTSPECIFICDOCMESSAGEHANDLERFN NULL
#endif

namespace rw {

/**
  \brief Constructs the doc message data, with the host's handler (none on this platform).
*/
// 0x833BC200
DocMessageData::DocMessageData()
    : m_messageHandler(rwHOSTSPECIFICDOCMESSAGEHANDLERFN)
{
}

/**
  \brief Generates a doc message. This will be internationalized if a translation is available.
  \param messageId  The internationalization identifier of this message.
  \param format     A printf style format, followed by its arguments.
*/
// 0x833CA780
void DocMessage::Send(unsigned int messageId, const char *format, ...)
{
    va_list args;

    // If there is nowhere to send this message, it is not worth processing.
    if ((DocMessageHandlerCallBack)NULL != Data().m_messageHandler)
    {
        va_start(args, format);
        (*Data().m_messageHandler)(m_file, m_line, messageId, format, args);
        va_end(args);
    }
}

/**
  \brief Sets the handler doc messages are sent to.
  \param fn  The handler. This may be NULL.
*/
// 0x833CA828
void DocMessage::SetTarget(DocMessageHandlerCallBack fn)
{
    Data().m_messageHandler = fn;
}

/**
  \brief Gets the doc message system's data (rw::SharedGlobal, which shares the handler between the
         modules of RenderWare's cross builds).
  \return  The data.
*/
// 0x833C1BC0
DocMessageData &DocMessage::Data()
{
    static rw::SharedGlobal<DocMessageData, 0x00000006> sData;

    return sData.Data();
}

} // namespace rw
