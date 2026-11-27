// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::SimpleDraw: the immediate-mode debug renderer of lines, triangles and quads.

#ifndef RENDER_SIMPLEDRAW_H
#define RENDER_SIMPLEDRAW_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/list.h"
#include "renderengine/states.h"
#include "renderengine/texture.h"
#include "renderengine/vertexdescriptor.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/detail/matrix44_operation_inline.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector4.h"
#include "xcore/impl/colour.h"

namespace Sk8 {
namespace Render {

/// A vertex descriptor and the RenderWare resource it was created in (SimpleDraw).
struct DummyForRWRes
{
    renderengine::VertexDescriptor *vertexDescriptorBackup;
    rw::Resource vertexDescriptorResource;
};

/// The vertex program state paired with its vertex descriptor, one per SimpleDraw vertex format
/// (SimpleDraw::m_vertexDescriptor).
struct VertexProgramStateAndDescriptor
{
    DummyForRWRes vdDummy;
    const renderengine::VertexProgramState *vertexProgramState;
};

} // namespace Render
} // namespace Sk8

class cInstanceScope;

namespace renderengine {

class Texture;

} // namespace renderengine

namespace Sk8 {
namespace Render {

/**
  \brief The immediate-mode debug renderer: draws line, triangle and quad primitives with a shared or
         per-vertex colour, optional normals, UVs and textures, through one instance scope and vertex
         descriptor per combination of normal, colour and UV streams (or a caller's custom scope).
*/
class SimpleDraw
{
public:
    enum ePrimType
    {
        PRIMTYPE_INVALID = 0,
        PRIMTYPE_LINE_LIST = 2,
        PRIMTYPE_LINE_STRIP = 3,
        PRIMTYPE_TRI_LIST = 4,
        PRIMTYPE_TRI_STRIP = 6,
        PRIMTYPE_TRI_FAN = 5,
        PRIMTYPE_QUAD_LIST = 13,
    };

    enum eIndexMode
    {
        INDEXMODE_INVALID = 0,
        INDEXMODE_NON_INDEXED = 1,
        INDEXMODE_INDEXED16 = 2,
        INDEXMODE_INDEXED32 = 3,
    };

    /// One draw: the primitive type and index mode, the vertex, index, normal, colour and UV arrays, the
    /// colour shared by all vertices, the model matrix and its transpose, up to three textures and an
    /// optional custom scope with the vertex descriptor built for it. Draw() submits it.
    class DrawParameters
    {
    public:
        /// The streams the custom scope's vertex descriptor uses (built on the first draw).
        struct DescriptorInitializer
        {
            int useNormals;
            int useColours;
            int useUVs;
            bool initialized;
        };

    protected:
        SimpleDraw::ePrimType primitiveType;
        unsigned int vertexCount;
        const rw::math::vpu::Vector4 *vertices;
        SimpleDraw::eIndexMode indexMode;
        unsigned int indexCount;
        const unsigned int *indices;
        const rw::math::vpu::Vector4 *normals;
        const xcore::tRGBA *colours;
        xcore::tRGBA sharedColour;
        rw::math::vpu::Matrix44 mat;
        rw::math::vpu::Matrix44 matTranspose;
        const rw::math::vpu::Vector2 *uvs;
        renderengine::Texture *texture;
        renderengine::Texture *texture1;
        renderengine::Texture *texture2;
        cInstanceScope *customScope;
        VertexProgramStateAndDescriptor customDescriptor;
        SimpleDraw::DrawParameters::DescriptorInitializer init;
        static rw::math::vpu::Matrix44 identityMat;

