// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Csis (csiscore 2.11.00) public interface: the functions, classes and global variables that the AEMS sound
/// projects describe in binary data, reached through handles resolved from an InterfaceId, and the subscriber
/// records (clients) through which AEMS and the game follow them.
/// csiscore.lib shipped without debug info, so this file was rebuilt from the binary: the file name comes from
/// the Skate 2 PDB module file lists (csiscore 2.11.00, as here), the declarations from the Skate 1 PDB types
/// the game uses (first written into sk8\code\audio\sk8_aems_foley.h), the layouts checked against the
/// Skate 2 PDB. sk8_aems_foley.h now includes this header.

#ifndef CSIS_CSIS_H
#define CSIS_CSIS_H

#if defined _MSC_VER
    #pragma once
#endif

#include <stddef.h>
#include "csis/dllinfo.h"

namespace EA {
namespace Allocator {

class ICoreAllocator;

} // namespace Allocator
} // namespace EA

namespace Csis {

class Class;

/// Csis status codes: RESULT_OK (0) or a negative error.
enum Result
{
    RESULT_OK = 0,
    RESULT_ERR_MEM = -1,
    RESULT_ERR_ALLOCATE = -2,
    RESULT_ERR_HANDLEEXPIRED = -3,
    RESULT_ERR_UNUSED = -4,
    RESULT_ERR_NOTFOUND = -5,
    RESULT_ERR_UNINITIALIZED = -6,
    RESULT_ERR_ILLEGALOP = -7
};

/// What Csis does when an InterfaceId does not match the loaded interface data
/// (System::SetUnmatchedInterfaceBehaviour).
enum UnmatchedInterface
{
    UNMATCHEDINTERFACE_FAIL = 0,    ///< Fail, then print a message.
    UNMATCHEDINTERFACE_ABORT = 1    ///< Abort and halt the game.
};

/// Describes a Csis function, class or global variable: its name, the CRC of its interface
/// collection (the sum of the collection's interface CRCs; it only speeds up the search) and the
/// CRC of its signature. The handles' Set resolves it.
struct InterfaceId
{
    const char *pString;
    short systemCrc;
    short interfaceCrc;
};

/// A parameter value handed to a subscriber.
union Parameter
{
    int iVal;
    float fVal;
};

/// Link to a Csis function, resolved once from its InterfaceId by Set, then used by Function.
class FunctionHandle
{
public:
    FunctionHandle();
    FunctionHandle(const InterfaceId *pInterfaceId);

    Result Set(const InterfaceId *pInterfaceId);
    Result SetFast(const InterfaceId *pInterfaceId);
    Result Valid();

    static void *operator new(unsigned int size);
    static void operator delete(void *ptr);

private:
    void *mpPrivate;
    int mKey;

    // Not copyable (declared, never defined).
    FunctionHandle(const FunctionHandle &);
    FunctionHandle &operator=(const FunctionHandle &);

    // The library resolves and checks handles (csis.cpp).
    friend class Function;
    template <class HandleType, class IdType, class DescType>
    friend Result SetHandle(HandleType *pHandle, IdType *pInterfaceId, DescType *pInterfaceDesc,
                            unsigned int interfaceTypeOffset, unsigned int numInterfacesOffset);
    template <class HandleType, class DescType>
    friend Result ValidHandle(HandleType *pHandle, DescType *pInterfaceDesc);
};

/// Link to a Csis class, resolved once from its InterfaceId by Set, then used by Class.
class ClassHandle
{
public:
    ClassHandle();
    ClassHandle(const InterfaceId *pInterfaceId);

    Result Set(const InterfaceId *pInterfaceId);
    Result SetFast(const InterfaceId *pInterfaceId);
    Result Valid();

    static void *operator new(unsigned int size);
    static void operator delete(void *ptr);

private:
    void *mpPrivate;
    int mKey;

    // Not copyable (declared, never defined).
    ClassHandle(const ClassHandle &);
    ClassHandle &operator=(const ClassHandle &);

    // The library resolves and checks handles (csis.cpp).
    friend class Class;
    template <class HandleType, class IdType, class DescType>
    friend Result SetHandle(HandleType *pHandle, IdType *pInterfaceId, DescType *pInterfaceDesc,
                            unsigned int interfaceTypeOffset, unsigned int numInterfacesOffset);
    template <class HandleType, class DescType>
    friend Result ValidHandle(HandleType *pHandle, DescType *pInterfaceDesc);
};

/// Link to a Csis global variable, resolved once from its InterfaceId by Set, then used by
/// GlobalVariable.
class GlobalVariableHandle
{
public:
    GlobalVariableHandle();
    GlobalVariableHandle(const InterfaceId *pInterfaceId);

    Result Set(const InterfaceId *pInterfaceId);
    Result SetFast(const InterfaceId *pInterfaceId);
    Result Valid();

    static void *operator new(unsigned int size);
    static void operator delete(void *ptr);

private:
    void *mpPrivate;
    int mKey;

    // Not copyable (declared, never defined).
    GlobalVariableHandle(const GlobalVariableHandle &);
    GlobalVariableHandle &operator=(const GlobalVariableHandle &);

