// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The decoder's interface to the frame geometry of postproc.c: creating, reconfiguring and deleting a
/// FRAMEINFO_INSTANCE.
/// The vp6 libraries shipped without debug info, so this header was rebuilt: Skate 2's file lists name it (vp6 2.02.01:
/// every module that includes pbdll.h lists it; postproc.cpp itself does not). Which functions it declared is
/// UNPROVEN; these are the postproc.c functions other modules call (FrameIni.c, vfwpbdll_if.c, pb_globals.c,
/// vfwcomp_if.c). Parameter names are Skate 2's.

#ifndef VP6_POSTPROC_IF_H
#define VP6_POSTPROC_IF_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vp6/codec_common_interface.h"

#include "postp.h"

void ChangeFrameInfoConfiguration(FRAMEINFO_INSTANCE *ppi, CONFIG_TYPE *ConfigurationInit);
FRAMEINFO_INSTANCE *CreateFrameInfoInstance(CONFIG_TYPE *ConfigurationInit);
void DeleteFrameInfoInstance(FRAMEINFO_INSTANCE **ppi);

#endif // VP6_POSTPROC_IF_H
