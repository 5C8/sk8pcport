// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Plasma SDK utilities: checksum, ID strings, address conversion, heap string, arena, heap list, error queue.


#include "fesl/internal/util.h"

#include "dirtyaddr.h"
#include "fesl/internal/addressimpl.h"

#include <exception>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <winsockx.h>

namespace Fesl {

/**
  \brief Computes the 16-bit one's complement sum of a buffer, as the IP checksum does.
  \param passedInData  The data, read as signed 16-bit words.
  \param dataSize      Size of the data in bytes; an odd last byte is left out.
  \return              The complemented sum; only its low 16 bits are significant.
*/
// 0x8324B748
__int64 Utilities::GenerateCheckSum(void *passedInData, unsigned int dataSize)
{
    __int64 sum = 0;

    dataSize -= dataSize % 2;
    short *buf = (short *)passedInData;

    // As shipped, the loop counts bytes, not words: it adds dataSize words, which reads twice
    // the given size.
    while (dataSize--)
    {
        sum += *buf;
        buf++;

        // End-around carry: drop the carry out of the low 16 bits and add 1.
        if (sum & 0xFFFF0000)
        {
            sum &= 0xFFFF;
            sum++;
        }
    }

    return ~(sum & 0xFFFF);
}

/// \brief Returns the bytes a copy of str takes: strlen(str) + 1, or 0 for NULL.
// 0x8324B840
unsigned int Utilities::SafeStringAllocSize(const char *str)
{
    if (str == NULL)
        return 0;

    return strlen(str) + 1;
}

/// \brief Returns the bytes a copy of the wide string str takes (terminator included), or 0 for NULL.
// 0x8324B888
unsigned int Utilities::SafeStringAllocSize(const wchar_t *str)
{
    if (str == NULL)
        return 0;

    return (wcslen(str) + 1) * sizeof(wchar_t);
}

/**
  \brief Converts a Fesl address into a DirtySock address.
  \param fesl   The address: an internet pair (its demangled address is used), a XUID or an
                Xbox 360 session.
  \param dirty  Receives the DirtySock address.
  \return       True on success; false for any other address type.
*/
// 0x8324B8D8
bool Utilities::FeslAddressToDirtySockAddress(Address *fesl, DirtyAddrT *dirty)
{
    if (fesl->GetType() == AddressInternetPair)
    {
        unsigned int address = fesl->GetDemangledAddress()->GetAddress();
        return DirtyAddrFromHostAddr(dirty, &address) == TRUE;
    }
    else if (fesl->GetType() == AddressXuid)
    {
        // '$' and the XUID in decimal.
        dirty->strMachineAddr[0] = '$';
        sprintf(&dirty->strMachineAddr[1], "%I64u", ((XuidAddress *)fesl)->GetXuid());
        return true;
    }
    else if (fesl->GetType() == AddressXb360Session)
    {
        // The raw session ID.
        XNKID xnkid = ((Xb360SessionAddress *)fesl)->GetSessionId();
        memcpy(dirty->strMachineAddr, &xnkid, sizeof(xnkid));
        return true;
    }
    else
    {
        FESL_VERIFY(false && "Unknown address type");
        return false;
    }
}

/**
  \brief Writes the arrayCount IDs into buffer as decimal numbers separated by del; an ID that
         does not fit into bufferSize (with its delimiter and the terminator) ends the string.
*/
// 0x8324BA48
void Utilities::BuildDelimitedString(const __int64 iDs[], unsigned int arrayCount, char *buffer, unsigned int bufferSize, char del)
{
    buffer[0] = '\0';
    if (arrayCount < 1)
        return;

    char uidStr[33];
    unsigned int bufLen = 0;
    char delStr[2] = { del, '\0' };
    unsigned int uidStrLen = 0;
    for (unsigned int i = 0; i < arrayCount; i++)
    {
        sprintf(uidStr, "%I64d", iDs[i]);
        uidStrLen = strlen(uidStr);
        if (uidStrLen + bufLen + 1 >= bufferSize)
        {
            FESL_VERIFY(false && "Not enough space.");
            break;
        }
        if (i > 0)
        {
            strcat(buffer, delStr);
            bufLen++;
        }
        strcat(buffer, uidStr);
        bufLen += uidStrLen;
    }
}

/**
  \brief Writes the numIds persistent IDs into buffer separated by del, as BuildDelimitedString does.
*/
// 0x8324BBE0
void Utilities::BuildDelimitedGameString(const char *persistentIds[], unsigned int numIds, char *buffer, unsigned int bufferSize, char del)
{
    buffer[0] = '\0';
    if (numIds < 1)
        return;

    unsigned int bufLen = 0;
    char delStr[2] = { del, '\0' };
    unsigned int idStrLen = 0;
    for (unsigned int i = 0; i < numIds; i++)
    {
        idStrLen = strlen(persistentIds[i]);
        if (idStrLen + bufLen + 1 >= bufferSize)
        {
            FESL_VERIFY(false && "Not enough space");
            break;
        }

        // A delimiter before every ID but the first.
        if (i > 0)
        {
            strcat(buffer, delStr);
            bufLen++;
        }

        strcat(buffer, persistentIds[i]);
        bufLen += idStrLen;
    }
}

/**
  \brief Returns the current time.
  \return  Seconds since 1970-01-01 00:00 UTC.
*/
// 0x8324BD70
__int64 Utilities::GetCurrentSeconds()
{
    __time64_t curTime;
    _time64(&curTime);
    return curTime;
}

/**
  \brief Creates an empty string (no buffer).
*/
// 0x8324BDD8
HeapString::HeapString()
: mBuffer(NULL),
  mLength(0)
{
}

/**
  \brief Frees the buffer.
*/
// 0x8324BE20
HeapString::~HeapString()
{
    if (mBuffer != NULL)
        AllocatorImpl::InternalInstance()->Free(mBuffer, ALLOCATION_TYPE_DEFAULT);

    mBuffer = NULL;
    mLength = 0;
}

/**
  \brief Copies str into the string, replacing the buffer when it is too small.
  \param str  The string to copy (not NULL).
*/
// 0x8324BEA0
void HeapString::Set(const char *str)
{
    unsigned int slen = strlen(str);
    // mLength is the size of the buffer, terminator included.
    if (slen >= mLength)
    {
        mLength = slen + 1;
        AllocatorImpl::InternalInstance()->Free(mBuffer, ALLOCATION_TYPE_DEFAULT);
        mBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(mLength, ALLOCATION_TYPE_DEFAULT);
    }

    FESL_VERIFY(mBuffer != NULL);
    strcpy(mBuffer, str);
}

/// \brief Creates an empty arena (no buffer, nothing reserved).
// 0x8324BFD8
AllocationArena::AllocationArena()
: mBuffer(NULL),
  mSize(0),
  mFreePos(0)
{
}

/// \brief Frees the buffer.
// 0x8324C028
AllocationArena::~AllocationArena()
{
    Clear();
}

/// \brief Reserves size bytes, after padding the reserved size to a 4-byte boundary.
// 0x8324C050
void AllocationArena::ReserveSpace(unsigned int size)
{
    // The padding Alloc adds when it aligns.
    mSize += (4 - mSize % 4) % 4 + size;
}

/// \brief Reserves room for a copy of str (CopyString).
// 0x8324C0C0
void AllocationArena::ReserveStringSpace(const char *str)
{
    mSize += Utilities::SafeStringAllocSize(str);
}

/// \brief Reserves room for a copy of the wide string str (CopyWString).
// 0x8324C108
void AllocationArena::ReserveStringSpace(const wchar_t *str)
{
    mSize += Utilities::SafeStringAllocSize(str);
}

/// \brief Allocates the buffer for the reserved size (freeing the old one); nothing is used yet.
// 0x8324C150
void AllocationArena::Preallocate()
{
    AllocatorImpl::InternalInstance()->Free(mBuffer, ALLOCATION_TYPE_DEFAULT);
    mFreePos = 0;
    mBuffer = (char *)AllocatorImpl::InternalInstance()->Alloc(mSize, ALLOCATION_TYPE_DEFAULT);
}

/// \brief Frees the buffer and forgets the reserved size.
// 0x8324C1F0
void AllocationArena::Clear()
{
    AllocatorImpl::InternalInstance()->Free(mBuffer, ALLOCATION_TYPE_DEFAULT);
    mBuffer = NULL;
    mSize = 0;
    mFreePos = 0;
}

/// \brief Hands out size bytes of the buffer (4-byte aligned when align is set), NULL when full.
// 0x8324C270
void *AllocationArena::Alloc(unsigned int size, bool align)
{
    unsigned int padding = align ? (4 - mFreePos % 4) % 4 : 0;

    if (size + mFreePos + padding > mSize)
    {
        FESL_VERIFY(false && "No space to alloc.");
        return NULL;
    }

    void *result = mBuffer + mFreePos + padding;
    mFreePos += size + padding;
    return result;
}

/// \brief Does nothing: the arena's memory is released all at once (Clear).
// 0x8324C3C8
void AllocationArena::Free(void *ptr)
{
}

/// \brief Copies str into the arena; NULL for NULL or when the arena is full.
// 0x8324C3F0
char *AllocationArena::CopyString(const char *str)
{
    if (str == NULL)
        return NULL;
    unsigned int len = strlen(str) + 1;
    char *data = (char *)Alloc(len, false);
    if (data == NULL)
        return NULL;
    strcpy(data, str);
    return data;
}

/// \brief Copies the wide string str into the arena; NULL for NULL or when the arena is full.
// 0x8324C488
wchar_t *AllocationArena::CopyWString(const wchar_t *str)
{
    if (str == NULL)
        return NULL;
    unsigned int len = Utilities::SafeStringAllocSize(str);
    wchar_t *data = (wchar_t *)Alloc(len, false);
    if (data == NULL)
        return NULL;
    wcscpy(data, str);
    return data;
}


/// Block of a singly linked list of heap blocks: a next pointer followed by Data (private to this file;
/// internal/util.h only names it for HeapList).
class HeapListBlock
{
    HeapListBlock *mNext;

public:
    /// \brief Returns the next block, NULL for the last one.
    // 0x83277DA0
    HeapListBlock *Next()
    {
        return mNext;
    }
    // 0x83277DD0: links b in after this block.
    void SetNext(HeapListBlock *b)
    {
        mNext = b;
    }

