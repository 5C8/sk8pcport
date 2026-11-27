// (c) Electronic Arts. All Rights Reserved.
/// \file
/// EA::Memcard::MemcardManager: the game's side of realmemcard (save, load and find tasks, their
/// callbacks to the front end, the memory card message strings and the list of entries found).
#include "be/beMemoryCard/dev/include/memcardmanager.hpp"

#include "eacore/locale/locale.h"
#include "be/be.h"
#include "be/be_profile.h"
#include "be/beMemoryCard/dev/include/fememcardinterface.hpp"
#include "be/beMemoryCard/dev/include/memorycardhelper.hpp"

#include "eathread/eathread.h"
#include "Localizer/localizer.hpp"
#include "realmemcard/system.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"

namespace EA {
namespace Memcard {

bool MemcardManager::mMemcardEnabled = true;
MemcardManager *MemcardManager::spInstance;





/// Orders memory card entries newest first (creation year, month, day, hour, minute): nonzero when before is newer.
// 0x838D98A0
int SortMemcardEntries(MemcardEntry *before, MemcardEntry *after)
{
    if (before->mTimeCreated.year == after->mTimeCreated.year)
    {
        if (before->mTimeCreated.month == after->mTimeCreated.month)
        {
            if (before->mTimeCreated.day == after->mTimeCreated.day)
            {
                if (before->mTimeCreated.hour == after->mTimeCreated.hour)
                {
                    return before->mTimeCreated.minute > after->mTimeCreated.minute;
                }
                else
                {
                    return before->mTimeCreated.hour > after->mTimeCreated.hour;
                }
            }
            else
            {
                return before->mTimeCreated.day > after->mTimeCreated.day;
            }
        }
        else
        {
            return before->mTimeCreated.month > after->mTimeCreated.month;
        }
    }
    else
    {
        return before->mTimeCreated.year > after->mTimeCreated.year;
    }
}

/// Makes an entry for a file found on the card.
// 0x838D9A20
MemcardEntry::MemcardEntry(const char *pFilename, int saveType, RealmcIface::DateTime timeCreated)
{
    mSaveType = saveType;
    mTimeCreated = timeCreated;
    rw::core::stdc::StringnCopy(mFilename, pFilename, sizeof(mFilename));
}

// 0x838D9AE0
MemcardManager::MemcardManager()
    : RealmcIface::IGameInterface(), mAutosaveRequested(false), mpEntries(0), mNumEntries(0), mFindEntriesDone(false),
      mAutosaveEnabled(false), mProfileLoaded(false), mCurFile(NULL), mSavablesSorted(false), mpRealmcMsg(NULL),
      mProfileSaved(false), mRealmemcardInitialized(false), mpGameTitle(NULL), mpMemcardAllocator(NULL), mpISystem(NULL),
      mpTitleInfo(NULL), mpGameInfo(NULL), mpBootupParams(NULL), mpIMemcard(NULL), mpLocale(NULL), mpFeInterface(NULL),
      mCardStatus(RealmcIface::STATUS_OK), mLoadingProfilePopupID(-1), mCloseLoadingPopup(true), mpRealmcMsgFile(NULL)
{
    mbProcessingBootFlow = false;
    mCardRemoved = false;
}

/// How long the destructor waits for realmemcard to become resettable, and the polling step (milliseconds).
enum { kShutdownWaitMs = 6000, kShutdownPollMs = 50 };

/// Waits (up to 6 seconds) for realmemcard to finish its task, shuts it down and frees everything the manager made.
// 0x838D9C70
MemcardManager::~MemcardManager()
{
    if (mpIMemcard != NULL)
    {
        float count = 0.0f;
        while (!mpIMemcard->IsResettable() && count < kShutdownWaitMs)
        {
            xcore::ConsolePrintFunction("Waiting for MemCardManager (%02f seconds)\n", count / 1000.0f);
            count += kShutdownPollMs;
            EA::Thread::ThreadSleep(kShutdownPollMs);
        }
        if (mpIMemcard->IsResettable())
        {
            mpIMemcard->Shutdown();
            mpIMemcard = NULL;
        }
    }
    MEMCARD_SAFE_FREE(mpRealmcMsgFile);
    MEMCARD_SAFE_DELETE(mpISystem);
    MEMCARD_SAFE_DELETE(mpGameInfo);
    MEMCARD_SAFE_DELETE(mpMemcardAllocator);
    MEMCARD_SAFE_DELETE_ARRAY(mpGameTitle);
    MEMCARD_SAFE_DELETE(mpLocale);
    MEMCARD_SAFE_DELETE(mpFeInterface);
}

/// Creates the platform's memory card manager.
// 0x838D9F80
void MemcardManager::Init()
{
    spInstance = CreateInstance();
}

/// Deletes the memory card manager.
// 0x838D9FB0
void MemcardManager::Destroy()
{
    MEMCARD_SAFE_DELETE(spInstance);
}

/// Starts realmemcard once: its allocator and system interface, the game title and the memory card interface.
// 0x838DA040
void MemcardManager::InitRealmemcard()
{
    if (mRealmemcardInitialized) return;
    mRealmemcardInitialized = true;
    mpMemcardAllocator = new (kMemCategory_Memcard, "MemcardManager::MemcardAllocator", EA::Allocator::MEM_PERM) MemcardAllocator();
    mpISystem = new (kMemCategory_Memcard, "MemcardManager::Realmc::SystemInterface", EA::Allocator::MEM_PERM) Realmc::SystemInterface();
    mpISystem->mAllocator = mpMemcardAllocator;
    mpISystem->mGetStrCallback = MemcardManager::StaticGetRealmcMsg;
    if (mpFeInterface != NULL)
    {
        mpGameTitle = new (kMemCategory_Memcard, "MemcardManager::mpGameTitle", EA::Allocator::MEM_PERM) wchar_t[mpFeInterface->GetSizeofGameTitle()];
        EA::Localizer::LocalizerManager::PackedToUCS2(reinterpret_cast<unsigned short *>(mpGameTitle), mpFeInterface->GetSizeofGameTitle(), mpFeInterface->MemcardGameTitle());
    }
    mpGameInfo = CreateGameInfo();
    mpIMemcard = RealmcIface::MemcardInterface::CreateInstance(mpISystem, this, *mpGameInfo);
}

/// Whether realmemcard can be reset now (no task running).
// 0x838DA280
bool MemcardManager::IsResetable()
{
    bool isResetable = true;
    if (mpIMemcard != NULL)
    {
        isResetable = mpIMemcard->IsResettable();
    }
    return isResetable;
}
/// Runs a requested autosave once the front end allows it, then updates realmemcard.
// 0x838DA2E0
void MemcardManager::Update(unsigned int millisecondsElapsed)
{
    if (!IsMemcardEnabled()) return;

    if (mAutosaveRequested && mpFeInterface != NULL && mpFeInterface->CanAutoSave())
    {

        XCORE_ASSERT(mpFeInterface);
        mAutosaveRequested = false;
        mpFeInterface->OnAutosave();
    }

    if (mpIMemcard != NULL) mpIMemcard->Update(millisecondsElapsed);
}
#if defined(SK8_PC)
// PC port (docs/DECISIONS.md 2026-11-21, docs/pc_memcard_texts.md): the save / load messages are PC texts built into the
// game, the same for Xbox 360 and PS3 data (the PS3 disc's LOCALE_*.loc holds the PS3 message set, whose ids are not
// the ones realmemcard_xenon asks for). Keyed by the Xbox message ids (realmemcard_core locale.h kTrc*,
// task_xenon_runnabletask.cpp); the parameters are the console's (%1 the saved game's name where the Xbox text had
// it; device names are not shown). UCS-2, returned through the char pointer as the locale file's strings were.
namespace {
const int kPCMemcardTextCount = 27;
const wchar_t *const kPCMemcardTexts[5][kPCMemcardTextCount] = {
    {   // English
        L"Saving is not available. Your progress will not be saved.",
        L"2.03.30",
        L"2.03.06",
        L"Continue",
        L"Continue without saving",
        L"Try again",
        L"Yes",
        L"No",
        L"Cancel",
        L"Saving is not available. You will not be able to save or load games.",
        L"Loading %1. Please don't quit the game.",
        L"%1 appears to be damaged and cannot be used.",
        L"The saved game could not be read. Load failed.",
        L"%1 already exists. Saving again with this name will overwrite the previously saved game. Are you sure you wish to proceed with saving?",
        L"Are you sure you want to overwrite %1?",
        L"Saving %1. Please don't quit the game.",
        L"Unable to save %1.",
        L"The saved game could not be written. Save failed.",
        L"Are you sure you want to delete %1?",
        L"Deleting %1. Please don't quit the game.",
        L"Unable to delete %1.",
        L"The saved game could not be deleted. Delete failed.",
        L"There is not enough free disk space to save the game.",
        L"Your profile was signed out during the operation. Operation failed.",
        L"Saving is no longer available. You will not be able to save or load games until it is available again.",
        L"%1 appears to be damaged. Are you sure you want to overwrite it?",
        L"No profile is signed in. You will not be able to save or load games without a profile.",
    },
    {   // French
        L"La sauvegarde n'est pas disponible. Votre progression ne sera pas sauvegardée.",
        L"2.03.30",
        L"2.03.06",
        L"Continuer",
        L"Continuer sans sauvegarder",
        L"Réessayer",
        L"Oui",
        L"Non",
        L"Annuler",
        L"La sauvegarde n'est pas disponible. Vous ne pourrez ni sauvegarder ni charger de partie.",
        L"Chargement de %1 en cours. Ne quittez pas le jeu.",
        L"%1 paraît endommagé et ne peut être utilisé.",
        L"La sauvegarde n'a pas pu être lue. Le chargement a échoué.",
        L"La sauvegarde %1 existe déjà. Si vous sauvegardez une partie avec le même nom, la sauvegarde existante sera écrasée. Voulez-vous vraiment continuer ?",
        L"Voulez-vous vraiment écraser %1 ?",
        L"Sauvegarde de %1 en cours. Ne quittez pas le jeu.",
        L"Sauvegarde de %1 impossible.",
        L"La sauvegarde n'a pas pu être écrite. La sauvegarde a échoué.",
        L"Voulez-vous vraiment effacer %1 ?",
        L"Suppression de %1 en cours. Ne quittez pas le jeu.",
        L"Suppression de %1 impossible.",
        L"La sauvegarde n'a pas pu être effacée. La suppression a échoué.",
        L"Il n'y a pas assez d'espace disque libre pour sauvegarder la partie.",
        L"Votre profil a été déconnecté pendant l'opération. L'opération a échoué.",
        L"La sauvegarde n'est plus disponible. Vous ne pourrez ni sauvegarder ni charger de partie tant qu'elle ne sera pas de nouveau disponible.",
        L"%1 semble être endommagé. Voulez-vous vraiment écrire par-dessus ?",
        L"Aucun profil n'est connecté. Vous ne pourrez ni sauvegarder ni charger de partie sans profil.",
    },
    {   // German
        L"Speichern ist nicht möglich. Dein Spielfortschritt wird nicht gespeichert.",
        L"2.03.30",
        L"2.03.06",
        L"Weiter",
        L"Ohne zu speichern weiterspielen",
        L"Erneut versuchen",
        L"Ja",
        L"Nein",
        L"Abbrechen",
        L"Speichern ist nicht möglich. Spielstände können weder gespeichert noch geladen werden.",
        L"%1 wird geladen. Bitte beende das Spiel nicht.",
        L"%1 ist möglicherweise beschädigt und kann nicht verwendet werden.",
        L"Der Spielstand konnte nicht gelesen werden. Laden ist fehlgeschlagen.",
        L"%1 existiert bereits. Der Spielstand wird überschrieben, wenn erneut unter diesem Namen gespeichert wird. Soll der Spielstand wirklich gespeichert werden?",
        L"Soll %1 wirklich überschrieben werden?",
        L"%1 wird gespeichert. Bitte beende das Spiel nicht.",
        L"%1 kann nicht gespeichert werden.",
        L"Der Spielstand konnte nicht geschrieben werden. Speichern ist fehlgeschlagen.",
        L"Soll %1 wirklich gelöscht werden?",
        L"%1 wird gelöscht. Bitte beende das Spiel nicht.",
        L"%1 kann nicht gelöscht werden.",
        L"Der Spielstand konnte nicht gelöscht werden. Löschen ist fehlgeschlagen.",
        L"Auf dem Datenträger ist nicht genügend freier Speicherplatz, um das Spiel zu speichern.",
        L"Dein Profil wurde während des Vorgangs abgemeldet. Vorgang fehlgeschlagen.",
        L"Speichern ist nicht mehr möglich. Spielstände können erst wieder gespeichert oder geladen werden, wenn Speichern wieder möglich ist.",
        L"%1 scheint beschädigt zu sein. Soll der Spielstand wirklich überschrieben werden?",
        L"Es ist kein Profil angemeldet. Ohne Profil können keine Spielstände gespeichert oder geladen werden.",
    },
    {   // Italian
        L"Il salvataggio non è disponibile. I tuoi progressi non verranno salvati.",
        L"2.03.30",
        L"2.03.06",
        L"Continua",
        L"Continua senza salvare",
        L"Riprova",
        L"Sì",
        L"No",
        L"Annulla",
        L"Il salvataggio non è disponibile. Non potrai salvare o caricare partite.",
        L"Caricamento di %1. Non uscire dal gioco.",
        L"%1 sembra essere danneggiato e non può essere utilizzato.",
        L"Impossibile leggere il salvataggio. Caricamento fallito.",
        L"%1 esiste già. Procedendo senza cambiare nome, sovrascriverai il salvataggio precedente. Sei sicuro di voler procedere con il salvataggio?",
        L"Sei sicuro di voler sovrascrivere %1?",
        L"Salvataggio di %1. Non uscire dal gioco.",
        L"Impossibile salvare %1.",
        L"Impossibile scrivere il salvataggio. Salvataggio fallito.",
        L"Sei sicuro di voler cancellare %1?",
        L"Cancellazione di %1. Non uscire dal gioco.",
        L"Impossibile cancellare %1.",
        L"Impossibile cancellare il salvataggio. Cancellazione fallita.",
        L"Spazio libero su disco insufficiente per salvare la partita.",
        L"Il tuo profilo è stato disconnesso durante l'operazione. Operazione fallita.",
        L"Il salvataggio non è più disponibile. Non potrai salvare o caricare partite finché non sarà di nuovo disponibile.",
        L"%1 sembra essere danneggiato. Sei sicuro di voler sovrascrivere i dati?",
        L"Nessun profilo connesso. Non potrai salvare o caricare partite senza un profilo.",
    },
    {   // Spanish
        L"No se puede guardar. Tu progreso no se guardará.",
        L"2.03.30",
        L"2.03.06",
        L"Continuar",
        L"Continuar sin guardar",
        L"Reintentar",
        L"Sí",
        L"No",
        L"Cancelar",
        L"No se puede guardar. No podrás guardar ni cargar partidas.",
        L"Cargando %1. No salgas del juego.",
        L"Parece que %1 está dañado y no puede utilizarse.",
        L"No se ha podido leer la partida guardada. Error al cargar.",
        L"Ya existe %1. Si vuelves a guardar con el mismo nombre, sobrescribirás la partida guardada anteriormente. ¿Seguro que quieres guardar?",
        L"¿Seguro que quieres sobrescribir %1?",
        L"Guardando %1. No salgas del juego.",
        L"Imposible guardar %1.",
        L"No se ha podido escribir la partida guardada. Error al guardar.",
        L"¿Seguro que quieres borrar %1?",
        L"Borrando %1. No salgas del juego.",
        L"Imposible borrar %1.",
        L"No se ha podido borrar la partida guardada. Error al borrar.",
        L"No hay suficiente espacio libre en el disco para guardar la partida.",
        L"Se ha cerrado la sesión de tu perfil durante el proceso. Operación fallida.",
        L"Ya no se puede guardar. No podrás guardar ni cargar partidas hasta que vuelva a estar disponible.",
        L"Parece que %1 está dañado. ¿Seguro que quieres sobrescribir estos datos?",
        L"No hay ningún perfil conectado. No podrás guardar ni cargar partidas sin un perfil.",
    },
};
} // namespace
#endif

/// String for a realmemcard message id: the autosave overwrite confirmation comes from the game's strings, the rest from the memcard locale.
// 0x838DA3F0
const char *MemcardManager::GetRealmcMsg(int strID)
{
    // The front end is called before the NULL check (kept as in the binary); the id compares signed.
    if (strID == static_cast<int>(mpFeInterface->GetConfirmOverwriteMsgID()) && mpFeInterface != NULL && mpFeInterface->NeedToShowAutosaveOverwriteMsg())
    {
        MEMCARD_SAFE_DELETE_ARRAY(mpRealmcMsg);
        // Realmemcard takes the text as UCS-2 (returned through the char pointer).
        char *pMsg = EA::Localizer::LocalizerManager::GetPackedString(mpFeInterface->autosaveGetConfirmAutosaveOverwriteHash(), true);
        unsigned int sizeofMsg = rw::core::stdc::StringLength(pMsg) + 1;
        mpRealmcMsg = new (kMemCategory_Memcard, "MemcardManager::mpRealmcMsg", EA::Allocator::MEM_PERM) wchar_t[sizeofMsg];
        EA::Localizer::LocalizerManager::PackedToUCS2(reinterpret_cast<unsigned short *>(mpRealmcMsg), sizeofMsg, pMsg);
        return reinterpret_cast<const char *>(mpRealmcMsg);
    }
#if defined(SK8_PC)
    if (strID >= 0 && strID < kPCMemcardTextCount)
    {
        int language = static_cast<int>(Sk8::FE::LanguageManager::GetCurrentLanguage());
        if (language < 0 || language >= 5)
            language = 0;   // as GetRealmcMsgFilename: English for the label / total "languages"
        return reinterpret_cast<const char *>(kPCMemcardTexts[language][strID]);
    }
#endif
    return mpLocale->GetString(strID);
}
/// Recreates the front-end interface, starts realmemcard and loads the memcard message strings of a language.
// 0x838DA580
void MemcardManager::LoadRealmcMessages(Sk8::FE::LanguageManager::eLanguages language)
{
    MEMCARD_SAFE_DELETE(mpFeInterface);
    mpFeInterface = IFEMemcard::CreateInstance();
    InitRealmemcard();

    MEMCARD_SAFE_FREE(mpRealmcMsgFile);
    MEMCARD_SAFE_DELETE(mpLocale);

    char path[256];
    unsigned int realmcMsgBufferSize;
    mpFeInterface->InitWSaveTypeNames();

    realmcMsgBufferSize = GetRealmcMsgBufferSize();


    sprintf(path, "data\\memcard/LOCALE_%s.loc", GetRealmcMsgFilename(language));
    xcore::ConvertSlashes(path, path);

    mpRealmcMsgFile = MemcardFileIO::FileLoad(path, realmcMsgBufferSize);

    if (mpRealmcMsgFile != NULL)
    {
        mpLocale = new (kMemCategory_Memcard, "MemcardManager::mpLocale", EA::Allocator::MEM_PERM) EA::Core::Locale(mpRealmcMsgFile, EA::Core::Locale::CT_UNICODE);
        mpLocale->SetLanguage(0);
    }
    else
    {
        XCORE_ASSERT_MSG(false, "memcard loc files not found on disk");
    }
}
// 0x838DA7B8
const char *MemcardManager::GetRealmcMsgFilename(Sk8::FE::LanguageManager::eLanguages language)
{
    if (language == Sk8::FE::LanguageManager::eLANGUAGE_TOTAL || language == Sk8::FE::LanguageManager::eLANGUAGE_LABELS)
    {
        return "ENGLISH"; // no message file for these: use English
    }
    return Sk8::FE::LanguageManager::GetLanguageName(static_cast<Sk8::FE::LanguageManager::eLanguages>(EA::Localizer::LocalizerManager::GetCurrentLanguage()));
}
// 0x838DA808
void MemcardManager::Autosave(bool bSilentAutosave)
{
    if (bSilentAutosave) // saves the active profile; a silent autosave shows only errors
    {
        ShowAutosaveErrorMsgsOnly();
    }
    else
    {
        ShowMessages(true);
    }
    XCORE_ASSERT(mpFeInterface);
    Save(mpFeInterface->GetCurrentlyActiveProfile());
}
// 0x838DA8B8
void MemcardManager::FindAllEntries(IMemcardFile *memFile)
{
    mCurFile = memFile;
    if (mCurFile != NULL)
    {
        mCurFile->InitEmptyFilename(); // the empty name matches every entry of the save type
        FindEntries(mCurFile);
    }
    else
    {
        XCORE_ASSERT_MSG(mCurFile, "No file specified for this operation");
    }
}
/// Deletes every entry in the list.
// 0x838DA968
void MemcardManager::InitEntryList()
{
    for (eastl::vector<MemcardEntry *, eastl::allocator>::iterator pointIter = mpEntries.begin(); pointIter != mpEntries.end(); ++pointIter)
    {
        MEMCARD_SAFE_DELETE(*pointIter);
    }

    mpEntries.clear();
    mNumEntries = 0;
}

/// Clears the entry list and starts finding the entries matching a file's name.
// 0x838DAA38
void MemcardManager::FindEntries(IMemcardFile *memFile)
{
    mCurFile = memFile;
    if (mCurFile != NULL)
    {
        InitEntryList();

        mpIMemcard->FindEntries(mCurFile->GetFilename(), mpTitleInfo != NULL, RealmcIface::TitleInfo::Empty(), NULL);
    }
    else
    {



        XCORE_ASSERT_MSG(mCurFile, "No file specified for this operation");
    }
}
// 0x838DAB20
void MemcardManager::Save(IMemcardFile *memFile)
{
    mCurFile = memFile;
    if (mCurFile != NULL)
    {
        mCurFile->SaveData(); // the file writes its header and data buffers
    }
    else
    {
        XCORE_ASSERT(mCurFile);
    }

    RealmcIface::DataBuffer header(mCurFile->GetHeaderSize(), mCurFile->GetHeaderBuffer());
    RealmcIface::DataBuffer body(mCurFile->GetSaveSize(), mCurFile->GetDataBuffer());

    mpIMemcard->Save(mCurFile->GetFilename(), header, body, *mCurFile->GetSaveInfo(), RealmcIface::TitleInfo::Empty());
}
// 0x838DAC88
void MemcardManager::ShowAutosaveErrorMsgsOnly()
{
    mpIMemcard->SetMessageState(RealmcIface::MESSAGE_HIDE, RealmcIface::ID_CHECKINGFORCARD); // only errors stay visible
    mpIMemcard->SetMessageState(RealmcIface::MESSAGE_HIDE, RealmcIface::ID_SAVE_READY);
    mpIMemcard->SetMessageState(RealmcIface::MESSAGE_HIDE, RealmcIface::ID_SAVE_COMPLETE);

    mpIMemcard->SetMessageState(RealmcIface::MESSAGE_HIDE, RealmcIface::ID_SAVE_WARNING);
}

/// Makes one save request per save type (for the save check); the caller frees them with DeleteSaveReqs.
// 0x838DAD48
RealmcIface::SaveReq **MemcardManager::CreateSaveReqs()
{
    int nSaveTypes = mpFeInterface->GetNumSaveTypes();
    RealmcIface::SaveReq **pSaveReqs = new (kMemCategory_Memcard, "MemcardManager::pSaveReqs", EA::Allocator::MEM_PERM) RealmcIface::SaveReq *[nSaveTypes];
    for (int i = 0; i < nSaveTypes; ++i)
    {
        IMemcardFile *file = mpFeInterface->GetIMemcardFile(i);

        file->InitFilename(GetFilterForAllEntries());

        RealmcIface::SaveInfo *saveInfo = file->GetCopyOfSaveInfo();

        pSaveReqs[i] = new (kMemCategory_Memcard, "MemcardManager::pSaveReqs", EA::Allocator::MEM_PERM) RealmcIface::SaveReq(file->GetFilename(), *saveInfo, file->GetHeaderSize(), file->GetSaveSize(), RealmcIface::TitleInfo::Empty());

        MEMCARD_SAFE_DELETE(saveInfo);
    }
    return pSaveReqs;
}


// 0x838DAF38
void MemcardManager::BootupCheckDone(const RealmcIface::BootupCheckResults &results)
{
    CleanUpBootParam();
    XCORE_ASSERT(mpFeInterface);
    mpFeInterface->OnBootupCheckDone(results);
}



/// Save check finished: report it, or the failure, to the front end (the sizes and per-entry results are not used).
// 0x838DAFC8
void MemcardManager::SaveCheckDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err, unsigned int freeBytes, unsigned int requiredBytes, const RealmcIface::SaveCheckInfo *const *checkInfos, int numEntries)
{
    if (err == RealmcIface::STATUS_OK && result == RealmcIface::RESULT_SUCCESS)
    {
        mpFeInterface->OnSaveCheckDone(result, err);
    }
    else
    {
        mpFeInterface->OnFailed(result, err);
    }
}
/// Save finished: tells the current file, or on failure the file and the front end.
// 0x838DB070
void MemcardManager::SaveDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err, const char *entryName)
{
    if (mCurFile != NULL)
    {
        if (err == RealmcIface::STATUS_OK && result == RealmcIface::RESULT_SUCCESS)
        {
            mCurFile->OnSaveDone(entryName);
        }
        else
        {
            mCurFile->OnFailed();
            mpFeInterface->OnFailed(result, err);
        }
    }
    else
    {
        XCORE_ASSERT(mCurFile);
    }
}
/// Checks loaded data with the current file (corrupt when there is none) and tells the front end.
// 0x838DB168
RealmcIface::DataStatus MemcardManager::CheckLoadedData(const char *entryName, const RealmcIface::DataBuffer &headerData, const RealmcIface::DataBuffer &bodyData)
{
    RealmcIface::DataStatus result = RealmcIface::DATA_CORRUPT;
    if (mCurFile != NULL)
    {
        result = mCurFile->CheckLoadedData(bodyData.buffer);
    }
    mpFeInterface->OnCheckLoadedData(bodyData.buffer);
    return result;
}
// 0x838DB208
void MemcardManager::LoadDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err, const RealmcIface::LoadEntryInfo &loadData)
{
    if (err == RealmcIface::STATUS_OK && result == RealmcIface::RESULT_SUCCESS)
    {
        if (mCurFile != NULL)
        {
            mCurFile->LoadData();
            mCurFile->OnLoadDone(loadData.GetEntryName());
        }
        else
        {
            XCORE_ASSERT_MSG(mCurFile, "No file specified for this operation");
        }
    }
    else
    {
        mpFeInterface->OnFailed(result, err);
    }
}
/// Deletes every entry in the list and tells the front end.
// 0x838DB318
void MemcardManager::ClearEntries()
{
    for (eastl::vector<MemcardEntry *, eastl::allocator>::iterator pointIter = mpEntries.begin(); pointIter != mpEntries.end(); ++pointIter)
    {
        MEMCARD_SAFE_DELETE(*pointIter);
    }

    mpEntries.clear();
    mNumEntries = 0;
    mpFeInterface->OnClearEntries();
}

