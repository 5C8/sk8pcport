// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Generic VMX skinning of vertex quartets: the blended bone matrices of four vertices in
/// structure-of-arrays form (matrix_quartet) and the loop that loads, skins, hands to the cloth
/// driver and stores four vertices at a time (vec_skinmesh).

#ifndef RENDER_SKINNING_VECTORSKINNING_H
#define RENDER_SKINNING_VECTORSKINNING_H

#if defined _MSC_VER
    #pragma once
#endif

#include "animcmd/vectorutilities_xenon.h"

/// A 4x3 matrix (three axis rows and a translation row, x/y/z only) for four vertices at once:
/// element i of each member is vertex i's value. The template arguments are the bit positions of
/// the four bone indices in a vertex's packed index word (used by the skinning constructor).
template <int N, int M, int K, int L>
class matrix_quartet
{
public:
    __vector4 m0x;
    __vector4 m0y;
    __vector4 m0z;
    __vector4 m1x;
    __vector4 m1y;
    __vector4 m1z;
    __vector4 m2x;
    __vector4 m2y;
    __vector4 m2z;
    __vector4 m3x;
    __vector4 m3y;
    __vector4 m3z;

    /**
      \brief The same matrix for all four vertices.
      \param matrix  Four rows: x, y and z axes and the translation.
    */
    // 0x82EFFC98: matrix_quartet<0,0,0,0>
    matrix_quartet(const __vector4 *matrix)
    {
        __vector4 xAxis = matrix[0];
        __vector4 yAxis = matrix[1];
        __vector4 zAxis = matrix[2];
        __vector4 wAxis = matrix[3];
        m0x = __vspltw(xAxis, 0);
        m0y = __vspltw(xAxis, 1);
        m0z = __vspltw(xAxis, 2);
        m1x = __vspltw(yAxis, 0);
        m1y = __vspltw(yAxis, 1);
        m1z = __vspltw(yAxis, 2);
        m2x = __vspltw(zAxis, 0);
        m2y = __vspltw(zAxis, 1);
        m2z = __vspltw(zAxis, 2);
        m3x = __vspltw(wAxis, 0);
        m3y = __vspltw(wAxis, 1);
        m3z = __vspltw(wAxis, 2);
    }

