// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptLoad: the loader (which movie files are loaded and the state machine that moves them from
/// queued to resolved), the linker (which file goes into which movie clip), the saved-input
/// checkpoints and the reference counting of the shared files.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptLoad.cpp is the model. Functions are in
/// address order; asserts sit on the binary's lines (#line). Version 2.03 has no file types (every
/// file is an animation), no movie clip loader and no loader futex.

#include <string.h>

#include "eathread/eathread_atomic.h"
#include "eathread/eathread_mutex.h"
#include "_Apt.h"
#include "_AptLoad.h"
#include "_AptFile.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptCharacter/AptCharacter.h"
#include "AptCharacterInst.h"
#include "AptValue/AptCIH.h"
#include "Display/AptDisplayList.h"
#include "Display/AptDisplayListState.h"
#include "AptGC.h"

void GlobalNotificationFunction(AptFilePtr f);

/// The loader mutex: constructed and destroyed only, the lock functions below are empty (the map
/// puts it in Apt-xenon-BulkBuild.obj; its initializer runs between AptActionInterpreter.cpp's and
/// AptTarget.cpp's, so AptLoad.cpp, UNPROVEN).
EA::Thread::Mutex MutexAptLoader(NULL, true);

/// Locks the loader mutex (empty: this build has no loader thread).
// 0x839EDC50
void AptLoaderMutexLock()
{
}

/// Unlocks the loader mutex (empty: this build has no loader thread).
// 0x839EDC58
void AptLoaderMutexUnlock()
{
}

/**
  \brief Compares two file names, ignoring case and the slash type.
  \param str1  The first name.
  \param str2  The second name.
  \return      True when they name the same file.
*/
// 0x839EDC60
bool FileNameCompare(const char *str1, const char *str2)
{
    if (str1 == NULL || str2 == NULL)
    {
        return false;
    }

    int nlen1 = (int)strlen(str1);
    if (nlen1 != (int)strlen(str2))
    {
        return false;
    }

    for (int i = 0; i < nlen1; i++)
    {
        if (str1[i] == str2[i])
        {
            continue;
        }

        char cChar1 = str1[i];
        char cChar2 = str2[i];

        if (cChar1 >= 'a' && cChar1 <= 'z')
        {
            cChar1 += 'A' - 'a';
        }
        else if (cChar1 == '\\')
        {
            cChar1 = '/';
        }

        if (cChar1 == cChar2)
        {
            continue;
        }

        if (cChar2 >= 'a' && cChar2 <= 'z')
        {
            cChar2 += 'A' - 'a';
        }
        else if (cChar2 == '\\')
        {
            cChar2 = '/';
        }

        if (cChar1 != cChar2)
        {
            return false;
        }
    }

    return true;
}

/**
  \brief Finds a symbol this file's animation exports.
  \param szName  The export name.
  \return        The exported character, or NULL (asserts) when there is none.
*/
// 0x839EDD80
AptCharacter *AptFile::FindExport(const char *szName)
{
    for (int i = 0; i < mCharacter->animation.nExports; ++i)
    {
        if (strcmp(szName, mCharacter->animation.aExports[i].szName) == 0)
        {
#line 231
            APT_ASSERT(mCharacter->animation.aExports[i].nID >= 0 && mCharacter->animation.aExports[i].nID < mCharacter->animation.nCharacters);
            AptCharacter *pRet = mCharacter->animation.apCharacters[mCharacter->animation.aExports[i].nID];
            APT_ASSERT(pRet);
            return pRet;
        }
    }
    AptDebuggerPrint(kAptDebugMsgDebugLvl, "Couldn't find export named '%s' in '%s'\n", szName, mName.c_str());
    APT_ASSERT(NOT_REACHED);
    return 0;
}

/**
  \brief Sets the size of a shared file's data.
  \param pFile  The file.
  \param nSize  The size in bytes.
*/
// 0x839EDEE0
void AptSharedPtrSetFileSize(AptFile *pFile, int nSize)
{
    pFile->SetFileSize(nSize);
}

/**
  \brief The size of a shared file's data.
  \param pFile  The file.
  \return       The size in bytes.
*/
// 0x839EDEE8
int AptSharedPtrGetFileSize(AptFile *pFile)
{
    return pFile->GetFileSize();
}

// The reference count is changed atomically: the render thread does not change it, but games
// move the simulation between threads.

/**
  \brief Adds a reference to a shared file.
  \param p  The file.
  \return   The new count.
*/
// 0x839EDEF0
int AptSharedPtrIncRef(AptFile *p)
{
    return InterlockedIncrement((LONG volatile *)&p->mRefCount);
}

