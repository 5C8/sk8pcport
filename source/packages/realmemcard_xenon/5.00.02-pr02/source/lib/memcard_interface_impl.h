// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::MemcardInterfaceImpl: the Xbox 360 implementation of MemcardInterface.

#ifndef SOURCE_LIB_MEMCARD_INTERFACE_IMPL_H
#define SOURCE_LIB_MEMCARD_INTERFACE_IMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xenon_util.h"
#include "realmemcard_core/messagequeue.h"
#include "realmemcard_core/task_state.h"
#include "realmemcard/interface.h"

namespace EA {
namespace Thread {

class Thread;
struct ThreadParameters;

} // namespace Thread
} // namespace EA

namespace Realmc {

struct SystemInterface;

} // namespace Realmc

namespace RealmcIface {

class IGameInterface;

/// The Xbox 360 MemcardInterface (MemcardInterface::CreateInstance): runs the memory card tasks on its own
/// thread, passes their messages to the game through the message queue and a GameCallbackProcessor, and keeps
/// the storage device state of each of the 4 users.
class MemcardInterfaceImpl : public MemcardInterface
{
    const GameInfo mGameInfo;
    EA::Thread::Mutex mStateMutex;
    EA::Thread::Thread *mThread;
    RealmcCore::MessageQueue mMessageQueue;
    RealmcCore::IMessageProcessor *mGameCallbackProcessor;
    RealmcCore::MemcardState mState;
    XenonMemcardState mXenonState[4];
    const EA::Thread::ThreadParameters *mThreadParameters;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A547D8
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("MemcardInterfaceImpl", size);
    }

    static void operator delete(void *, void *);

    // 0x83A553E8
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    MemcardInterfaceImpl(const EA::Thread::ThreadParameters *pThreadParameters, IGameInterface *iGame, const GameInfo &gameInfo);

    virtual ~MemcardInterfaceImpl();

    virtual void Shutdown();

    virtual MemcardTask Update(unsigned int elapsedTime);

    virtual bool IsResettable();

    virtual void SetSignedUserIndex(int userInd);

    virtual void MessageDone(MessageChoices choice);

    virtual void CheckCard(CardId cardId);

    virtual void SetActiveCard(CardId cardId, bool displaySelectorNow, DeviceSelectorFlag selectorFlag);

    virtual void SetMessageState(MessageState state, unsigned int message);

    virtual void BootupCheck(const BootupCheckParams &parameters);

    virtual void SaveCheck(const SaveCheckParams &saveCheckData);

    virtual void SetAutosave(AutosaveState autosave, const SaveCheckParams &saveCheckData);

    virtual void SetMonitor(MonitorState state);

    virtual void Save(const char *entryName, const DataBuffer &header, const DataBuffer &body, const SaveInfo &saveInfo, const TitleInfo &titleInfo);

    virtual void ChunkSave(const char *entryName, unsigned int totalDataSize, const SaveInfo &saveInfo, const TitleInfo &titleInfo);

    virtual void Load(LoadEntryInfo &loadInfo, unsigned int loadFlags, const TitleInfo &titleInfo);

    virtual void Delete(const char *entryName, const EntryContentName &contentName, const TitleInfo &titleInfo);

    virtual void FindEntries(const char *entryName, bool fast, const TitleInfo &titleInfo, ContentStringFilter *contentFilter);

private:
    template <class T>
    void RunAsync(T *runnable);

    void CleanupThread();

    XenonMemcardState &CurrentUserXenonState();

    MemcardInterfaceImpl(const MemcardInterfaceImpl &);

    MemcardInterfaceImpl &operator=(const MemcardInterfaceImpl &);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_MEMCARD_INTERFACE_IMPL_H
