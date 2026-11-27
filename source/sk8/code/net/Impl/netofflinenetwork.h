// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::OfflineNetwork: the single-player INetwork.

#ifndef NET_IMPL_NETOFFLINENETWORK_H
#define NET_IMPL_NETOFFLINENETWORK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "interfaces/inetwork.h"

namespace Sk8 {
namespace Input {

class InputSK8;

} // namespace Input

namespace Net {

/// The network of offline play: the commands sent for a frame come straight back from GetCommands.
class OfflineNetwork : public Sk8::INetwork
{
    eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> mCommands;
    bool mValidCommands;

public:
    OfflineNetwork();

private:
    // 0x82CE1268
    virtual void Update()
    {
    }

    virtual void Input(Sk8::Input::InputSK8 *input);

    virtual bool SendCommands(unsigned int formal, const eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands);

    virtual bool GetCommands(unsigned int frame, eastl::fixed_vector<Sk8::Command,10,1,eastl::allocator> &commands, bool visualUpdate);

    virtual void OnSimulate(unsigned int frame);

    virtual bool HasUpdate() const;

    // 0x82CE1270
    virtual bool IsInSync() const
    {
        return true;
    }

    virtual void OnReset();
};

} // namespace Net
} // namespace Sk8

#endif // NET_IMPL_NETOFFLINENETWORK_H
