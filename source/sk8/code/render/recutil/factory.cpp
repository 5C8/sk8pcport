// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Materials::CreateSamplerState, DestroySamplerState: sampler states for the recutil material factory.
#include "factory.h"

#include "renderengine/states.h"
#include "renderengine/stateparams.h"
#include "rw/core/resource/resourceallocator.h"
#include "scaffold/singletons/thexallocator.h"
#include "xcore/impl/memory.h"

// Number of sampler states created and destroyed (debug counters; nothing reads them).
static unsigned int createdSamplerStates;
static unsigned int destroyedSamplerStates;

namespace Materials {

/**
  \brief Creates a sampler state with trilinear filtering (other parameters at their defaults).
  \param ss   Receives the new sampler state.
  \param res  Receives the resource allocated for it (pass it to DestroySamplerState).
  \return     Always true.
*/
// 0x82F0F128
bool CreateSamplerState(renderengine::SamplerState **ss, rw::Resource *res)
{
    renderengine::SamplerState::Parameters samplerStateParams;

    ++createdSamplerStates;
    samplerStateParams.SetMagFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    samplerStateParams.SetMinFilter(renderengine::SamplerState::FILTERMODE_LINEAR);
    samplerStateParams.SetMipFilter(renderengine::SamplerState::FILTERMODE_LINEAR);

    rw::ResourceDescriptor samplerStateResDesc = renderengine::SamplerState::GetResourceDescriptor(samplerStateParams);
    *res = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(samplerStateResDesc, NULL);
    *ss = renderengine::SamplerState::Initialize(*res, samplerStateParams);
    return true;
}

/**
  \brief Frees the resource of a sampler state CreateSamplerState made.
  \param ss   The sampler state (not used).
  \param res  Its resource.
*/
// 0x82F0F2A8
void DestroySamplerState(renderengine::SamplerState *ss, rw::Resource *res)
{
    ++destroyedSamplerStates;
    TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Free(*res);
}

} // namespace Materials