/**
  \brief Removes a reference from a shared file.
  \param p  The file.
  \return   The new count.
*/
// 0x839EDF18
int AptSharedPtrDecRef(AptFile *p)
{
    return InterlockedDecrement((LONG volatile *)&p->mRefCount);
}

/**
  \brief Adds a reference to a linker entry.
  \param p  The entry.
  \return   The new count.
*/
// 0x839EDF40
int AptSharedPtrIncRef(AptLinkerThingy *p)
{
    return InterlockedIncrement((LONG volatile *)&p->mRefCount);
}

/**
  \brief Removes a reference from a linker entry.
  \param p  The entry.
  \return   The new count.
*/
// 0x839EDF68
int AptSharedPtrDecRef(AptLinkerThingy *p)
{
    return InterlockedDecrement((LONG volatile *)&p->mRefCount);
}

/**
  \brief The file of the given name in the file list.
  \param sFilename  The name (compared ignoring case and slash type).
  \return           The file, or NULL.
*/
// 0x83A00068
AptFilePtr AptLoader::findFile(const EAStringC &sFilename)
{
    AptAssertIsSimulationThread();

    for (RawFileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
    {
        if (FileNameCompare((*i)->GetName().c_str(), sFilename.c_str()) == true)
        {
            return AptFilePtr(*i);
        }
    }
    return AptFilePtr(0);
}

/**
  \brief Whether a file is loaded (resolved, or kept as a zombie).
  \param sFilename  The file name.
  \return           The file, or NULL when it is not loaded (yet).
*/
// 0x83A00148
AptFilePtr AptLoader::IsLoaded(const EAStringC &sFilename)
{
    AptAssertIsSimulationThread();

    AptFilePtr f = findFile(sFilename);
    if (f && (f->GetState() == AptFile::Resolved || f->GetState() == AptFile::Zombie))
    {
        return f;
    }
    return AptFilePtr(0);
}

/**
  \brief Prints an XML dump of the files the linker holds (simulation thread, debugging only).
  \param bPrintImports  Unused (the imports are always printed).
  \param bPrintExports  Unused (the exports are always printed).
*/
// 0x83A00250
void AptLinker::PrintLoadedFiles(bool bPrintImports, bool bPrintExports)
{
    int nTotalFiles = 0;
    for (ThingyList::Iterator i = mThingys.Begin(); i != mThingys.End(); ++i)
    {
        AptFile *pFile = (*i)->GetFile().Get();
        int nImports = (pFile->GetState() == AptFile::Resolved && pFile->GetMainCharacter()) ? pFile->GetMainCharacter()->animation.nImports : 0;
        int nExports = (pFile->GetState() == AptFile::Resolved && pFile->GetMainCharacter()) ? pFile->GetMainCharacter()->animation.nExports : 0;

        // The element closes itself when it has no children (library bug, kept: the imports are
        // not looked at).
        char cEndChar = ' ';
        if (nExports == 0 && nExports == 0)
        {
            cEndChar = '/';
        }

        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<SWFFile name=\"%s\" state=\"%d\" target=\"%s\" imports=\"%d\" exports=\"%d\" %c>\n",
            pFile->GetName().c_str(),
            pFile->GetState(),
            (*i)->GetTarget() ? (*i)->GetTarget()->GetInstanceName().c_str() : "",
            nImports,
            nExports,
            cEndChar);

        if (nImports)
        {
            for (int j = 0; j < nImports; j++)
            {
                AptDebuggerPrint(kAptDebugMsgDefaultLvl, "\t<imports name=\"%s\"/>\n", pFile->GetMainCharacter()->animation.aImports[j].szFile);
            }
        }

        if (nExports)
        {
            for (int j = 0; j < nExports; j++)
            {
                AptDebuggerPrint(kAptDebugMsgDefaultLvl, "\t<exports name=\"%s\"/>\n", pFile->GetMainCharacter()->animation.aExports[j].szName);
            }
        }

        if (nExports > 0 || nExports > 0)
        {
            AptDebuggerPrint(kAptDebugMsgDefaultLvl, "</SWFFile>\n");
        }

        nTotalFiles++;
    }
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<total SWF_files=\"%d\"/>\n", nTotalFiles);
}

/**
  \brief Whether every expected file is in the given state.
  \param state0  The state.
  \return        True when all are (or none is expected).
*/
// 0x83A0D678
bool AptSavedInputCheckpoints::allStatesAre1(AptFileSavedInputState::State state0)
{
    for (FileSavedInputStateVector::Iterator i = mPending.Begin(); i != mPending.End(); ++i)
        if (i->GetState() != state0)
            return false;
    return true;
}