/// Find finished (no entry found is no failure): frees the title info and tells the front end.
// 0x838DB408
void MemcardManager::FindEntriesDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err)
{
    if (err == RealmcIface::STATUS_ENTRY_NOT_FOUND || (err == RealmcIface::STATUS_OK && result == RealmcIface::RESULT_SUCCESS))
    {
        mCardStatus = err;

        MEMCARD_SAFE_DELETE(mpTitleInfo);

        XCORE_ASSERT(mpFeInterface);
        mpFeInterface->OnFindEntriesDone(err);
    }
    else
    {
        mpFeInterface->OnFailed(result, err);
    }
}
// 0x838DB510
void MemcardManager::Failed(RealmcIface::TaskResult result, RealmcIface::CardStatus status)
{
    if (mCurFile != NULL)
    {
        mCurFile->OnFailed();
    }
    mCardStatus = status;
    XCORE_ASSERT(mpFeInterface);
    mpFeInterface->OnFailed(result, status);
}

// 0x838DB5C8
void MemcardManager::CardChecked(RealmcIface::TaskResult result, RealmcIface::CardStatus err, const RealmcIface::CardInfo &info)
{
    if (err == RealmcIface::STATUS_OK && result == RealmcIface::RESULT_SUCCESS)
    {
        mpFeInterface->OnCardChecked(&info);
    }
    else
    {
        mpFeInterface->OnFailed(result, err);
    }
}


