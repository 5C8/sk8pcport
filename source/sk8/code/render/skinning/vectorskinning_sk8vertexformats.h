// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The skate character vertex format for the VMX skinning loop (vertex_quartet_sk8character: four
/// 32-byte vertices loaded, unpacked, skinned, packed and stored at once) and the cloth driver
/// functor that hands the skinned positions and normals to the ROPA cloth simulation
/// (ropa_quartet).

#ifndef RENDER_SKINNING_VECTORSKINNING_SK8VERTEXFORMATS_H
#define RENDER_SKINNING_VECTORSKINNING_SK8VERTEXFORMATS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "vectorskinning.h"
#include "animcmd/vectorconvertutilities.h"

/// Four skate character vertices in structure-of-arrays form. A vertex is two quadwords: position
/// x|y and z|w (16 bits each, PosConverter's format; w is the vertex's cloth particle), normal
/// (11:11:10), uv; binormal and tangent (11:11:10), four bone indices and four bone weights (one
/// byte each, the last bone's first). PC: the 11:11:10 fields are DEC3N 10:10:10 (converted assets,
/// render/dec3n_pc.h); UnitConverter reads and writes that through its PC constants.
template <typename PosConverter, typename UnitConverter>
struct vertex_quartet_sk8character
{
    /// One vertex as stored in the vertex buffer.
    struct Vertex
    {
        __vector4 data[2];
    };

    enum
    {
        kCount = 4,
    };

    PosConverter pos_handler;
    UnitConverter unit_handler;
    __vector4 p_pos_xy;
    __vector4 p_pos_zw;
    __vector4 p_uv_xy;
    __vector4 p_norm;
    __vector4 p_bt;
    __vector4 p_tan;
    __vector4 p_wgt;
    __vector4 p_idx;
    __vector4 pos_x;
    __vector4 pos_y;
    __vector4 pos_z;
    __vector4 norm_x;
    __vector4 norm_y;
    __vector4 norm_z;
    __vector4 bt_x;
    __vector4 bt_y;
    __vector4 bt_z;
    __vector4 tan_x;
    __vector4 tan_y;
    __vector4 tan_z;
    __vector4 b0weight;
    __vector4 b1weight;
    __vector4 b2weight;
    __vector4 b3weight;
    unsigned char *sourceBasePtr;
    unsigned short *baseOffsets;
    __vector4 vZero;
    __vector4 vHighShortMask;
    __vector4 vOne;
    __vector4 vPosOffsetX;
    __vector4 vPosOffsetY;
    __vector4 vPosOffsetZ;
    __vector4 vPosPackScale;
    __vector4 vPosUnpackScale;

    /**
      \brief Makes the constants of the format.
      \param _offset       Position unpacking: x, y, z offsets and the scale (w).
      \param _baseOffsets  First bone matrix of each vertex's bone palette, one per vertex.
    */
    // 0x82EED1D8: vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10>
    // 0x82EED3A8: vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10>
    vertex_quartet_sk8character(__vector4 _offset, unsigned short *_baseOffsets)
    {
        baseOffsets = _baseOffsets;
        __dcbt(0, _baseOffsets);
        vZero = __vspltisw(0);
        vHighShortMask = __vslw(__vspltisw(-2), __vspltisw(15));   // 0xFFFF0000
        vOne = __vcfux(__vspltisw(1), 0);
        vPosOffsetX = __vspltw(_offset, 0);
        vPosOffsetY = __vspltw(_offset, 1);
        vPosOffsetZ = __vspltw(_offset, 2);
        vPosUnpackScale = __vspltw(_offset, 3);
        vPosPackScale = vec_recip(vPosUnpackScale, vOne);
    }

