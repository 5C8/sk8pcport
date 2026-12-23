// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::System, the RenderWare audio core system (memory, the command buffer to the mixer thread,
/// timers and tasks, voices, the plug-in/decoder/encoder registries, debug features), and ITask, the interface of
/// the tasks its timer calls.

#ifndef RW_AUDIO_CORE_SYSTEM_H
#define RW_AUDIO_CORE_SYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/plugins/packetplayer.h"
#include "rw/audio/core/private/pbase.h"

namespace EA
{
    namespace Allocator
    {
        class ICoreAllocator;
    }

    namespace Jobs
    {
        class JobScheduler;
    }
}

namespace rw {
namespace audio {
namespace core {

class DecoderRegistry;
class EncoderRegistry;
class PlugIn;
class PlugInRegistry;
class StackAllocator;

/// Interface of the tasks the audio core's timer calls (System::AddTimer): RwAudioCoreTimer runs on the mixer
/// thread every timer period; listDNode links the task into the system's timer list.
class ITask
{
    ListDNode listDNode;

public:
    // 0x828BD878
    virtual ~ITask()
    {
    }

    virtual void RwAudioCoreTimer(float) = 0;

private:
    friend class System;

    /**
      \brief The task a timer list node belongs to.
      \param pNode  A task's listDNode, or NULL.
      \return       The task, NULL for NULL.
    */
    // 0x83127A70
    static ITask *GetITaskFromNode(ListDNode *pNode)
    {
        return pNode ? reinterpret_cast<ITask *>(reinterpret_cast<char *>(pNode) - offsetof(ITask, listDNode)) : 0;
    }
};

/// The audio core system, a reference-counted singleton (CreateInstance/GetInstance/Release): allocation through
/// the core allocator and the physical allocators, the command buffer that queues commands for the mixer thread
/// (GetCommandSlot, ExecuteCommands, command time stamps), the system time and timers, the voice lists, the
/// registries, the mastering submix and the debug features.
class System
{
public:
    enum DEBUGFEATURE
    {
        DEBUGFEATURE_ASSERTONMEMORYALLOCATION = 0,
        DEBUGFEATURE_ASSERTONFEEDBACKLOOP = 1,
        DEBUGFEATURE_ASSERTONINVALIDSAMPLEDATA = 2,
        DEBUGFEATURE_ASSERTONINVALIDPARAMETERS = 3,
        DEBUGFEATURE_PRINTWARNINGS = 4,
        DEBUGFEATURE_ASSERTONINVALIDAEMSPLAYERINPUTS = 5,
        DEBUGFEATURE_MAX = 6,
    };

    typedef unsigned int CommandTimeStamp;
    enum PhysicalMemoryFlags
    {
        PHYSICAL_READONLY = 2,
        PHYSICAL_READWRITE = 4,
        PHYSICAL_WRITECOMBINE = 1024,
        PHYSICAL_PAGE_64KB = 536870912,
        PHYSICAL_PAGE_16MB = -2147483648,
    };

    typedef void *(*PhysicalAllocCallback)(unsigned int, unsigned int, unsigned int, const char *);
    typedef void (*PhysicalFreeCallback)(void *);
    static const unsigned char COMMAND_ALIGNMENT = 4;
private:
    StackAllocator *mpStackAllocator;
    void (*mpAssertImplementation)(System *, const char *, const char *, const char *, int);
    double mSystemTime;
    ListDStack mExpelledVoiceList;
    static System *spInstance;
    EA::Allocator::ICoreAllocator *mpAllocator;
    void *(*mpPhysicalAlloc)(unsigned int, unsigned int, unsigned int, const char *);
    void (*mpPhysicalFree)(void *);
    char *mpCommandBuffer;
    PlugIn *mpMasteringSubMix;
    PlugInRegistry *mpPlugInRegistry;
    DecoderRegistry *mpDecoderRegistry;
    EncoderRegistry *mpEncoderRegistry;
    Profiler *mpProfiler;
    EA::Jobs::JobScheduler *mpJobScheduler;
    bool (*mMutexIsLockedFn)();
    void (*mMutexLockFn)();
    void (*mMutexUnlockFn)();
    EA::Thread::Mutex *mpExecuteCommandsMutex;
    EA::Thread::Mutex *mpMutex;
    void *mpLockThreadId;
    void *mpRwAudioCoreThreadId;
    VoiceListNode *mpVoiceListNodes;
    ListDStack mTimerList;
    TimerManager mTimerManager;
    bool (*mpAssertHandler)(const char *);
    unsigned char (*mGetCsisLibraryType)();
    int mCommandBufferSize;
    int mCommandIndex;
    int mCommandBufferHighWater;
    float mSystemTimerPeriod;
    float mSampleRate;
    float mCpuFrequency;
    float mCpuLoadLimit;
    unsigned int mMixerCpuCycles;
    volatile unsigned int mCommandTimeStamp;
    volatile int mRefCount;
    int mThreadPriority;
    unsigned short mNumActiveVoices;
    unsigned short mMaxActiveVoices;
    unsigned char mCommandsExecuting;
    unsigned char mMutexLockAttempted;
    unsigned char mProcessor;
    unsigned char mDebugFeatures[6];

public:
    // 0x83127AA0
    bool IsDebugFeatureEnabled(System::DEBUGFEATURE debugFeature)
    {
        return mDebugFeatures[debugFeature] != 0;
    }

