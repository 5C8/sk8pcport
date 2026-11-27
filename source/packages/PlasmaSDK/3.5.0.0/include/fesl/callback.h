// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl's functors: callbacks to plain functions or member functions taking up to four arguments.

#ifndef FESL_CALLBACK_H
#define FESL_CALLBACK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "debug.h"

#include <string.h>

namespace Fesl {

/// The data of every functor: a plain function, or an execute function with the object and the
/// member function pointer it calls (copied into mMemberFunc, which shares mFunc's storage).
class FunctorBase
{
public:
    FunctorBase() : mExecuteFunc(NULL), mObject(NULL), mFunc(NULL) {}                    // 0x832783D0
    FunctorBase(void *function) : mExecuteFunc(NULL), mObject(NULL), mFunc(function) {}  // 0x83278460

    // 0x82CBD588
    FunctorBase(void *executePtr, void *object, void *memFunc, unsigned int memFuncSize)
        : mExecuteFunc(executePtr), mObject(object)
    {
        memset(mMemberFunc, 0, sizeof(mMemberFunc));
        FESL_VERIFY(memFuncSize < sizeof(mMemberFunc) && "ERROR: MEMBER FUNCTION POITNER SIZE TOO LARGE!!!");
        memcpy(mMemberFunc, memFunc, memFuncSize);
    }

    void Clear() { mExecuteFunc = NULL; mObject = NULL; mFunc = NULL; }  // 0x83264380

    bool IsValid() const { return mExecuteFunc != NULL || mFunc != NULL; }  // 0x83264C50
    void *GetFunction() const { return mFunc; }                             // 0x83278550
    void *GetObject() const { return mObject; }                             // 0x82CBD630
    const char *GetMemberFunction() const { return mMemberFunc; }           // 0x82CBD640
    void *GetExecuteFunc() const { return mExecuteFunc; }                   // 0x83278580

private:
    void *mExecuteFunc;
    void *mObject;
    union
    {
        void *mFunc;
        char mMemberFunc[16];
    };
};

/// A functor call packed with its arguments, run later by Execute: Dispatcher queues listener
/// notifications in these (DelayedDispatch), ServiceHubImpl::FlushDelayedDispatchQueue runs them.
class DelayedFunctor
{
public:
    DelayedFunctor() : mExecuteFunc(NULL) {}  // 0x83374FB8

    // 0x83386AB8
    void Init(FunctorBase &base, void (*executeFunc)(DelayedFunctor *))
    {
        mBase = base;
        mExecuteFunc = executeFunc;
        mArgPtr = mArgMem;
    }

    // 0x8326F498
    void Execute()
    {
        // The execute function unpacks the arguments from the start of mArgMem.
        if (mExecuteFunc != NULL)
        {
            mArgPtr = mArgMem;
            mExecuteFunc(this);
        }
    }

    // 0x83388950
    void PackArg(void *argMem, unsigned int argSize)
    {
        // Each argument is stored as a size byte followed by its bytes. (The #line puts the assert
        // on the line the shipped header has it on.)
#line 77
        FESL_ASSERT(mArgPtr + (argSize + 1) < mArgMem + sizeof(mArgMem));
        *mArgPtr++ = (char)argSize;
        memcpy(mArgPtr, argMem, argSize);
        mArgPtr += argSize;
    }

    // 0x83389028
    void UnpackArg(void *argMem)
    {
        unsigned int argSize = *mArgPtr++;
        memcpy(argMem, mArgPtr, argSize);
        mArgPtr += argSize;
    }

