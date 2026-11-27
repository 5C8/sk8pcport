// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECVertexFormat1: the vertex layout of the Lion particle renderer's vertex buffers.

#ifndef LIONREC_LIONRECVERTEXFORMATS_H
#define LIONREC_LIONRECVERTEXFORMATS_H

#if defined _MSC_VER
    #pragma once
#endif

class cVector;
#include "renderengine/vertexdescriptor.h"

/// Two floats of a particle vertex (a texture coordinate pair or the miscellaneous data).
struct Vec2
{
    float x;
    float y;

    // 0x837AC660
    void SetX(float x)
    {
        this->x = x;
    }

    // 0x837AC668
    void SetY(float y)
    {
        this->y = y;
    }
};

/// Lion particle system types (LionREC.lib).
struct Vec3
{
    float x;
    float y;
    float z;

    void SetX(float);

    void SetY(float);

    void SetZ(float);
};

struct Vec4
{
    float x;
    float y;
    float z;
    float w;

    void SetX(float);

    void SetY(float);

    void SetZ(float);

    void SetW(float);
};

/// game types.
enum eLionRECVertexFormat
{
    LIONRECVERTEXFORMAT_1 = 0,
    LIONRECVERTEXFORMAT_NUMFORMATS = 1,
};

/// Particle vertex (40 bytes): position, packed colour, two texture coordinate sets and a third
/// float pair of miscellaneous data; GetVertexDescriptorParameters describes it to renderengine.
struct LionRECVertexFormat1
{
    Vec3 mPos;
    unsigned int mColor;
    Vec2 mUV1;
    Vec2 mUV2;
    Vec2 mMiscData;

    // 0x837AC690
    void SetXYZ(const rw::math::vpu::Vector4 &aPos)
    {
        mPos.x = aPos.GetX();
        mPos.y = aPos.GetY();
        mPos.z = aPos.GetZ();
    }

    // 0x837AC670
    void SetXYZ(cVector &aPos)
    {
        mPos.x = aPos.GetX();
        mPos.y = aPos.GetY();
        mPos.z = aPos.GetZ();
    }

    // 0x837AC6B0
    void SetUs(float aU0, float aU1)
    {
        mUV1.x = aU0;
        mUV2.x = aU1;
    }

    // 0x837AC6C0
    void SetVs(float aV0, float aV1)
    {
        mUV1.y = aV0;
        mUV2.y = aV1;
    }

    // 0x837AC6D0
    void SetColor(unsigned int color)
    {
        mColor = color;
    }

    /**
      \brief Describes the vertex layout: element type, format and usage of the five elements, in
             member order (the stream, offset and usage index keep the Parameters defaults).
      \param params  Vertex descriptor parameters to fill.
    */
    // 0x837AC6D8
    static void GetVertexDescriptorParameters(renderengine::VertexDescriptor::Parameters &params)
    {
        // mPos
        params.SetElementType(0, renderengine::VertexDescriptor::ELEMENTTYPE_XYZ);
        params.SetElementFormat(0, renderengine::VERTEXFORMAT_FLOAT3);
        params.SetElementUsage(0, D3DDECLUSAGE_POSITION);

        // mColor
        params.SetElementType(1, renderengine::VertexDescriptor::ELEMENTTYPE_VERTEXCOLOR);
        params.SetElementFormat(1, renderengine::VERTEXFORMAT_D3DCOLOR);
        params.SetElementUsage(1, D3DDECLUSAGE_COLOR);

        // mUV1
        params.SetElementType(2, renderengine::VertexDescriptor::ELEMENTTYPE_TEX0);
        params.SetElementFormat(2, renderengine::VERTEXFORMAT_FLOAT2);
        params.SetElementUsage(2, D3DDECLUSAGE_TEXCOORD);

        // mUV2
        params.SetElementType(3, renderengine::VertexDescriptor::ELEMENTTYPE_TEX1);
        params.SetElementFormat(3, renderengine::VERTEXFORMAT_FLOAT2);
        params.SetElementUsage(3, D3DDECLUSAGE_TEXCOORD);

        // mMiscData
        params.SetElementType(4, renderengine::VertexDescriptor::ELEMENTTYPE_TEX2);
        params.SetElementFormat(4, renderengine::VERTEXFORMAT_FLOAT2);
        params.SetElementUsage(4, D3DDECLUSAGE_TEXCOORD);
    }
};

#endif // LIONREC_LIONRECVERTEXFORMATS_H
