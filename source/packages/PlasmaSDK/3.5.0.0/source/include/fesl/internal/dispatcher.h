// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Fesl::Dispatcher: the listeners of a Fesl object and the calls that notify them (members on their PDB lines).
#ifndef FESL_INTERNAL_DISPATCHER_H
#define FESL_INTERNAL_DISPATCHER_H
#include "eastl/fixed_vector.h"
#include "fesl/callback.h"
#include "fesl/debug.h"
namespace Fesl {
class AttributeMap; class CommBlockedUser;
/// The listeners (interface T, room for N before the heap) of a Fesl object plus a debug listener notified last.
template <typename T, int N> class Dispatcher
{
    typedef plasma_eastl::fixed_vector<T *, N, true> ListenerVector;
    ListenerVector mListeners;
    T *mDebugListener;
    mutable int mDispatchLevel;    // running dispatches: RemoveListener only clears slots while one runs
public:
    void Dispatch(void (T::*mfn)()) const  // 0x832AB608: <ConnectionListener, 8> (5 instantiations in the binary)
    {
        ++mDispatchLevel;
        for (typename ListenerVector::const_iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr != NULL)
            {
                ((*itr)->*mfn)();
            }
        }
        if (mDebugListener != NULL)
            (mDebugListener->*mfn)();
        --mDispatchLevel;
    }

