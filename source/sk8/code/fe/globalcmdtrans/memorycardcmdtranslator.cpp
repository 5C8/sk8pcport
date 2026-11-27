// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::MemoryCardCmdTranslator: the "FEMemoryCard" Apt command translator. Every method is a stub in this
/// build (Xbox 360 storage goes through the profile and save code instead): the original bodies were compiled out,
/// leaving fixed answers and dummy file data.

#include "memorycardcmdtranslator.h"

#include "aptvaluefactory.h"

namespace Sk8 {
namespace FE {

AptNativeFunction *MemoryCardCmdTranslator::psMethod_OpenDialog;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_CompleteTest;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_Cancel;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_AutoWarn;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_ShowIcon;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_HideIcon;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_QuerySave;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_Save;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_QueryLoadOption;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_ConfirmLoadOption;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_LoadOption;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_QueryBoot;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_Boot;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_FileListAutoLoadProfile;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_OpenFileList;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_CloseFileList;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_GetNumListFiles;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_GetListFileData;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_SelectFile;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_LoadSelectedFiles;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_PopupResponseCB;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_IsValidProfileName;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_IsNameTaken;
AptNativeFunction *MemoryCardCmdTranslator::psMethod_HasActiveDialog;

// 0x837C3D08
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void MemoryCardCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(OpenDialog);
    APT_REGISTER_METHOD(CompleteTest);
    APT_REGISTER_METHOD(Cancel);
    APT_REGISTER_METHOD(AutoWarn);
    APT_REGISTER_METHOD(ShowIcon);
    APT_REGISTER_METHOD(HideIcon);

    APT_REGISTER_METHOD(QuerySave);
    APT_REGISTER_METHOD(Save);
    APT_REGISTER_METHOD(QueryLoadOption);
    APT_REGISTER_METHOD(ConfirmLoadOption);
    APT_REGISTER_METHOD(LoadOption);
    APT_REGISTER_METHOD(QueryBoot);
    APT_REGISTER_METHOD(Boot);
    APT_REGISTER_METHOD(FileListAutoLoadProfile);
    APT_REGISTER_METHOD(OpenFileList);
    APT_REGISTER_METHOD(CloseFileList);
    APT_REGISTER_METHOD(GetNumListFiles);
    APT_REGISTER_METHOD(GetListFileData);
    APT_REGISTER_METHOD(SelectFile);
    APT_REGISTER_METHOD(LoadSelectedFiles);
    APT_REGISTER_METHOD(PopupResponseCB);
    APT_REGISTER_METHOD(IsValidProfileName);
    APT_REGISTER_METHOD(IsNameTaken);
    APT_REGISTER_METHOD(HasActiveDialog);
}

// 0x837C4208
/**
  \brief Opens a storage dialog; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_OpenDialog(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4230
/**
  \brief Completes the storage test; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_CompleteTest(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4258
/**
  \brief Cancels the storage operation; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_Cancel(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4280
/**
  \brief Shows the autosave warning; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_AutoWarn(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C42A8
/**
  \brief Shows the saving icon; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_ShowIcon(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C42D0
/**
  \brief Hides the saving icon; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_HideIcon(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C42F8
/**
  \brief Asks whether the profile can be saved; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object whose field result is "0".
*/
AptValue *MemoryCardCmdTranslator::sMethod_QuerySave(AptValue *pThis, int nParams)
{
    AptValue *pReturn = CreateNewAptObject(1);
    AddReturnParam(pReturn, "result", "0");
    return pReturn;
}

// 0x837C4348
/**
  \brief Saves the profile; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_Save(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4370
/**
  \brief Asks which load option applies; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object whose field result is "0".
*/
AptValue *MemoryCardCmdTranslator::sMethod_QueryLoadOption(AptValue *pThis, int nParams)
{
    AptValue *pReturn = CreateNewAptObject(1);
    AddReturnParam(pReturn, "result", "0");
    return pReturn;
}

// 0x837C43C0
/**
  \brief Confirms the chosen load option; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_ConfirmLoadOption(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C43E8
/**
  \brief Loads with the chosen option; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_LoadOption(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4410
/**
  \brief Asks for the boot-time storage check result; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An object whose field result is "0".
*/
AptValue *MemoryCardCmdTranslator::sMethod_QueryBoot(AptValue *pThis, int nParams)
{
    AptValue *pReturn = CreateNewAptObject(1);
    AddReturnParam(pReturn, "result", "0");
    return pReturn;
}

// 0x837C4460
/**
  \brief Runs the boot-time storage check; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_Boot(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4488
/**
  \brief Loads the profile from the file list automatically; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_FileListAutoLoadProfile(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C44B0
/**
  \brief Opens the profile file list; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_OpenFileList(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C44D8
/**
  \brief Closes the profile file list; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_CloseFileList(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4500
/**
  \brief The number of files in the profile file list; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Always 0.
*/
AptValue *MemoryCardCmdTranslator::sMethod_GetNumListFiles(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(0);
}

// 0x837C4530
/**
  \brief Dummy data for one entry of the profile file list.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the file index (read, then ignored).
  \return         An object with the fields name, corrupted, completed, rideType, gender, persona and rank.
*/
AptValue *MemoryCardCmdTranslator::sMethod_GetListFileData(AptValue *pThis, int nParams)
{
    const int NUM_HEADER_FIELDS = 8;

    // The file lookup that used the index was compiled out.
    int index = GetIntParam(0);

    AptValue *pReturn = CreateNewAptObject(NUM_HEADER_FIELDS);

    AddReturnParam(pReturn, "name", "memcardtranslator");
    AddReturnParam(pReturn, "corrupted", false);
    AddReturnParam(pReturn, "completed", 20);
    AddReturnParam(pReturn, "rideType", 1);
    AddReturnParam(pReturn, "gender", 1);
    AddReturnParam(pReturn, "persona", "fe se");
    AddReturnParam(pReturn, "rank", 1);

    return pReturn;
}

// 0x837C4610
/**
  \brief Selects a file in the profile file list; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_SelectFile(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4638
/**
  \brief Loads the selected files; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_LoadSelectedFiles(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4660
/**
  \brief Takes the player's answer to a storage popup; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *MemoryCardCmdTranslator::sMethod_PopupResponseCB(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateUndefined();
}

// 0x837C4688
/**
  \brief Whether a profile name is valid; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Always false.
*/
AptValue *MemoryCardCmdTranslator::sMethod_IsValidProfileName(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(false);
}

// 0x837C46B8
/**
  \brief Whether a profile name is already used; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Always 0.
*/
AptValue *MemoryCardCmdTranslator::sMethod_IsNameTaken(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateInteger(0);
}

// 0x837C46E8
/**
  \brief Whether a storage dialog is open; a stub in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Always false.
*/
AptValue *MemoryCardCmdTranslator::sMethod_HasActiveDialog(AptValue *pThis, int nParams)
{
    return AptValueFactory::CreateBoolean(false);
}

} // namespace FE
} // namespace Sk8