    FunctorBase *GetFunctor() { return &mBase; }  // 0x83386B90

private:
    FunctorBase mBase;
    char *mArgPtr;
    char mArgMem[48];
    void (*mExecuteFunc)(DelayedFunctor *);
};

/// A functor taking no arguments. It calls a plain function, or (made by MakeFunctor) a member
/// function of an object through the execute function of a FunctorTemplate. Functor1 to Functor4
/// are the same for one to four arguments.
class Functor : public FunctorBase
{
    typedef void (*FuncCallback)();
    typedef void (*ExecuteFunc)(const Functor *);

public:
    Functor() {}  // 0x83333A40
    Functor(FuncCallback function) : FunctorBase((void *)function) {}

    // 0x8334CA80
    Functor(ExecuteFunc executePtr, void *object, void *memFunc, unsigned int memFuncSize)
        : FunctorBase((void *)executePtr, object, memFunc, memFuncSize)
    {
    }

    // 0x83338520
    void operator()() const
    {
        if (GetExecuteFunc() != NULL)
            ((ExecuteFunc)GetExecuteFunc())(this);
        else if (GetFunction() != NULL)
            ((FuncCallback)GetFunction())();
    }

    /// Packs this call into df, to run when df is executed.
    // 0x83386A80
    void DelayedExecute(DelayedFunctor *df)
    {
        df->Init(*this, ExecuteDelayedFunctor);
    }

private:
    // 0x83386B60
    static void ExecuteDelayedFunctor(DelayedFunctor *df)
    {
        (*(const Functor *)df->GetFunctor())();
    }
};

/// A Functor bound to the member function func (of pointer type Func) of an object of class T.
template <class T, class Func>
class FunctorTemplate : public Functor
{
public:
    // 0x8334CA30: <GameManagerGameImpl> (5 instantiations in the binary)
    FunctorTemplate(T *obj, Func func) : Functor(ExecuteFunction, obj, &func, sizeof(Func))
    {
    }

private:
    // 0x8334D310: <GameManagerGameImpl> (5 instantiations in the binary)
    static void ExecuteFunction(const Functor *base)
    {
        T *object = (T *)base->GetObject();
        const Func *memFunc = (const Func *)base->GetMemberFunction();
        (object->*(*memFunc))();
    }
};

/// Makes functor call obj->func() (the overloads below: with one to three arguments).
// 0x83348208: <GameManagerGameImpl, GameManagerGameImpl> (5 instantiations in the binary)
template <class Callee, class CallType>
inline void MakeFunctor(Functor &functor, Callee *obj, void (CallType::*func)())
{
    FunctorTemplate<Callee, void (CallType::*)()> temp(obj, func);
    functor = temp;
}

/// Packs a call of obj->func() into df, to run when df is executed.
// 0x83386A08: <CommunicatorImpl, CommunicatorImpl> (3 instantiations in the binary)
template <class Callee, class CallType>
inline void MakeDelayedFunctor(DelayedFunctor &df, Callee *obj, void (CallType::*func)())
{
    Functor functor;
    MakeFunctor(functor, obj, func);
    functor.DelayedExecute(&df);
}

/// A functor taking one argument (see Functor).
template <class P1>
class Functor1 : public FunctorBase
{
    typedef void (*FuncCallback)(P1);
    typedef void (*ExecuteFunc)(const Functor1 *, P1);

public:
    Functor1() {}  // 0x832CC880: <bool> (3 instantiations in the binary)
    Functor1(FuncCallback function) : FunctorBase((void *)function) {}

    // 0x832D4EE0: <bool> (3 instantiations in the binary)
    Functor1(ExecuteFunc executePtr, void *object, void *memFunc, unsigned int memFuncSize)
        : FunctorBase((void *)executePtr, object, memFunc, memFuncSize)
    {
    }

    // 0x832CC8B8: <bool> (3 instantiations in the binary)
    void operator()(P1 arg1) const
    {
        if (GetExecuteFunc() != NULL)
            ((ExecuteFunc)GetExecuteFunc())(this, arg1);
        else if (GetFunction() != NULL)
            ((FuncCallback)GetFunction())(arg1);
    }

