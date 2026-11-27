// (c) Electronic Arts. All Rights Reserved.

/// \file
/// xcore::xhash_map: an eastl::hash_map that allocates from an xcore memory category.

#ifndef XCORE_CONTAINERS_XHASH_MAP_H
#define XCORE_CONTAINERS_XHASH_MAP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/hash_map.h"
#include "xcontainer_common.h"

namespace xcore {

/// EASTL hash_map whose allocator (eastl_allocator<N, M>) takes its memory from category N of the game's
/// memory manager. Its default constructor and destructor are implicit (compiler generated, PDB attr
/// 0x103); the binary has them out of line (the inlined hash_map ones) for each instantiation listed
/// in the class; an eleventh one, <eUNLOCK_CATEGORY, int, 7, 0,
/// UnlockablesBackEnd::eUNLOCK_CATEGORY_hash>, only appears as a parameter type.
template <typename Key, typename Value, int N, int M, typename Hash, typename Equal, int Cache>
class xhash_map : public eastl::hash_map<Key, Value, Hash, Equal, eastl_allocator<N, M>, Cache>
{
public:
    // Implicit default constructor:
    // 0x82A368E8: <void const *, xlist<Sk8::Debug::Shape *, 18, 0>, 18, 0>
    // 0x82D502D8: <unsigned __int64, Sk8::Physics::GrindData::Implementation::AssetRecord *, 34, 0>
    // 0x82E42D08: <unsigned __int64, int, 33, 0>
    // 0x82E432B0: <unsigned __int64, Sk8::cParticlePresEntity *, 33, 0>
    // 0x82EC6730: <assman::cAssetID, eastl::pair<renderengine::Texture *, rw::Resource>, 38, 0>
    // 0x82EC67F8: <assman::cAssetID, assman::cAssetID, 38, 0>
    // 0x82F35260: <Sk8::PresentationEntity *, Sk8::PresentationEntity *, 37, 0>
    // 0x837476D8: <unsigned int, Util::PooledString::SharedString *, 19, 0>
    // 0x83776F50: <Util::PooledString, unsigned int, 40, 0>
    // 0x838ED0A8: <Sk8::FE::eSk8FEScreenState, int, 7, 0>

    // Implicit destructor:
    // 0x82A36938: <void const *, xlist<Sk8::Debug::Shape *, 18, 0>, 18, 0>
    // 0x82D50328: <unsigned __int64, Sk8::Physics::GrindData::Implementation::AssetRecord *, 34, 0>
    // 0x82E42D58: <unsigned __int64, int, 33, 0>
    // 0x82E43300: <unsigned __int64, Sk8::cParticlePresEntity *, 33, 0>
    // 0x82EC6780: <assman::cAssetID, eastl::pair<renderengine::Texture *, rw::Resource>, 38, 0>
    // 0x82EC6848: <assman::cAssetID, assman::cAssetID, 38, 0>
    // 0x82F352B0: <Sk8::PresentationEntity *, Sk8::PresentationEntity *, 37, 0>
    // 0x83747718: <unsigned int, Util::PooledString::SharedString *, 19, 0>
    // 0x83776F90: <Util::PooledString, unsigned int, 40, 0>
    // 0x838ED138: <Sk8::FE::eSk8FEScreenState, int, 7, 0>
};

} // namespace xcore

#endif // XCORE_CONTAINERS_XHASH_MAP_H
