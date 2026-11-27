// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::UserMusicArbiter: the user music arbiter plug-in's run-time description, the Xbox 360 guide
/// notification listener and creation (the processing is in usermusicarbiterprocess.cpp, the tool-side description in
/// usermusicarbitertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name and the functions' order come from the Skate 2 PDB (rwaudiocore 4.04.00, usermusicarbiter.cpp:97-
/// 121); EAAudioCore's usermusicarbiter_deprecated.cpp has only the platform-neutral stubs. The descriptions are the
/// binary's data (.data 0x8447C5CC-0x8447C603). mPreviousTitleHasControl (initially 1) sits in the binary's .data
/// among the 9\ generic players' data (0x844755A6, a padding byte after layer3samplerate), its definition here is
/// UNPROVEN; mNotificationListener is in .bss.

#include <xtl.h>
#include <xmp.h>
#include "rw/audio/core/plugins/usermusicarbiter.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Whether the title (not the user's music) had control of the playback in the last frame.
unsigned char UserMusicArbiter::mPreviousTitleHasControl = 1;

/// Listener for the guide's music player (XMP) notifications, created with the first GetPlugInDescRunTime.
void *UserMusicArbiter::mNotificationListener;

/// Channel configurations: any standard input, the same number of output channels.
ChannelMapPair UserMusicArbiter::sChannelMaps[] =
{
    { CHANNELMAPVALUE_STANDARD, CHANNELMAPVALUE_SAMEASINPUT },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time description of the plug-in type (no attributes or events).
PlugInDescRunTime UserMusicArbiter::sPlugInDescRunTime =
{
    "UserMusicArbiter",
    UserMusicArbiter::GetSize,
    UserMusicArbiter::CreateInstance,
    NULL,                   // no pre-process
    UserMusicArbiter::Process,
    UserMusicArbiter::sChannelMaps,
    NULL,                   // no parameters
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    UserMusicArbiter::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    0,                      // attributes
    0,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn). The first call
  creates the listener for the music player notifications and takes whether the title has control of the playback.
  \return  The description.
*/
// 0x83163078
PlugInDescRunTime *UserMusicArbiter::GetPlugInDescRunTime()
{
    if (!mNotificationListener)
    {
        mNotificationListener = XNotifyCreateListener(XNOTIFY_XMP);

        BOOL titleHasControl;
        XMPTitleHasPlaybackControl(&titleHasControl);
        mPreviousTitleHasControl = titleHasControl != 0;
    }

    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a user music arbiter (no state of its own).
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83183D50
bool UserMusicArbiter::CreateInstance(PlugIn *pPlugIn, void *)
{
    UserMusicArbiter *pThis = static_cast<UserMusicArbiter *>(pPlugIn);
    Initialize(pThis, 0);
    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
