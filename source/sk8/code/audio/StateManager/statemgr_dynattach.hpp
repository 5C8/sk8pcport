// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::CSTATEMGR_DynamicAttachable: the audio state manager of an object that attaches dynamically.

#ifndef AUDIO_STATEMANAGER_STATEMGR_DYNATTACH_HPP
#define AUDIO_STATEMANAGER_STATEMGR_DYNATTACH_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "statemgr_base.hpp"
#include "camera/cameramanager.h"

namespace Sk8 {
namespace Audio {

/// Audio state manager of a dynamically attachable object; adds the connect distance (m_fConnectDistance), and its
/// UpdateParams only calls the base class.
class CSTATEMGR_DynamicAttachable : public CSTATEMGR_Base
{
public:
    float m_fConnectDistance;

    CSTATEMGR_DynamicAttachable();

    virtual ~CSTATEMGR_DynamicAttachable();

    virtual void UpdateParams(float t);
};

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_STATEMANAGER_STATEMGR_DYNATTACH_HPP
