// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Apt's file loading: the loader (files moving through their load states), the files themselves,
/// the linker (which movie clip each loaded file goes into) and the saved-input checkpoints.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (layouts from the
/// inline members' code), the Skate 2 PDB (Apt 2.07.01 _aptload.h), Skate It (Apt 2.06.01
/// _AptLoad.h) and the Apt 3.02.02 _AptLoad.h. Version 2.03 is older than all of them: AptFile
/// itself holds what 3.02.02 moved to AptAnimationFile (no file types, no movie clip loader, no
/// time stamp), the linker still names its entries "thingys", and there is no loader futex.

#ifndef ___APTLOAD_H__
#define ___APTLOAD_H__

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>

#include "CommonSense/SingleList/SingleList.h"
#include "apt.h"
#include "aptdefine.h"
#include "aptsharedptr.h"
#include "aptstring/eastring.h"
#include "DogmaAllocator.h"
#include "_aptvector.h"

class AptCIH;
struct AptCharacter;

/// Node allocator of Apt's single lists: blocks of the non-GC pool.
struct AptSingleListPolicy
{
    struct Allocator
    {
        // 0x83A022D0
        static void *Alloc( size_t size )
        {
            return gpNonGCPoolManager->SizeVerifyAllocate(size);
        }

        // 0x83A022E0
        static void Free( void* ptr, size_t size )
        {
            gpNonGCPoolManager->SizeVerifyDeallocate(ptr, size);
        }
    };
};

typedef AptSharedPtr< AptFile > AptFilePtr;
typedef VectorFactory< AptFilePtr >::type FilePtrVector;
typedef CommonSense::SingleList::SingleList< AptFile *, AptSingleListPolicy> RawFileList;

/// The file loader (4 bytes): the files being loaded or loaded, moved through their states by Update.
struct AptLoader
{
private:
    RawFileList mFiles; // TODO need to enforce that there's only one file with a given name in this list

    void notify(AptFilePtr f);
    AptFilePtr findFile(const EAStringC &sFilename);

public:
    ~AptLoader();

    void Invalidate(AptFile *pFile);

    AptFilePtr IsLoaded(const EAStringC &sFilename);
    AptFilePtr Load(const EAStringC &sFilename);

    bool AllImportsAvailable(AptFilePtr f);

    // move all files in the list as far as possible through their states
    void Update();

    void CompleteLoad(AptFilePtr f, void *pData, void *pConstTable, void *pUser);

    void GetFileVector(AptFilePtr *aFilePtrs, int nMaxSize);

    void CancelPreloadedAnimation(const EAStringC &sFilename);

    // 0x83A02348
    static void *operator new(size_t size)              { return gpNonGCPoolManager->SizeVerifyAllocate(size); }
    // 0x83A02358
    static void operator delete(void *p, size_t size)   { gpNonGCPoolManager->SizeVerifyDeallocate(p, size); }
};

/// The reference count an AptSharedPtr shares (the object's first word, changed atomically).
struct AptSharedPtrRefCount
{
    int mRefCount;

    // 0x839E4998
    AptSharedPtrRefCount() : mRefCount(0) {}
};

/// One movie file (32 bytes): its name, load state and, once loaded, its data and main character.
// (LEO) The Zombie state was added to keep track of files that are being held onto after they were
// unloaded by Apt (bug253 Flow broken on backward).
struct AptFile : public AptSharedPtrRefCount
{
    // 0x83A023C0
    static void *operator new(size_t size)              { return gpNonGCPoolManager->SizeVerifyAllocate(size); }
    // 0x83A023D0
    static void operator delete(void *p, size_t size)   { gpNonGCPoolManager->SizeVerifyDeallocate(p, size); }

    // 0x83A08858
    AptFile(const EAStringC &name) :
        nFileSize(0),
        mName(name),
        mState(Queued),
        mPrevState(Queued),
        mAptData(NULL),
        mCharacter(NULL),
        mUserData(NULL)
    {}

    ~AptFile();

    /// Load state of a file.
    enum State
    {
        Invalid,
        Queued,
        WaitingForData,
        WaitingForImports,
        Resolved,
        Zombie,
        Unloaded
    };

    AptCharacter *FindExport(const char *szName);

    int isFileImported(AptFilePtr pFile);

    // 0x839E49A8
    const EAStringC &GetName() const { return mName; }
    // 0x839E49B0
    const State GetState() const { return mState; }
    // 0x839E49B8
    const State GetPrevState() const { return mPrevState; }
    // 0x839E49C0
    AptCharacter *GetMainCharacter() const { return mCharacter; }
    // 0x839E49C8
    void *GetUserData() const { return mUserData; }
    // 0x839E49D0
    void *GetAptData() const { return mAptData; }

    // 0x839E49D8
    void setState(State s) {
        mPrevState = mState;
        mState = s;
    }

    friend struct AptLoader;

    // 0x839E49E8
    void SetFileSize(int nSize)
    {
        nFileSize = nSize;
    }
    // 0x839E49F0
    int GetFileSize()
    {
        return nFileSize;
    }

private:
    // 0x839E49F8
    void setDataPointers(void *aptData, AptCharacter *mainCharacter, void *userData)
    {
        mAptData = aptData;
        mCharacter = mainCharacter;
        mUserData = userData;
    }

protected:
    int nFileSize;
    EAStringC mName;
    State mState;
    State mPrevState;

private:
    void *mAptData;
    AptCharacter *mCharacter;
    void *mUserData;
};

