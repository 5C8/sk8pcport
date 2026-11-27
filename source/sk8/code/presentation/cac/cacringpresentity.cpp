// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACRingPresEntity: the static presentation entity of the create-a-skater ring.

#include "cacringpresentity.h"

#include "render/modelinstance.h"

namespace Sk8 {

/**
  \brief A static entity without a pose buffer.
*/
// 0x82DF2870
CACRingPresEntity::CACRingPresEntity()
{
    m_EntityType = eEntTypStatic;
    poseBuffer = NULL;
}

// 0x82DF2908
CACRingPresEntity::~CACRingPresEntity()
{
}

/**
  \brief Places the ring: the model instances of the current LOD get identity bone matrices
         multiplied by the new local to world matrix.
  \param matLtoW  The local to world matrix.
*/
// 0x82DF2920
void CACRingPresEntity::SetLocalToWorldMatrix(const rw::math::vpu::Matrix44 &matLtoW)
{
    for (unsigned int i = 0; i < m_uiLODNumParts[m_uiCurrLODLvl]; ++i)
    {
        m_vLODMdlInstances[m_uiCurrLODLvl][i].SetMatricesToIdentity();
        m_vLODMdlInstances[m_uiCurrLODLvl][i].PackAndMultiplyMatricesForUpload(matLtoW);
    }

    PresentationEntity::SetLocalToWorldMatrix(matLtoW);
}

} // namespace Sk8