    template <typename P1>
    void Dispatch(void (T::*mfn)(P1), P1 p1) const  // 0x832ADB90: <ConnSubSystemListener, 8>::Dispatch<int> (22 instantiations)
    {
        ++mDispatchLevel;
        for (typename ListenerVector::const_iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr != NULL)
            {
                ((*itr)->*mfn)(p1);
            }
        }
        if (mDebugListener != NULL)
            (mDebugListener->*mfn)(p1);
        --mDispatchLevel;
    }

    /// Packs a Dispatch(mfn, p1) into fn, to run when fn is executed.
    template <typename P1>
    void DelayedDispatch(DelayedFunctor *fn, void (T::*mfn)(P1), P1 p1)  // 0x833A05C8: <ClubListener, 8>::DelayedDispatch<MyClubMember *>
    {

        Functor3<Dispatcher *, void (T::*)(P1), P1> functor(&Dispatcher::DispatchS<P1>);
        functor.DelayedExecute(fn, this, mfn, p1);



    }

    template <typename P1, typename P2>
    void Dispatch(void (T::*mfn)(P1, P2), P1 p1, P2 p2) const  // 0x832963A0: <AssociationManagerListener, 8>::Dispatch<const AssociationList *, int> (36 instantiations)
    {
        ++mDispatchLevel;
        for (typename ListenerVector::const_iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr != NULL)
            {
                ((*itr)->*mfn)(p1, p2);
            }
        }
        if (mDebugListener != NULL)
            (mDebugListener->*mfn)(p1, p2);
        --mDispatchLevel;
    }

    template <typename P1, typename P2>
    void DelayedDispatch(DelayedFunctor *fn, void (T::*mfn)(P1, P2), P1 p1, P2 p2)  // 0x83386568: <CommListener, 8>::DelayedDispatch<CommBlockedUser *, int> (3 instantiations)
    {

        Functor4<Dispatcher *, void (T::*)(P1, P2), P1, P2> functor(&Dispatcher::DispatchS<P1, P2>);
        functor.DelayedExecute(fn, this, mfn, p1, p2);



    }

    template <typename P1, typename P2, typename P3>
    void Dispatch(void (T::*mfn)(P1, P2, P3), P1 p1, P2 p2, P3 p3) const  // 0x83296048: <AssociationManagerListener, 8>::Dispatch<const AssociationList *, const AssociationListOutcomeCollection *, int> (19 instantiations)
    {
        ++mDispatchLevel;
        for (typename ListenerVector::const_iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr != NULL)
            {
                ((*itr)->*mfn)(p1, p2, p3);
            }
        }
        if (mDebugListener != NULL)
            (mDebugListener->*mfn)(p1, p2, p3);
        --mDispatchLevel;
    }

    // Dispatch with four arguments.










    template <typename P1, typename P2, typename P3, typename P4>
    void Dispatch(void (T::*mfn)(P1, P2, P3, P4), P1 p1, P2 p2, P3 p3, P4 p4) const  // 0x832D1930: <GameBrowserListener, 8>::Dispatch<int, int, const AttributeMap *, float> (7 instantiations)
    {
        ++mDispatchLevel;
        for (typename ListenerVector::const_iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr != NULL)
            {
                ((*itr)->*mfn)(p1, p2, p3, p4);
            }
        }
        if (mDebugListener != NULL)
            (mDebugListener->*mfn)(p1, p2, p3, p4);
        --mDispatchLevel;
    }

    // Dispatch with five arguments.
    // 0x83348D50: <GameManagerListener, 8>::Dispatch<const AttributeMap *, const __int64 *, unsigned int,
    // const char *, int> (3 instantiations in the binary)








    template <typename P1, typename P2, typename P3, typename P4, typename P5>
    void Dispatch(void (T::*mfn)(P1, P2, P3, P4, P5), P1 p1, P2 p2, P3 p3, P4 p4, P5 p5) const
    {
        ++mDispatchLevel;
        for (typename ListenerVector::const_iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr != NULL)
            {
                ((*itr)->*mfn)(p1, p2, p3, p4, p5);
            }
        }
        if (mDebugListener != NULL)
            (mDebugListener->*mfn)(p1, p2, p3, p4, p5);
        --mDispatchLevel;
    }

    // Dispatch with seven arguments (lines 170..208 held more Dispatch forms the binary never instantiated).
    // 0x83348C18: <GameManagerListener, 8>::Dispatch<const char *, __int64, int, const AttributeMap *,
    // const __int64 *, unsigned int, __int64>




































    template <typename P1, typename P2, typename P3, typename P4, typename P5, typename P6, typename P7>
    void Dispatch(void (T::*mfn)(P1, P2, P3, P4, P5, P6, P7),
                  P1 p1, P2 p2, P3 p3, P4 p4, P5 p5, P6 p6, P7 p7) const
    {
        ++mDispatchLevel;
        for (typename ListenerVector::const_iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr != NULL)
            {
                ((*itr)->*mfn)(p1, p2, p3, p4, p5, p6, p7);
            }
        }
        if (mDebugListener != NULL)
            (mDebugListener->*mfn)(p1, p2, p3, p4, p5, p6, p7);
        --mDispatchLevel;
    }

    // 0x83294DB8: <AssociationManagerListener, 8> (17 instantiations in the binary)












    Dispatcher() : mDebugListener(NULL), mDispatchLevel(0)
    {
    }
    // 0x83294E18: <AssociationManagerListener, 8> (17 instantiations in the binary)
    virtual ~Dispatcher()
    {
        mListeners.clear();
    }
    /// Adds a listener: into a cleared slot when no dispatch runs, else at the end. 0x83294E60: <AssociationManagerListener, 8> (16 instantiations)
    void AddListener(T *listener)
    {

        for (typename ListenerVector::iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr == listener)
            {
                FESL_VERIFY(false && "Trying to add listener twice!");
                return;
            }
        }

        if (mDispatchLevel == 0)
        {
            // During a dispatch the slots ahead of the running loop must keep their listeners, so
            // cleared slots are only reused when no dispatch runs.

            for (typename ListenerVector::iterator itr = mListeners.begin(),
                 enditr = mListeners.end();
                 itr != enditr; ++itr)
            {
                if (*itr == NULL)
                {
                    *itr = listener;
                    return;
                }
            }
        }


        mListeners.push_back(listener);
    }
    /// Removes a listener by clearing its slot (a running dispatch is not disturbed). 0x83294FD0 (15 instantiations)
    void RemoveListener(T *listener)
    {

        for (typename ListenerVector::iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            if (*itr == listener)
            {
                *itr = NULL;
                return;
            }
        }
    }

    void Clear();



    /// \return  The number of slots, cleared ones included.
    // 0x832ABD78: <ConnSubSystemListener, 8>
    unsigned int GetListenerCount()
    {

        unsigned int listenerCount = 0;
        for (typename ListenerVector::iterator itr = mListeners.begin(),
             enditr = mListeners.end();
             itr != enditr; ++itr)
        {
            ++listenerCount;
        }
        return listenerCount;
    }
    // 0x832ABE10: <ConnSubSystemListener, 8>
    T *GetListenerAtIndex(unsigned int index) { return mListeners[index]; }
    T *GetDebugListener();
    // 0x832AB9A8: <ConnectionListener, 8> (3 instantiations in the binary)
    void SetDebugListener(T *listener) { mDebugListener = listener; }
private:
    // 0x833A3118: <ClubListener, 8>::DispatchS<MyClubMember *>: the function a delayed dispatch calls.
    template <typename P1>
    static void DispatchS(Dispatcher *dispatcher, void (T::*mfn)(P1), P1 p1)
    {
        dispatcher->Dispatch(mfn, p1);
    }
    // 0x8338A2F0: <CommListener, 8>::DispatchS<CommBlockedUser *, int> (3 instantiations in the binary)
    template <typename P1, typename P2>
    static void DispatchS(Dispatcher *dispatcher, void (T::*mfn)(P1, P2), P1 p1, P2 p2)
    {
        dispatcher->Dispatch(mfn, p1, p2);
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_DISPATCHER_H