    // The library resolves and checks handles (csis.cpp).
    friend class GlobalVariable;
    template <class HandleType, class IdType, class DescType>
    friend Result SetHandle(HandleType *pHandle, IdType *pInterfaceId, DescType *pInterfaceDesc,
                            unsigned int interfaceTypeOffset, unsigned int numInterfacesOffset);
    template <class HandleType, class DescType>
    friend Result ValidHandle(HandleType *pHandle, DescType *pInterfaceDesc);
};

/// A subscriber to a function call, to the member data of a class instance or to a global
/// variable: pClientFunc gets the parameters and pClientData (reserved belongs to Csis).
struct FunctionClient
{
    void *reserved[2];
    void (*pClientFunc)(Parameter *pParameters, void *pClientData);
    void *pClientData;
};

/// A subscriber to the construction of a class's instances.
struct ClassConstructorClient
{
    void *reserved[2];
    void (*pClientFunc)(Class *pClass, Parameter *pParameters, void *pClientData);
    void *pClientData;
};

/// A subscriber to the destruction of a class instance.
struct ClassDestructorClient
{
    void *reserved[2];
    void (*pClientFunc)(Class *pClass, void *pClientData);
    void *pClientData;
};

/// Csis system services: allocator, initialization, the Csis lock, registration of interface
/// data (Subscribe) and memory. Static only: no instances.
class System
{
public:
    static Result SetAllocator(EA::Allocator::ICoreAllocator *pAllocator);
    static Result SetUnmatchedInterfaceBehaviour(UnmatchedInterface behaviour);
    static Result SetAbortMessage(void (*abortMessage)(const char *message));
    static Result Init();
    static Result Restore();
    static bool IsInited();
    static Result Lock();
    static Result Unlock();
    static bool IsLocked();
    static unsigned char GetLibraryType();
    static Result Subscribe(void *pInterfaceSystem);
    static Result Unsubscribe(void *pInterfaceSystem);
    static void *Alloc(int size);
    static void *Alloc(unsigned int size);
    static void Free(void *pMem);

private:
    static void *AllocFast(unsigned int size);
    static void FreeFast(void *pMem);

    System();
    ~System();
    System(const System &);
    System &operator=(const System &);

    // The handles' operator new/delete and Class::CreateInstanceFast allocate with AllocFast.
    friend class FunctionHandle;
    friend class ClassHandle;
    friend class GlobalVariableHandle;
    friend class Class;
};

/// Calls of and subscriptions to Csis functions. Static only: no instances.
class Function
{
public:
    static Result Call(FunctionHandle *pFunctionHandle, void *pParameters);
    static Result CallFast(FunctionHandle *pFunctionHandle, void *pParameters);
    static Result Subscribe(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient);
    static Result SubscribeFast(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient);
    static Result Unsubscribe(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient);
    static Result UnsubscribeFast(FunctionHandle *pFunctionHandle, FunctionClient *pFunctionClient);

private:
    Function();
    ~Function();
    Function(const Function &);
    Function &operator=(const Function &);
};

/// An instance of a Csis class: created from a class handle and the member data (CreateInstance),
/// updated by SetMemberData, destroyed by Release. Csis allocates it: no new or embedding.
class Class
{
public:
    static Result CreateInstance(ClassHandle *pClassHandle, void *pMemberData, Class **ppClass);
    static Result CreateInstanceFast(ClassHandle *pClassHandle, void *pMemberData, Class **ppClass);
    Result Release();
    Result ReleaseFast();
    Result SetMemberData(void *pMemberData);
    Result SetMemberDataFast(void *pMemberData);
    Result GetRefCount(int *pRefCount);
    Result AddRef();
    Result DecRef();
    static Result SubscribeConstructor(ClassHandle *pClassHandle, ClassConstructorClient *pClient);
    static Result SubscribeConstructorFast(ClassHandle *pClassHandle, ClassConstructorClient *pClient);
    static Result UnsubscribeConstructor(ClassHandle *pClassHandle, ClassConstructorClient *pClient);
    static Result UnsubscribeConstructorFast(ClassHandle *pClassHandle, ClassConstructorClient *pClient);
    Result SubscribeDestructor(ClassDestructorClient *pClient);
    Result SubscribeDestructorFast(ClassDestructorClient *pClient);
    Result UnsubscribeDestructor(ClassDestructorClient *pClient);
    Result UnsubscribeDestructorFast(ClassDestructorClient *pClient);
    Result SubscribeMemberData(FunctionClient *pClient);
    Result SubscribeMemberDataFast(FunctionClient *pClient);
    Result UnsubscribeMemberData(FunctionClient *pClient);
    Result UnsubscribeMemberDataFast(FunctionClient *pClient);
    Result GetClassName(const char **pClassName);

private:
    Class();
    ~Class();
    Class(const Class &);
    Class &operator=(const Class &);
};

/// Writes of and subscriptions to Csis global variables. Static only: no instances.
class GlobalVariable
{
public:
    static Result Set(GlobalVariableHandle *pHandle, void *pGlobalVariable);
    static Result SetFast(GlobalVariableHandle *pHandle, void *pGlobalVariable);
    static Result Subscribe(GlobalVariableHandle *pHandle, FunctionClient *pClient);
    static Result SubscribeFast(GlobalVariableHandle *pHandle, FunctionClient *pClient);
    static Result Unsubscribe(GlobalVariableHandle *pHandle, FunctionClient *pClient);
    static Result UnsubscribeFast(GlobalVariableHandle *pHandle, FunctionClient *pClient);

private:
    GlobalVariable();
    ~GlobalVariable();
    GlobalVariable(const GlobalVariable &);
    GlobalVariable &operator=(const GlobalVariable &);
};

} // namespace Csis

#endif // CSIS_CSIS_H