    void DelayedExecute(DelayedFunctor *df, P1 arg1)
    {
        df->Init(*this, ExecuteDelayedFunctor);
        df->PackArg(&arg1, sizeof(arg1));
    }

private:
    static void ExecuteDelayedFunctor(DelayedFunctor *df)
    {
        P1 arg1;
        df->UnpackArg(&arg1);
        (*(const Functor1 *)df->GetFunctor())(arg1);
    }
};

/// A Functor1 bound to the member function func (of pointer type Func) of an object of class T.
template <class T, class P1, class Func>
class Functor1Template : public Functor1<P1>
{
public:
    // 0x832D4D50: <GameBrowserImpl, bool> (13 instantiations in the binary)
    Functor1Template(T *obj, Func func) : Functor1<P1>(ExecuteFunction, obj, &func, sizeof(Func))
    {
    }

private:
    // 0x832D5008: <GameBrowserImpl, bool> (13 instantiations in the binary)
    static void ExecuteFunction(const Functor1<P1> *base, P1 arg1)
    {
        T *object = (T *)base->GetObject();
        const Func *memFunc = (const Func *)base->GetMemberFunction();
        (object->*(*memFunc))(arg1);
    }
};

// 0x832D0B28: <GameBrowserImpl, bool, GameBrowserImpl, bool> (13 instantiations in the binary)
template <class Callee, class P1, class CallType, class CallP1>
inline void MakeFunctor(Functor1<P1> &functor, Callee *obj, void (CallType::*func)(CallP1))
{
    Functor1Template<Callee, P1, void (CallType::*)(CallP1)> temp(obj, func);
    functor = temp;
}

/// A functor taking two arguments (see Functor).
template <class P1, class P2>
class Functor2 : public FunctorBase
{
    typedef void (*FuncCallback)(P1, P2);
    typedef void (*ExecuteFunc)(const Functor2 *, P1, P2);

public:
    Functor2() {}  // 0x83278398: <Transaction *, void *> (3 instantiations in the binary)
    Functor2(FuncCallback function) : FunctorBase((void *)function) {}  // 0x83278420: <Transaction *, void *>

    // 0x82CCA1F8: <Transaction *, void *> (3 instantiations in the binary)
    Functor2(ExecuteFunc executePtr, void *object, void *memFunc, unsigned int memFuncSize)
        : FunctorBase((void *)executePtr, object, memFunc, memFuncSize)
    {
    }

    // 0x832784B8: <Transaction *, void *> (3 instantiations in the binary)
    void operator()(P1 arg1, P2 arg2) const
    {
        if (GetExecuteFunc() != NULL)
            ((ExecuteFunc)GetExecuteFunc())(this, arg1, arg2);
        else if (GetFunction() != NULL)
            ((FuncCallback)GetFunction())(arg1, arg2);
    }

