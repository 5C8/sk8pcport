// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Processor: the base of the Juice managers.

#ifndef JUICECORE_JUICEPROCESSOR_H
#define JUICECORE_JUICEPROCESSOR_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Juice {

class cJuiceCom;

/**
  \brief A Juice manager: handles the messages of one block of 100 message IDs (it sits in
         JuiceHook::mProcessors at the block's index).

  JuiceHook calls Initialize once connected, ProcessMessage for every message of the block,
  Update on every Juice update, Flush from FlushAll and Disable when Juice is disabled.
*/
class Processor
{
public:
    /// Takes the hook's communicator; starts initialized and enabled.
    Processor();

    // 0x8371B730
    virtual ~Processor() { }

    /// \return  Whether the manager has finished initializing (JuiceHook::Connect waits for it).
    // 0x8371C008
    const bool InitializeComplete() const { return mInitialized; }

    const bool Enabled() const;

    /// Takes communicator as the manager's communicator.
    virtual void Initialize(cJuiceCom *communicator);

    /// Turns the manager off (Juice is being disabled).
    virtual void Disable() = 0;

    /// Sends what the manager holds back (nothing by default).
    // 0x8371B748
    virtual void Flush() { }

    /// Handles message (a Command of the manager's block), whose data the communicator holds.
    virtual void ProcessMessage(const int message) = 0;

    /// Called on every Juice update.
    virtual void Update() = 0;

protected:
    cJuiceCom *mCom;        ///< The communicator.
    bool mInitialized;
    bool mEnabled;
};

} // namespace Juice

#endif // JUICECORE_JUICEPROCESSOR_H