/**
  \brief Whether every expected file is in one of the two given states.
  \param state0  A state.
  \param state1  Another state.
  \return        True when all are (or none is expected).
*/
// 0x83A0D780
bool AptSavedInputCheckpoints::allStatesAre2(AptFileSavedInputState::State state0, AptFileSavedInputState::State state1)
{
    for (FileSavedInputStateVector::Iterator i = mPending.Begin(); i != mPending.End(); ++i)
    {
        if (i->GetState() != state0 && i->GetState() != state1)
        {
            return false;
        }
    }
    return true;
}

/**
  \brief Whether every expected file is in one of the three given states.
  \param state0  A state.
  \param state1  Another state.
  \param state2  A third state.
  \return        True when all are (or none is expected).
*/
// 0x83A0D8C8
bool AptSavedInputCheckpoints::allStatesAre3(AptFileSavedInputState::State state0, AptFileSavedInputState::State state1, AptFileSavedInputState::State state2)
{
    for (FileSavedInputStateVector::Iterator i = mPending.Begin(); i != mPending.End(); ++i)
        if (i->GetState() != state0 && i->GetState() != state1 && i->GetState() != state2)
            return false;
    return true;
}

/// \return  Whether the linker may link the loaded files (all are at their checkpoint).
// 0x83A0DA58
bool AptSavedInputCheckpoints::CanLinkPendingFiles()
{
    return allStatesAre2(AptFileSavedInputState::ReadyToBeLinked, AptFileSavedInputState::LoadedButNotAtCheckpoint);
}

/// \return  Whether saved-input playback may go on (every file it waits for is linked).
// 0x83A0DA68
bool AptSavedInputCheckpoints::CanContinueSavedInputs()
{
    return allStatesAre2(AptFileSavedInputState::Linked, AptFileSavedInputState::LoadedButNotAtCheckpoint);
}

/**
  \brief Whether this file's animation imports \a pFile (only the linker calls this).
  \param pFile  The file.
  \return       1 when it does, else 0.
*/
// 0x83A0DA78
int AptFile::isFileImported(AptFilePtr pFile)
{
    for (int j = 0; j < GetMainCharacter()->animation.nImports; j++)
    {
        if (EAStringC(GetMainCharacter()->animation.aImports[j].szFile) == pFile->GetName())
        {
            return 1;
        }
    }
    return 0;
}

/**
  \brief Whether every file a file's animation imports is loaded.
  \param f  The file (its animation is resolved).
  \return   True when all are.
*/
// 0x83A0DBE0
bool AptLoader::AllImportsAvailable(AptFilePtr f)
{
    AptAssertIsSimulationThread();

    bool bReady = true;
    for (int j = 0; j < f->GetMainCharacter()->animation.nImports && bReady; j++)
    {
        if (!IsLoaded(EAStringC(f->GetMainCharacter()->animation.aImports[j].szFile)))
        {
            bReady = false;
            break;
        }
    }
    return bReady;
}

/**
  \brief Deletes a linker entry whose last reference went away.
  \param p  The entry, or NULL.
*/
// 0x83A0DD18
void AptSharedPtrDelete(AptLinkerThingy *p)
{
    delete p;
}

/**
  \brief Removes a file from the file list (~AptFile calls this; the list holds plain pointers).
  \param pFile  The file.
*/
// 0x83A13788
void AptLoader::Invalidate(AptFile *pFile)
{
    // The first entry is read without checking that the list has one.
    if (*(mFiles.Begin()) == pFile)
    {
        mFiles.PopFront();
    }
    else
    {
        for (RawFileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
        {
            RawFileList::Iterator next(i);
            ++next;
            if (next != mFiles.End() && *next == pFile)
            {
                mFiles.EraseAfter(i);
                return;
            }
        }
#line 617
        APT_ASSERT((pFile->GetMainCharacter() == NULL) && "Trying to remove an item from the file list that isn't there!!!");
    }
}

/**
  \brief Queues a file for loading; a file already loaded or loading is returned as it is.
  \param sFilename  The file name.
  \return           The file.
*/
// 0x83A13858
AptFilePtr AptLoader::Load(const EAStringC &sFilename)
{
    AptAssertIsSimulationThread();

    AptFilePtr f = findFile(sFilename);
    if (f.pData != NULL)
    {
        // The load is already in progress.
        return f;
    }

    AptFilePtr ret(new AptFile(sFilename));
    mFiles.PushFront(ret.pData);
    return ret;
}

/**
  \brief Destroys a file once its last reference went away: takes it out of the current target's
  file list and, when its data was resolved, unresolves the animation and frees the data.
*/
// 0x83A203C8
AptFile::~AptFile()
{
    if (GetTarget() && GetTarget()->GetLoader())
    {
        GetTarget()->GetLoader()->Invalidate(this);
    }

    if (mState == WaitingForImports || mState == Resolved || mState == Zombie || mState == Unloaded)
    {
        if (mCharacter)
        {
            mCharacter->animation.Unresolve(mAptData);
            gAptFuncs.pfnFreeAnimation(mUserData);
        }
    }
    else if (mState == WaitingForData)
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "TODO: should have cancelled load of '%s'\n", mName.c_str());
    }
}

