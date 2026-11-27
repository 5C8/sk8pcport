// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACRingPresEntity: presentation entity of the ring of the create-a-skater screen.

#ifndef PRESENTATION_CAC_CACRINGPRESENTITY_H
#define PRESENTATION_CAC_CACRINGPRESENTITY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "presentation/simplepresentity.h"
#include "render/screenshot.h"
#include "util/edgedetector.h"

namespace Sk8 {

/// Static presentation entity of the create-a-skater ring: placing it (SetLocalToWorldMatrix) also uploads the
/// matrix to the model instances of its current LOD.
class CACRingPresEntity : public SimplePresEntity
{
public:
    CACRingPresEntity();

    virtual ~CACRingPresEntity();

    virtual void SetLocalToWorldMatrix(const rw::math::vpu::Matrix44 &matLtoW);
};

} // namespace Sk8

#endif // PRESENTATION_CAC_CACRINGPRESENTITY_H
