// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PauseMan: the stack of pause states; the state on top owns the pause and its flag table entry says
/// which systems pause.

#include "pauseman.h"

#include "command/commanddata.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/renderman.h"
#include "render/RenderView.h"

/// The systems each pause state (ePauseState order) pauses: everything except the flags it lets run
/// (the front end's Apt movies, video encoding, the data system restore, ...).
static const unsigned int kFlagsTable[22] = {
    Sk8::kPAUSE_FLAG_NONE,                                                                                      // INIT
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING),                                 // CAC_FLOW
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // MENUSYS
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING),                                 // FRONTEND
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_SIM | Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_DATASYSRESTORE),      // WORLDPREPARE
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_CHALLENGE | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // CHALLENGE
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // MANUALCAM
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_CHALLENGE | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // REPLAY
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // SHOTEDIT
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // SINGLESTEP
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING),                                 // FOCUSSTALLED
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_CHALLENGE | Sk8::kPAUSE_FLAG_ENCODING),     // NIS
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_CHALLENGE | Sk8::kPAUSE_FLAG_ENCODING),     // ONLINE
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING),                                 // CAREER_INTRO
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING),                                 // GAMELOAD
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING),                                 // GAMEUNLOAD
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // CONTROLLERPULLED
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING | Sk8::kPAUSE_FLAG_DATASYSRESTORE),  // PROGRESSION_FLOW
    Sk8::kPAUSE_FLAG_ALL & ~Sk8::kPAUSE_FLAG_APT,                                                               // SYSTEM_INTERUPT
    Sk8::kPAUSE_FLAG_NONE,                                                                                      // TRANSITIONMANAGER
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING),                                 // QUICKLOAD
    Sk8::kPAUSE_FLAG_ALL & ~(Sk8::kPAUSE_FLAG_APT | Sk8::kPAUSE_FLAG_ENCODING)                                  // REPLAYLOAD
};

namespace Sk8 {

/** \brief Makes the pause manager with the INIT state (which pauses nothing) on the stack and no flag
    ignored. */
// 0x82C16E58
#line 20
PauseMan::PauseMan() : mFlags(0), mMask(0xFFFFFFFF)
{
    Push(kPAUSE_STATE_INIT);
}

/**
  \brief Pushes a pause state: it owns the pause until it is pulled.
  \param state  The pause state.
*/
// 0x82C10660
#line 27
void PauseMan::Push(ePauseState state)
{
    EA::Thread::AutoSpinLock lock(mMutex);
    XCORE_ASSERT(mStack.size() < mStack.capacity() - 1);
    mStack.push_back(state);
    mFlags = kFlagsTable[mStack.back()];
}

/** \brief Empties the stack down to the INIT state. */
// 0x82C10778
#line 37
void PauseMan::Clear()
{
    EA::Thread::AutoSpinLock lock(mMutex);

    mStack.clear();
    Push(kPAUSE_STATE_INIT);
}

/**
  \brief Pulls a pause state (every entry of it, wherever it is on the stack); the new top owns the pause.
  \param state  The pause state.
*/
// 0x82C09030
#line 46
void PauseMan::Pull(ePauseState state)
{
    EA::Thread::AutoSpinLock lock(mMutex);
    mStack.erase(eastl::remove(mStack.begin(), mStack.end(), state), mStack.end());
    mFlags = !mStack.empty() ? kFlagsTable[mStack.back()] : 0;
}

/// Names of the pause states (ePauseState order), for debug output.
const char *kPauseStateNames[22] = {
    "INIT",
    "CAC_FLOW",
    "MENUSYS",
    "FRONTEND",
    "WORLDPREPARE",
    "CHALLENGE",
    "MANUALCAM",
    "REPLAY",
    "SHOTEDIT",
    "SINGLESTEP",
    "FOCUSSTALLED",
    "NIS",
    "ONLINE",
    "CAREER_INTRO",
    "GAMELOAD",
    "GAMEUNLOAD",
    "CONTROLLERPULLED",
    "PROGRESSION_FLOW",
    "SYSTEM_INTERUPT",
    "TRANSITIONMANAGER",
    "QUICKLOAD",
    "REPLAYLOAD"
};

/** \brief Prints the pause state stack (bottom first) on the screen, in yellow. */
// 0x82C03B38
#line 63
void PauseMan::DebugRender()
{
    EA::Thread::AutoSpinLock lock(mMutex);

    // Screen space text, then back to the camera in use.
    Render::eCAMERAIDX camera = Render::GfxMan->GetCurrentCameraIndex();
    Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);

#line 88
    Render::cFont *font = Render::GfxMan->fontMan->GetDebugFont();
    font->SetDrawShadow(true);
    font->SetColor(xcore::tRGBA::kYellow);
    font->Printf(1000.0f, 550.0f, "PauseMan: Pause States");

    // One line per state, bottom of the stack first.
    unsigned int y = 565;
    for (PauseStateStack::iterator it = mStack.begin(); it != mStack.end(); ++it, y += 15)
        font->Printf(1000.0f, (float)y, "     %s", kPauseStateNames[*it]);

    font->SetDrawShadow(false);
    Render::GfxMan->SetCurrentCameraIndex(camera);
}

} // namespace Sk8
