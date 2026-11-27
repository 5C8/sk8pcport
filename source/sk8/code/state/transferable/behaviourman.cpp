// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::BehaviourMan: the registered behaviour sources and the transferable behaviour cache.

#include "behaviourman.h"

#include "interfaces/ibehavioursource.h"

namespace Sk8 {
namespace LivingWorld {

/**
  \brief No sources, an empty cache.
*/
// 0x83082418
BehaviourMan::BehaviourMan()
{
}

/**
  \brief Releases the cached behaviours and the source list.
*/
// 0x83074DA0
BehaviourMan::~BehaviourMan()
{
}

/**
  \brief Forgets every behaviour source.
*/
// 0x82FF0270
void BehaviourMan::Clear()
{
    mBehaviours.clear();
}

/**
  \brief Unregisters a behaviour source.
  \param pSource  The source.
*/
// 0x82FF02D8
void BehaviourMan::RemoveBehaviourSource(IBehaviourSource *pSource)
{
    mBehaviours.remove(pSource);
}

/**
  \brief A transferable behaviour graph, from the cache (parsed on first use).
  \param szFileName  The behaviour file, under data\.
  \return            Its root behaviour.
*/
// 0x82FF93D0
eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> BehaviourMan::Load(const char *szFileName)
{
    return mBehaviourCache.Load(szFileName, false);
}

} // namespace LivingWorld
} // namespace Sk8