/// Forgets every expected file (all are linked).
// 0x83A237A0
void AptSavedInputCheckpoints::AllLinked()
{
    FileSavedInputStateVector x = FileSavedInputStateVector();
    mPending.Swap(x);
}

/**
  \brief Drops the pending load into a movie clip, if there is one.
  \param pCIH  The movie clip.
*/
// 0x83A237F8
void AptLinker::CancelLoad(AptCIH *pCIH)
{
    AptAssertIsSimulationThread();

    ThingyList::Iterator i = findThingy(pCIH);
    if (i != mThingys.End())
    {
        mThingys.Erase(i);
    }
}

/**
  \brief Deletes a file whose last reference went away.
  \param p  The file, or NULL.
*/
// 0x83A23878
void AptSharedPtrDelete(AptFile *p)
{
    delete p;
}

/**
  \brief Moves an expected file from one state to another, or starts expecting it.
  \param name        The file name.
  \param lookFor     The state the file must be in to change.
  \param setTo       Its new state.
  \param ifNotFound  The state a file not expected yet starts in.
*/
// 0x83A26F98
void AptSavedInputCheckpoints::updateState(const EAStringC &name, AptFileSavedInputState::State lookFor, AptFileSavedInputState::State setTo, AptFileSavedInputState::State ifNotFound)
{
    for (FileSavedInputStateVector::Iterator i = mPending.Begin(); i != mPending.End(); ++i)
    {
        if (i->GetName() == name)
        {
            if (i->GetState() == lookFor)
            {
                i->SetState(setTo);
            }
            return;
        }
    }
    mPending.PushBack(AptFileSavedInputState(name, ifNotFound));
}

/**
  \brief A checkpoint of the saved inputs: playback waits for the file until it is loaded and
  linked.
  \param s  The file name.
*/
// 0x83A27230
void AptSavedInputCheckpoints::Checkpoint(const EAStringC &s)
{
    for (FileSavedInputStateVector::Iterator i = mPending.Begin(); i != mPending.End(); ++i)
    {
        if (i->GetName() == s)
        {
            if (i->GetState() == AptFileSavedInputState::LoadedButNotAtCheckpoint)
            {
                i->SetState(AptFileSavedInputState::ReadyToBeLinked);
            }
            return;
        }
    }

    if (GetTargetSim()->GetLoader()->IsLoaded(s))
    {
        mPending.PushBack(AptFileSavedInputState(s, AptFileSavedInputState::ReadyToBeLinked));
    }
    else
    {
        mPending.PushBack(AptFileSavedInputState(s, AptFileSavedInputState::ExpectedBySavedInputButUnavailable));
    }
}

/**
  \brief A file finished loading during saved-input playback.
  \param s  The file name.
*/
// 0x83A275E8
void AptSavedInputCheckpoints::FileLoaded(const EAStringC &s)
{
    updateState(s, AptFileSavedInputState::ExpectedBySavedInputButUnavailable,
        AptFileSavedInputState::ReadyToBeLinked,
        AptFileSavedInputState::LoadedButNotAtCheckpoint);
}

