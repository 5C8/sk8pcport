// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Materials::CreateSamplerState, DestroySamplerState: creation of renderengine sampler states.

#ifndef RENDER_RECUTIL_FACTORY_H
#define RENDER_RECUTIL_FACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

namespace renderengine {

class SamplerState;

} // namespace renderengine

namespace rw {

class Resource;

} // namespace rw

// Create a renderengine::SamplerState (default parameters: linear filters, point z filters, sRGB texture,
// point border) from a resource and destroy it again.
namespace Materials {

bool CreateSamplerState(renderengine::SamplerState **ss, rw::Resource *res);

void DestroySamplerState(renderengine::SamplerState *ss, rw::Resource *res);

} // namespace Materials

#endif // RENDER_RECUTIL_FACTORY_H
