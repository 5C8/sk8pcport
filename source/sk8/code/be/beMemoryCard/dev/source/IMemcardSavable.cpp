// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::IMemcardSavable: a savable's nested chunk in the profile save and the typed chunk readers and writers.
#include "be/beMemoryCard/dev/include/imemcardsavable.hpp"
#include "be/beMemoryCard/dev/include/memcardchunk.hpp"
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/beMemoryCard/dev/include/memcardprofile.hpp"
#include "be/be_profile.h"
#include "fe/fe.h"
#include "Localizer/localizer.hpp"
#include "rw/core/stdc/string.h"
#include "xcore/impl/print.h"

namespace EA {
namespace Memcard {

/// Frames a profile load popup stays up before WarningTimeout closes it (3 seconds at 60 Hz).
enum { kWarningTimeoutFrames = 180 };

// 0x838D6B28
IMemcardSavable::IMemcardSavable(const char *name)
    : mPopupID(-1)
{
    RegisterForSave(name);
}

// 0x838D6B78
void IMemcardSavable::RegisterForSave(const char *name)
{
    SetNameHash(name);
    MemcardProfile::AddSavable(this);
}

// 0x838D6BB0
bool IMemcardSavable::CanLoadData(MemcardChunk *chunk)
{
    return chunk->ChunkMatchID(mNameHash);
}

// 0x838D6BE8
void IMemcardSavable::SetNameHash(const char *name)
{
    mNameHash = MemcardChunk::StringHash(name);
}

/// Writes the save version chunk (MEMCARD_SAVE_VERSION) nested in this savable's chunk; returns the end of the data.
// 0x838D6C20
MemcardChunk *IMemcardSavable::SaveMemcardSaveVersion(MemcardChunk *buffer, char *endOfBuffer)
{
    mpEndOfBuffer = endOfBuffer;
    MemcardChunk *start = buffer;
    mpChunk = buffer;
    XCORE_ASSERT_MSG(reinterpret_cast<char *>(mpChunk) < mpEndOfBuffer, "Over ran buffer");
    mpChunk->SetID(mNameHash);
    mpChunk->SetIsNestedChunk(true);
    mpChunk = reinterpret_cast<MemcardChunk *>(mpChunk->GetData());
    WriteIntToChunk(0, MemcardManager::GetMemcardManagerSaveVersion());
    start->SetSize(reinterpret_cast<char *>(mpChunk) - reinterpret_cast<char *>(start) - sizeof(MemcardChunk));

    XCORE_ASSERT_MSG(reinterpret_cast<char *>(mpChunk) <= endOfBuffer, "Over ran buffer");

    return mpChunk;
}
/// Writes this savable's chunk: its header, then the child chunks SaveData() writes; returns the end of the data.
// 0x838D6D58
MemcardChunk *IMemcardSavable::SaveToBuffer(MemcardChunk *buffer, char *endOfBuffer)
{
    mpEndOfBuffer = endOfBuffer;
    MemcardChunk *start = buffer;
    mpChunk = buffer;
    XCORE_ASSERT_MSG(reinterpret_cast<char *>(mpChunk) < mpEndOfBuffer, "Over ran buffer");
    mpChunk->SetID(mNameHash);
    mpChunk->SetIsNestedChunk(true);
    mpChunk = reinterpret_cast<MemcardChunk *>(mpChunk->GetData());
    SaveData();
    start->SetSize(reinterpret_cast<char *>(mpChunk) - reinterpret_cast<char *>(start) - sizeof(MemcardChunk));

    XCORE_ASSERT_MSG(reinterpret_cast<char *>(mpChunk) <= endOfBuffer, "Over ran buffer");

    return mpChunk;
}
/// Reads the save version chunk; a version other than MEMCARD_SAVE_VERSION resets the profile. Returns the version read.
// 0x838D6E90
int IMemcardSavable::LoadMemcardSaveVersion(MemcardChunk *buffer, char *endOfBuffer)
{
    mpEndOfBuffer = endOfBuffer;
    XCORE_ASSERT_MSG(buffer < reinterpret_cast<MemcardChunk *>(endOfBuffer), "Over ran buffer");
    mpChunk = reinterpret_cast<MemcardChunk *>(buffer->GetData());
    int memVersion = 0;
    ReadInt(memVersion, true);
    XCORE_PRINT("FE", "MEMCARD_SAVE_VERSION is:%d and memcard save version read is:%d\n", MemcardManager::GetMemcardManagerSaveVersion(), memVersion);

    // A save from another version cannot be read: start from a fresh profile.
    if (MemcardManager::GetMemcardManagerSaveVersion() != memVersion)
    {
        Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
        profileBackEnd->ResetProfile();
    }

    return memVersion;
}

/// Popup callback: closes the profile load popup once it has been up for kWarningTimeoutFrames calls.
// 0x838D6F80
void IMemcardSavable::WarningTimeout(int screenId, int buttonIndex, void *pObject)
{
    static int timeout = 0;

    ++timeout;
    if (timeout > kWarningTimeoutFrames && MemcardManager::Get()->GetProfileLoadPopupID() != -1)
    {
        timeout = 0;
        Sk8::FE::FrontEndManager *fe = &SingletonHolder<Sk8::FE::FrontEndManager, DynamicMemorySingletonTypeTraits<Sk8::FE::FrontEndManager> >::Instance();
        fe->ClosePopup(MemcardManager::Get()->GetProfileLoadPopupID());
    }
}


/// Reads this savable's chunk: the child chunks are read by LoadData().
// 0x838D7018
void IMemcardSavable::LoadFromBuffer(MemcardChunk *buffer, char *endOfBuffer)
{
    mpEndOfBuffer = endOfBuffer;
    XCORE_ASSERT_MSG(buffer < reinterpret_cast<MemcardChunk *>(endOfBuffer), "Over ran buffer");
    mpChunk = reinterpret_cast<MemcardChunk *>(buffer->GetData());
    LoadData();
}

/**
  \brief Writes an int chunk and moves to the next chunk.
  \param hash   Chunk ID.
  \param value  Value.
*/
// 0x838D70B0
void IMemcardSavable::WriteIntToChunk(int hash, int value)
{
    if (mpChunk != NULL)
    {
        mpChunk->SetID(hash);
        mpChunk->SetSize(sizeof(int));
        char *data = mpChunk->GetData();
        rw::core::stdc::MemCopy(data, &value, mpChunk->GetSize());
        mpChunk = mpChunk->GetNext();
    }
}

/**
  \brief Writes a 64-bit chunk and moves to the next chunk.
  \param hash   Chunk ID.
  \param value  Value.
*/
// 0x838D7148
void IMemcardSavable::WriteUInt64ToChunk(int hash, unsigned __int64 value)
{
    if (mpChunk != NULL)
    {
        mpChunk->SetID(hash);
        mpChunk->SetSize(sizeof(unsigned __int64));
        char *data = mpChunk->GetData();
        rw::core::stdc::MemCopy(data, &value, mpChunk->GetSize());
        mpChunk = mpChunk->GetNext();
    }
}

/**
  \brief Writes a data chunk and moves to the next chunk.
  \param hash  Chunk ID.
  \param data  Data to copy.
  \param size  Size of the data in bytes.
*/
// 0x838D71E0
void IMemcardSavable::WriteDataToChunk(int hash, const void *data, unsigned int size)
{
    if (mpChunk != NULL)
    {
        mpChunk->SetID(hash);
        mpChunk->SetSize(size);
        char *destData = mpChunk->GetData();
        rw::core::stdc::MemCopy(destData, data, mpChunk->GetSize());
        mpChunk = mpChunk->GetNext();
    }
}

/**
  \brief Writes a string chunk and moves to the next chunk.
  \param hash   Chunk ID.
  \param value  String.
  \param size   Bytes to store (the string buffer's size).
*/
// 0x838D7280
void IMemcardSavable::WriteStringToChunk(int hash, const char *value, int size)
{
    if (mpChunk != NULL)
    {
        mpChunk->SetID(hash);
        mpChunk->SetSize(size);
        char *data = mpChunk->GetData();
        rw::core::stdc::MemCopy(data, value, mpChunk->GetSize());
        mpChunk = mpChunk->GetNext();
    }
}

/**
  \brief Writes a float chunk and moves to the next chunk.
  \param hash   Chunk ID.
  \param value  Value.
*/
// 0x838D7320
void IMemcardSavable::WriteFloatToChunk(int hash, float value)
{
    if (mpChunk != NULL)
    {
        mpChunk->SetID(hash);
        mpChunk->SetSize(sizeof(float));
        char *data = mpChunk->GetData();
        rw::core::stdc::MemCopy(data, &value, mpChunk->GetSize());
        mpChunk = mpChunk->GetNext();
    }
}

/**
  \brief Writes a bool chunk (stored as a 4-byte 0 or 1) and moves to the next chunk.
  \param hash   Chunk ID.
  \param value  Value.
*/
// 0x838D73B8
void IMemcardSavable::WriteBoolToChunk(int hash, bool value)
{
    if (mpChunk != NULL)
    {
        mpChunk->SetID(hash);
        mpChunk->SetSize(sizeof(int));
        int tmpValue = 0;
        if (value) tmpValue = 1;
        char *data = mpChunk->GetData();
        rw::core::stdc::MemCopy(data, &tmpValue, mpChunk->GetSize());
        mpChunk = mpChunk->GetNext();
    }
}

/**
  \brief Reads the current chunk's ID.
  \param value          Receives the ID.
  \param advanceToNext  Move to the next chunk afterwards.
  \return               false when there is no current chunk (or no next one, when advancing).
*/
// 0x838D7470
bool IMemcardSavable::ReadHash(int &value, bool advanceToNext)
{
    if (mpChunk != NULL)
    {
        value = mpChunk->GetID();
        if (advanceToNext)
        {
            return GetNextChunk();
        }
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Moves to the next chunk whose ID is the Localizer hash of a text.
  \param hashText  Text whose hash is the chunk ID.
  \return          true when found.
*/
// 0x838D74E8
bool IMemcardSavable::ReadHashSkipUnknownHashValues(const char *hashText)
{
    return ReadHashSkipUnknownHashValues(EA::Localizer::LocalizerManager::StringHash(hashText));
}

/**
  \brief Moves to the next chunk with an ID, skipping chunks with other IDs.
  \param hash  Chunk ID.
  \return      true when found (it becomes the current chunk); false leaves the current chunk.
*/
// 0x838D7520
bool IMemcardSavable::ReadHashSkipUnknownHashValues(unsigned int hash)
{
    MemcardChunk *chunk = mpChunk;
    while (chunk != NULL && chunk->GetID() != hash)
    {
        chunk = GetNextChunk(chunk);
    }

    if (chunk != NULL && chunk->GetID() == hash)
    {
        mpChunk = chunk;
        return true;
    }
    return false;
}

/**
  \brief Reads a string data chunk.
  \param value          Receives the chunk's data (its whole size).
  \param advanceToNext  Move to the next chunk afterwards.
  \return               false when the current chunk is missing or nested.
*/
// 0x838D75C0
bool IMemcardSavable::ReadString(char *value, bool advanceToNext)
{
    if (mpChunk != NULL && mpChunk->IsDataChunk())
    {
        rw::core::stdc::MemCopy(value, mpChunk->GetData(), mpChunk->GetSize());
        if (advanceToNext)
        {
            return GetNextChunk();
        }
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Reads an int data chunk.
  \param value          Receives the value.
  \param advanceToNext  Move to the next chunk afterwards.
  \return               false when the current chunk is missing or nested.
*/
// 0x838D7668
bool IMemcardSavable::ReadInt(int &value, bool advanceToNext)
{
    if (mpChunk != NULL && mpChunk->IsDataChunk())
    {
        value = *reinterpret_cast<int *>(mpChunk->GetData());
        if (advanceToNext)
        {
            return GetNextChunk();
        }
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Reads a 64-bit data chunk.
  \param value          Receives the value.
  \param advanceToNext  Move to the next chunk afterwards.
  \return               false when the current chunk is missing or nested.
*/
// 0x838D76F8
bool IMemcardSavable::ReadUInt64(unsigned __int64 &value, bool advanceToNext)
{
    if (mpChunk != NULL && mpChunk->IsDataChunk())
    {
        value = *reinterpret_cast<unsigned __int64 *>(mpChunk->GetData());
        if (advanceToNext)
        {
            return GetNextChunk();
        }
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Reads a float data chunk.
  \param value          Receives the value.
  \param advanceToNext  Move to the next chunk afterwards.
  \return               false when the current chunk is missing or nested.
*/
// 0x838D7788
bool IMemcardSavable::ReadFloat(float &value, bool advanceToNext)
{
    if (mpChunk != NULL && mpChunk->IsDataChunk())
    {
        value = *reinterpret_cast<float *>(mpChunk->GetData());
        if (advanceToNext)
        {
            return GetNextChunk();
        }
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Reads a bool data chunk (a 4-byte value; only 1 reads as true).
  \param value          Receives the value.
  \param advanceToNext  Move to the next chunk afterwards.
  \return               false when the current chunk is missing or nested.
*/
// 0x838D7818
bool IMemcardSavable::ReadBool(bool &value, bool advanceToNext)
{
    if (mpChunk != NULL && mpChunk->IsDataChunk())
    {
        value = *reinterpret_cast<int *>(mpChunk->GetData()) == 1;
        if (advanceToNext)
        {
            return GetNextChunk();
        }
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief Points at the current data chunk's data (no copy).
  \param data           Receives the data pointer (NULL on failure).
  \param dataSize       Receives the data size (0 on failure).
  \param advanceToNext  Move to the next chunk afterwards.
  \return               false when the current chunk is missing or nested.
*/
// 0x838D78B8
bool IMemcardSavable::ReadData(void *&data, unsigned int &dataSize, bool advanceToNext)
{
    data = NULL;
    dataSize = 0;
    if (mpChunk != NULL && mpChunk->IsDataChunk())
    {
        data = mpChunk->GetData();
        dataSize = mpChunk->GetSize();
        if (advanceToNext)
        {
            return GetNextChunk();
        }
        return true;
    }
    else
    {
        return false;
    }
}

/**
  \brief The chunk after a chunk, inside the buffer.
  \param current  Chunk.
  \return         The next chunk, or NULL at the end of the parent chunk or past the end of the buffer.
*/
// 0x838D7970
MemcardChunk *IMemcardSavable::GetNextChunk(MemcardChunk *current)
{
    if (current != NULL && current < current->GetLastChunk())
    {
        current = current->GetNext();
        if (reinterpret_cast<char *>(current) <= mpEndOfBuffer)
        {
            return current;
        }
        else
        {
            return NULL;
        }
    }
    else
    {
        return NULL;
    }
}

/**
  \brief Moves to the next chunk.
  \return  false at the end.
*/
// 0x838D79F0
bool IMemcardSavable::GetNextChunk()
{
    mpChunk = GetNextChunk(mpChunk);
    return mpChunk != NULL;
}

} // namespace Memcard
} // namespace EA
