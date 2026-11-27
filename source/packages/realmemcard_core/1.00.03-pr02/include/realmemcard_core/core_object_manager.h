// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcCore::ObjectManager: owner of the library's shared empty message, empty response and continue response.
/// The library shipped without debug info: this header was rebuilt from the PDB file lists (memcard_interface_impl.cpp
/// lists core_object_manager.h), the PDB type and the binary.

#ifndef REALMEMCARD_CORE_CORE_OBJECT_MANAGER_H
#define REALMEMCARD_CORE_CORE_OBJECT_MANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace RealmcCore {

class MessageFilter;
class MessagePtr;
class ResponsePtr;

/// Owner of the shared empty message, empty response and continue response (Initialize and
/// Finalize create and release them).
class ObjectManager
{
    // The binary's MessagePtr::EMPTY_MESSAGE, ResponsePtr::EMPTY_RESPONSE and MessageFilter::RESPONSE_CONTINUE call
    // the protected getters directly; this compiler's PDB records no friends, so these are inferred from that.
    friend class MessageFilter;
    friend class MessagePtr;
    friend class ResponsePtr;

    static MessagePtr *mEmptyMessagePtr;
    static ResponsePtr *mEmptyResponsePtr;
    static ResponsePtr *mResponseContinuePtr;

public:
    static void Initialize();

    static void Finalize();

protected:
    static const MessagePtr &GetEmptyMessagePtr();

    static const ResponsePtr &GetEmptyResponsePtr();

    static const ResponsePtr &GetResponseContinuePtr();
};

} // namespace RealmcCore

#endif // REALMEMCARD_CORE_CORE_OBJECT_MANAGER_H
