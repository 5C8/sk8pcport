// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::PresenceStack: the stack of rich presence requests; the topmost valid one is sent to
/// the PresenceManager.

#include "netpresencestack.h"

#include "NetUtil.h"

namespace Sk8 {
namespace Net {

/// Lists the presence stack in the Plasma channel on every update.
static cVarBoolRef kbDebugPresenceStack("Net", "kbDebugPresenceStack", "Debug Presence Stack", false, NULL);

/**
  \brief Makes a handle that has no presence yet (not valid until SetPresence).
  \param debugName  Name listed by the debug output of the stack.
*/
// 0x82CECC30
PresenceHandleImpl::PresenceHandleImpl(const char *debugName)
    : mValid(false), mName(debugName), mPresence(NP_InMainMenu)
{
}

/**
  \brief Sets the presence and makes the handle valid.
  \param presence  The presence to show.
*/
// 0x82CECCC8
void PresenceHandleImpl::SetPresence(NetPresence presence)
{
    mPresence = presence;
    mValid = true;
}

/**
  \brief Sends the presence with the current district to the manager when the handle is valid.
  \param manager  The presence manager.
  \return         Whether the handle is valid (the presence was sent).
*/
// 0x82CF5680
bool PresenceHandleImpl::Commit(PresenceManager &manager)
{
    if (mValid)
        manager.SetPresence(mPresence, GetCurrentDistrict());

    return mValid;
}

/**
  \brief The debug name of the handle.
*/
// 0x82CECCE0
const char *PresenceHandleImpl::GetName() const
{
    return mName.c_str();
}

/**
  \brief Makes an empty stack; the first Update commits at once.
  \param manager     The presence manager the presences go to.
  \param updateRate  Seconds between two commits.
*/
// 0x82CE6378
PresenceStack::PresenceStack(PresenceManager &manager, float updateRate)
    : mManager(manager), mUpdateRate(updateRate), mAccumTime(updateRate), mDirty(false)
{
}

// 0x82CE1B18
PresenceStack::~PresenceStack()
{
}

/**
  \brief Every mUpdateRate seconds, or at once after a Push: drops the handles nobody else holds
         and commits the topmost handle that has a valid presence.
  \param dT  Seconds since the last update.
*/
// 0x82CF56F0
// (#line: body from line 76 as in the original file; the prints report lines 86, 90 and 92.)
void PresenceStack::Update(float dT)
#line 76
{
    mAccumTime += dT;

    if (mAccumTime >= mUpdateRate || mDirty)
    {
        // A handle only the stack still holds was released by its owner.
        mHandles.erase(eastl::remove_if(mHandles.begin(), mHandles.end(), IsUnique()), mHandles.end());

        if (kbDebugPresenceStack)
        {
            XCORE_PRINT("Plasma", "=== PresenceStack Top=== \n");
            for (PresenceHandles::reverse_iterator it = mHandles.rbegin(); it != mHandles.rend(); ++it)
            {
                // topmost first
                XCORE_PRINT("Plasma", "     %s\n", (*it)->GetName());
            }
            XCORE_PRINT("Plasma", "=== PresenceStack End=== \n");
        }

        for (PresenceHandles::reverse_iterator it = mHandles.rbegin(); it != mHandles.rend(); ++it)
        {
            if ((*it)->Commit(mManager))
                break;
        }

        mDirty = false;
        mAccumTime = 0.0f;
    }
}

/**
  \brief Pushes a new handle on top of the stack; the stack keeps it until the caller lets go.
  \param debugName  Name listed by the debug output.
  \return           The new handle (set its presence with SetPresence).
*/
// 0x82CF7530
Ptr<IPresenceHandle> PresenceStack::Push(const char *debugName)
{
    Ptr<IPresenceHandle> handle(new ("PresenceHandleImpl") PresenceHandleImpl(debugName));
    mHandles.push_back(handle);
    mDirty = true;
    return handle;
}

} // namespace Net
} // namespace Sk8
