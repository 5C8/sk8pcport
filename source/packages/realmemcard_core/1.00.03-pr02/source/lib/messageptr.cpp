// (c) Electronic Arts. All Rights Reserved.
/// \file
/// RealmcCore::MessagePtr: the reference-counted pointer to a Message.
/// The library shipped without debug info: rebuilt from the binary (asserts on the binary's lines; names are guesses).
#include "realmemcard_core/messageptr.h"
#include "realmemcard_core/message.h"
#include "eaassert/eaassert.h"
namespace RealmcCore {
/** \brief An empty pointer (to the shared empty message), or a pointer to other; either adds a reference. */
// 0x83A50F80
MessagePtr::MessagePtr()
{
    mpImpl = ObjectManager::GetEmptyMessagePtr().mpImpl;
    EA_ASSERT(mpImpl);
    mpImpl->AddRef();
}
// 0x83A51038
MessagePtr::MessagePtr(const Message *other)
{
    EA_ASSERT(other);
    other->AddRef();
    mpImpl = const_cast<Message *>(other);
}

/** \brief Drop the reference to the message. */
// 0x83A510E8
MessagePtr::~MessagePtr()
{
    mpImpl->Release();
    mpImpl = NULL;
}

/** \brief Another pointer to rhs's message (adds a reference). */
// 0x83A51130
MessagePtr::MessagePtr(const MessagePtr &rhs)
{
    rhs.mpImpl->AddRef();
    mpImpl = rhs.mpImpl;
}

/** \brief Point at rhs's message: release the old one, reference the new one (nothing when they are the same). */
// 0x83A51170
MessagePtr &MessagePtr::operator=(const MessagePtr &rhs)
{
    if (mpImpl != rhs.mpImpl)
    {
        mpImpl->Release();
        mpImpl = rhs.mpImpl;
        mpImpl->AddRef();
    }
    return *this;
}

/** \brief Whether both point at the same message. */
// 0x83A4F350
bool MessagePtr::operator==(const MessagePtr &rhs) const
{
    return mpImpl == rhs.mpImpl;
}

// 0x83A4F368
bool MessagePtr::operator!=(const MessagePtr &rhs) const
{
    return mpImpl != rhs.mpImpl;
}

/** \brief Whether this points at the message rhs. */
// 0x83A4F388
bool MessagePtr::operator==(const Message *rhs) const
{
    return mpImpl == rhs;
}

// 0x83A4F3A0
bool MessagePtr::operator!=(const Message *rhs) const
{
    return mpImpl != rhs;
}

/** \brief The shared empty message pointer (ObjectManager's). */
// 0x83A4F3B8
const MessagePtr &MessagePtr::EMPTY_MESSAGE()
{
    return ObjectManager::GetEmptyMessagePtr();
}

/** \brief Hand the message to a processor. */
// 0x83A4F3C0
void MessagePtr::Apply(IMessageProcessor *mp) const
{
    mpImpl->Apply(mp);
}

} // namespace RealmcCore