/// One linker entry (16 bytes): a loaded file and the movie clip it goes into.
struct AptLinkerThingy : AptSharedPtrRefCount
{
    // 0x83A02438
    static void *operator new(size_t size)              { return gpNonGCPoolManager->SizeVerifyAllocate(size); }
    // 0x83A02448
    static void operator delete(void *p, size_t size)   { gpNonGCPoolManager->SizeVerifyDeallocate(p, size); }

    AptFilePtr mFile;
    AptCIH *pTarget;
    bool mAttachedToMovie;

    // 0x839F2E50
    AptFilePtr GetFile() const { return mFile; }
    // 0x839E4A08
    AptCIH *GetTarget() const { return pTarget; }

    // 0x839E4A10
    bool IsAttachedToMovie() const { return mAttachedToMovie; }
    // 0x839E4A18
    void SetAttachedToMovie(bool attached) { mAttachedToMovie = attached; }

    // 0x839F2E80
    AptLinkerThingy(AptFilePtr file, AptCIH *target) : mFile(file), pTarget(target), mAttachedToMovie(false) {}
};

/// The linker (24 bytes): which loaded file goes into which movie clip, and the files waiting to be linked.
struct AptLinker
{
    // 0x83A024B0
    static void *operator new(size_t size)              { return gpNonGCPoolManager->SizeVerifyAllocate(size); }
    // 0x83A024C0
    static void operator delete(void *p, size_t size)   { gpNonGCPoolManager->SizeVerifyDeallocate(p, size); }

    typedef AptSharedPtr< AptLinkerThingy > ThingyPtr;
    typedef CommonSense::SingleList::SingleList< ThingyPtr, AptSingleListPolicy > ThingyList;
    ThingyList mThingys;

    FilePtrVector mLoadedFilesWaitingForLink;

private:
    /// The entry that loads into movie clip \a pCIH, or End().
    // 0x839FC868
    ThingyList::Iterator findThingy(AptCIH *pCIH)
    {
        AptAssertIsSimulationThread();
        for (ThingyList::Iterator it = mThingys.Begin(); it != mThingys.End(); ++it)
        {
            if ((*it)->pTarget == pCIH)
                return it;
        }
        return mThingys.End();
    }

public:

    void PrintLoadedFiles(bool bPrintImports = false, bool bPrintExports = false);
    AptCIH *ConvertToZombie(AptCIH *pCIH);

    void SwapOut(AptFilePtr f1, AptFilePtr f2);

    /// The entry for file \a pFile, or End().
    // 0x839FC8F8
    ThingyList::Iterator findThingy(AptFilePtr pFile)
    {
        AptAssertIsSimulationThread();
        for (ThingyList::Iterator it = mThingys.Begin(); it != mThingys.End(); ++it)
        {
            if ((*it)->mFile.Get() == pFile.Get())
                return it;
        }
        return mThingys.End();
    }

    /// Nonzero when some linked file imports \a pFile.
    // 0x83A10B98
    int isFileImported(AptFilePtr pFile)
    {
        AptAssertIsSimulationThread();
        for (ThingyList::Iterator it = mThingys.Begin(); it != mThingys.End(); ++it)
        {
            if ((*it)->mFile->isFileImported(pFile))
                return 1;
        }
        return 0;
    }

    // 0x83A2B708
    AptLinker() {}

    void Update();
    void Notify(AptFilePtr f);
    void Load(const EAStringC &sFilename, EAStringC sTarget);
    void CancelLoad(AptCIH *pCIH);
};

/// Saved-input state of one file (8 bytes): its name and how far it got towards being linked.
struct AptFileSavedInputState
{
    enum State
    {
        Invalid,
        ExpectedBySavedInputButUnavailable,
        LoadedButNotAtCheckpoint,
        ReadyToBeLinked,
        Linked,
    };

    // 0x839E4A20
    State GetState() const { return mState; }
    // 0x839E4A28
    void SetState(State state) { mState = state; }
    // 0x839E4A30
    const EAStringC &GetName() const { return mName; }

    // 0x83A088C0
    AptFileSavedInputState(const EAStringC &name, State state = Invalid) : mName(name), mState(state) {}
    // 0x83A08908
    AptFileSavedInputState() : mState(Invalid) {}

private:
    EAStringC mName;
    State mState;
};

typedef VectorFactory< AptFileSavedInputState >::type FileSavedInputStateVector;

/// Saved-input playback checkpoints (28 bytes): the files saved input expects, with their states.
struct AptSavedInputCheckpoints
{
    // 0x83A02528
    static void *operator new(size_t size)              { return gpNonGCPoolManager->SizeVerifyAllocate(size); }
    // 0x83A02538
    static void operator delete(void *p, size_t size)   { gpNonGCPoolManager->SizeVerifyDeallocate(p, size); }

private:
    FileSavedInputStateVector mPending;

    void updateState(const EAStringC &name, AptFileSavedInputState::State lookFor, AptFileSavedInputState::State setTo, AptFileSavedInputState::State ifNotFound);
    bool allStatesAre1(AptFileSavedInputState::State state0);
    bool allStatesAre2(AptFileSavedInputState::State state0, AptFileSavedInputState::State state1);
    bool allStatesAre3(AptFileSavedInputState::State state0, AptFileSavedInputState::State state1, AptFileSavedInputState::State state2);
public:
    void Checkpoint(const EAStringC &s);
    void FileLoaded(const EAStringC &s);
    void AllLinked();
    bool CanLinkPendingFiles();
    bool CanContinueSavedInputs();
};

extern AptSavedInputCheckpoints *gpSavedInputCheckpoints;

#endif // ___APTLOAD_H__