    /**
      \brief Loads four vertices and transposes them into the packed members p_*.
    */
    // 0x82EEF2F0: vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10>
    // 0x82EEFD28: vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10>
    void load(Vertex *src)
    {
        sourceBasePtr = (unsigned char *)src;
        vec_transpose(src[0].data[0], src[1].data[0], src[2].data[0], src[3].data[0], p_pos_xy, p_pos_zw, p_norm, p_uv_xy);
        vec_transpose(src[0].data[1], src[1].data[1], src[2].data[1], src[3].data[1], p_bt, p_tan, p_idx, p_wgt);
#if !defined(EA_PLATFORM_XENON)
        // PC: the position components are little-endian 16-bit values in element order (the
        // converter swaps FLOAT16_4 / SHORT4N by 16 bits), so each word image holds x (z) in its low
        // half; the code below expects the console order, x (z) high. The normal, binormal and
        // tangent (DEC3N) and the UBYTE4 bone indices / weights are 32-bit words with the console
        // values; the uv word is only copied.
        p_pos_xy = sk8_vmx_halves(p_pos_xy);
        p_pos_zw = sk8_vmx_halves(p_pos_zw);
#endif
    }

    /**
      \brief Unpacks the position, normal, binormal and tangent to floats, and the bone weights,
             scaled so that each vertex's weights add up to 1.
    */
    // 0x82EEF400: vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10>
    // 0x82EEFE38: vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10>
    void unpack()
    {
        // A position word holds x (or z) in its high half and y (or w) in its low half: rotating
        // by 16 brings the high half down, the mask keeps the low half.
        __vector4 rotate16 = __vspltisw(-16);
        pos_x = __vmaddfp(pos_handler.unpack(__vandc(__vrlw(p_pos_xy, rotate16), vHighShortMask)), vPosUnpackScale, vPosOffsetX);
        pos_y = __vmaddfp(pos_handler.unpack(__vandc(p_pos_xy, vHighShortMask)), vPosUnpackScale, vPosOffsetY);
        pos_z = __vmaddfp(pos_handler.unpack(__vandc(__vrlw(p_pos_zw, rotate16), vHighShortMask)), vPosUnpackScale, vPosOffsetZ);
        unit_handler.unpack(p_norm, norm_x, norm_y, norm_z);
        unit_handler.unpack(p_bt, bt_x, bt_y, bt_z);
        unit_handler.unpack(p_tan, tan_x, tan_y, tan_z);

        // The weight bytes of each vertex as floats; the first byte is the last bone's weight.
        vec_transpose(internal_unpack_byte16n(__vspltw(p_wgt, 0)),
                      internal_unpack_byte16n(__vspltw(p_wgt, 1)),
                      internal_unpack_byte16n(__vspltw(p_wgt, 2)),
                      internal_unpack_byte16n(__vspltw(p_wgt, 3)),
                      b3weight, b2weight, b1weight, b0weight);
        __vector4 scale = vec_recip(__vaddfp(__vaddfp(b0weight, b1weight), __vaddfp(b2weight, b3weight)), vOne);
        b0weight = __vmulfp(b0weight, scale);
        b1weight = __vmulfp(b1weight, scale);
        b2weight = __vmulfp(b2weight, scale);
        b3weight = __vmulfp(b3weight, scale);
    }

    /**
      \brief Packs the position, normal, binormal and tangent back into p_* (the position members
             are left in the packed scale). The uv, the bone indices and weights and each vertex's w
             are kept.
    */
    // 0x82EEF870: vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10>
    // 0x82EF02B8: vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10>
    void pack()
    {
        pos_x = __vmulfp(__vsubfp(pos_x, vPosOffsetX), vPosPackScale);
        pos_y = __vmulfp(__vsubfp(pos_y, vPosOffsetY), vPosPackScale);
        pos_z = __vmulfp(__vsubfp(pos_z, vPosOffsetZ), vPosPackScale);

        // The converter packs x into the high 64 bits and y into the low 64 bits: interleave
        // them back into one x|y word per vertex. z goes to the high half of the z|w word.
        __vector4 xy = pos_handler.pack(pos_x, pos_y);
        __vector4 zw = pos_handler.pack(pos_z, vZero);
        p_pos_xy = __vmrghh(xy, __vsldoi(xy, xy, 8));
        p_pos_zw = __vor(__vmrghh(zw, vZero), __vandc(p_pos_zw, vHighShortMask));
        p_norm = unit_handler.pack(norm_x, norm_y, norm_z);
        p_bt = unit_handler.pack(bt_x, bt_y, bt_z);
        p_tan = unit_handler.pack(tan_x, tan_y, tan_z);
    }