// 0x838DB660
void MemcardManager::CardChanged(RealmcIface::TaskResult result, RealmcIface::CardStatus status)
{
    mCardStatus = status;


    XCORE_ASSERT(mpFeInterface);
    mpFeInterface->OnCardChanged(result, status);
}

/// Active card set: tells the front end and drops the profile's media file list (they belong to the old card).
// 0x838DB6E8
void MemcardManager::SetActiveCardDone(RealmcIface::TaskResult result, RealmcIface::CardStatus err)
{
    if (err != RealmcIface::STATUS_OK || result != RealmcIface::RESULT_SUCCESS)
    {
        mpFeInterface->OnFailed(result, err);
    }
    else
    {
        mpFeInterface->OnSetActiveCardDone(result, err);
        Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
        profileBackEnd->ClearMediaFiles();
    }
}


// 0x838DB790
void MemcardManager::SetAutosaveDone(RealmcIface::TaskResult result, RealmcIface::CardStatus status, RealmcIface::AutosaveState state)
{
    mCardStatus = status;

    mAutosaveEnabled = state == RealmcIface::AUTOSAVE_ENABLE;

    XCORE_ASSERT(mpFeInterface);
    mpFeInterface->OnSetAutosaveDone(result, status, state);
}
// 0x838DB840
void MemcardManager::DeleteSaveReqs(RealmcIface::SaveReq **pSaveReqs)
{
    int nSaveTypes = mpFeInterface->GetNumSaveTypes();
    for (int i = 0; i < nSaveTypes; ++i)
    {
        RealmcIface::SaveInfo *currentSaveInfo = const_cast<RealmcIface::SaveInfo *>(&pSaveReqs[i]->GetSaveInfo());
        IMemcardFile::DeleteSaveInfo(currentSaveInfo);
        MEMCARD_SAFE_DELETE(pSaveReqs[i]);
    }

    MEMCARD_SAFE_DELETE_ARRAY(pSaveReqs);
}
// 0x838DB968
void MemcardManager::AddMemcardEntry(const RealmcIface::EntryInfo *info)
{
    XCORE_ASSERT(mpFeInterface);

    IMemcardFile *mcFile;
    int saveType;
    int lenName;

    saveType = mpFeInterface->GetSaveTypeFromEntryName(info->entryName);
    lenName = rw::core::stdc::StringLength(info->entryName);

    mcFile = mpFeInterface->GetIMemcardFile(saveType);

    if (mcFile != NULL)
    {
        int totalPrefixLen = mpFeInterface->GetIMemcardFile(saveType)->GetFilenamePrefixLength();
        if (mpFeInterface != NULL && mpFeInterface->IsFindingOldEntries()) // old entries are only counted
        {
            ++mNumEntries;
        }
        else if (lenName > totalPrefixLen)
        {
            ++mNumEntries;
            eastl::vector<MemcardEntry *, eastl::allocator>::iterator it = mpEntries.end();

            // The entry keeps the name without the save prefix.
            const char *pEntryName = info->entryName + totalPrefixLen;
            MemcardEntry *entry = new (kMemCategory_Memcard, "MemcardManager::MemcardEntry", EA::Allocator::MEM_PERM) MemcardEntry(pEntryName, saveType, info->time.created);

            mpEntries.insert(it, entry);
        }
    }
}