    void EnableDebugFeature(System::DEBUGFEATURE);

    void DisableDebugFeature(System::DEBUGFEATURE);

    void EnableAllDebugFeatures();

    void DisableAllDebugFeatures();

    static System *CreateInstance(EA::Allocator::ICoreAllocator *, int);

    int GetCommandBufferHighWater();

    void SetJobScheduler(EA::Jobs::JobScheduler *);

    EA::Jobs::JobScheduler *GetJobScheduler();

    void SetThreadProcessor(int);

    // 0x828BD8F0
    int GetThreadProcessor()
    {
        return mProcessor;
    }

    void SetThreadPriority(int);

    // 0x83127AB8
    int GetThreadPriority()
    {
        return mThreadPriority;
    }

    void SetRwAudioCoreThreadId(void *);

    void *GetRwAudioCoreThreadId();

    // 0x828BD900
    void SetCpuLoadLimit(float percent)
    {
        mCpuLoadLimit = percent;
    }

    void SetAssertHandler(bool (*)(const char *));

    void Assert(const char *, const char *, const char *, int);

    static System *GetInstance();

    void Release();

    void RegisterStandardRunTime();

    void SetMasteringSubMix(PlugIn *);

    PlugIn *GetMasteringSubMix();

    PlugInRegistry *GetPlugInRegistry();

    DecoderRegistry *GetDecoderRegistry();

    EncoderRegistry *GetEncoderRegistry();

    Profiler *GetProfiler();

    void Lock();

    void Unlock();

    bool IsLocked();

    void AddTimer(ITask *);

    void RemoveTimer(ITask *);

    void AddTimerClient(TimerClient *, TimerClient::TimerStage);

    void RemoveTimerClient(TimerClient *);

    // 0x828BD910
    double GetTime()
    {
        return mSystemTime;
    }

    // 0x83127AC0
    unsigned int GetCommandTimeStamp()
    {
        return mCommandTimeStamp;
    }

    bool IsCommandComplete(unsigned int);

    float GetMixerCpu();

    // 0x83127AC8
    void SetMixerCpuCycles(unsigned int cycles)
    {
        mMixerCpuCycles = cycles;
    }

    void VectorToCsisMutex();

    bool IsMutexVectoredToCsis();

    /// Advances the system time by one mixer frame.
    // 0x83127AD0
    void AdvanceTime()
    {
        mSystemTime += mSystemTimerPeriod;
    }

    /**
      \brief Sets the output sample rate, and with it the length of a mixer frame (the system and timer period).
      \param sampleRate  Samples per second.
    */
    // 0x83127AE8
    void SetSampleRate(float sampleRate)
    {
        mSampleRate = sampleRate;
        mSystemTimerPeriod = static_cast<float>(MIXER_FRAME_SIZE) / sampleRate;
        mTimerManager.SetTimerPeriod(static_cast<float>(MIXER_FRAME_SIZE) / sampleRate);
    }

    // 0x83127B08
    float GetSampleRate()
    {
        return mSampleRate;
    }

    /**
      \brief Reserves space for a command in the command buffer.
      \param sizeOfCommand  Bytes the command takes (the Command header and its parameters).
      \return               The command's slot.
    */
    // 0x83127B10
    Command *GetCommandSlot(int sizeOfCommand)
    {
#if defined(SK8_PC)
        // PC: never past the end (the console had no check; GrowCommandBuffer, system.cpp).
        if (mCommandIndex + sizeOfCommand > mCommandBufferSize)
            GrowCommandBuffer(mCommandIndex + sizeOfCommand);
#endif
        Command *pCommand = reinterpret_cast<Command *>(&mpCommandBuffer[mCommandIndex]);
        mCommandIndex += sizeOfCommand;
        return pCommand;
    }

