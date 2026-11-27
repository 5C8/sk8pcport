// <xobjbase.h> for the PC build - PLACEHOLDER (owner: platform lane).
//
// The XDK's COM base header (IUnknown, GUID helpers, STDMETHOD macros).
// Add the declarations the lane needs here (XDK names and signatures); implementations go to
// port/platform/<family>.cpp, stubs log through SK8_STUB().
#ifndef SK8_XDK_SHIM_XOBJBASE_H
#define SK8_XDK_SHIM_XOBJBASE_H

#include <xtl.h>
#if defined(_WIN32)
    #include <objbase.h>
#endif
#endif // SK8_XDK_SHIM_XOBJBASE_H