    public:
        /**
          \brief Describes a draw without a custom scope or the second and third textures (customDescriptor
                 is default-constructed, init is left uninitialized).
          \param pType   Primitive type.
          \param vCount  Number of vertices.
          \param v       Vertex positions.
          \param iMode   Index mode.
          \param iCount  Number of indices.
          \param i       Indices, or NULL.
          \param n       Normals, or NULL.
          \param c       Per-vertex colours, or NULL to use sc.
          \param sc      Colour of all vertices.
          \param m       Model matrix (its transpose is kept as well).
          \param uv      Texture coordinates, or NULL.
          \param tex     Texture, or NULL.
        */
        // 0x82A2D940
        DrawParameters(SimpleDraw::ePrimType pType, unsigned int vCount, const rw::math::vpu::Vector4 *v, SimpleDraw::eIndexMode iMode, unsigned int iCount, const unsigned int *i, const rw::math::vpu::Vector4 *n, const xcore::tRGBA *c, xcore::tRGBA sc, rw::math::vpu::Matrix44 m, const rw::math::vpu::Vector2 *uv, renderengine::Texture *tex)
            : primitiveType(pType)
            , vertexCount(vCount)
            , vertices(v)
            , indexMode(iMode)
            , indexCount(iCount)
            , indices(i)
            , normals(n)
            , colours(c)
            , sharedColour(sc)
            , mat(m)
            , matTranspose(rw::math::vpu::Transpose(m))
            , uvs(uv)
            , texture(tex)
            , texture1(NULL)
            , texture2(NULL)
            , customScope(NULL)
        {
        }

        DrawParameters();

        ~DrawParameters();

        void Draw();

        void SetPrimitiveType(SimpleDraw::ePrimType);

        SimpleDraw::ePrimType GetPrimitiveType() const;

        void SetVertexCount(unsigned int);

        unsigned int GetVertexCount() const;

        // 0x82A18FC8
        void SetVertices(const rw::math::vpu::Vector4 *v)
        {
            vertices = v;
        }

        const rw::math::vpu::Vector4 *GetVertices() const;

        void SetIndexMode(SimpleDraw::eIndexMode);

        SimpleDraw::eIndexMode GetIndexMode() const;

        void SetIndexCount(unsigned int);

        unsigned int GetIndexCount() const;

        void SetIndices(const unsigned int *);

        const unsigned int *GetIndices() const;

        void SetNormals(const rw::math::vpu::Vector4 *);

        const rw::math::vpu::Vector4 *GetNormals() const;

        void SetSharedColour(xcore::tRGBA);

        xcore::tRGBA GetSharedColour() const;

        // 0x82EDDC78
        void SetColours(const xcore::tRGBA *c)
        {
            colours = c;
        }

        const xcore::tRGBA *GetColours();

        // 0x82EF26A8
        static void BuildIdentityMat()
        {
            identityMat = rw::math::vpu::GetMatrix44_Identity();
        }

        /**
          \brief Sets the model matrix and its transpose.
        */
        // 0x82EF2718
        void SetModelMatrix(const rw::math::vpu::Matrix44 &inMat)
        {
            mat = inMat;
            matTranspose = rw::math::vpu::Transpose(mat);
        }

        const rw::math::vpu::Matrix44 &GetModelMatrix();

        void SetUVs(const rw::math::vpu::Vector2 *);

        const rw::math::vpu::Vector2 *GetUVs() const;

        void SetTexture(renderengine::Texture *);

        // 0x8383B348
        void SetTexture1(renderengine::Texture *tex)
        {
            texture1 = tex;
        }

        // 0x8383B360
        void SetTexture2(renderengine::Texture *tex)
        {
            texture2 = tex;
        }

        renderengine::Texture *GetTexture();

        renderengine::Texture *GetTexture1();

        renderengine::Texture *GetTexture2();

        /**
          \brief Draws through p_customScope instead of the scope SimpleDraw picks; its vertex descriptor
                 (with the given streams) is built on the next draw.
        */
        // 0x82BE8FD8
        void SetCustomScope(cInstanceScope *p_customScope, int usesNormals, int useColours, int useUVs)
        {
            customScope = p_customScope;
            init.useNormals = usesNormals;
            init.useColours = useColours;
            init.useUVs = useUVs;
            init.initialized = false;
        }
    };

    // The primitives: each class below fills DrawParameters for one kind of primitive (the colour
    // shared by all vertices unless the name ends in C or Coloured, which take per-vertex colours over
    // white, or black for Draw_TriListIndexedNC); each Draw_ class builds it and draws it at once.

