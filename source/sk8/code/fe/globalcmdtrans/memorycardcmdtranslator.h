// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::FE::MemoryCardCmdTranslator: the "FEMemoryCard" Apt command translator (storage dialogs, profile save, load and boot).

#ifndef FE_GLOBALCMDTRANS_MEMORYCARDCMDTRANSLATOR_H
#define FE_GLOBALCMDTRANS_MEMORYCARDCMDTRANSLATOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/apt/aptbasecmdtranslator.h"

class AptValue;

namespace Sk8 {
namespace FE {

/// Native functions the Flash front end calls for storage: memory card dialogs and icon, profile save/load/boot queries, the profile file list and profile name checks.
class MemoryCardCmdTranslator : public AptBaseCmdTranslator
{
public:
    static AptNativeFunction *psMethod_OpenDialog;
    static AptNativeFunction *psMethod_CompleteTest;
    static AptNativeFunction *psMethod_Cancel;
    static AptNativeFunction *psMethod_AutoWarn;
    static AptNativeFunction *psMethod_ShowIcon;
    static AptNativeFunction *psMethod_HideIcon;
    static AptNativeFunction *psMethod_QuerySave;
    static AptNativeFunction *psMethod_Save;
    static AptNativeFunction *psMethod_QueryLoadOption;
    static AptNativeFunction *psMethod_ConfirmLoadOption;
    static AptNativeFunction *psMethod_LoadOption;
    static AptNativeFunction *psMethod_QueryBoot;
    static AptNativeFunction *psMethod_Boot;
    static AptNativeFunction *psMethod_FileListAutoLoadProfile;
    static AptNativeFunction *psMethod_OpenFileList;
    static AptNativeFunction *psMethod_CloseFileList;
    static AptNativeFunction *psMethod_GetNumListFiles;
    static AptNativeFunction *psMethod_GetListFileData;
    static AptNativeFunction *psMethod_SelectFile;
    static AptNativeFunction *psMethod_LoadSelectedFiles;
    static AptNativeFunction *psMethod_PopupResponseCB;
    static AptNativeFunction *psMethod_IsValidProfileName;
    static AptNativeFunction *psMethod_IsNameTaken;
    static AptNativeFunction *psMethod_HasActiveDialog;

    MemoryCardCmdTranslator()
    : AptBaseCmdTranslator("FEMemoryCard")
    {
    }

    virtual ~MemoryCardCmdTranslator()
    {
    }

    virtual void Initialize();

    static AptValue *sMethod_OpenDialog(AptValue *pThis, int nParams);

    static AptValue *sMethod_CompleteTest(AptValue *pThis, int nParams);

    static AptValue *sMethod_Cancel(AptValue *pThis, int nParams);

    static AptValue *sMethod_AutoWarn(AptValue *pThis, int nParams);

    static AptValue *sMethod_ShowIcon(AptValue *pThis, int nParams);

    static AptValue *sMethod_HideIcon(AptValue *pThis, int nParams);

    static AptValue *sMethod_QuerySave(AptValue *pThis, int nParams);

    static AptValue *sMethod_Save(AptValue *pThis, int nParams);

    static AptValue *sMethod_QueryLoadOption(AptValue *pThis, int nParams);

    static AptValue *sMethod_ConfirmLoadOption(AptValue *pThis, int nParams);

    static AptValue *sMethod_LoadOption(AptValue *pThis, int nParams);

    static AptValue *sMethod_QueryBoot(AptValue *pThis, int nParams);

    static AptValue *sMethod_Boot(AptValue *pThis, int nParams);

    static AptValue *sMethod_FileListAutoLoadProfile(AptValue *pThis, int nParams);

    static AptValue *sMethod_OpenFileList(AptValue *pThis, int nParams);

    static AptValue *sMethod_CloseFileList(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetNumListFiles(AptValue *pThis, int nParams);

    static AptValue *sMethod_GetListFileData(AptValue *pThis, int nParams);

    static AptValue *sMethod_SelectFile(AptValue *pThis, int nParams);

    static AptValue *sMethod_LoadSelectedFiles(AptValue *pThis, int nParams);

    static AptValue *sMethod_PopupResponseCB(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsValidProfileName(AptValue *pThis, int nParams);

    static AptValue *sMethod_IsNameTaken(AptValue *pThis, int nParams);

    static AptValue *sMethod_HasActiveDialog(AptValue *pThis, int nParams);
};

} // namespace FE
} // namespace Sk8

#endif // FE_GLOBALCMDTRANS_MEMORYCARDCMDTRANSLATOR_H