    void ExecuteCommandsLock();

    void ExecuteCommandsUnlock();

    void AddRef();

    void DecRef();

    void ExecuteCommands();

#if defined(SK8_PC)
    void GrowCommandBuffer(int bytesNeeded);
#endif

    /**
      \brief Queues a command without parameters for the mixer thread.
      \param pHandler  The function that runs the command.
      \param pThis     The object it acts on.
    */
    // 0x83127B30
    void SetHandler(int (*pHandler)(Command *), void *pThis)
    {
        Command *pCommand = GetCommandSlot(sizeof(Command));
        pCommand->handler = pHandler;
        pCommand->pObject = pThis;
    }

    void *Alloc(unsigned int size, const char *name, unsigned int alignment = 16, EA::Allocator::ICoreAllocator *pAllocator = 0);

    void Free(void *pMemory, EA::Allocator::ICoreAllocator *pAllocator = 0);

    void SetPhysicalAllocators(void *(*)(unsigned int, unsigned int, unsigned int, const char *), void (*)(void *));

    /**
      \brief Allocates an object with Alloc and default-constructs it in place.
      \param ppThis      Receives the object, NULL if the allocation failed.
      \param name        Name of the allocation.
      \param size        Bytes to allocate; 0 for sizeof(TClass).
      \param alignment   Alignment of the allocation.
      \param pAllocator  Allocator to use; NULL for the system's.
    */
    // 0x828C9AA0: New2<Sk8::Audio::SkateSamplePlayer>
    // 0x83163798: New2<Snd9::AemsStandardSamplePlayer>
    // 0x83163810: New2<DecoderExtended>
    // 0x83163900: New2<DecoderRegistry>
    // 0x831639B0: New2<Decoder>
    // 0x83163A78: New2<EncoderExtended>
    // 0x83163B50: New2<PlugInRegistry>
    // 0x83176518: New2<EncoderRegistry>
    // 0x831765E8: New2<StreamPool>
    // 0x83176678: New2<Voice>
    // 0x83176718: New2<Pcm16BigEnc>
    // 0x83176798: New2<XasEnc>
    // 0x83176818: New2<Xas1Enc>
    // 0x83176A28: New2<Mixer>
    template <class TClass>
    void New2(TClass **ppThis, const char *name, unsigned int size = 0, unsigned int alignment = 16, EA::Allocator::ICoreAllocator *pAllocator = 0)
    {
        size = (size ? size : sizeof(TClass));

        *ppThis = static_cast<TClass *>(Alloc(size, name, alignment, pAllocator));

        if (!*ppThis)
            return;

        *ppThis = new (*ppThis) TClass();
    }

    /**
      \brief Frees an object allocated with New2. TClass is the object's pointer type (Delete<T *>), so the
             destructor call is a no-op pseudo-destructor and only the memory is freed.
      \param pClass      The object.
      \param pAllocator  Allocator it came from; NULL for the system's.
    */
    // 0x828C9A98: Delete<Sk8::Audio::SkateSamplePlayer *>
    // 0x83163710: Delete<Decoder *>
    // 0x83163770: Delete<Snd9::AemsStandardSamplePlayer *>
    // 0x831638C8: Delete<DecoderExtended *>
    // 0x83163988: Delete<DecoderRegistry *>
    // 0x83163A50: Delete<Encoder *>
    // 0x83163AF0: Delete<EncoderExtended *>
    // 0x83163B18: Delete<EncoderRegistry *>
    // 0x83163BD8: Delete<PlugInRegistry *>
    // 0x83163C00: Delete<StreamPool *>
    // 0x83163CA8: Delete<Voice *>
    // 0x83163D20: Delete<Mixer *>
    template <class TClass>
    void Delete(TClass pClass, EA::Allocator::ICoreAllocator *pAllocator = 0)
    {
        pClass.~TClass();
        Free(pClass, pAllocator);
    }

