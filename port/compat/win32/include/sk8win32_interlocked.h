// sk8win32_interlocked.h - Win32 Interlocked* / barriers on the compiler's __atomic builtins (POSIX hosts).
// Full barriers, as on x86 Windows (a locked instruction).
#ifndef SK8_WIN32_INTERLOCKED_H
#define SK8_WIN32_INTERLOCKED_H

#define SK8W_IL static __inline__ __attribute__((always_inline, unused))
#define SK8W_SC __ATOMIC_SEQ_CST

SK8W_IL LONG InterlockedIncrement(LONG volatile* p) { return __atomic_add_fetch(p, 1, SK8W_SC); }
SK8W_IL LONG InterlockedDecrement(LONG volatile* p) { return __atomic_sub_fetch(p, 1, SK8W_SC); }
SK8W_IL LONG InterlockedExchange(LONG volatile* p, LONG v) { return __atomic_exchange_n(p, v, SK8W_SC); }
SK8W_IL LONG InterlockedExchangeAdd(LONG volatile* p, LONG v) { return __atomic_fetch_add(p, v, SK8W_SC); }
SK8W_IL LONG InterlockedAdd(LONG volatile* p, LONG v) { return __atomic_add_fetch(p, v, SK8W_SC); }
SK8W_IL LONG InterlockedAnd(LONG volatile* p, LONG v) { return __atomic_fetch_and(p, v, SK8W_SC); }
SK8W_IL LONG InterlockedOr(LONG volatile* p, LONG v) { return __atomic_fetch_or(p, v, SK8W_SC); }
SK8W_IL LONG InterlockedXor(LONG volatile* p, LONG v) { return __atomic_fetch_xor(p, v, SK8W_SC); }
SK8W_IL LONG InterlockedCompareExchange(LONG volatile* p, LONG exchange, LONG comparand)
{
    __atomic_compare_exchange_n(p, &comparand, exchange, 0, SK8W_SC, SK8W_SC);
    return comparand;
}
SK8W_IL LONGLONG InterlockedCompareExchange64(LONGLONG volatile* p, LONGLONG exchange, LONGLONG comparand)
{
    __atomic_compare_exchange_n(p, &comparand, exchange, 0, SK8W_SC, SK8W_SC);
    return comparand;
}
SK8W_IL LONGLONG InterlockedIncrement64(LONGLONG volatile* p) { return __atomic_add_fetch(p, 1, SK8W_SC); }
SK8W_IL LONGLONG InterlockedDecrement64(LONGLONG volatile* p) { return __atomic_sub_fetch(p, 1, SK8W_SC); }
SK8W_IL LONGLONG InterlockedExchange64(LONGLONG volatile* p, LONGLONG v) { return __atomic_exchange_n(p, v, SK8W_SC); }
SK8W_IL LONGLONG InterlockedExchangeAdd64(LONGLONG volatile* p, LONGLONG v) { return __atomic_fetch_add(p, v, SK8W_SC); }
SK8W_IL PVOID InterlockedCompareExchangePointer(PVOID volatile* p, PVOID exchange, PVOID comparand)
{
    __atomic_compare_exchange_n(p, &comparand, exchange, 0, SK8W_SC, SK8W_SC);
    return comparand;
}
SK8W_IL PVOID InterlockedExchangePointer(PVOID volatile* p, PVOID v) { return __atomic_exchange_n(p, v, SK8W_SC); }

#define InterlockedIncrementAcquire InterlockedIncrement
#define InterlockedIncrementRelease InterlockedIncrement
#define InterlockedDecrementAcquire InterlockedDecrement
#define InterlockedDecrementRelease InterlockedDecrement
#define InterlockedCompareExchangeAcquire InterlockedCompareExchange
#define InterlockedCompareExchangeRelease InterlockedCompareExchange
#define InterlockedCompareExchangePointerAcquire InterlockedCompareExchangePointer
#define InterlockedCompareExchangePointerRelease InterlockedCompareExchangePointer
#define InterlockedExchangeAcquire InterlockedExchange
#define InterlockedCompareExchangeAcquire64 InterlockedCompareExchange64
#define InterlockedCompareExchangeRelease64 InterlockedCompareExchange64

#ifndef MemoryBarrier
#define MemoryBarrier() __atomic_thread_fence(SK8W_SC)
#endif
#ifndef YieldProcessor
#define YieldProcessor() __builtin_ia32_pause()
#endif
#ifndef _mm_pause
#endif

// Singly linked lists (SLIST): a lock-free stack of 8-byte headers (x86: depth + sequence + next).
typedef union _SLIST_HEADER {
    ULONGLONG Alignment;
    struct { SINGLE_LIST_ENTRY Next; WORD Depth; WORD Sequence; };
} SLIST_HEADER, *PSLIST_HEADER;
typedef SINGLE_LIST_ENTRY SLIST_ENTRY, *PSLIST_ENTRY;
SK8W_IL VOID InitializeSListHead(PSLIST_HEADER h) { h->Alignment = 0; }
SK8W_IL PSLIST_ENTRY InterlockedPushEntrySList(PSLIST_HEADER h, PSLIST_ENTRY e)
{
    SLIST_HEADER o, n;
    o.Alignment = __atomic_load_n(&h->Alignment, SK8W_SC);
    do {
        e->Next = o.Next.Next;
        n.Next.Next = e;
        n.Depth = (WORD)(o.Depth + 1);
        n.Sequence = (WORD)(o.Sequence + 1);
    } while (!__atomic_compare_exchange_n(&h->Alignment, &o.Alignment, n.Alignment, 0, SK8W_SC, SK8W_SC));
    return o.Next.Next;
}
SK8W_IL PSLIST_ENTRY InterlockedPopEntrySList(PSLIST_HEADER h)
{
    SLIST_HEADER o, n;
    o.Alignment = __atomic_load_n(&h->Alignment, SK8W_SC);
    do {
        if (!o.Next.Next)
            return 0;
        n.Next.Next = o.Next.Next->Next;
        n.Depth = (WORD)(o.Depth - 1);
        n.Sequence = (WORD)(o.Sequence + 1);
    } while (!__atomic_compare_exchange_n(&h->Alignment, &o.Alignment, n.Alignment, 0, SK8W_SC, SK8W_SC));
    return o.Next.Next;
}
SK8W_IL PSLIST_ENTRY InterlockedFlushSList(PSLIST_HEADER h)
{
    SLIST_HEADER o, n;
    o.Alignment = __atomic_load_n(&h->Alignment, SK8W_SC);
    do {
        n.Alignment = 0;
        n.Sequence = o.Sequence;
    } while (!__atomic_compare_exchange_n(&h->Alignment, &o.Alignment, n.Alignment, 0, SK8W_SC, SK8W_SC));
    return o.Next.Next;
}
SK8W_IL USHORT QueryDepthSList(PSLIST_HEADER h) { return h->Depth; }

#endif // SK8_WIN32_INTERLOCKED_H
