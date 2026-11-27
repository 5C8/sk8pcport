// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StringPool: the reserved ActionScript names Apt keeps as constant strings (StringCode), and the
/// pool of shared string values.
/// Apt.lib shipped without debug info: this header was rebuilt from the binary (the 88 constant
/// strings sStringPoolData's initializer fills in, read in their order), the Skate 2 PDB (Apt 2.07.01:
/// source\apt\string\stringpool.h; StringCode, StringPool's members and access) and the Apt 3.02.02
/// StringPool.h. Apt 2.03 has the first 89 Skate 2 names except SC_MovieClipLoader (no
/// MovieClipLoader class yet), so SC_LAST is 88: the constant strings are "__proto__", "_alpha" ...
/// "yMin" in this order (spelled in lower case for the class names: "array", "movieclip", "xml" ...).

#ifndef APT_STRING_STRINGPOOL_H
#define APT_STRING_STRINGPOOL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aptstring/eastring.h"

class AptString;

/// The reserved names: indexes of StringPool's constant strings.
enum StringCode
{
    SC_FIRST,
    SC___proto__ = SC_FIRST,
    SC__alpha,
    SC__currentframe,
    SC__down,
    SC__droptarget,
    SC__focusrect,
    SC__framesloaded,
    SC__global,
    SC__height,
    SC__highquality,
    SC__left,
    SC__name,
    SC__quality,
    SC__right,
    SC__rotation,
    SC__soundbuftime,
    SC__target,
    SC__totalframes,
    SC__type,
    SC__up,
    SC__url,
    SC__visible,
    SC__width,
    SC__x,
    SC__xmouse,
    SC__xscale,
    SC__y,
    SC__ymouse,
    SC__yscale,
    SC_aa,
    SC_ab,
    SC_Array,
    SC_ba,
    SC_bb,
    SC_Boolean,
    SC_center,
    SC_Color,
    SC_controller,
    SC_Date,
    SC_Error,
    SC_false,
    SC_Function,
    SC_ga,
    SC_gb,
    SC_getRGB,
    SC_getTransform,
    SC_left,
    SC_LoadVars,
    SC_MovieClip,
    SC_none,
    SC_null,
    SC_Number,
    SC_Object,
    SC_onData,
    SC_onDragOut,
    SC_onDragOver,
    SC_onEnterFrame,
    SC_onKeyDown,
    SC_onKeyUp,
    SC_onLoad,
    SC_onMouseDown,
    SC_onMouseMove,
    SC_onMouseUp,
    SC_onMouseWheel,
    SC_onPress,
    SC_onRelease,
    SC_onReleaseOutside,
    SC_onRollOut,
    SC_onRollOver,
    SC_onUnload,
    SC_prototype,
    SC_ra,
    SC_rb,
    SC_right,
    SC_setRGB,
    SC_setTransform,
    SC_Sound,
    SC_String,
    SC_super,
    SC_TextFormat,
    SC_this,
    SC_true,
    SC_Undefined,
    SC_xMax,
    SC_xMin,
    SC_XML,
    SC_yMax,
    SC_yMin,
    SC_LAST
};

/**
  \brief The string pool (static only): the constant reserved-name strings (GetString(StringCode)),
  and the pool of string values that share one buffer per text (GetFromPool), with the free list of
  released AptString values that AptString::Create recycles.
*/
class StringPool
{
public:
    static void Initialize(const int);

    static void Teardown();

    static const EAStringC *GetString(const StringCode);

    static AptString *GetFromPool(const char *const);

    static void RemoveFromPool(AptString *const);

    static void ClearTemporaryPool();

private:
    // Never instantiated.
    StringPool();
    explicit StringPool(const StringPool &);
    ~StringPool();

    StringPool &operator=(const StringPool &);

    static const EAStringC *GetString(const char *const);

    static bool CheckContent();

    static int GetDeltaCreated(AptString *const);

    static int GetDeltaDuplicated(AptString *const);

    static EAStringC saConstant[SC_LAST];
    static AptString **spPool;
    static int spPoolSize;
    static AptString *spFirstFree;

    friend class AptString;
};

#endif // APT_STRING_STRINGPOOL_H