    void DelayedExecute(DelayedFunctor *df, P1 arg1, P2 arg2)
    {
        df->Init(*this, ExecuteDelayedFunctor);
        df->PackArg(&arg1, sizeof(arg1));
        df->PackArg(&arg2, sizeof(arg2));
    }

private:
    static void ExecuteDelayedFunctor(DelayedFunctor *df)
    {
        P1 arg1;
        P2 arg2;
        df->UnpackArg(&arg1);
        df->UnpackArg(&arg2);
        (*(const Functor2 *)df->GetFunctor())(arg1, arg2);
    }
};

/// A Functor2 bound to the member function *func (of pointer type Func) of an object of class T.
template <class T, class P1, class P2, class Func>
class Functor2Template : public Functor2<P1, P2>
{
public:
    // 0x82CD33A8: <Sk8::Net::Config, Transaction *, void *> (43 instantiations in the binary, e.g.
    // 0x83280518 <ServiceHubImpl, int, int>)
    Functor2Template(T *obj, Func *func) : Functor2<P1, P2>(ExecuteFunction, obj, func, sizeof(Func))
    {
    }

private:
    // 0x82CCA1D8: <Sk8::Net::Config, Transaction *, void *> (43 instantiations in the binary)
    static void ExecuteFunction(const Functor2<P1, P2> *base, P1 arg1, P2 arg2)
    {
        T *object = (T *)base->GetObject();
        const Func *memFunc = (const Func *)base->GetMemberFunction();
        (object->*(*memFunc))(arg1, arg2);
    }
};

// 0x8327F720: <ServiceHubImpl, int, int, ServiceHubImpl, int, int> (4 instantiations in the binary)
template <class Callee, class P1, class P2, class CallType, class CallP1, class CallP2>
inline void MakeFunctor(Functor2<P1, P2> &functor, Callee *obj, void (CallType::*func)(CallP1, CallP2))
{
    Functor2Template<Callee, P1, P2, void (CallType::*)(CallP1, CallP2)> temp(obj, &func);
    functor = temp;
}

/// A functor taking three arguments (see Functor). Dispatcher<Listener, N>::DelayedDispatch packs
/// listener notifications as Functor3/Functor4 calls of its static dispatch function (arguments:
/// the dispatcher, the listener member function and the notification's arguments).
template <class P1, class P2, class P3>
class Functor3 : public FunctorBase
{
    typedef void (*FuncCallback)(P1, P2, P3);
    typedef void (*ExecuteFunc)(const Functor3 *, P1, P2, P3);

public:
    // 0x832CD110: <GameBrowserGameImpl *, const LookupByUserKey *, int> (2 instantiations in the binary)
    Functor3() {}

    // 0x8333C098: <int, GameManagerPlayerImpl *, const DecodingBuffer &> (2 instantiations in the binary)
    Functor3(FuncCallback function) : FunctorBase((void *)function) {}

    // 0x832D4F38: <GameBrowserGameImpl *, const LookupByUserKey *, int> (2 instantiations in the binary)
    Functor3(ExecuteFunc executePtr, void *object, void *memFunc, unsigned int memFuncSize)
        : FunctorBase((void *)executePtr, object, memFunc, memFuncSize)
    {
    }

    // 0x832CD148: <GameBrowserGameImpl *, const LookupByUserKey *, int> (3 instantiations in the binary)
    void operator()(P1 arg1, P2 arg2, P3 arg3) const
    {
        if (GetExecuteFunc() != NULL)
            ((ExecuteFunc)GetExecuteFunc())(this, arg1, arg2, arg3);
        else if (GetFunction() != NULL)
            ((FuncCallback)GetFunction())(arg1, arg2, arg3);
    }