/**
  \brief Copies the file list into an array (each element takes a reference).
  \param aFilePtrs  The array.
  \param nMaxSize   Its size (asserts when there are more files).
*/
// 0x83A295E0
void AptLoader::GetFileVector(AptFilePtr *aFilePtrs, int nMaxSize)
{
    int j = 0;
    for (RawFileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
    {
#line 550
        APT_ASSERT(j < nMaxSize);
        aFilePtrs[j++] = AptFilePtr(*i);
    }
}

/**
  \brief Cancels the load of a file: frees the data of a pending load, and cancels the loads of
  the files it imports that no linked file imports; the file goes when its last reference does.
  \param sFilename  The file name.
*/
// 0x83A29738
void AptLoader::CancelPreloadedAnimation(const EAStringC &sFilename)
{
    AptAssertIsSimulationThread();

    AptFilePtr f = findFile(sFilename);
    if (!f)
    {
        return;
    }

    AptFile::State state = f->GetState();
    if (state == AptFile::Queued)
    {
        // Nothing is loaded yet.
    }
    else if (state == AptFile::WaitingForData)
    {
        // pfnLoadAnimation was called, but the auxiliary library may not have completed the load
        // (AptCompleteAnimationAsyncLoad sets the user data): free it only when it is there.
        if (f->GetUserData())
        {
            gAptFuncs.pfnFreeAnimation(f->GetUserData());
        }
    }
    else if ((state == AptFile::WaitingForImports) || (state == AptFile::Resolved) || (state == AptFile::Zombie))
    {
        // Cancel the imported files too, unless a linked animation imports them (only the linked
        // files are checked, not the imports of every playing movie).
        for (int j = 0; j < f->GetMainCharacter()->animation.nImports; j++)
        {
            AptFilePtr fTemp = findFile(EAStringC(f->GetMainCharacter()->animation.aImports[j].szFile));
            if (fTemp)
            {
                if (!GetTargetSim()->GetLinker()->isFileImported(fTemp))
                {
                    CancelPreloadedAnimation(EAStringC(f->GetMainCharacter()->animation.aImports[j].szFile));
                }
            }
        }
    }

    // Dropping the last reference deletes the file, which takes it out of the list and frees
    // its resolved data.
    f.Reset();
}

/// Cancels every file still in the list.
// 0x83A2B098
AptLoader::~AptLoader()
{
    AptAssertIsSimulationThread();

    while (!mFiles.Empty())
    {
        RawFileList::Iterator i = mFiles.Begin();
        CancelPreloadedAnimation((*i)->GetName());
        if (i == mFiles.Begin())
        {
            // A reference to the file remains: drop the entry anyway.
            mFiles.Erase(i);
        }
    }
}

/**
  \brief The data of a file has been loaded (the auxiliary library's callback): resolves the
  animation and moves the file on to wait for its imports.
  \param f            The file.
  \param pData        The .apt data, or NULL when the load was cancelled.
  \param pConstTable  The .const data (freed here).
  \param pUserData    The auxiliary library's handle of the file.
*/
// 0x83A2B150
void AptLoader::CompleteLoad(AptFilePtr f, void *pData, void *pConstTable, void *pUserData)
{
    AptAssertIsSimulationThread();

    // The load was cancelled: just drop the file.
    if (pData == 0)
        return;

#line 852
    APT_ASSERT(f->GetState() == AptFile::WaitingForData);

    unsigned char *pBase = (unsigned char *)pData;
    AptConstFile *pConstFile = (AptConstFile *)pConstTable;

    APT_RESOLVE(pConstFile->pMainCharacter);
    pConstFile->pMainCharacter->animation.Resolve(pData, pConstFile, pUserData, f);

    f->setDataPointers(pData, pConstFile->pMainCharacter, pUserData);
    f->setState(AptFile::WaitingForImports);

    APT_UNRESOLVE(pConstFile->pMainCharacter);
    gAptFuncs.pfnFreeConstantTable(pConstTable);
}

/**
  \brief Queues a loaded file for linking (once).
  \param f  The file.
*/
// 0x83A2D008
void AptLinker::Notify(AptFilePtr f)
{
    for (FilePtrVector::Iterator i = mLoadedFilesWaitingForLink.Begin(); i != mLoadedFilesWaitingForLink.End(); ++i)
    {
        if (i->pData == f.pData)
            return;
    }
    mLoadedFilesWaitingForLink.PushBack(f);
}

/**
  \brief A file is resolved: the current target's linker queues it, and saved-input playback
  records that it loaded.
  \param f  The file.
*/
// 0x83A2D1C8
void GlobalNotificationFunction(AptFilePtr f)
{
    AptAssertIsSimulationThread();

    GetTarget()->GetLinker()->Notify(f);
    if (gSIPlayback.pSavedInputs)
    {
        gpSavedInputCheckpoints->FileLoaded(f->GetName());
    }
}

/**
  \brief Passes a resolved file on (GlobalNotificationFunction).
  \param f  The file.
*/
// 0x83A2D9C8
void AptLoader::notify(AptFilePtr f)
{
    AptAssertIsSimulationThread();

    GlobalNotificationFunction(f);
}

/**
  \brief Moves the files as far as possible through their states: starts the loads of queued
  files and resolves the files whose imports are loaded (which may let more files resolve, so
  it runs until nothing moves to resolved).
*/
// 0x83A2DAB0
void AptLoader::Update()
{
    AptAssertIsSimulationThread();

    bool bMovedToResolved = false;
    do
    {
        bMovedToResolved = false;
        for (RawFileList::Iterator i = mFiles.Begin(); i != mFiles.End(); ++i)
        {
            for (; i != mFiles.End();)
            {
                AptFilePtr f(*i);
                AptFile::State state = f->GetState();
                if (state == AptFile::Queued)
                {
                    f->setState(AptFile::WaitingForData);
                    gAptFuncs.pfnLoadAnimation(f->GetName().c_str(), f);
                    // The callback may change the list: start over. When it emptied the list,
                    // the outer ++i reads through NULL (a library bug, fixed in later versions).
                    i = mFiles.Begin();
                }
                else if (state == AptFile::WaitingForData)
                {
                    break;
                }
                else if (state == AptFile::WaitingForImports)
                {
                    if (AllImportsAvailable(f))
                    {
                        f->setState(AptFile::Resolved);
                        bMovedToResolved = true;
                        f->GetMainCharacter()->animation.Link(f->GetMainCharacter(), f->GetUserData());
                        notify(f);
                    }
                    else
                    {
                        break;
                    }
                }
                else if (state == AptFile::Resolved || state == AptFile::Zombie || state == AptFile::Unloaded)
                {
                    break;
                }
                else
                {
#line 813
                    APT_ASSERT(false && "Invalid File in the file List!!!");
                    // Take it out of the list to prevent a crash (this only hides the problem).
                    Invalidate(f.pData);
                    break;
                }
            }
        }
    } while (bMovedToResolved);
}

/**
  \brief Re-links the movie clip a file was loaded into with another file (a file loaded again
  while its previous copy is still in use).
  \param f1  The file whose movie clip is taken.
  \param f2  The file that goes into it.
*/
// 0x83A2DDE8
void AptLinker::SwapOut(AptFilePtr f1, AptFilePtr f2)
{
    Notify(f2);
    ThingyPtr pThingy = *(findThingy(f1));
    AptCIH *pTarget = pThingy->GetTarget();
    ThingyList::Iterator pThingy2 = findThingy(pTarget);
    if (pThingy2 == mThingys.End())
    {
        mThingys.PushFront(ThingyPtr(new AptLinkerThingy(f2, pTarget)));
    }
    else
    {
        mThingys.Erase(pThingy2);
        mThingys.PushFront(ThingyPtr(new AptLinkerThingy(f2, pTarget)));
    }
}

/**
  \brief Replaces a zombie movie clip (one that must stay alive) with a new, empty one in its
  place; any other movie clip is just marked unloaded.
  \param pCIH  The movie clip.
  \return      The replacement, or \a pCIH when it was no zombie.
*/
// 0x83A300E8
AptCIH *AptLinker::ConvertToZombie(AptCIH *pCIH)
{
    AptAssertIsSimulationThread();

    if (pCIH->GetCIHState() == AptCIH::AptCIHState_Zombie)
    {
        ThingyList::Iterator j = findThingy(pCIH);
        ThingyPtr pThingy = *j;
        AptFile *pFileTemp = pThingy->GetFile().Get();

        // A file that is no zombie yet becomes one (gpZombieVector cleans it up); its entry goes
        // here, else the linker would keep the original movie clip.
        if (pFileTemp->GetState() != AptFile::Zombie)
        {
            mThingys.Erase(j);
            pFileTemp->setState(AptFile::Zombie);
        }

        AptCIH *pNewItem = new AptCIH(NULL, pCIH->GetDisplayListParent());

        AptCIH *pCIHParent = pCIH->GetDisplayListParent();
        if (pCIHParent)
        {
            // A sprite.
            pCIHParent->ReplaceZombieChild(pNewItem, pCIH);
            pCIH->AddRef();
            pCIH->setIsDefined(1);      // removeObject set it undefined
        }
        else
        {
            // An animation loaded into a level.
            pNewItem->GetCharacterInst()->CopyRenderDataFrom(pCIH->GetCharacterInst());
            pNewItem->GetCharacterInst()->SetDepth(pCIH->GetDepth());

            AptCIH *pPrev = pCIH->GetDisplayListPrevious();
            GetTargetSim()->GetAnimationTarget()->GetDisplayList()->removeObject(pCIH);
            pCIH->AddRef();
            pCIH->setIsDefined(1);      // removeObject set it undefined
            GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->insert(pPrev, pNewItem);
        }

        pNewItem->AddRef();
        pCIH->setGCRoot(1);
        ReplaceReferences(pCIH, pNewItem);

        AptDebuggerPrint(kAptDebugMsgDebugLvl, "####### Swaping zombie[%i : %x] with[%i : %x]\n", pCIH->getRefCount(), pCIH, pNewItem->getRefCount(), pNewItem);
        return pNewItem;
    }
    else
    {
        pCIH->SetCIHState(AptCIH::AptCIHState_Unloaded);
    }
    return pCIH;
}

/**
  \brief Starts loading a file into a movie clip (loadMovie): the movie clip is unloaded and an
  entry links it with the file; an empty file name unloads the movie clip.
  \param filename  The file name ("" unloads).
  \param sTarget   The path of the movie clip.
*/
// 0x83A37CE8
void AptLinker::Load(const EAStringC &filename, EAStringC sTarget)
{
    AptAssertIsSimulationThread();

    AptValue *pTarget = gAptActionInterpreter.getVariable(_AptGetAnimationAtLevel(0), NULL, &sTarget);
    if (pTarget == 0 || !pTarget->isCIH(false))
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "target ('%s') for '%s' is undefined; not loading\n", sTarget.c_str(), filename.c_str());
        return;
    }

    // No two entries may load into the same movie clip.
    for (ThingyList::Iterator i = mThingys.Begin(); i != mThingys.End(); ++i)
    {
        for (ThingyList::Iterator j = mThingys.Begin(); j != mThingys.End(); ++j)
        {
            if (i != j)
            {
#line 1330
                APT_ASSERT((*i)->GetTarget() != (*j)->GetTarget());
            }
        }
    }

    AptCIH *pCIH = pTarget->c_cih(false);
    AptFilePtr f;
    if (filename == EAStringC(""))
    {
        /* nothing */
    }
    else
    {
        f = GetTargetSim()->GetLoader()->IsLoaded(filename);
        if (f.pData == NULL)
        {
            // It is not loaded, or only partially.
            f = GetTargetSim()->GetLoader()->Load(filename);
            if (f->GetState() == AptFile::Unloaded)
            {
                f->setState(f->GetPrevState());
                if (f->GetState() == AptFile::Resolved)
                {
                    Notify(f);
                }
            }
        }
        else
        {
            Notify(f);
        }
    }

    extern bool gbDumpOnLoadAnimation;
    if (gbDumpOnLoadAnimation)
    {
        extern void PrintObjectMapXML(const char *);
        PrintObjectMapXML(filename.c_str());
    }

