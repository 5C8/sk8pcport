// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::CACCamera: the Create-a-Character camera, set up from the cac_position attributes of each CaC state.

#include "caccamera.h"

#include "fe/fe_thumbnail.h"
#include "generated/attribsys/classes/cac_position.h"
#include "rw/math/fpu/constants.h"
#include "scaffold/attrib/attribsysutils.h"

namespace Sk8 {
namespace FE {

// 0x838124F8
CACCamera::CACCamera()
{
}

/**
  \brief Places the camera for a CaC state: field of view, near plane, position, rotation and pitch come from
         the cac_position collection of that state, or from the generic one (cac_screen eCaCState_None) met
         before it.
  \param state  The CaC state (screen) to frame.
*/
// 0x83812538
void CACCamera::SetDefaultsForState(eCaCState state)
{
    eastl::vector<unsigned __int64> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_position::ClassKey(), keyVector);

    eastl::vector<unsigned __int64>::iterator iter = keyVector.begin();
    eastl::vector<unsigned __int64>::iterator enditer = keyVector.end();
    bool found = false;
    for (; iter != enditer && !found; ++iter)
    {
        Attrib::Gen::cac_position cacAttribs(*iter, 0);
        eCaCState stateSettings = cacAttribs.cac_screen();
        found = (stateSettings == state);

        // A generic collection applies until the state's own one is found (the search stops there).
        if (found || stateSettings == eCaCState_None)
        {
            Clear();
            SetFOV(cacAttribs.camera_field_of_view());
            SetNearPlane(cacAttribs.camera_near_plane());
            SetPosition(cacAttribs.camera_position());
            SetRotation(cacAttribs.camera_rotation() * rw::math::fpu::DEGREES_TO_RADIANS);
            SetPitch(cacAttribs.camera_pitch() * rw::math::fpu::DEGREES_TO_RADIANS);
        }
    }

    UpdateCameraPosition();
}

} // namespace FE
} // namespace Sk8
