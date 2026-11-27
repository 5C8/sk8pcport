// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Debug::Manager: the debug text overlay, and the game's build date and version.

#ifndef DEBUG_MANAGER_H
#define DEBUG_MANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/list.h"
#include "interfaces/irenderobject.h"
#include "eathread/eathread_mutex.h"

namespace Sk8 {

class DebugStringRef;

namespace Render {
namespace Debug {

class DebugString;

} // namespace Debug
} // namespace Render

namespace Debug {

/// Render object that draws debug text: strings are queued as DebugString objects
/// (AquireTextString / ReleaseTextString) and drawn by Draw, one line under the other from a
/// fixed screen position; the list is guarded by mMutex.
class DebugTextManager : public Sk8::Render::IRenderObject
{
    // DebugStringRef is the only caller of the protected AquireTextString / ReleaseTextString.
    friend class Sk8::DebugStringRef;

    typedef eastl::list<Sk8::Render::Debug::DebugString *,eastl::allocator> DebugStringListType;
protected:
    eastl::list<Sk8::Render::Debug::DebugString *,eastl::allocator> mTextStrings;
    EA::Thread::Mutex mMutex;

    Sk8::Render::Debug::DebugString *AquireTextString(const char *const s);

    void ReleaseTextString(Sk8::Render::Debug::DebugString *dbstr);

    virtual void Draw();
};

/// The game's debug manager: a DebugTextManager that Init adds to the render scene graph.
/// (Purge adds it again instead of removing it, as the binary does.)
class Manager : public DebugTextManager
{
public:
    // 0x82C05CA0
    virtual ~Manager()
    {
    }

    void Init();

    void Purge();

protected:
    virtual void Draw();
};

} // namespace Debug

const char *GetGameBuildDate();

const char *GetGameVersionString();

unsigned int GetGameVersionNumber();

} // namespace Sk8

extern const char *kBuildDate;
extern const char *kszChangeListVersion;

#endif // DEBUG_MANAGER_H