#line 1373
    APT_ASSERT(pCIH->GetCIHState() != AptCIH::AptCIHState_Zombie);
    pCIH->SetCIHState(AptCIH::AptCIHState_Unloaded);
    pCIH->setIsDefined(1);
    pCIH->SetDirtyState(false, false);      // not dirty: no time wasted ticking it next frame

    ThingyList::Iterator pThingy = findThingy(pCIH);
    if (pThingy != mThingys.End())
    {
        mThingys.Erase(pThingy);
    }

    if (f.pData != NULL)
    {
        mThingys.PushFront(ThingyPtr(new AptLinkerThingy(f, pCIH)));
    }
    else
    {
        if (pCIH->IsLevelInst())
        {
            // Unloading a level: nothing to do.
        }
        else if (!pCIH->IsAnimationInst())
        {
            AptFilePtr ret(new AptFile(filename));
            f = ret;
            f->setState(AptFile::Unloaded);
            mThingys.PushFront(ThingyPtr(new AptLinkerThingy(f, pCIH)));
        }
        else
        {
            // unloadMovie of an animation: an unloaded file on the linker list makes Update
            // process the movie clip.
            AptFilePtr filePtr(new AptFile(filename));
            filePtr->setState(AptFile::Unloaded);
            mThingys.PushFront(ThingyPtr(new AptLinkerThingy(filePtr, pCIH)));
        }
    }
}

