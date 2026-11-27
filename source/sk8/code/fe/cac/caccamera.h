// (c) Electronic Arts. All Rights Reserved.

/// \file
/// CACCamera: the Create-a-Character camera, placed for each CaC state.

#ifndef FE_CAC_CACCAMERA_H
#define FE_CAC_CACCAMERA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fecamera.h"
#include "fe/fe_thumbnail.h"    // eCaCState

namespace Sk8 {
namespace FE {

/// The Create-a-Character camera: an FECamera that frames the character for the current CaC state.
class CACCamera : public FECamera
{
public:
    CACCamera();

    virtual ~CACCamera()
    {
    }

    void SetDefaultsForState(eCaCState state);
};

} // namespace FE
} // namespace Sk8

#endif // FE_CAC_CACCAMERA_H
