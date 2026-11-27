// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::IMemcardSavable: base of the game objects whose data the memory card profile saves.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_IMEMCARDSAVABLE_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_IMEMCARDSAVABLE_HPP

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Memcard {

struct MemcardChunk;

/// Base of a game object saved in the profile: it registers with the profile under a name (whose
/// hash names its chunk) and implements SaveData/LoadData/DefaultData with the Write*ToChunk and
/// Read* helpers, which walk the chunks of the save buffer (mpChunk up to mpEndOfBuffer).
class IMemcardSavable
{
protected:
    unsigned int mNameHash;
private:
    MemcardChunk *mpChunk;
    char *mpEndOfBuffer;
    int mPopupID;

public:
    // 0x838E51D8
    virtual ~IMemcardSavable()
    {
    }

    IMemcardSavable(const char *name);

    virtual void RegisterForSave(const char *name);

    MemcardChunk *SaveMemcardSaveVersion(MemcardChunk *buffer, char *endOfBuffer);

    MemcardChunk *SaveToBuffer(MemcardChunk *buffer, char *endOfBuffer);

    virtual void SaveData() = 0;

    bool CanLoadData(MemcardChunk *chunk);

    int LoadMemcardSaveVersion(MemcardChunk *buffer, char *endOfBuffer);

    static void WarningTimeout(int screenId, int buttonIndex, void *pObject);

    void LoadFromBuffer(MemcardChunk *buffer, char *endOfBuffer);

    virtual void LoadData() = 0;

    virtual void DefaultData() = 0;

    // 0x838F1520
    unsigned int GetNameHash()
    {
        return mNameHash;
    }

    void WriteStringToChunk(int hash, const char *value, int size);

    void WriteIntToChunk(int hash, int value);

    void WriteFloatToChunk(int hash, float value);

    void WriteBoolToChunk(int hash, bool value);

    void WriteUInt64ToChunk(int, unsigned __int64);

    void WriteDataToChunk(int hash, const void *data, unsigned int size);

    bool ReadHash(int &value, bool advanceToNext);

    bool ReadHashSkipUnknownHashValues(unsigned int hash);

    bool ReadHashSkipUnknownHashValues(const char *hashText);

    bool ReadString(char *value, bool advanceToNext);

    bool ReadInt(int &value, bool advanceToNext);

    bool ReadUInt64(unsigned __int64 &value, bool advanceToNext);

    bool ReadFloat(float &value, bool advanceToNext);

    bool ReadBool(bool &value, bool advanceToNext);

    bool ReadData(void *&data, unsigned int &dataSize, bool advanceToNext);

private:
    MemcardChunk *GetNextChunk(MemcardChunk *current);

public:
    bool GetNextChunk();

protected:
    void SetNameHash(const char *name);
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_IMEMCARDSAVABLE_HPP