    /**
      \brief Transforms the position, normal, binormal and tangent by the vertices' blended bone
             matrices, and moves on to the next four vertices' bone palette offsets.
      \param skeleton  Bone matrices, four rows each.
    */
    // 0x82F12BE8: vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10>
    // 0x82F133B8: vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10>
    void transform(const __vector4 *skeleton)
    {
        __dcbt(128, baseOffsets);
        unsigned int voffset0 = *baseOffsets++;
        unsigned int voffset1 = *baseOffsets++;
        unsigned int voffset2 = *baseOffsets++;
        unsigned int voffset3 = *baseOffsets++;

        // The bone index word (the third word of each vertex's second quadword).
        const Vertex *src = (const Vertex *)sourceBasePtr;
        matrix_quartet<0, 8, 16, 24> m(skeleton, voffset0, voffset1, voffset2, voffset3,
                                       ((const unsigned int *)&src[0].data[1])[2],
                                       ((const unsigned int *)&src[1].data[1])[2],
                                       ((const unsigned int *)&src[2].data[1])[2],
                                       ((const unsigned int *)&src[3].data[1])[2],
                                       b0weight, b1weight, b2weight, b3weight);
        m.transform_coord(pos_x, pos_y, pos_z, pos_x, pos_y, pos_z);
        m.transform_vector(norm_x, norm_y, norm_z, norm_x, norm_y, norm_z);
        m.transform_vector(bt_x, bt_y, bt_z, bt_x, bt_y, bt_z);
        m.transform_vector(tan_x, tan_y, tan_z, tan_x, tan_y, tan_z);
    }

    /**
      \brief Transposes p_* back into vertices and stores the first count of them (1 to 4).
    */
    // 0x82EEFBD0: vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10>
    // 0x82EF0640: vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10>
    void store(Vertex *dst, unsigned int count)
    {
        __vector4 v0d0, v1d0, v2d0, v3d0;
        __vector4 v0d1, v1d1, v2d1, v3d1;
#if defined(EA_PLATFORM_XENON)
        vec_transpose(p_pos_xy, p_pos_zw, p_norm, p_uv_xy, v0d0, v1d0, v2d0, v3d0);
#else
        // PC: back to the little-endian element order of the vertex buffer (see load).
        vec_transpose(sk8_vmx_halves(p_pos_xy), sk8_vmx_halves(p_pos_zw), p_norm, p_uv_xy, v0d0, v1d0, v2d0, v3d0);
#endif
        vec_transpose(p_bt, p_tan, p_idx, p_wgt, v0d1, v1d1, v2d1, v3d1);

        if (count == kCount)
        {
            dst[0].data[0] = v0d0;
            dst[0].data[1] = v0d1;
            dst[1].data[0] = v1d0;
            dst[1].data[1] = v1d1;
            dst[2].data[0] = v2d0;
            dst[2].data[1] = v2d1;
            dst[3].data[0] = v3d0;
            dst[3].data[1] = v3d1;
        }
        else
        {
            switch (count)
            {
            case 3:
                dst[2].data[0] = v2d0;
                dst[2].data[1] = v2d1;
            case 2:
                dst[1].data[0] = v1d0;
                dst[1].data[1] = v1d1;
            case 1:
                dst[0].data[0] = v0d0;
                dst[0].data[1] = v0d1;
            }
        }
    }
};

