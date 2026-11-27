// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::OfflineNetwork: the single-player INetwork, which hands each frame's sent commands
/// straight back.

#include "netofflinenetwork.h"

#include "input/inputsk8.h"

namespace Sk8 {
namespace Net {

/**
  \brief Makes the offline network with no commands pending.
*/
// 0x82CE1218
OfflineNetwork::OfflineNetwork()
: mValidCommands(false)
{
}

/**
  \brief Offline play takes no network input.
  \param input  Unused.
*/
// 0x82CC1780
void OfflineNetwork::Input(Sk8::Input::InputSK8 *input)
{
}

/**
  \brief Whether sent commands are waiting for GetCommands.
  \return  True if commands are pending.
*/
// 0x82CC1788
bool OfflineNetwork::HasUpdate() const
{
    return mValidCommands;
}

/**
  \brief Keeps a frame's commands for the next GetCommands; only one frame can be pending.
  \param formal    The frame (unused).
  \param commands  The frame's commands.
  \return          False if the previous frame's commands were not taken yet.
*/
// 0x82CFB408
bool OfflineNetwork::SendCommands(unsigned int formal, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands)
{
    if (mValidCommands)
    {
        return false;
    }

    mCommands = commands;
    mValidCommands = true;
    return true;
}

/**
  \brief Hands back the pending commands.
  \param frame         The simulation frame (unused).
  \param commands      Receives the commands (replaced).
  \param visualUpdate  Unused.
  \return              True if commands were pending.
*/
// 0x82CFB4A8
bool OfflineNetwork::GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands, bool visualUpdate)
{
    if (mValidCommands)
    {
        commands = mCommands;
        mValidCommands = false;
        return true;
    }

    return false;
}

/**
  \brief Nothing to do: GetCommands already consumed the commands.
  \param frame  Unused.
*/
// 0x82CC1798
void OfflineNetwork::OnSimulate(unsigned int frame)
{
}

/**
  \brief Drops the pending commands.
*/
// 0x82CD7C10
void OfflineNetwork::OnReset()
{
    mValidCommands = false;
    mCommands.clear();
}

} // namespace Net
} // namespace Sk8
