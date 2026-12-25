// port/online/game/gamenetwork.cpp - the network of an online game (online_hooks.h, docs/online/README.md).
//
// The original's online games run a lockstep (Net::OnlineNetwork): every console simulates every skater from the
// players' commands, which the reset server collects and hands out a frame at a time. The PC's do not: each console
// runs its own ticks at once, as an offline game does, with its own skater's commands.

#include "online_hooks.h"

#include "interfaces/inetwork.h"
#include "input/inputsk8.h"

namespace Sk8Online {

namespace {

class GameNetwork : public Sk8::INetwork
{
public:
    GameNetwork() : mValidCommands(false) {}

    virtual void Update() {}

    virtual void Input(Sk8::Input::InputSK8 *) {}

    virtual bool SendCommands(unsigned int, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands)
    {
        if (mValidCommands)
            return false;
        mCommands = commands;
        mValidCommands = true;
        return true;
    }

    virtual bool GetCommands(unsigned int, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands, bool)
    {
        if (!mValidCommands)
            return false;
        commands = mCommands;
        mValidCommands = false;
        return true;
    }

    virtual void OnSimulate(unsigned int) {}

    virtual bool HasUpdate() const { return mValidCommands; }

    virtual bool IsInSync() const { return true; }

    virtual void OnReset()
    {
        mValidCommands = false;
        mCommands.clear();
    }

private:
    eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> mCommands;
    bool mValidCommands;
};

} // namespace

Sk8::INetwork *CreateGameNetwork(int)
{
    return new (kMemCategory_Online, "Online::GameNetwork", EA::Allocator::MEM_PERM) GameNetwork;
}

} // namespace Sk8Online