/// Cloth driver functor of vec_skinmesh: stores each skinned vertex's position and normal,
/// transformed by the cloth's world matrix, as the driver of its ROPA cloth particle (the w of the
/// vertex position); vertices without cloth all write the first driver.
struct ropa_quartet
{
    /// One cloth particle driver.
    struct Driver
    {
        __vector4 pos;
        __vector4 norm;
    };

    const unsigned short stridemask;
    const unsigned int maxoffset;
    __vector4 v0;
    matrix_quartet<0,0,0,0> m;

    /**
      \param _useCloth   Whether the mesh has cloth (else every vertex writes driver 0).
      \param _maxoffset  Byte size of the driver buffer: offsets are clamped to it.
      \param mat         Cloth world matrix (four rows).
    */
    // 0x82F0FF50
    ropa_quartet(bool _useCloth, unsigned int _maxoffset, void *mat)
        : stridemask(_useCloth ? 0xFFFF : 0), maxoffset(_maxoffset), v0(__vspltisw(0)), m((const __vector4 *)mat)
    {
    }

    /**
      \brief Writes the drivers of the first count vertices (1 to 4) of v.
      \param dst    Driver buffer.
      \param v      Skinned (not yet packed) vertex quartet.
      \param count  Number of vertices.
    */
    // 0x82F02118: ropa_quartet::operator()<vertex_quartet_sk8character<vec_converter_half,vec_converter_11_11_10> >
    // 0x82F02428: ropa_quartet::operator()<vertex_quartet_sk8character<vec_converter_normfixed,vec_converter_11_11_10> >
    template <typename T>
    void operator()(void *dst, const T &v, unsigned int count)
    {
        __vector4 x;
        __vector4 y;
        __vector4 z;
        __vector4 nx;
        __vector4 ny;
        __vector4 nz;
        m.transform_coord(v.pos_x, v.pos_y, v.pos_z, x, y, z);
        m.transform_vector(v.norm_x, v.norm_y, v.norm_z, nx, ny, nz);

        __vector4 pos0, pos1, pos2, pos3;
        __vector4 norm0, norm1, norm2, norm3;
        vec_transpose(x, y, z, v0, pos0, pos1, pos2, pos3);
        vec_transpose(nx, ny, nz, v0, norm0, norm1, norm2, norm3);

        // Each vertex's particle is the low half of its z|w position word.
        const typename T::Vertex *src = (const typename T::Vertex *)v.sourceBasePtr;
        Driver *driver0 = (Driver *)((char *)dst + fast_minint<unsigned int>((((const unsigned short *)&src[0])[3] & stridemask) * sizeof(Driver), maxoffset));
        Driver *driver1 = (Driver *)((char *)dst + fast_minint<unsigned int>((((const unsigned short *)&src[1])[3] & stridemask) * sizeof(Driver), maxoffset));
        Driver *driver2 = (Driver *)((char *)dst + fast_minint<unsigned int>((((const unsigned short *)&src[2])[3] & stridemask) * sizeof(Driver), maxoffset));
        Driver *driver3 = (Driver *)((char *)dst + fast_minint<unsigned int>((((const unsigned short *)&src[3])[3] & stridemask) * sizeof(Driver), maxoffset));

        if (count == T::kCount)
        {
            driver0->pos = pos0;
            driver1->pos = pos1;
            driver2->pos = pos2;
            driver3->pos = pos3;
            driver0->norm = norm0;
            driver1->norm = norm1;
            driver2->norm = norm2;
            driver3->norm = norm3;
        }
        else
        {
            switch (count)
            {
            case 3:
                driver2->pos = pos2;
                driver2->norm = norm2;
            case 2:
                driver1->pos = pos1;
                driver1->norm = norm1;
            case 1:
                driver0->pos = pos0;
                driver0->norm = norm0;
            }
        }
    }
};

#endif // RENDER_SKINNING_VECTORSKINNING_SK8VERTEXFORMATS_H
