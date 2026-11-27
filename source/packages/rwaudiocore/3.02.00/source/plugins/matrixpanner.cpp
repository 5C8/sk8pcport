// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::audio::core::MatrixPanner: the matrix panner plug-in's run-time description and creation (the processing is in
/// matrixpannerprocess.cpp, the tool-side description in matrixpannertoolside.cpp).
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// the file name comes from the Skate 2 PDB (rwaudiocore 4.04.00), the code follows EAAudioCore's matrixpanner.cpp.
/// The descriptions are the binary's data (.data 0x8447A9A0-0x8447AA9B: maps, parameters, plug-in).

#include <stddef.h>
#include "rw/audio/core/plugins/matrixpanner.h"
#include "rw/audio/core/pluginregistry.h"

namespace rw {
namespace audio {
namespace core {

/// Channel configurations: mono in, 2, 4 or 6 channels out.
ChannelMapPair MatrixPanner::sChannelMaps[] =
{
    { 1, 2 },
    { 1, 4 },
    { 1, 6 },
    { CHANNELMAPVALUE_TERMINATOR, CHANNELMAPVALUE_TERMINATOR }
};

/// Run-time descriptions of the attributes: the gain of each speaker (FL, C, FR, RL, RR, LFE).
ParameterDescRunTime MatrixPanner::sParameterDescRunTime[] =
{
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -2.0, 2.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -2.0, 2.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -2.0, 2.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -2.0, 2.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -2.0, 2.0, NULL },
    { PARAMETERDIRECTION_INPUT, PARAMETERTYPE_FLOAT32, -2.0, 2.0, NULL }
};

/// Run-time description of the plug-in type.
PlugInDescRunTime MatrixPanner::sPlugInDescRunTime =
{
    "MatrixPanner",
    MatrixPanner::GetSize,
    MatrixPanner::CreateInstance,
    NULL,                   // no pre-process
    MatrixPanner::Process,
    MatrixPanner::sChannelMaps,
    MatrixPanner::sParameterDescRunTime,
    NULL,                   // no events
    NULL,                   // set by GetPlugInDescToolSide
    NULL,
    MatrixPanner::GUID,
    PLUGINTYPE_STANDARD,
    0,                      // constructor parameters
    ATTRIBUTE_MAX,
    0,                      // events
    0,
    0,
    0
};

/**
  \brief Gives the run-time description of the plug-in type (for PlugInRegistry::RegisterPlugIn).
  \return  The description.
*/
// 0x8315D9B8
PlugInDescRunTime *MatrixPanner::GetPlugInDescRunTime()
{
    return &sPlugInDescRunTime;
}

/**
  \brief Constructs a matrix panner: picks the attribute map for the output channel count (2, 4, else 6) and sets
  every speaker gain (attribute and current) to 1.
  \param pPlugIn  The plug-in's memory.
  \return         True.
*/
// 0x83182038
bool MatrixPanner::CreateInstance(PlugIn *pPlugIn, void *)
{
    MatrixPanner *pThis = static_cast<MatrixPanner *>(pPlugIn);
    Initialize(pThis, offsetof(MatrixPanner, mAttribute));

    // Precompute the index into the channel mapper here so we don't have to every time through.
    if (pThis->GetOutputChannels() == 2)
        pThis->mConfigChannelMapIndex = 0;
    else if (pThis->GetOutputChannels() == 4)
        pThis->mConfigChannelMapIndex = 1;
    else
        pThis->mConfigChannelMapIndex = 2;

    // The mapping from the attributes to the channels is not always 1:1, so set every one.
    for (unsigned int i = 0; i < ATTRIBUTE_MAX; i++)
    {
        pThis->mAttribute[i].f32 = 1.0f;
        pThis->mGain[i] = 1.0f;
    }

    return true;
}

} // namespace core
} // namespace audio
} // namespace rw
