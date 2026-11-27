// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EAThread memory barriers for x86 / x86-64 (PC port; twin of powerpc/eathread_sync_powerpc.h,
/// which is an empty recreated header in this tree).
///
/// EAThread's own sources use the PowerPC barrier __lwsync() directly. x86 is strongly ordered:
/// loads are not reordered with older loads and stores not with older stores, so the "light"
/// barrier only has to stop the compiler; port/compat/ppc/ppc_scalar.h supplies __lwsync with
/// exactly that meaning, and it is reached through <xtl.h> as on the console.

#ifndef EATHREAD_X86_EATHREAD_SYNC_X86_H
#define EATHREAD_X86_EATHREAD_SYNC_X86_H

#if defined _MSC_VER
    #pragma once
#endif

#endif // EATHREAD_X86_EATHREAD_SYNC_X86_H