    /**
      \brief Queues a command with parameters for the mixer thread: the parameters are copied behind the
             Command header, the slot rounded up to COMMAND_ALIGNMENT.
      \param pParams   The command's parameters.
      \param pHandler  The function that runs the command.
      \param pThis     The object it acts on.
    */
    // 0x83163748: SetParamHandler<Snd9::RemoveModuleBankParams>
    // 0x83163D48: SetParamHandler<Dac::SetModeParams>
    // 0x83163D70: SetParamHandler<Dac::SetSampleRateParams>
    // 0x83163E20: SetParamHandler<RawPuller2::PlayParams>
    // 0x83163E78: SetParamHandler<Route::ConnectByPointerParams>
    // 0x83163ED0: SetParamHandler<Send::ConnectByPointerParams>
    // 0x83163F08: SetParamHandler<SinePlayer::PlayParams>
    template <class TParams>
    void SetParamHandler(TParams *pParams, int pHandler(Command *pCommand), void *pThis)
    {
        Command *pCommand = GetCommandSlot(static_cast<int>(AlignUp(sizeof(Command) + sizeof(TParams), COMMAND_ALIGNMENT)));
        pCommand->handler = pHandler;
        pCommand->pObject = pThis;
        *reinterpret_cast<TParams *>(pCommand + 1) = *pParams;
    }

    /**
      \brief Unpacks a command in its handler: the object it acts on and the command with its parameters.
      \param pCommand       The command.
      \param ppThis         Receives the object (pCommand->pObject).
      \param ppThisCommand  Receives the command as its derived command type.
    */
    // 0x83163B40: HandlerGetThis<PlugIn, PlugIn::SetAttributeCommand>
    // 0x83163CD0: HandlerGetThis<Voice, Voice::SetPriorityCommand>
    // 0x83163D98: HandlerGetThis<Dac, Dac::SetModeCommand>
    // 0x83163DA8: HandlerGetThis<Dac, Dac::SetSampleRateCommand>
    // 0x83163DB8: HandlerGetThis<Dac, Dac::SetProcessingModeCommand>
    // 0x83163DC8: HandlerGetThis<GainFader, GainFader::StartFadeCommand>
    // 0x83163DD8: HandlerGetThis<PacketPlayer, PacketPlayer::PlayCommand>
    // 0x83163DE8: HandlerGetThis<PacketPlayer, PacketPlayer::SubmitCommand>
    // 0x83163E68: HandlerGetThis<ReverbIR1, ReverbIR1::ApplyReverbCommand>
    // 0x83163EC0: HandlerGetThis<Route, Route::ConnectByPointerCommand>
    // 0x83163EF8: HandlerGetThis<Send, Send::ConnectByPointerCommand>
    // 0x83163F30: HandlerGetThis<SndPlayer1, SndPlayer1::PlayCommand>
    // 0x83163F40: HandlerGetThis<SndPlayer1, SndPlayer1::ModifyStartTimeCommand>
    template <class TThis, class TThisCommand>
    static void HandlerGetThis(Command *pCommand, TThis **ppThis, TThisCommand **ppThisCommand)
    {
        *ppThis = static_cast<TThis *>(pCommand->pObject);
        *ppThisCommand = static_cast<TThisCommand *>(pCommand);
    }

    // 0x83127B50
    StackAllocator *GetStackAllocator()
    {
        return mpStackAllocator;
    }

    // 0x83127B58
    VoiceListNode *GetVoiceListNodes()
    {
        return mpVoiceListNodes;
    }

    // 0x83127B60
    int GetNumActiveVoices()
    {
        return mNumActiveVoices;
    }

private:
    friend class Mixer;

    void *PhysicalAlloc(unsigned int, unsigned int, unsigned int, const char *);

    void PhysicalFree(void *);

    static void *DefaultPhysicalAlloc(unsigned int, unsigned int, unsigned int, const char *);

    static void DefaultPhysicalFree(void *);

    void InitStackAllocator();

    static void AssertImplementation(System *, const char *, const char *, const char *, int);

    // 0x83127B68
    void SetCpuFrequency(float frequency)
    {
        mCpuFrequency = frequency;
    }

    // 0x83127B70
    float GetCpuFrequency()
    {
        return mCpuFrequency;
    }

    System();

    // 0x83177E70 (emitted without callers, after the library's last plug-in file; inline as in the 2.11.00
    // reference)
    ~System()
    {
    }

    friend class Voice;
    friend class PlugIn;
    friend class CpuLoadBalancer;
    friend class EaXmaDec;

    static int ReleaseHandler(Command *);

    int GetProcessorsCount();

    int GetRefCount();

    bool CommandBufferEmpty();

    void UpdateExpellingVoices();
};

} // namespace core
} // namespace audio
} // namespace rw

#endif // RW_AUDIO_CORE_SYSTEM_H