/// Resets the active profile to its defaults and marks it neither saved nor loaded.
// 0x838DBB60
void MemcardManager::DeleteCurrentActiveProfile()
{
    XCORE_ASSERT(mpFeInterface);
    mpFeInterface->GetCurrentlyActiveProfile()->ResetToDefault();

    mProfileSaved = false;
    mProfileLoaded = false;
}

/**
  \brief Number of profile entries in the list.
  \return  The count of SAVETYPE_PROFILE entries.
*/
// 0x838DBC00
unsigned int MemcardManager::GetNumProfileEntries()
{
    unsigned int profileCount;
    eastl::vector<MemcardEntry *, eastl::allocator> *vect;
    eastl::vector<MemcardEntry *, eastl::allocator>::iterator entItr;

    vect = GetEntries();
    profileCount = 0;
    for (entItr = vect->begin(); entItr != vect->end(); ++entItr)
    {
        if ((*entItr)->mSaveType == SAVETYPE_PROFILE)
            ++profileCount;
    }
    return profileCount;
}

/**
  \brief Whether the profile wants autosave but realmemcard has it off.
  \return  true when autosave needs enabling.
*/
// 0x838DBC90
bool MemcardManager::NeedToEnableAutosave() const
{
    bool autosaveOn = false;
    Sk8::BE::ProfileBackEnd *profileBackEnd = static_cast<Sk8::BE::ProfileBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PROFILE));
    autosaveOn = profileBackEnd->GetAutoSave();
    return autosaveOn && !mAutosaveEnabled;
}

