// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 base object: module name, last error with logging, and the object state most library classes share.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVEBASEOBJECT_H
#define MASSIVEBASEOBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "massiveadobjectsubscriber.h"

namespace MassiveAdClient3 {

// Media states of ad objects (CMassiveAdObject) and assets (CMassiveAsset). The library uses them at values 18-24,
// three above the STATE_MEDIA_* enumerators of the game's __MAD_STATE (massiveadobjectsubscriber.h, which ends at
// STATE_ROTATE_ASSET = 21): CMassiveAdObject::Tick dispatches 18 to StateRequestMedia, 19 to StateDownload, 20 to
// StateDownloadComplete, 21 to StateClearBuffer, 23 to StateError and 24 to StateRotate. Names reconstructed.
#define MASSIVE_STATE_MEDIA_REQUEST             ((__MAD_STATE)18)
#define MASSIVE_STATE_MEDIA_DOWNLOAD            ((__MAD_STATE)19)
#define MASSIVE_STATE_MEDIA_DOWNLOAD_COMPLETE   ((__MAD_STATE)20)
#define MASSIVE_STATE_MEDIA_CLEAR_BUFFER        ((__MAD_STATE)21)
#define MASSIVE_STATE_MEDIA_IDLE                ((__MAD_STATE)22)
#define MASSIVE_STATE_MEDIA_ERROR               ((__MAD_STATE)23)
#define MASSIVE_STATE_ROTATE_ASSET              ((__MAD_STATE)24)

/// Base of the library's objects (20 bytes: vtable, last error, last logged error, module name, state). SetLastError
/// logs each new error once under the object's module name.
class CMassiveBaseObject
{
public:
    CMassiveBaseObject(char *szName);

    virtual ~CMassiveBaseObject();

    // 0x834A5028
    const char *GetBaseObjectName()
    {
        return m_szModuleName;
    }

    // 0x834A5030
    __MAD_INTERNAL_ERROR GetLastError()
    {
        return m_LastError;
    }

    /**
     \brief Records an error without a message (the log line shows its code).
     \param eError  The error.
     \return        eError.
    */
    // 0x834A5038
    __MAD_INTERNAL_ERROR SetLastError(__MAD_INTERNAL_ERROR eError)
    {
        return SetLastError(eError, "");
    }

    __MAD_INTERNAL_ERROR SetLastError(__MAD_INTERNAL_ERROR eError, char *szFormat, ...);

    // 0x834A5048
    void ClearLastError()
    {
        m_LastError = MAD_INTERNAL_SUCCESS;
    }

    // 0x834A5058
    void SetState(__MAD_STATE eState)
    {
        m_eState = eState;
    }

    // 0x834A5060
    __MAD_STATE GetState()
    {
        return m_eState;
    }

    // 0x834A5068
    int IsState(__MAD_STATE eState)
    {
        return m_eState == eState;
    }

    int IsValidString(const char *szString);

    static void *operator new[](unsigned int size);

    static void operator delete[](void *pMemory);

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

protected:
    __MAD_INTERNAL_ERROR m_LastError;
    __MAD_INTERNAL_ERROR m_LastLoggedError;
    char *m_szModuleName;
    __MAD_STATE m_eState;
};

} // namespace MassiveAdClient3

#endif // MASSIVEBASEOBJECT_H