    // 0x833A1E00: <Dispatcher<ClubListener, 8> *, void (ClubListener::*)(MyClubMember *), MyClubMember *>
    void DelayedExecute(DelayedFunctor *df, P1 arg1, P2 arg2, P3 arg3)
    {
        df->Init(*this, ExecuteDelayedFunctor);
        df->PackArg(&arg1, sizeof(arg1));
        df->PackArg(&arg2, sizeof(arg2));
        df->PackArg(&arg3, sizeof(arg3));
    }

private:
    // 0x833A22B8: <Dispatcher<ClubListener, 8> *, void (ClubListener::*)(MyClubMember *), MyClubMember *>
    static void ExecuteDelayedFunctor(DelayedFunctor *df)
    {
        P1 arg1;
        P2 arg2;
        P3 arg3;
        df->UnpackArg(&arg1);
        df->UnpackArg(&arg2);
        df->UnpackArg(&arg3);
        (*(const Functor3 *)df->GetFunctor())(arg1, arg2, arg3);
    }
};

/// A Functor3 bound to the member function *func (of pointer type Func) of an object of class T.
template <class T, class P1, class P2, class P3, class Func>
class Functor3Template : public Functor3<P1, P2, P3>
{
public:
    // 0x832D4DA0: <GameBrowserImpl, GameBrowserGameImpl *, const LookupByUserKey *, int> (7 instantiations
    // in the binary)
    Functor3Template(T *obj, Func *func) : Functor3<P1, P2, P3>(ExecuteFunction, obj, func, sizeof(Func))
    {
    }

private:
    // 0x832D5078: <GameBrowserImpl, GameBrowserGameImpl *, const LookupByUserKey *, int> (7 instantiations
    // in the binary)
    static void ExecuteFunction(const Functor3<P1, P2, P3> *base, P1 arg1, P2 arg2, P3 arg3)
    {
        T *object = (T *)base->GetObject();
        const Func *memFunc = (const Func *)base->GetMemberFunction();
        (object->*(*memFunc))(arg1, arg2, arg3);
    }
};

// 0x832D0F68: <GameBrowserImpl, GameBrowserGameImpl *, const LookupByUserKey *, int, GameBrowserImpl, ...>
// (7 instantiations in the binary)
template <class Callee, class P1, class P2, class P3,
          class CallType, class CallP1, class CallP2, class CallP3>
inline void MakeFunctor(Functor3<P1, P2, P3> &functor, Callee *obj,
                        void (CallType::*func)(CallP1, CallP2, CallP3))
{
    Functor3Template<Callee, P1, P2, P3, void (CallType::*)(CallP1, CallP2, CallP3)> temp(obj, &func);
    functor = temp;
}

/// A functor taking four arguments (see Functor and Functor3).
template <class P1, class P2, class P3, class P4>
class Functor4 : public FunctorBase
{
    typedef void (*FuncCallback)(P1, P2, P3, P4);
    typedef void (*ExecuteFunc)(const Functor4 *, P1, P2, P3, P4);

public:
    Functor4() {}

    // 0x83388888: <Dispatcher<CommListener, 8> *, void (CommListener::*)(CommBlockedUser *, int),
    // CommBlockedUser *, int> (3 instantiations in the binary)
    Functor4(FuncCallback function) : FunctorBase((void *)function)
    {
    }

    Functor4(ExecuteFunc executePtr, void *object, void *memFunc, unsigned int memFuncSize)
        : FunctorBase((void *)executePtr, object, memFunc, memFuncSize)
    {
    }

    // 0x833895F0: <Dispatcher<CommListener, 8> *, ...> (3 instantiations in the binary)
    void operator()(P1 arg1, P2 arg2, P3 arg3, P4 arg4) const
    {
        if (GetExecuteFunc() != NULL)
            ((ExecuteFunc)GetExecuteFunc())(this, arg1, arg2, arg3, arg4);
        else if (GetFunction() != NULL)
            ((FuncCallback)GetFunction())(arg1, arg2, arg3, arg4);
    }

    // 0x833888C8: <Dispatcher<CommListener, 8> *, ...> (3 instantiations in the binary)
    void DelayedExecute(DelayedFunctor *df, P1 arg1, P2 arg2, P3 arg3, P4 arg4)
    {
        df->Init(*this, ExecuteDelayedFunctor);
        df->PackArg(&arg1, sizeof(arg1));
        df->PackArg(&arg2, sizeof(arg2));
        df->PackArg(&arg3, sizeof(arg3));
        df->PackArg(&arg4, sizeof(arg4));
    }

private:
    // 0x83388F88: <Dispatcher<CommListener, 8> *, ...> (3 instantiations in the binary)
    static void ExecuteDelayedFunctor(DelayedFunctor *df)
    {
        P1 arg1;
        P2 arg2;
        P3 arg3;
        P4 arg4;
        df->UnpackArg(&arg1);
        df->UnpackArg(&arg2);
        df->UnpackArg(&arg3);
        df->UnpackArg(&arg4);
        (*(const Functor4 *)df->GetFunctor())(arg1, arg2, arg3, arg4);
    }
};

} // namespace Fesl

#endif // FESL_CALLBACK_H
