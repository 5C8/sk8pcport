// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rwaudiocore umbrella header: the registries, utilities, profiler and every standard plug-in, decoder and encoder.
/// rwaudiocore.lib shipped without debug info, so this file was rebuilt: the include list is rwaudiocore 2.11.00's
/// core.h (Burnout Headers); whether 3.02.00 also listed its newer headers (complexringmod.h, hilbert.h, snd9.h ...)
/// is unknown.

#ifndef RW_AUDIO_CORE_H
#define RW_AUDIO_CORE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "rw/audio/core/decoderregistry.h"
#include "rw/audio/core/encoderregistry.h"
#include "rw/audio/core/pluginregistry.h"
#include "rw/audio/core/util.h"
#include "rw/audio/core/profiler.h"
#include "rw/audio/core/plugins/aiffwriter.h"
#include "rw/audio/core/plugins/bandpassfir64.h"
#include "rw/audio/core/plugins/bandpassiir2.h"
#include "rw/audio/core/plugins/compressor1.h"
#include "rw/audio/core/plugins/dac.h"
#include "rw/audio/core/plugins/delay.h"
#include "rw/audio/core/plugins/gain.h"
#include "rw/audio/core/plugins/gainfader.h"
#include "rw/audio/core/plugins/highpassfir64.h"
#include "rw/audio/core/plugins/highpassiir2.h"
#include "rw/audio/core/plugins/highshelfiir2.h"
#include "rw/audio/core/plugins/limiter1.h"
#include "rw/audio/core/plugins/lowpassfir64.h"
#include "rw/audio/core/plugins/lowpassiir2.h"
#include "rw/audio/core/plugins/lowshelfiir2.h"
#include "rw/audio/core/plugins/matrixpanner.h"
#include "rw/audio/core/plugins/pan2d.h"
#include "rw/audio/core/plugins/pan2d1.h"
#include "rw/audio/core/plugins/pause.h"
#include "rw/audio/core/plugins/peakingiir2.h"
#include "rw/audio/core/plugins/rawpuller2.h"
#include "rw/audio/core/plugins/rechannel.h"
#include "rw/audio/core/plugins/resample.h"
#include "rw/audio/core/plugins/reverbir1.h"
#include "rw/audio/core/plugins/reverbmodel1.h"
#include "rw/audio/core/plugins/route.h"
#include "rw/audio/core/plugins/send.h"
#include "rw/audio/core/plugins/sineplayer.h"
#include "rw/audio/core/plugins/sndplayer1.h"
#include "rw/audio/core/plugins/timestretch.h"
#include "rw/audio/core/plugins/usermusicarbiter.h"
#include "rw/audio/core/plugins/vumeter.h"
#include "rw/audio/core/decoders/decealayer31.h"
#include "rw/audio/core/decoders/decealayer3.h"
#include "rw/audio/core/decoders/deceaxma.h"
#include "rw/audio/core/decoders/declayer3.h"
#include "rw/audio/core/decoders/decpcm16big.h"
#include "rw/audio/core/decoders/decxas1.h"
#include "rw/audio/core/decoders/decxas.h"
#include "rw/audio/core/encoders/enceaxma.h"
#include "rw/audio/core/encoders/encpcm16big.h"
#include "rw/audio/core/encoders/encxas1.h"

#endif // RW_AUDIO_CORE_H
