// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::MemcardMessage: packed copies of a memory card dialog's message and button texts.
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"

#include "Localizer/localizer.hpp"
#include "coreallocator/icoreallocator_interface.h"
#include "scaffold/core/memory/memcategories.h"
#include "xcore/impl/memory.h"

namespace EA {
namespace Memcard {

/**
  \brief Converts the dialog's UCS-2 message and button texts to packed text in newly allocated buffers.
  \param pMsg         Message text (at most 200 characters are kept).
  \param nButtons     Number of buttons.
  \param pButtonMsgs  Text of each button (at most 50 characters each are kept).
*/
// 0x838E19D0
MemcardMessage::MemcardMessage(const unsigned short *pMsg, unsigned int nButtons, unsigned short **pButtonMsgs)
    : mnButtons(nButtons), mpMsg(NULL), mpButtonMsgs(NULL)
{
    mnButtons = nButtons;
    mpMsg = new (kMemCategory_Memcard, "MemcardMessage mpMsg", EA::Allocator::MEM_PERM) char[200];
    EA::Localizer::LocalizerManager::UCS2ToPacked(mpMsg, 200, pMsg);

    if (nButtons > 0)
    {
        mpButtonMsgs = new (kMemCategory_Memcard, "MemcardMessage mpButtonMsgs", EA::Allocator::MEM_PERM) char *[nButtons];
        for (unsigned int i = 0; i < nButtons; ++i)
        {
            mpButtonMsgs[i] = new (kMemCategory_Memcard, "MemcardMessage mpButtonMsgs[]", EA::Allocator::MEM_PERM) char[50];
            EA::Localizer::LocalizerManager::UCS2ToPacked(mpButtonMsgs[i], 50, pButtonMsgs[i]);
        }
    }
}

/**
  \brief Frees the message and button texts.
*/
// 0x838E1B78
MemcardMessage::~MemcardMessage()
{
    // The binary frees the text buffers with scalar delete, the button array with delete[].
    if (mpMsg != NULL)
        delete mpMsg;
    for (unsigned char i = 0; i < mnButtons; ++i)
    {
        if (mpButtonMsgs[i] != NULL)
            delete mpButtonMsgs[i];
    }

    delete[] mpButtonMsgs;
}

} // namespace Memcard
} // namespace EA
