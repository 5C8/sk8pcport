# PC texts of the save / load messages

The realmemcard messages (the save code's own dialogs: device check at boot, loading, saving, deleting, errors) are PC
texts built into the game (`source/sk8/code/be/beMemoryCard/dev/source/MemcardManager.cpp`, `kPCMemcardTexts`,
`MemcardManager::GetRealmcMsg`), the same for Xbox 360 and PS3 data (docs/DECISIONS.md 2026-11-21). They replace
the console texts of `data\memcard\LOCALE_<language>.loc` (Xbox: storage device, gamer profile, "don't turn off your
Xbox 360 console"; PS3: memory card (PS3) and slots, with other message ids: the Xbox save code found no text in
it and crashed at the boot save check). Keyed by the Xbox message ids (`realmemcard_core` locale.h `kTrc*`,
`task_xenon_runnabletask.cpp`); the flows, options and parameters stay the console's: `%1` is the saved game's name
where the Xbox text had it; the device names the Xbox texts showed as `%2` (and `%1` in 22) are not shown. The
autosave overwrite question still comes from the game's string table. Language = the game's current language
(English for the label / total entries, as the file name choice was). Ids 1 and 2 keep the version strings.

## English

| id | text |
|---|---|
| 0 (no device; the first of two Xbox texts for key 0) | Saving is not available. Your progress will not be saved. |
| 1 (version) | 2.03.30 |
| 2 (version) | 2.03.06 |
| 3 kTrcOptionOk | Continue |
| 4 kTrcOptionDontSave | Continue without saving |
| 5 kTrcOptionSelectDevice | Try again |
| 6 kTrcOptionYes | Yes |
| 7 kTrcOptionNo | No |
| 8 (cancel) | Cancel |
| 9 kTrcNoDeviceSelected | Saving is not available. You will not be able to save or load games. |
| 10 kTrcLoading | Loading %1. Please don't quit the game. |
| 11 kTrcLoadFailed | %1 appears to be damaged and cannot be used. |
| 12 kTrcLoadCardError | The saved game could not be read. Load failed. |
| 13 (save over an existing name) | %1 already exists. Saving again with this name will overwrite the previously saved game. Are you sure you wish to proceed with saving? |
| 14 kTrcConfirmOverwrite | Are you sure you want to overwrite %1? |
| 15 kTrcSaving | Saving %1. Please don't quit the game. |
| 16 kTrcSaveFailed | Unable to save %1. |
| 17 kTrcSaveCardError | The saved game could not be written. Save failed. |
| 18 kTrcConfirmDelete | Are you sure you want to delete %1? |
| 19 kTrcDeleting | Deleting %1. Please don't quit the game. |
| 20 kTrcDeleteFailed | Unable to delete %1. |
| 21 kTrcCardError | The saved game could not be deleted. Delete failed. |
| 22 kTrcNotEnoughSpace | There is not enough free disk space to save the game. |
| 23 kTrcNotSignedIn | Your profile was signed out during the operation. Operation failed. |
| 24 kTrcSelectedDeviceLost | Saving is no longer available. You will not be able to save or load games until it is available again. |
| 25 kTrcConfirmOverwriteCorrupt | %1 appears to be damaged. Are you sure you want to overwrite it? |
| 26 (no profile) | No profile is signed in. You will not be able to save or load games without a profile. |

## French

| id | text |
|---|---|
| 0 (no device; the first of two Xbox texts for key 0) | La sauvegarde n'est pas disponible. Votre progression ne sera pas sauvegardée. |
| 1 (version) | 2.03.30 |
| 2 (version) | 2.03.06 |
| 3 kTrcOptionOk | Continuer |
| 4 kTrcOptionDontSave | Continuer sans sauvegarder |
| 5 kTrcOptionSelectDevice | Réessayer |
| 6 kTrcOptionYes | Oui |
| 7 kTrcOptionNo | Non |
| 8 (cancel) | Annuler |
| 9 kTrcNoDeviceSelected | La sauvegarde n'est pas disponible. Vous ne pourrez ni sauvegarder ni charger de partie. |
| 10 kTrcLoading | Chargement de %1 en cours. Ne quittez pas le jeu. |
| 11 kTrcLoadFailed | %1 paraît endommagé et ne peut être utilisé. |
| 12 kTrcLoadCardError | La sauvegarde n'a pas pu être lue. Le chargement a échoué. |
| 13 (save over an existing name) | La sauvegarde %1 existe déjà. Si vous sauvegardez une partie avec le même nom, la sauvegarde existante sera écrasée. Voulez-vous vraiment continuer ? |
| 14 kTrcConfirmOverwrite | Voulez-vous vraiment écraser %1 ? |
| 15 kTrcSaving | Sauvegarde de %1 en cours. Ne quittez pas le jeu. |
| 16 kTrcSaveFailed | Sauvegarde de %1 impossible. |
| 17 kTrcSaveCardError | La sauvegarde n'a pas pu être écrite. La sauvegarde a échoué. |
| 18 kTrcConfirmDelete | Voulez-vous vraiment effacer %1 ? |
| 19 kTrcDeleting | Suppression de %1 en cours. Ne quittez pas le jeu. |
| 20 kTrcDeleteFailed | Suppression de %1 impossible. |
| 21 kTrcCardError | La sauvegarde n'a pas pu être effacée. La suppression a échoué. |
| 22 kTrcNotEnoughSpace | Il n'y a pas assez d'espace disque libre pour sauvegarder la partie. |
| 23 kTrcNotSignedIn | Votre profil a été déconnecté pendant l'opération. L'opération a échoué. |
| 24 kTrcSelectedDeviceLost | La sauvegarde n'est plus disponible. Vous ne pourrez ni sauvegarder ni charger de partie tant qu'elle ne sera pas de nouveau disponible. |
| 25 kTrcConfirmOverwriteCorrupt | %1 semble être endommagé. Voulez-vous vraiment écrire par-dessus ? |
| 26 (no profile) | Aucun profil n'est connecté. Vous ne pourrez ni sauvegarder ni charger de partie sans profil. |

## German

| id | text |
|---|---|
| 0 (no device; the first of two Xbox texts for key 0) | Speichern ist nicht möglich. Dein Spielfortschritt wird nicht gespeichert. |
| 1 (version) | 2.03.30 |
| 2 (version) | 2.03.06 |
| 3 kTrcOptionOk | Weiter |
| 4 kTrcOptionDontSave | Ohne zu speichern weiterspielen |
| 5 kTrcOptionSelectDevice | Erneut versuchen |
| 6 kTrcOptionYes | Ja |
| 7 kTrcOptionNo | Nein |
| 8 (cancel) | Abbrechen |
| 9 kTrcNoDeviceSelected | Speichern ist nicht möglich. Spielstände können weder gespeichert noch geladen werden. |
| 10 kTrcLoading | %1 wird geladen. Bitte beende das Spiel nicht. |
| 11 kTrcLoadFailed | %1 ist möglicherweise beschädigt und kann nicht verwendet werden. |
| 12 kTrcLoadCardError | Der Spielstand konnte nicht gelesen werden. Laden ist fehlgeschlagen. |
| 13 (save over an existing name) | %1 existiert bereits. Der Spielstand wird überschrieben, wenn erneut unter diesem Namen gespeichert wird. Soll der Spielstand wirklich gespeichert werden? |
| 14 kTrcConfirmOverwrite | Soll %1 wirklich überschrieben werden? |
| 15 kTrcSaving | %1 wird gespeichert. Bitte beende das Spiel nicht. |
| 16 kTrcSaveFailed | %1 kann nicht gespeichert werden. |
| 17 kTrcSaveCardError | Der Spielstand konnte nicht geschrieben werden. Speichern ist fehlgeschlagen. |
| 18 kTrcConfirmDelete | Soll %1 wirklich gelöscht werden? |
| 19 kTrcDeleting | %1 wird gelöscht. Bitte beende das Spiel nicht. |
| 20 kTrcDeleteFailed | %1 kann nicht gelöscht werden. |
| 21 kTrcCardError | Der Spielstand konnte nicht gelöscht werden. Löschen ist fehlgeschlagen. |
| 22 kTrcNotEnoughSpace | Auf dem Datenträger ist nicht genügend freier Speicherplatz, um das Spiel zu speichern. |
| 23 kTrcNotSignedIn | Dein Profil wurde während des Vorgangs abgemeldet. Vorgang fehlgeschlagen. |
| 24 kTrcSelectedDeviceLost | Speichern ist nicht mehr möglich. Spielstände können erst wieder gespeichert oder geladen werden, wenn Speichern wieder möglich ist. |
| 25 kTrcConfirmOverwriteCorrupt | %1 scheint beschädigt zu sein. Soll der Spielstand wirklich überschrieben werden? |
| 26 (no profile) | Es ist kein Profil angemeldet. Ohne Profil können keine Spielstände gespeichert oder geladen werden. |

## Italian

| id | text |
|---|---|
| 0 (no device; the first of two Xbox texts for key 0) | Il salvataggio non è disponibile. I tuoi progressi non verranno salvati. |
| 1 (version) | 2.03.30 |
| 2 (version) | 2.03.06 |
| 3 kTrcOptionOk | Continua |
| 4 kTrcOptionDontSave | Continua senza salvare |
| 5 kTrcOptionSelectDevice | Riprova |
| 6 kTrcOptionYes | Sì |
| 7 kTrcOptionNo | No |
| 8 (cancel) | Annulla |
| 9 kTrcNoDeviceSelected | Il salvataggio non è disponibile. Non potrai salvare o caricare partite. |
| 10 kTrcLoading | Caricamento di %1. Non uscire dal gioco. |
| 11 kTrcLoadFailed | %1 sembra essere danneggiato e non può essere utilizzato. |
| 12 kTrcLoadCardError | Impossibile leggere il salvataggio. Caricamento fallito. |
| 13 (save over an existing name) | %1 esiste già. Procedendo senza cambiare nome, sovrascriverai il salvataggio precedente. Sei sicuro di voler procedere con il salvataggio? |
| 14 kTrcConfirmOverwrite | Sei sicuro di voler sovrascrivere %1? |
| 15 kTrcSaving | Salvataggio di %1. Non uscire dal gioco. |
| 16 kTrcSaveFailed | Impossibile salvare %1. |
| 17 kTrcSaveCardError | Impossibile scrivere il salvataggio. Salvataggio fallito. |
| 18 kTrcConfirmDelete | Sei sicuro di voler cancellare %1? |
| 19 kTrcDeleting | Cancellazione di %1. Non uscire dal gioco. |
| 20 kTrcDeleteFailed | Impossibile cancellare %1. |
| 21 kTrcCardError | Impossibile cancellare il salvataggio. Cancellazione fallita. |
| 22 kTrcNotEnoughSpace | Spazio libero su disco insufficiente per salvare la partita. |
| 23 kTrcNotSignedIn | Il tuo profilo è stato disconnesso durante l'operazione. Operazione fallita. |
| 24 kTrcSelectedDeviceLost | Il salvataggio non è più disponibile. Non potrai salvare o caricare partite finché non sarà di nuovo disponibile. |
| 25 kTrcConfirmOverwriteCorrupt | %1 sembra essere danneggiato. Sei sicuro di voler sovrascrivere i dati? |
| 26 (no profile) | Nessun profilo connesso. Non potrai salvare o caricare partite senza un profilo. |

## Spanish

| id | text |
|---|---|
| 0 (no device; the first of two Xbox texts for key 0) | No se puede guardar. Tu progreso no se guardará. |
| 1 (version) | 2.03.30 |
| 2 (version) | 2.03.06 |
| 3 kTrcOptionOk | Continuar |
| 4 kTrcOptionDontSave | Continuar sin guardar |
| 5 kTrcOptionSelectDevice | Reintentar |
| 6 kTrcOptionYes | Sí |
| 7 kTrcOptionNo | No |
| 8 (cancel) | Cancelar |
| 9 kTrcNoDeviceSelected | No se puede guardar. No podrás guardar ni cargar partidas. |
| 10 kTrcLoading | Cargando %1. No salgas del juego. |
| 11 kTrcLoadFailed | Parece que %1 está dañado y no puede utilizarse. |
| 12 kTrcLoadCardError | No se ha podido leer la partida guardada. Error al cargar. |
| 13 (save over an existing name) | Ya existe %1. Si vuelves a guardar con el mismo nombre, sobrescribirás la partida guardada anteriormente. ¿Seguro que quieres guardar? |
| 14 kTrcConfirmOverwrite | ¿Seguro que quieres sobrescribir %1? |
| 15 kTrcSaving | Guardando %1. No salgas del juego. |
| 16 kTrcSaveFailed | Imposible guardar %1. |
| 17 kTrcSaveCardError | No se ha podido escribir la partida guardada. Error al guardar. |
| 18 kTrcConfirmDelete | ¿Seguro que quieres borrar %1? |
| 19 kTrcDeleting | Borrando %1. No salgas del juego. |
| 20 kTrcDeleteFailed | Imposible borrar %1. |
| 21 kTrcCardError | No se ha podido borrar la partida guardada. Error al borrar. |
| 22 kTrcNotEnoughSpace | No hay suficiente espacio libre en el disco para guardar la partida. |
| 23 kTrcNotSignedIn | Se ha cerrado la sesión de tu perfil durante el proceso. Operación fallida. |
| 24 kTrcSelectedDeviceLost | Ya no se puede guardar. No podrás guardar ni cargar partidas hasta que vuelva a estar disponible. |
| 25 kTrcConfirmOverwriteCorrupt | Parece que %1 está dañado. ¿Seguro que quieres sobrescribir estos datos? |
| 26 (no profile) | No hay ningún perfil conectado. No podrás guardar ni cargar partidas sin un perfil. |
