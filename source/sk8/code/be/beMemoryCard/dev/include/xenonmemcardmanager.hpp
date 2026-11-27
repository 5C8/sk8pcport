// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EA::Memcard::XenonMemcardManager: the Xbox 360 memory card manager.

#ifndef BE_BEMEMORYCARD_DEV_INCLUDE_XENONMEMCARDMANAGER_HPP
#define BE_BEMEMORYCARD_DEV_INCLUDE_XENONMEMCARDMANAGER_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "memcardmanager.hpp"

namespace EA {
namespace Memcard {

class IMemcardFile;

/// The Xbox 360 MemcardManager (MemcardManager::CreateInstance makes it): keeps the active storage device
/// (CARD_ANY until one is chosen or after the card is removed), builds the boot check from every save type's
/// save request, and loads, deletes and finds entries through realmemcard.
class XenonMemcardManager : public MemcardManager
{
    static XenonMemcardManager *spInstance;
    RealmcIface::CardId mActiveCard;
    RealmcIface::SaveReq **mpSaveReqs;

public:
    XenonMemcardManager();

    virtual ~XenonMemcardManager();

    static XenonMemcardManager *Get();

    virtual void BootupCheck();

    virtual RealmcIface::GameInfo *CreateGameInfo();

    virtual void CheckCard(RealmcIface::CardId id);

    virtual void Load(IMemcardFile *memFile);

    virtual void Delete(IMemcardFile *memFile);

    virtual void DeleteDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err, const char *entryName);

    virtual void FindAllEntries(IMemcardFile *memFile);

    RealmcIface::CardId GetActiveCard();

    virtual void SetActiveCard(RealmcIface::CardId cardId);

    virtual void SetAutosave(RealmcIface::AutosaveState state);

    virtual void SetUserIndex(int nIndex)
    {
        mpIMemcard->SetSignedUserIndex(nIndex);
    }

    void CardChecked(const RealmcIface::CardInfo *info);

    virtual void CardRemoved();

protected:
    virtual const char *GetSaveIconFilePath() const
    {
        return "memcard\\SaveImage.xbx";
    }

    virtual int GetRealmcMsgBufferSize() const
    {
        return 4096;
    }

    virtual void InitEntryNamePatterns();

    virtual bool IsCurrentActiveProfile(const char *entryName) const;

private:
    void FindOldEntries(unsigned int);
};

} // namespace Memcard
} // namespace EA

#endif // BE_BEMEMORYCARD_DEV_INCLUDE_XENONMEMCARDMANAGER_HPP