/**
  \brief Updates the loader, then links: movie clips whose file was unloaded get an empty level
  instance (or become zombies), and every loaded file waiting for its movie clip becomes its
  animation instance, runs its first frame and is reported to the application.
*/
// 0x83A3FEA0
void AptLinker::Update()
{
    AptAssertIsSimulationThread();

    GetTargetSim()->GetLoader()->Update();

    if (gSIPlayback.pSavedInputs && !gpSavedInputCheckpoints->CanLinkPendingFiles())
        return;

    int nOrigLength = mLoadedFilesWaitingForLink.Size();
    FilePtrVector::Iterator i = mLoadedFilesWaitingForLink.Begin();

    // Unloads.
    for (ThingyList::Iterator j = mThingys.Begin(); j != mThingys.End(); j++)
    {
        ThingyPtr pThingy = *j;
        if (pThingy->GetTarget() && pThingy->GetFile()->GetState() == AptFile::Unloaded)
        {
            AptCIH *pTarget = pThingy->GetTarget();
            int nTmpD = pTarget->GetDepth();
            pTarget->SetCIHState(AptCIH::AptCIHState_Normal);
            pTarget->ClearCIH(false);
            if (pTarget->GetCIHState() == AptCIH::AptCIHState_Zombie)
            {
                pTarget = ConvertToZombie(pTarget);
                pTarget->GetCharacterInst()->SetDepth(nTmpD);
            }
            else
            {
                pTarget->SetCharacterInst(new AptCharacterLevelInst(NULL, NULL), true);
                pTarget->GetCharacterInst()->SetDepth(nTmpD);
                mThingys.Erase(j);
            }

            // Start over; the loop's j++ skips the first entry (as in later versions).
            j = mThingys.Begin();
            if (mThingys.Empty())
            {
                break;
            }
        }
    }

    // Links.
    while (i != mLoadedFilesWaitingForLink.End())
    {
        bool flag = false;
        AptFilePtr f = *i;
        for (ThingyList::Iterator j = mThingys.Begin(); j != mThingys.End(); j++)
        {
            ThingyPtr pThingy = *j;
            if (pThingy->GetFile().Get() == f.Get() && !pThingy->IsAttachedToMovie())
            {
                AptCIH *pTarget = pThingy->GetTarget();
                AptCharacterAnimationInst *cai = new AptCharacterAnimationInst(pTarget, f->GetMainCharacter(), f);

                // The Flash version of the first animation linked is the library's.
                int SwfID = AptGetSwfVersion();
                if (SwfID == 0)
                {
                    SwfID = cai->GetSwfVersion();
                    AptSetSwfVersion(SwfID);
                }

                // Clean out the target if it already had a hash.
                if (pTarget->GetCharacterInst()->GetNativeHash() != NULL)
                {
                    pTarget->ClearCIH(true);
                    pTarget->ForceCleanNativeHash();
                }

                pTarget->SetCIHState(AptCIH::AptCIHState_Normal);
                pTarget->SetCharacterInst(cai, true);
                pTarget->setIsDefined(1);
                pTarget->GetSpriteInstBase()->mnFrame = -1;
                // Its onLoad runs too (FR 380, async load complete function).
                pTarget->GetSpriteInstBase()->mbJustLoaded = 1;

                pTarget->SetDirtyState(true, false);    // dirty: its parents tick it
                pTarget->tick();
                pTarget->SetDirtyState(true, true);
                pThingy->SetAttachedToMovie(true);

                // Tell the auxiliary library the animation is loaded (the callback is optional).
                if (gAptFuncs.pfnLoadAnimationCompleted)
                {
                    gAptFuncs.pfnLoadAnimationCompleted(f->GetName().c_str(), pTarget->GetInstanceName().c_str());
                }

                if (gbSavedInputsEnabled)
                {
                    AptSavedInputRecordCheckpoint inputRecord;
                    const EAStringC &sName = f->GetName();
                    int nLength = sName.Size();
                    inputRecord.nTick = gnCurTick;
                    inputRecord.szBuf[0] = SET_CHECKPOINT_INPUT(1);
                    strcpy(&inputRecord.szBuf[1], sName.c_str());
                    nLength += (5 + 1);     // the tick and the type byte, and the '\0'

                    // Records are 4-byte aligned (big endian).
                    if (nLength & 0x03)
                    {
                        nLength += 4;
                        nLength &= ~0x03;
                    }
                    gAptFuncs.pfnDebugAddSavedInput(&inputRecord, nLength);
                }

                // Files loaded meanwhile (the first frame may load more) invalidate the vector's
                // debug iterators: start over.
                if (nOrigLength != mLoadedFilesWaitingForLink.Size())
                {
                    i = mLoadedFilesWaitingForLink.Begin();
                    nOrigLength = mLoadedFilesWaitingForLink.Size();
                    flag = true;
                    break;
                }
            }
        }

        if (!flag)
        {
            ++i;
        }
    }

    if (gSIPlayback.pSavedInputs)
        gpSavedInputCheckpoints->AllLinked();

    if (nOrigLength > 0)
    {
        FilePtrVector tmp = FilePtrVector();
        mLoadedFilesWaitingForLink.Swap(tmp);
        GetTargetSim()->GetAnimationTarget()->RunActions();
    }
}
