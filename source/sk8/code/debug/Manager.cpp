// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The debug manager: on-screen debug text strings, and the game's build date and version.

#include "manager.h"

#include "render/debugobjects.h"
#include "render/renderman.h"
#include "scaffold/core/memory/memcategories.h"

/// The build's date and time (the build machine stamps it).
// 0x8445F064
const char *kBuildDate = "10/10/2007 10:45:15 AM";

/// The Perforce changelist the build was made from.
// 0x8445F068
const char *kszChangeListVersion = "372777";

namespace {

/// Screen position of the first debug text string;
/// each further string is 16 pixels lower.
// (Construction: the dynamic initializer at 0x84142B30.)
rw::math::vpu::Vector2 kTextPosition(900.0f, 56.0f);

}
namespace Sk8 {
namespace Debug {

/** \brief Draws every debug text string, one line below the other. */
// 0x82A26518
void DebugTextManager::Draw()
{
    mMutex.Lock();
    const rw::math::vpu::Vector2 lineStep(0.0f, 16.0f);
    rw::math::vpu::Vector2 pos = kTextPosition;
    for (DebugStringListType::iterator it = mTextStrings.begin(); it != mTextStrings.end(); ++it)
    {
        (*it)->Draw(pos);
        pos += lineStep;
    }
    mMutex.Unlock();
}

/**
  \brief Creates a debug text string and adds it to the strings drawn.
  \param s  The string's text.
  \return   The new string (NULL when out of memory).
*/
// 0x82A2F200
Sk8::Render::Debug::DebugString *DebugTextManager::AquireTextString(const char *const s)
{
    mMutex.Lock();
    Sk8::Render::Debug::DebugString *str = new (kMemCategory_Debug, "DebugString", 1) Sk8::Render::Debug::DebugString(s);
    if (str != NULL)
        mTextStrings.push_back(str);
    mMutex.Unlock();
    return str;
}

/** \brief Removes a string from the strings drawn and destroys it (asserts when it is not one of them). */
// 0x82A2C360
void DebugTextManager::ReleaseTextString(Sk8::Render::Debug::DebugString *dbstr)
{
    mMutex.Lock();
    DebugStringListType::iterator it = eastl::find(mTextStrings.begin(), mTextStrings.end(), dbstr);
    if (it != mTextStrings.end())
    {
        mTextStrings.erase(it);
        delete dbstr;
    }
    else
    {
        XCORE_ASSERT_MSG(false, "Releasing a text string that we don't know about!\n");
    }
    mMutex.Unlock();
}

/** \brief Draws the debug text. */
// 0x82A26608
void Manager::Draw()
{
    DebugTextManager::Draw();
}

/** \brief Adds the manager to the render scene graph. */
// 0x82A19990
void Manager::Init()
{
    Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(this);
}

/** \brief Meant to take the manager out of the scene graph: it adds it again (binary, kept). */
// 0x82A199D8
void Manager::Purge()
{
    Sk8::Render::RenderMan::Get()->TemporaryGetSceneGraph().Add(this);
}

} // namespace Debug

// 0x82A19A20
const char *GetGameBuildDate() { return kBuildDate; }
// 0x82A19A30
const char *GetGameVersionString() { return kszChangeListVersion; }
// 0x82A19A40
unsigned int GetGameVersionNumber() { return 372777; }

} // namespace Sk8
