// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render mesh debug dumps on the Render print channel: bone remapping tables, index and vertex
/// buffer contents, vertex element types and material channels of pegasus meshes and models.

#include "meshdebug.h"

#include "pegasus/rmaterialdata.h"
#include "pegasus/rmeshdata.h"
#include "pegasus/rmodeldata.h"
#include "render/half/half.h"
#include "render/renderconversions.h"
#include "renderengine/indexbuffer.h"
#include "renderengine/meshhelper.h"

#include <xtl.h>

namespace Sk8 {
namespace Render {

/**
  \brief Whether a mesh's vertex declaration has a used element of a type.
  \param pMesh     The mesh.
  \param elemType  The element type.
  \return          true when an element of that type is present.
*/
// 0x82EF3500
bool MeshElementTypePresent(pegasus::tRMeshData *pMesh, renderengine::VertexDescriptor::ElementType elemType)
{
    renderengine::VertexDescriptor::Parameters params;
    pMesh->m_pVertexDescriptor->GetParameters(params);

    for (unsigned int i = 0; i < D3DMAXSTREAMS; ++i)
    {
        if (params.GetElementFormat(i) != renderengine::VERTEXFORMAT_UNUSED && params.GetElementType(i) == elemType)
            return true;
    }

    return false;
}

/**
  \brief Prints a mesh's bone remapping table (one remapped bone index per bone matrix).
  \param pMesh  The mesh.
*/
// 0x82EF3608
void GetMeshBoneRemapping(pegasus::tRMeshData *pMesh)
{
    renderengine::IndexBuffer::Locked lLockBuffer;

    if (pMesh->m_pRemapTable->Lock(renderengine::IndexBuffer::LOCK_READ, lLockBuffer))
    {
        const unsigned short *remappedBone = static_cast<const unsigned short *>(lLockBuffer.indices);

        for (unsigned int bone = 0; bone < pMesh->m_uiNumBoneMats; ++bone)
        {
#line 57
            XCORE_PRINT("Render", "Mesh Bone %3i, remapped to %3i\n", bone, *remappedBone++);
        }
    }

    // Unlocked even when the lock failed.
    pMesh->m_pRemapTable->Unlock(lLockBuffer);
}

/**
  \brief Prints the bone remapping of every mesh of a model (when s_bPrintMeshRemapping is set).
  \param pModel  The model.
*/
// 0x82EF36D0
void GetModelBoneRemapping(const pegasus::tRModelData *pModel)
{
    static bool s_bPrintMeshRemapping = false;

    if (s_bPrintMeshRemapping)
    {
        xcore::GetPrintManager()->AddChannel("Render", false);
        xcore::GetPrintManager()->EnableChannel("Render");

        for (unsigned int mesh = 0; mesh < pModel->m_iNumMeshes; ++mesh)
        {
#line 79
            XCORE_PRINT("Render", "\nMesh %3i bone remapping\n", mesh);
            GetMeshBoneRemapping(pModel->m_pMeshTable[mesh].m_pMesh);
        }
    }
}

/**
  \brief Prints the element types, index count and vertex buffer contents of every mesh of a model (when
         s_bPrintMeshAttributes is set).
  \param pModel   The model.
  \param pszName  Name printed first.
*/
// 0x82F15B10
void GetModelVB(const pegasus::tRModelData *pModel, const char *pszName)
{
    static bool s_bPrintMeshAttributes = false;

    if (s_bPrintMeshAttributes)
    {
        xcore::GetPrintManager()->AddChannel("Render", false);
        xcore::GetPrintManager()->EnableChannel("Render");
#line 101
        XCORE_PRINT("Render", "\n%s\n\n", pszName);

        for (unsigned int mesh = 0; mesh < pModel->m_iNumMeshes; ++mesh)
        {
            GetMeshElementTypes(pModel->m_pMeshTable[mesh].m_pMesh);
            GetMeshIB(pModel->m_pMeshTable[mesh].m_pMesh);
            GetMeshVB(pModel->m_pMeshTable[mesh].m_pMesh);
        }
    }
}

/**
  \brief Prints the index count of a mesh's index buffer.
  \param pMesh  The mesh.
*/
// 0x82EF37C0
void GetMeshIB(pegasus::tRMeshData *pMesh)
{
    renderengine::MeshHelper::Parameters params;
    pMesh->m_pMeshHelper->GetParameters(params);

    const renderengine::IndexBuffer *pIB = params.GetIndexBuffer(0);
#line 122
    XCORE_ASSERT(pIB);

    XCORE_PRINT("Render", "\nNumIndices = %5i\n", pIB->GetNumIndices());
}

/**
  \brief Prints a mesh's vertex buffer, one line per vertex element: the float, half, byte and short formats
         and the normalized SHORT2N, SHORT4N and HEND3N ones as values; other formats as "Unhandled type".
  \param pMesh  The mesh.
*/
// 0x82F067C8
void GetMeshVB(pegasus::tRMeshData *pMesh)
{
    renderengine::MeshHelper::Parameters params;
    pMesh->m_pMeshHelper->GetParameters(params);

    renderengine::VertexBuffer *pVB = const_cast<renderengine::VertexBuffer *>(params.GetVertexBuffer(0));
    renderengine::VertexBuffer::BatchIterator batchIterator;
    pVB->Lock(renderengine::VertexBuffer::LOCK_READWRITE, batchIterator, 0, 0);

    // Each element is read in 32-bit words.
    const unsigned int *pData = static_cast<const unsigned int *>(batchIterator.GetLockedBuffer());

    renderengine::MeshHelper::Parameters meshParams;
    pMesh->m_pMeshHelper->GetParameters(meshParams);
    renderengine::VertexDescriptor::Parameters srcVertexDescParams;
    pMesh->m_pVertexDescriptor->GetParameters(srcVertexDescParams);
    renderengine::VertexBuffer::Parameters vertexBufferParams;
    pVB->GetParameters(vertexBufferParams);

    const unsigned int numVerts = vertexBufferParams.bufferSize / pMesh->m_pVertexDescriptor->GetStride();
#line 156
    XCORE_PRINT("Render", "\nBuffer size = %7i stride = %3i num verts = %6i\n\n", vertexBufferParams.bufferSize, pMesh->m_pVertexDescriptor->GetStride(), numVerts);

    for (unsigned int vert = 0; vert < numVerts; ++vert)
    {
        renderengine::VertexDescriptor::Parameters vdparams;
        pMesh->m_pVertexDescriptor->GetParameters(vdparams);

        for (unsigned int element = 0; element < pMesh->m_pVertexDescriptor->GetNumElements(); ++element)
        {
            const renderengine::VertexFormat format = vdparams.GetElementFormat(element);
            const renderengine::VertexDescriptor::ElementType type = vdparams.GetElementType(element);

            switch (format)
            {
                case renderengine::VERTEXFORMAT_FLOAT2:
                {
                    const float *pFloat = reinterpret_cast<const float *>(pData);
#line 174
                    XCORE_PRINT("Render", "%8.3f %8.3f\n", pFloat[0], pFloat[1]);
                    pData += 2;
                    break;
                }
                case renderengine::VERTEXFORMAT_FLOAT3:
                {
                    const float *pFloat = reinterpret_cast<const float *>(pData);
#line 182
                    XCORE_PRINT("Render", "%8.3f %8.3f %8.3f\n", pFloat[0], pFloat[1], pFloat[2]);
                    pData += 3;
                    break;
                }
                case renderengine::VERTEXFORMAT_FLOAT4:
                {
                    const float *pFloat = reinterpret_cast<const float *>(pData);
#line 190
                    XCORE_PRINT("Render", "%8.3f %8.3f %8.3f %8.3f\n", pFloat[0], pFloat[1], pFloat[2], pFloat[3]);
                    pData += 4;
                    break;
                }
                case renderengine::VERTEXFORMAT_UBYTE4:
                {
                    const unsigned char *pByte = reinterpret_cast<const unsigned char *>(pData);
#line 198
                    XCORE_PRINT("Render", "%8i %8i %8i %8i\n", pByte[3], pByte[2], pByte[1], pByte[0]);
                    pData += 1;
                    break;
                }
                case renderengine::VERTEXFORMAT_FLOAT16_2:
                {
                    const half *pHalf = reinterpret_cast<const half *>(pData);
#line 206
                    XCORE_PRINT("Render", "%8.3f %8.3f\n", (float)pHalf[0], (float)pHalf[1]);
                    pData += 1;
                    break;
                }
                case renderengine::VERTEXFORMAT_FLOAT16_4:
                {
                    // Four blend weights, otherwise a vector with an unused fourth component.
                    const half *pHalf = reinterpret_cast<const half *>(pData);
                    if (type == renderengine::VertexDescriptor::ELEMENTTYPE_WEIGHTS)
                    {
#line 216
                        XCORE_PRINT("Render", "%8.3f %8.3f %8.3f %8.3f\n", (float)pHalf[0], (float)pHalf[1], (float)pHalf[2], (float)pHalf[3]);
                    }
                    else
                    {
#line 220
                        XCORE_PRINT("Render", "%8.3f %8.3f %8.3f\n", (float)pHalf[0], (float)pHalf[1], (float)pHalf[2]);
                    }
                    pData += 2;
                    break;
                }
                case renderengine::VERTEXFORMAT_SHORT2:
                {
                    const unsigned short *pShort = reinterpret_cast<const unsigned short *>(pData);
#line 229
                    XCORE_PRINT("Render", "%8u %8u\n", pShort[0], pShort[1]);
                    pData += 1;
                    break;
                }
                case renderengine::VERTEXFORMAT_SHORT2N:
                {
                    // Read as unsigned 16-bit values over 65535.
                    const unsigned short *pShort = reinterpret_cast<const unsigned short *>(pData);
#line 238
                    XCORE_PRINT("Render", "%8.3f %8.3f\n", (float)pShort[0] * (1.0f / 65535.0f), (float)pShort[1] * (1.0f / 65535.0f));
                    pData += 1;
                    break;
                }
                case renderengine::VERTEXFORMAT_HEND3N:
#if !defined(EA_PLATFORM_XENON)
                // PC: converted normals are DEC3N; UnpackHenDN3 reads DEC3N there.
                case renderengine::VERTEXFORMAT_DEC3N:
#endif
                {
                    float x, y, z;
                    UnpackHenDN3(*pData, x, y, z);
#line 258
                    XCORE_PRINT("Render", "%8.3f %8.3f %8.3f\n", x, y, z);
                    pData += 1;
                    break;
                }
                case renderengine::VERTEXFORMAT_SHORT4N:
                {
                    float x, y, z, w;
                    UnpackShort4N(reinterpret_cast<const unsigned __int64 *>(pData), x, y, z, w);
#line 272
                    XCORE_PRINT("Render", "%8.3f %8.3f %8.3f %8.3f\n", x, y, z, w);
                    pData += 2;
                    break;
                }
                case renderengine::VERTEXFORMAT_FLOAT1:
                case renderengine::VERTEXFORMAT_INT1:
                case renderengine::VERTEXFORMAT_INT2:
                case renderengine::VERTEXFORMAT_INT4:
                case renderengine::VERTEXFORMAT_UINT1:
                case renderengine::VERTEXFORMAT_UINT2:
                case renderengine::VERTEXFORMAT_UINT4:
                case renderengine::VERTEXFORMAT_INT1N:
                case renderengine::VERTEXFORMAT_INT2N:
                case renderengine::VERTEXFORMAT_INT4N:
                case renderengine::VERTEXFORMAT_UINT1N:
                case renderengine::VERTEXFORMAT_UINT2N:
                case renderengine::VERTEXFORMAT_UINT4N:
                case renderengine::VERTEXFORMAT_D3DCOLOR:
                case renderengine::VERTEXFORMAT_BYTE4:
                case renderengine::VERTEXFORMAT_UBYTE4N:
                case renderengine::VERTEXFORMAT_BYTE4N:
                case renderengine::VERTEXFORMAT_SHORT4:
                case renderengine::VERTEXFORMAT_USHORT2:
                case renderengine::VERTEXFORMAT_USHORT4:
                case renderengine::VERTEXFORMAT_USHORT2N:
                case renderengine::VERTEXFORMAT_USHORT4N:
                case renderengine::VERTEXFORMAT_UDEC3:
                case renderengine::VERTEXFORMAT_DEC3:
                case renderengine::VERTEXFORMAT_UDEC3N:
#if defined(EA_PLATFORM_XENON)
                case renderengine::VERTEXFORMAT_DEC3N:
#endif
                case renderengine::VERTEXFORMAT_UDEC4:
                case renderengine::VERTEXFORMAT_DEC4:
                case renderengine::VERTEXFORMAT_UDEC4N:
                case renderengine::VERTEXFORMAT_DEC4N:
                case renderengine::VERTEXFORMAT_UHEND3:
                case renderengine::VERTEXFORMAT_HEND3:
                case renderengine::VERTEXFORMAT_UHEND3N:
                case renderengine::VERTEXFORMAT_UDHEN3:
                case renderengine::VERTEXFORMAT_DHEN3:
                case renderengine::VERTEXFORMAT_UDHEN3N:
                case renderengine::VERTEXFORMAT_DHEN3N:
                    // The data pointer is not advanced past these: the rest of the vertex is misread.
#line 337
                    XCORE_PRINT("Render", "Unhandled type %i\n", format);
                    break;
                default:
                    break;
            }
        }

#line 343
        XCORE_PRINT("Render", "\n");
    }

    XCORE_PRINT("Render", "\n\n");
    pVB->Unlock(batchIterator);
}

/// Names of the vertex element types (GetElementString), up to the ELEMENTTYPE_FORCEENUMSIZEINT terminator.
ELEM_TYPE aszElem[30] = {
    { renderengine::VertexDescriptor::ELEMENTTYPE_NA, "ELEMENTTYPE_NA" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_XYZ, "ELEMENTTYPE_XYZ" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_XYZRHW, "ELEMENTTYPE_XYZRHW" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_NORMAL, "ELEMENTTYPE_NORMAL" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_VERTEXCOLOR, "ELEMENTTYPE_VERTEXCOLOR" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_PRELIT, "ELEMENTTYPE_PRELIT" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX0, "ELEMENTTYPE_TEX0" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX1, "ELEMENTTYPE_TEX1" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX2, "ELEMENTTYPE_TEX2" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX3, "ELEMENTTYPE_TEX3" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX4, "ELEMENTTYPE_TEX4" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX5, "ELEMENTTYPE_TEX5" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX6, "ELEMENTTYPE_TEX6" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TEX7, "ELEMENTTYPE_TEX7" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_INDICES, "ELEMENTTYPE_INDICES" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_WEIGHTS, "ELEMENTTYPE_WEIGHTS" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_XYZ2, "ELEMENTTYPE_XYZ2" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_NORMAL2, "ELEMENTTYPE_NORMAL2" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_XZ, "ELEMENTTYPE_XZ" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_Y, "ELEMENTTYPE_Y" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_Y2, "ELEMENTTYPE_Y2" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_TANGENT, "ELEMENTTYPE_TANGENT" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_BINORMAL, "ELEMENTTYPE_BINORMAL" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_SPECULAR, "ELEMENTTYPE_SPECULAR" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_FOG, "ELEMENTTYPE_FOG" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_PSIZE, "ELEMENTTYPE_PSIZE" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_INDICES2, "ELEMENTTYPE_INDICES2" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_WEIGHTS2, "ELEMENTTYPE_WEIGHTS2" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_MAX, "ELEMENTTYPE_MAX" },
    { renderengine::VertexDescriptor::ELEMENTTYPE_FORCEENUMSIZEINT, "ELEMENTTYPE_NUM" }
};

/// Names of the vertex formats GetMeshElementTypes prints.
ELEMFORMAT asFormat[19] = {
    { renderengine::VERTEXFORMAT_UNUSED, "VERTEXFORMAT_UNUSED" },
    { renderengine::VERTEXFORMAT_FLOAT1, "VERTEXFORMAT_FLOAT1" },
    { renderengine::VERTEXFORMAT_FLOAT2, "VERTEXFORMAT_FLOAT2" },
    { renderengine::VERTEXFORMAT_FLOAT3, "VERTEXFORMAT_FLOAT3" },
    { renderengine::VERTEXFORMAT_FLOAT4, "VERTEXFORMAT_FLOAT4" },
    { renderengine::VERTEXFORMAT_D3DCOLOR, "VERTEXFORMAT_D3DCOLOR" },
    { renderengine::VERTEXFORMAT_UBYTE4, "VERTEXFORMAT_UBYTE4" },
    { renderengine::VERTEXFORMAT_UBYTE4N, "VERTEXFORMAT_UBYTE4N" },
    { renderengine::VERTEXFORMAT_SHORT2, "VERTEXFORMAT_SHORT2" },
    { renderengine::VERTEXFORMAT_SHORT4, "VERTEXFORMAT_SHORT4" },
    { renderengine::VERTEXFORMAT_SHORT2N, "VERTEXFORMAT_SHORT2N" },
    { renderengine::VERTEXFORMAT_SHORT4N, "VERTEXFORMAT_SHORT4N" },
    { renderengine::VERTEXFORMAT_USHORT2N, "VERTEXFORMAT_USHORT2N" },
    { renderengine::VERTEXFORMAT_USHORT4N, "VERTEXFORMAT_USHORT4N" },
    { renderengine::VERTEXFORMAT_UDEC3, "VERTEXFORMAT_UDEC3" },
    { renderengine::VERTEXFORMAT_DEC3N, "VERTEXFORMAT_DEC3N" },
    { renderengine::VERTEXFORMAT_HEND3N, "VERTEXFORMAT_HEND3N" },
    { renderengine::VERTEXFORMAT_FLOAT16_2, "VERTEXFORMAT_FLOAT16_2" },
    { renderengine::VERTEXFORMAT_FLOAT16_4, "VERTEXFORMAT_FLOAT16_4" }
};

/**
  \brief The name of a vertex element type.
  \param elemType  The element type.
  \return          Its name, or "VERTEXFORMAT_UNKNOWN_TYPE".
*/
// 0x82EE2808
const char *GetElementString(const renderengine::VertexDescriptor::ElementType elemType)
{
    for (int i = 0; aszElem[i].elemType != renderengine::VertexDescriptor::ELEMENTTYPE_FORCEENUMSIZEINT; ++i)
    {
        if (aszElem[i].elemType == elemType)
            return aszElem[i].szElem;
    }

    return "VERTEXFORMAT_UNKNOWN_TYPE";
}

/**
  \brief Prints the type and format of every element of a mesh's vertex declaration (when
         s_bPrintElementTypes is set; it is by default).
  \param pMesh  The mesh.
*/
// 0x82EF3898
void GetMeshElementTypes(const pegasus::tRMeshData *pMesh)
{
    static bool s_bPrintElementTypes = true;

    if (s_bPrintElementTypes)
    {
        renderengine::VertexDescriptor::Parameters params;
        pMesh->m_pVertexDescriptor->GetParameters(params);
#line 529
        XCORE_PRINT("Render", "\tMesh element types:\n");

        for (unsigned int i = 0; i < pMesh->m_pVertexDescriptor->GetNumElements(); ++i)
        {
            const renderengine::VertexFormat format = params.GetElementFormat(i);
            const renderengine::VertexDescriptor::ElementType type = params.GetElementType(i);

            // Binary bug, kept: the search runs over sizeof(asFormat) entries, not the 19 the array has.
            for (unsigned int j = 0; j < sizeof(asFormat); ++j)
            {
                if (format == asFormat[j].format)
                {
#line 541
                    XCORE_PRINT("Render", "\t\t%24s %24s\n", GetElementString(type), asFormat[j].szFormat);
                    break;
                }
            }
        }
    }
}

/**
  \brief Prints the shader input and texture name of every material channel of a model's meshes.
  \param pModel  The model.
*/
// 0x82EF3A60
void GetModelMaterials(const pegasus::tRModelData *pModel)
{
#line 553
    XCORE_PRINT("Render", "\tMesh textures:\n");

    for (unsigned int mesh = 0; mesh < pModel->m_iNumMeshes; ++mesh)
    {
        for (unsigned int channel = 0; channel < pModel->m_pMeshTable[mesh].m_pMaterial->m_uiNumChannels; ++channel)
        {
            const pegasus::tRMaterial::tChannel &materialChannel = pModel->m_pMeshTable[mesh].m_pMaterial->m_pChannels[channel];
#line 562
            XCORE_PRINT("Render", "\t\t%24s %24s\n", materialChannel.m_ShaderInput.Pointer, materialChannel.m_StreamName.Pointer);
        }
    }

    XCORE_PRINT("Render", "\n");
}

/**
  \brief Prints the vertex element types of every mesh of a model.
  \param pModel  The model.
*/
// 0x82EF3BA8
void GetModelElementTypes(const pegasus::tRModelData *pModel)
{
    for (unsigned int mesh = 0; mesh < pModel->m_iNumMeshes; ++mesh)
        GetMeshElementTypes(pModel->m_pMeshTable[mesh].m_pMesh);

#line 580
    XCORE_PRINT("Render", "\n\n");
}

} // namespace Render
} // namespace Sk8