    /// Non-indexed triangle list in one colour.
    class TriList : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82F247F0
        TriList(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_TRI_LIST, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a TriList.
    class Draw_TriList : public SimpleDraw::TriList
    {
    public:
        // 0x83830C18
        Draw_TriList(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : TriList(numVerts, verts, colour, m)
        {
            Draw();
        }
    };

    /// Textured triangle list (no copy in the binary).
    class TriListTextured : public SimpleDraw::DrawParameters
    {
    public:
        TriListTextured(unsigned int, const rw::math::vpu::Vector4 *, const rw::math::vpu::Vector2 *, renderengine::Texture *, xcore::tRGBA, const rw::math::vpu::Matrix44 &);
    };

    /// Draws a TriListTextured (no copy in the binary).
    class Draw_TriListTextured : public SimpleDraw::TriListTextured
    {
    public:
        Draw_TriListTextured(unsigned int, const rw::math::vpu::Vector4 *, const rw::math::vpu::Vector2 *, renderengine::Texture *, xcore::tRGBA, const rw::math::vpu::Matrix44 &);
    };

    /// Triangle list with normals (no copy in the binary).
    class TriListN : public SimpleDraw::DrawParameters
    {
    public:
        TriListN(unsigned int, const rw::math::vpu::Vector4 *, const rw::math::vpu::Vector4 *, xcore::tRGBA, const rw::math::vpu::Matrix44 &);
    };

    /// Draws a TriListN (no copy in the binary).
    class Draw_TriListN : public SimpleDraw::TriListN
    {
    public:
        Draw_TriListN(unsigned int, const rw::math::vpu::Vector4 *, const rw::math::vpu::Vector4 *, xcore::tRGBA, const rw::math::vpu::Matrix44 &);
    };

    /// Triangle list with 32-bit indices and normals, in one colour.
    class TriListIndexedN : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82F248E0
        TriListIndexedN(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, unsigned int numIndices, const unsigned int *i, const rw::math::vpu::Vector4 *n, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_TRI_LIST, numVerts, verts, INDEXMODE_INDEXED32, numIndices, i, n, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a TriListIndexedN.
    class Draw_TriListIndexedN : public SimpleDraw::TriListIndexedN
    {
    public:
        // 0x82F249B8
        Draw_TriListIndexedN(unsigned int numVerts, const rw::math::vpu::Vector4 *posData, unsigned int numIndices, const unsigned int *indexData, const rw::math::vpu::Vector4 *normalData, xcore::tRGBA inColour, const rw::math::vpu::Matrix44 &m = identityMat)
            : TriListIndexedN(numVerts, posData, numIndices, indexData, normalData, inColour, m)
        {
            Draw();
        }
    };

    /// Draws a triangle list with 32-bit indices, normals and per-vertex colours.
    class Draw_TriListIndexedNC : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82F24A18
        Draw_TriListIndexedNC(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, unsigned int numIndices, const unsigned int *i, const rw::math::vpu::Vector4 *n, xcore::tRGBA *colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_TRI_LIST, numVerts, verts, INDEXMODE_INDEXED32, numIndices, i, n, NULL, xcore::tRGBA::kBlack, m, NULL, NULL)
        {
            colours = colour;
            Draw();
        }
    };

    /// Triangle strip in one colour.
    class TriStrip : public SimpleDraw::DrawParameters
    {
    public:
        // 0x830C0450
        TriStrip(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_TRI_STRIP, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a TriStrip.
    class Draw_TriStrip : public SimpleDraw::TriStrip
    {
    public:
        // 0x830C0540
        Draw_TriStrip(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : TriStrip(numVerts, verts, colour, m)
        {
            Draw();
        }
    };

    /// Triangle strip with per-vertex colours.
    class TriStripC : public SimpleDraw::DrawParameters
    {
    public:
        // 0x830C05A0
        TriStripC(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA *colors, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_TRI_STRIP, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, colors, xcore::tRGBA::kWhite, m, NULL, NULL)
        {
        }
    };

    /// Draws a TriStripC.
    class Draw_TriStripC : public SimpleDraw::TriStripC
    {
    public:
        // 0x830C06A0
        Draw_TriStripC(unsigned int numVerts, const rw::math::vpu::Vector4 *posData, xcore::tRGBA *colors, const rw::math::vpu::Matrix44 &m = identityMat)
            : TriStripC(numVerts, posData, colors, m)
        {
            Draw();
        }
    };

    /// Triangle fan in one colour.
    class TriFan : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82F24B08
        TriFan(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_TRI_FAN, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a TriFan (no copy in the binary).
    class Draw_TriFan : public SimpleDraw::TriFan
    {
    public:
        Draw_TriFan(unsigned int, const rw::math::vpu::Vector4 *, xcore::tRGBA, const rw::math::vpu::Matrix44 &);
    };

    /// One line in one colour; its two points are copied into the object.
    class Line : public SimpleDraw::DrawParameters
    {
        rw::math::vpu::Vector4 m_linePosList[2];

    public:
        // 0x82A2DA78
        // Default matrix: callers outside SimpleDraw get the protected identityMat through it.
        Line(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_LINE_LIST, 2, NULL, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, NULL, NULL)
        {
            m_linePosList[0] = start;
            m_linePosList[1] = end;
            vertices = m_linePosList;
        }
    };

    /// Draws a Line.
    class Draw_Line : public SimpleDraw::Line
    {
    public:
        // 0x82A2DB78
        Draw_Line(const rw::math::vpu::Vector4 &start, const rw::math::vpu::Vector4 &end, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : Line(start, end, colour, m)
        {
            Draw();
        }
    };

    /// Line list with 32-bit indices, in one colour.
    class LineListIndexed : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82F24BF8
        LineListIndexed(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, unsigned int numIndices, const unsigned int *i, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_LINE_LIST, numVerts, verts, INDEXMODE_INDEXED32, numIndices, i, NULL, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a LineListIndexed (no copy in the binary).
    class Draw_LineListIndexed : public SimpleDraw::LineListIndexed
    {
    public:
        Draw_LineListIndexed(unsigned int, const rw::math::vpu::Vector4 *, unsigned int, const unsigned int *, xcore::tRGBA, const rw::math::vpu::Matrix44 &);
    };

    /// Line list in one colour.
    class LineList : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82E09020
        LineList(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_LINE_LIST, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a LineList.
    class Draw_LineList : public SimpleDraw::LineList
    {
    public:
        // 0x82E09110
        Draw_LineList(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : LineList(numVerts, verts, colour, m)
        {
            Draw();
        }
    };

    /// Line strip in one colour.
    class LineStrip : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82A2DBD8
        LineStrip(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_LINE_STRIP, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a LineStrip.
    class Draw_LineStrip : public SimpleDraw::LineStrip
    {
    public:
        // 0x82A2DCC8
        Draw_LineStrip(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : LineStrip(numVerts, verts, colour, m)
        {
            Draw();
        }
    };

    /// Line list with per-vertex colours.
    class LineListColoured : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82A2DD28
        LineListColoured(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const xcore::tRGBA *colors, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_LINE_LIST, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, colors, xcore::tRGBA::kWhite, m, NULL, NULL)
        {
        }
    };

    /// Draws a LineListColoured (no copy in the binary).
    class Draw_LineListColoured : public SimpleDraw::LineListColoured
    {
    public:
        Draw_LineListColoured(unsigned int, const rw::math::vpu::Vector4 *, xcore::tRGBA *, const rw::math::vpu::Matrix44 &);
    };

    /// Quad list in one colour.
    class QuadList : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82A2DE28
        QuadList(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_QUAD_LIST, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, NULL, NULL)
        {
        }
    };

    /// Draws a QuadList.
    class Draw_QuadList : public SimpleDraw::QuadList
    {
    public:
        // 0x82C02B10
        Draw_QuadList(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : QuadList(numVerts, verts, colour, m)
        {
            Draw();
        }
    };

    /// Quad list with per-vertex colours.
    class QuadListColoured : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82A7A020
        QuadListColoured(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const xcore::tRGBA *colours, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_QUAD_LIST, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, colours, xcore::tRGBA::kWhite, m, NULL, NULL)
        {
        }
    };

    /// Draws a QuadListColoured.
    class Draw_QuadListColoured : public SimpleDraw::QuadListColoured
    {
    public:
        // 0x82A7A120
        Draw_QuadListColoured(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, xcore::tRGBA *colours, const rw::math::vpu::Matrix44 &m = identityMat)
            : QuadListColoured(numVerts, verts, colours, m)
        {
            Draw();
        }
    };

    /// Textured quad list in one colour.
    class QuadListTextured : public SimpleDraw::DrawParameters
    {
    public:
        // 0x82C02B70
        QuadListTextured(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const rw::math::vpu::Vector2 *uv, renderengine::Texture *tex, const xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat)
            : DrawParameters(PRIMTYPE_QUAD_LIST, numVerts, verts, INDEXMODE_NON_INDEXED, 0, NULL, NULL, NULL, colour, m, uv, tex)
        {
        }
    };

    /// Draws a QuadListTextured through a custom scope.
    class Draw_QuadListTextured : public SimpleDraw::QuadListTextured
    {
    public:
        // 0x82C02C48
        Draw_QuadListTextured(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const rw::math::vpu::Vector2 *uv, renderengine::Texture *tex, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m = identityMat, cInstanceScope *p_customScope = NULL, bool usesNormals = false, bool useColours = false, bool useUVs = false)
            : QuadListTextured(numVerts, verts, uv, tex, colour, m)
        {
            SetCustomScope(p_customScope, usesNormals, useColours, useUVs);
            Draw();
        }
    };

    /// Draws a quad list with three textures (tex[0], tex[1], tex[2]) through a custom scope.
    class Draw_QuadListMultiTextured : public SimpleDraw::QuadListTextured
    {
    public:
        // 0x8383B278
        Draw_QuadListMultiTextured(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const rw::math::vpu::Vector2 *uv, renderengine::Texture *tex[3], xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m, cInstanceScope *p_customScope, bool usesNormals, bool useColours, bool useUVs)
            : QuadListTextured(numVerts, verts, uv, tex[0], colour, m)
        {
            SetCustomScope(p_customScope, usesNormals, useColours, useUVs);
            SetTexture1(tex[1]);
            SetTexture2(tex[2]);
            Draw();
        }
    };

    /// Textured quad list with per-vertex colours (no copy in the binary).
    class QuadListTexturedC : public SimpleDraw::DrawParameters
    {
    public:
        QuadListTexturedC(unsigned int, const rw::math::vpu::Vector4 *, const rw::math::vpu::Vector2 *, renderengine::Texture *, xcore::tRGBA *, const rw::math::vpu::Matrix44 &);
    };

    /// Draws a QuadListTexturedC (no copy in the binary).
    class Draw_QuadListTexturedC : public SimpleDraw::QuadListTexturedC
    {
    public:
        Draw_QuadListTexturedC(unsigned int, const rw::math::vpu::Vector4 *, const rw::math::vpu::Vector2 *, renderengine::Texture *, xcore::tRGBA *, const rw::math::vpu::Matrix44 &);
    };

    enum
    {
        NORMALSTREAM_OFF = 0,
        NORMALSTREAM_ON = 1,
        NORMALSTREAM_COUNT = 2,
    };

private:
    cInstanceScope *m_scope[2][2][2];
    VertexProgramStateAndDescriptor m_vertexDescriptor[2][2][2];

public:
    SimpleDraw();

    ~SimpleDraw();

    void Draw_TriListTextured_Fasttrack(unsigned int numVerts, const rw::math::vpu::Vector4 *verts, const rw::math::vpu::Vector2 *uvs, renderengine::Texture *tex, xcore::tRGBA colour, const rw::math::vpu::Matrix44 &m);

private:
    static DummyForRWRes CreateVertexDescriptors(int normalStream, int colourStream, int uvStream);

    void SetupVertexProgramStatesAndDescriptors(int normalStream, int colourStream, int uvStream);
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_SIMPLEDRAW_H