    /**
      \brief The skinning matrices of four vertices: each vertex's four bone matrices blended by
             its bone weights.
      \param skeleton  Bone matrices, four rows each.
      \param voffset0  First bone matrix of vertex 0's bone palette (likewise voffset1..3).
      \param indices0  Vertex 0's four bone indices, one byte each at bits N, M, K and L
                       (likewise indices1..3).
      \param b0weight  Weight of each vertex's first bone (b1weight..b3weight: the others).
    */
    // 0x82F01500: matrix_quartet<0,8,16,24>
    matrix_quartet(const __vector4 *skeleton, unsigned int voffset0, unsigned int voffset1, unsigned int voffset2, unsigned int voffset3, unsigned int indices0, unsigned int indices1, unsigned int indices2, unsigned int indices3, __vector4 b0weight, __vector4 b1weight, __vector4 b2weight, __vector4 b3weight)
    {
        __vector4 v0r0, v0r1, v0r2, v0r3;
        __vector4 v1r0, v1r1, v1r2, v1r3;
        __vector4 v2r0, v2r1, v2r2, v2r3;
        __vector4 v3r0, v3r1, v3r2, v3r3;

        // The matrices of one bone of the four vertices (vertex i's rows viR0..viR3), transposed
        // so that element i of each result is vertex i's (bone: result prefix).
#define MATRIX_QUARTET_LOAD_BONE(shift, bone)                                                     \
        load_matrix(skeleton, voffset0 + ((indices0 >> (shift)) & 0xFF), v0r0, v0r1, v0r2, v0r3); \
        load_matrix(skeleton, voffset1 + ((indices1 >> (shift)) & 0xFF), v1r0, v1r1, v1r2, v1r3); \
        load_matrix(skeleton, voffset2 + ((indices2 >> (shift)) & 0xFF), v2r0, v2r1, v2r2, v2r3); \
        load_matrix(skeleton, voffset3 + ((indices3 >> (shift)) & 0xFF), v3r0, v3r1, v3r2, v3r3); \
        vec_transpose(v0r0, v1r0, v2r0, v3r0, bone##0x, bone##0y, bone##0z);                      \
        vec_transpose(v0r1, v1r1, v2r1, v3r1, bone##1x, bone##1y, bone##1z);                      \
        vec_transpose(v0r2, v1r2, v2r2, v3r2, bone##2x, bone##2y, bone##2z);                      \
        vec_transpose(v0r3, v1r3, v2r3, v3r3, bone##3x, bone##3y, bone##3z)

        __vector4 a0x, a0y, a0z, a1x, a1y, a1z, a2x, a2y, a2z, a3x, a3y, a3z;
        __vector4 b0x, b0y, b0z, b1x, b1y, b1z, b2x, b2y, b2z, b3x, b3y, b3z;
        __vector4 c0x, c0y, c0z, c1x, c1y, c1z, c2x, c2y, c2z, c3x, c3y, c3z;
        __vector4 d0x, d0y, d0z, d1x, d1y, d1z, d2x, d2y, d2z, d3x, d3y, d3z;
        MATRIX_QUARTET_LOAD_BONE(N, a);
        MATRIX_QUARTET_LOAD_BONE(M, b);
        MATRIX_QUARTET_LOAD_BONE(K, c);
        MATRIX_QUARTET_LOAD_BONE(L, d);
#undef MATRIX_QUARTET_LOAD_BONE

        // a * w0 + (b * w1 + (c * w2 + d * w3)) for each element.
#define MATRIX_QUARTET_BLEND(row, axis) \
        m##row##axis = __vmaddfp(a##row##axis, b0weight, __vmaddfp(b##row##axis, b1weight, __vmaddfp(c##row##axis, b2weight, __vmulfp(d##row##axis, b3weight))))

        MATRIX_QUARTET_BLEND(0, x);
        MATRIX_QUARTET_BLEND(0, y);
        MATRIX_QUARTET_BLEND(0, z);
        MATRIX_QUARTET_BLEND(1, x);
        MATRIX_QUARTET_BLEND(1, y);
        MATRIX_QUARTET_BLEND(1, z);
        MATRIX_QUARTET_BLEND(2, x);
        MATRIX_QUARTET_BLEND(2, y);
        MATRIX_QUARTET_BLEND(2, z);
        MATRIX_QUARTET_BLEND(3, x);
        MATRIX_QUARTET_BLEND(3, y);
        MATRIX_QUARTET_BLEND(3, z);
#undef MATRIX_QUARTET_BLEND
    }

    /**
      \brief Copies the four rows of bone matrix index of skeleton to r0..r3.
    */
    // 0x82EED818: matrix_quartet<0,0,0,0>
    // 0x82EF0978: matrix_quartet<0,8,16,24>
    void load_matrix(const __vector4 *skeleton, unsigned int index, __vector4 &r0, __vector4 &r1, __vector4 &r2, __vector4 &r3)
    {
        const __vector4 *matrix = &skeleton[index * 4];
        r0 = matrix[0];
        r1 = matrix[1];
        r2 = matrix[2];
        r3 = matrix[3];
    }

    /**
      \brief Transforms the points (_x, _y, _z) of the four vertices: x = _x * m0x + _y * m1x +
             _z * m2x + m3x (likewise y and z).
    */
    // 0x82EF13F0: matrix_quartet<0,0,0,0>
    // 0x82EF0818: matrix_quartet<0,8,16,24>
    void transform_coord(__vector4 _x, __vector4 _y, __vector4 _z, __vector4 &x, __vector4 &y, __vector4 &z)
    {
        x = __vmaddfp(m0x, _x, __vmaddfp(m1x, _y, __vmaddfp(m2x, _z, m3x)));
        y = __vmaddfp(m0y, _x, __vmaddfp(m1y, _y, __vmaddfp(m2y, _z, m3y)));
        z = __vmaddfp(m0z, _x, __vmaddfp(m1z, _y, __vmaddfp(m2z, _z, m3z)));
    }

    /**
      \brief Transforms the directions (_x, _y, _z) of the four vertices (no translation).
    */
    // 0x82EF14B0: matrix_quartet<0,0,0,0>
    // 0x82EF08D8: matrix_quartet<0,8,16,24>
    void transform_vector(__vector4 _x, __vector4 _y, __vector4 _z, __vector4 &x, __vector4 &y, __vector4 &z)
    {
        x = __vmaddfp(m0x, _x, __vmaddfp(m1x, _y, __vmulfp(m2x, _z)));
        y = __vmaddfp(m0y, _x, __vmaddfp(m1y, _y, __vmulfp(m2y, _z)));
        z = __vmaddfp(m0z, _x, __vmaddfp(m1z, _y, __vmulfp(m2z, _z)));
    }
};

/**
  \brief Skins a vertex stream four vertices at a time: each quartet is loaded and unpacked,
         transformed by its blended bone matrices, handed to the cloth functor, packed and stored.
  \param v                 Vertex quartet of the stream's format (constants and the bone palette
                           offsets it walks).
  \param c                 Cloth functor: writes the skinned positions and normals the cloth
                           simulation follows.
  \param numBones          Number of bone matrices (not used).
  \param skeleton          Bone matrices, four rows each.
  \param numVerts          Number of vertices.
  \param srcVertex         Source vertices.
  \param dstVertex         Skinned vertices.
  \param clothVertex       Cloth driver output (see c).
  \param workbuffersize    Not used.
  \param workbuffer        Not used.
*/
// 0x82F20C48: vec_skinmesh<vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10>,ropa_quartet>
// 0x82F22248: vec_skinmesh<vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10>,ropa_quartet>
template <typename V, typename C>
void vec_skinmesh(V &v, C &c, unsigned int numBones, const __vector4 *skeleton, unsigned int numVerts, const void *srcVertex, void *dstVertex, void *clothVertex, unsigned int workbuffersize, char *workbuffer)
{
    __dcbt(0, skeleton);
    __dcbt(0, srcVertex);
    typename V::Vertex *inVerts = (typename V::Vertex *)srcVertex;
    typename V::Vertex *private_outputstream_ptroutVerts = (typename V::Vertex *)dstVertex;
    // Binary bug, kept: the loop runs once per vertex, not once per quartet (numVerts / 4 rounded
    // up). Once every vertex is done, count is 0 and the extra passes store nothing, but they still
    // read past the end of the source vertices and the bone palette offsets.
    const int numQuartets = numVerts;
    for (int quartet = 0; quartet < numQuartets; ++quartet)
    {
#if defined(SK8_PC)
        // PC: the passes after the last vertex store nothing (count 0: neither the cloth functor
        // nor store writes) and their locals die with the loop; skipping them leaves every output
        // as it was and saves three quarters of the work (and the reads past the stream's end).
        if (numVerts == 0)
            break;
#endif
        __dcbt(128, inVerts);
        v.load(inVerts);
        unsigned int count = fast_minint<unsigned int>(V::kCount, numVerts);
        v.unpack();
        v.transform(skeleton);
        c(clothVertex, v, count);
        v.pack();
        v.store(private_outputstream_ptroutVerts, count);
        inVerts += V::kCount;
        private_outputstream_ptroutVerts += count;
        numVerts -= count;
    }
}

#endif // RENDER_SKINNING_VECTORSKINNING_H
