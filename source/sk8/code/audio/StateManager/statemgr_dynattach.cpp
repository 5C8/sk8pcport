// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Audio::CSTATEMGR_DynamicAttachable: construction and update of the state manager of
/// dynamically attachable objects.

#include "statemgr_dynattach.hpp"

// The functions sit on their PDB lines (#line before each signature).

namespace Sk8 {
namespace Audio {

// 0x82957470
#line 11
CSTATEMGR_DynamicAttachable::CSTATEMGR_DynamicAttachable()
    : m_fConnectDistance(135.0f)
{
}

// 0x829574C0
#line 17
CSTATEMGR_DynamicAttachable::~CSTATEMGR_DynamicAttachable()
{
}

// 0x829574D8
#line 24
void CSTATEMGR_DynamicAttachable::UpdateParams(float t)
{
    CSTATEMGR_Base::UpdateParams(t);
}

} // namespace Audio
} // namespace Sk8