    static HeapListBlock *Create(unsigned int size);
    // 0x83277E00: returns the block's data, which follows the block header.
    void *Data()
    {
        HeapListBlock *b = this;
        return b + 1;
    }
};


/**
  \brief Allocates an unlinked block with size bytes of data on the Plasma heap.
  \param size  Size of the data.
  \return      The block.
*/
// 0x8324C520
HeapListBlock *HeapListBlock::Create(unsigned int size)
{
    // The data follows the block header.
    HeapListBlock *b = (HeapListBlock *)AllocatorImpl::InternalInstance()->Alloc(size + sizeof(HeapListBlock), ALLOCATION_TYPE_DEFAULT);
    b->mNext = NULL;
    return b;
}
/// \brief Creates an empty list.
// 0x8324C598
HeapList::HeapList()
{
    mNumElements = 0;
    mFirst = NULL;
    mLast = NULL;
}
/// \brief Frees all blocks.
// 0x8324C5E8
HeapList::~HeapList()
{
    Clear();
}
/// \brief Frees all blocks and empties the list.
// 0x8324C610
void HeapList::Clear()
{
    HeapListBlock *block = mFirst;

    while (block != NULL)
    {
        HeapListBlock *next = block->Next();
        AllocatorImpl::InternalInstance()->Free(block, ALLOCATION_TYPE_DEFAULT);
        block = next;
    }

    mNumElements = 0;
    mFirst = NULL;
    mLast = NULL;
}
/// \brief Appends a block with size bytes of data and returns the data.
// 0x8324C6C0
void *HeapList::Append(unsigned int size)
{
    HeapListBlock *block = HeapListBlock::Create(size);
    if (mLast == NULL)
    {
        mFirst = block;
    }
    else
    {
        mLast->SetNext(block);
    }
    mLast = block;
    mNumElements++;
    return block->Data();
}
/// \brief Returns the data of the first block, NULL when the list is empty.
// 0x8324C760
void *HeapList::GetFirst()
{
    return (mNumElements != 0) ? mFirst->Data() : NULL;
}
/// \brief Frees the first block, if any.
// 0x8324C7C8
void HeapList::RemoveFirst()
{
    if (mFirst == NULL)
        return;
    HeapListBlock *next = mFirst->Next();
    AllocatorImpl::InternalInstance()->Free(mFirst, ALLOCATION_TYPE_DEFAULT);
    mFirst = next;
    if (mFirst == NULL)
    {
        mLast = NULL;
    }
    mNumElements--;
}
// 0x8324C888: an empty error case (error code 0, no functor; the user data is left unset).
ErrorCase::ErrorCase()
{
    mErrorCode = 0;
}
// 0x8324C8D0: an error case for errorCode that calls functor, without user data.
ErrorCase::ErrorCase(int errorCode, Functor2<Transaction *,void *> &functor)
{
    mErrorCode = errorCode;
    mFunctor = functor;
    mUserData = NULL;
}
ErrorCase::~ErrorCase()  // 0x8324C990
{
}
// 0x8324C9B0: returns the error code.
int ErrorCase::GetErrorCode() const
{
    return mErrorCode;
}
// 0x8324C9E0: returns a copy of the functor.
const Functor2<Transaction *,void *> ErrorCase::GetFunctor() const
{
    return mFunctor;
}
// 0x8324CA78: returns the user data passed to the functor.
void *ErrorCase::GetUserData()
{
    return mUserData;
}
// 0x8324CAA8: an empty queue.
ErrorQueue::ErrorQueue()
{
    // No case yet (see AddNewErrorCase).
    mCurrError = -1;
}
ErrorQueue::~ErrorQueue()  // 0x8324CB00
{
}
// 0x8324CB40: takes the latest error case off the queue into error; false (queue reset to -1) when empty.
bool ErrorQueue::GetNextErrorCase(ErrorCase *error)
{
    // The cases are taken off in the reverse order of their adding.

    mCurrError--;
    if (mCurrError >= 0 && mCurrError < MAX_ERROR_CASES)
    {
        // Copy the case out.
        error->mFunctor = mErrorCasesArray[mCurrError].mFunctor;
        error->mErrorCode = mErrorCasesArray[mCurrError].mErrorCode;
        error->mUserData = mErrorCasesArray[mCurrError].mUserData;

        return true;
    }

    // Empty: start again at slot 0.
    mCurrError = -1;
    return false;

}
bool ErrorQueue::AddNewErrorCase(ErrorCase *errorCase)  // 0x8324CC78: adds a copy of errorCase; false when the queue is full
{
    return AddNewErrorCase(errorCase->GetErrorCode(), errorCase->GetFunctor(), errorCase->GetUserData());
}
// 0x8324CD48: adds an error case (errorCode, the functor to call, which must be valid, and its userData).
bool ErrorQueue::AddNewErrorCase(int errorCode, Functor2<Transaction *,void *> functor, void *userData)
{
    FESL_VERIFY(functor.IsValid());
    // mCurrError is -1 in a new queue and after GetNextErrorCase found the queue empty: start at slot 0.
    if (mCurrError == -1)
    {
        mCurrError = 0;
    }

    // Store the case in the next free slot.
    if (mCurrError < MAX_ERROR_CASES)
    {
        mErrorCasesArray[mCurrError].mErrorCode = errorCode;
        mErrorCasesArray[mCurrError].mFunctor = functor;
        mErrorCasesArray[mCurrError].mUserData = userData;

        mCurrError++;
        return true;
    }

    // All MAX_ERROR_CASES slots are taken (GetNextErrorCase takes off the most recently added
    // case).
    FESL_VERIFY(false && "No room for Error Case");
    return false;
}

} // namespace Fesl