// 0x838DBD08
void MemcardManager::OnStartFlow()
{
}

/**
  \brief Frees the overwrite message and the bootup parameters when the memory card flow ends.
*/
// 0x838DBD10
void MemcardManager::OnExitFlow()
{
    MEMCARD_SAFE_DELETE_ARRAY(mpRealmcMsg);

    CleanUpBootParam();

    mCardStatus = RealmcIface::STATUS_OK;
}

/**
  \brief Frees the bootup check parameters.
*/
// 0x838DBD88
void MemcardManager::CleanUpBootParam()
{
    if (mpBootupParams != NULL)
    {
        MEMCARD_SAFE_DELETE(mpBootupParams);
        mpBootupParams = NULL;
    }
}

// 0x838DBE20
void MemcardManager::InitEntryNamePatterns()
{
}

/**
  \brief Copies a UCS-2 string up to its terminator or m characters (no terminator added when cut).
  \param to    Destination.
  \param from  Source.
  \param m     Maximum characters to copy.
  \return      to.
*/
// 0x838DBE28
unsigned short *MemcardManager::WideStrNCpy(unsigned short *to, const unsigned short *from, int m)
{
    int n = 0;
    while (m-- && (to[n] = from[n]) != 0) n++;
    return to;
}

} // namespace Memcard
} // namespace EA
