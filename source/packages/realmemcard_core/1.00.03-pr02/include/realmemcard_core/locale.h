// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::Locale: the localized message strings of the memory card library, fetched through a callback the
/// game sets (Realmc::SystemInterface::mGetStrCallback).

#ifndef REALMEMCARD_CORE_LOCALE_H
#define REALMEMCARD_CORE_LOCALE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace RealmcCore {

// Ids of the localized TRC message and option strings (the game's realmemcard string table) that the tasks
// pass to Trc. The PDB has no names for them (they were not an enum): these are named for how the tasks use
// them.
enum
{
    kTrcOptionOk = 3,          ///< The single option of an error message.
    kTrcOptionDontSave = 4,    ///< Option of the save errors: go on without saving.
    kTrcOptionSelectDevice = 5, ///< First option of kTrcNotEnoughSpace: pick another device.
    kTrcOptionYes = 6,         ///< Affirmative option (second option of kTrcConfirmDelete, kTrcConfirmOverwrite...).
    kTrcOptionNo = 7,          ///< Negative option (first option of the confirmations; cancels).

    kTrcLoading = 10,          ///< Shown while the entry (content name) is loaded, for at least 3 seconds.
    kTrcLoadFailed = 11,       ///< The entry (content name) could not be loaded or is corrupt.
    kTrcLoadCardError = 12,    ///< Device (card name) missing, changed or removed (load, entry search), or no entry to load.

    kTrcConfirmOverwrite = 14, ///< Overwrite the existing entry (content name) on the device (card name)?
    kTrcSaving = 15,           ///< Shown while the entry (content name) is saved, for at least 3 seconds.
    kTrcSaveFailed = 16,       ///< The entry (content name) could not be saved.
    kTrcSaveCardError = 17,    ///< Device (card name) missing, changed or removed during a save.

    kTrcConfirmDelete = 18,    ///< Delete the entry (content name) from the device (card name)?
    kTrcDeleting = 19,         ///< Shown while the entry (content name) is deleted, for at least 3 seconds.
    kTrcDeleteFailed = 20,     ///< The entry (content name) could not be deleted.
    kTrcCardError = 21,        ///< Device (card name) missing, changed or removed, or the entry was not found.
    kTrcNotEnoughSpace = 22,   ///< Not enough free space on the device (card name) for the save.
    kTrcNotSignedIn = 23,      ///< No signed-in user.
    kTrcConfirmOverwriteCorrupt = 25 ///< The entry (content name) on the device (card name) is corrupt: overwrite it?
};

namespace Locale {

// 0x83A4E640
void SetLocaleGetStrCallback(const char *(*getStrCallback)(int));

// 0x83A4E650
const wchar_t *GetString(int stringId, const char *format, ...);

// 0x83A4EAD8
void ConvertAsciiToUnicode(const char *source, unsigned short *dest);

// 0x83A4EC68
int GetWstrLength(const wchar_t *str);

} // namespace Locale
} // namespace RealmcCore

#endif // REALMEMCARD_CORE_LOCALE_H
