// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BlendPoseBuffer, the token streams the animation tree writes its pose blending commands into.

#ifndef ANIM_ANIMTREE_BLENDPOSEBUFFER_H
#define ANIM_ANIMTREE_BLENDPOSEBUFFER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "xcore/impl/assert.h"

#include <winnt.h>
#include "sk8extern/input/gameinputeventstates.h"
/// Number of streams (skeleton parts blended separately) a BlendPoseBuffer holds.
#define MAX_BLENDPOSE_PARTS 3

namespace Anim {
namespace AnimTree {

/// Pose blending program built while an animation tree is evaluated: one token stream per skeleton part
/// (up to MAX_BLENDPOSE_PARTS), each a run of 32-bit tokens in the static pool sTokenPool of its
/// BufferType (the main buffer or a temporary one). A token pushes a pose (KEY), sets a blend
/// coefficient (BLENDCOEF) or blends the last keys (BLENDN). The part names come in two sets, the
/// streams' names and their mirror names; mIndex selects the current set (Mirror swaps them).
///
/// Token layout: bits 30-31 TokenType, bits 23-29 pose index, bits 20-22 number of keys to blend,
/// bits 0-19 blend coefficient in steps of 1/1048575.
class BlendPoseBuffer
{
public:
    enum TokenType
    {
        KEY = 0,
        BLENDCOEF = 1,
        BLENDN = 2,
    };

    typedef unsigned int Token;
    enum BufferType
    {
        E_MAINBUFFER = 0,
        E_TEMPBUFFER = 1,
    };

    static const int TOKENPOOLSIZE = 8000;
    static int sTokenPoolTop[2][3];
    static unsigned int sTokenPool[2][3][8000];
private:
    Util::FastString<36> mPartName[2][3];
    int mIndex;
    int mPoolIndex;
    int mNbStreams;
    unsigned int *mBuffer[3];
    int mTop[3];

public:
    // 0x8283C478
    static void SET_TYPE(unsigned int &token, BlendPoseBuffer::TokenType t)
    {
        token = (token & 0x3FFFFFFF) | (t << 30);
    }

    // 0x8283C490
    static BlendPoseBuffer::TokenType GET_TYPE(const unsigned int &token)
    {
        return (BlendPoseBuffer::TokenType)(token >> 30);
    }

    // 0x8283C4A0
    static void SET_POSE(unsigned int &token, int p)
    {
        token = (token & 0xC07FFFFF) | (p << 23);
    }

    // 0x8283C4C0
    static int GET_POSE(const unsigned int &token)
    {
        return (token >> 23) & 0x7F;
    }

    // 0x8283C4D0
    static void SET_NBLEND(unsigned int &token, unsigned int n)
    {
        token = (token & 0xFF8FFFFF) | (n << 20);
    }

    // 0x8283C4F0
    static unsigned int GET_NBLEND(const unsigned int &token)
    {
        return (token >> 20) & 0x7;
    }

    // 0x8283C500
    static void SET_COEF(unsigned int &token, float c)
    {
        token = (token & 0xFFF00000) | (unsigned int)(c * 1048575.0f);
    }

    // 0x8283C540
    static float GET_COEF(const unsigned int &token)
    {
        return (float)(token & 0xFFFFF) * (1.0f / 1048575.0f);
    }

    // 0x82A3A7E8
    // Empties the token pools of both buffer types.
    static void Reset()
    {
        for (int streamindex = 0; streamindex < MAX_BLENDPOSE_PARTS; streamindex++)
        {
            sTokenPoolTop[E_MAINBUFFER][streamindex] = 0;
            sTokenPoolTop[E_TEMPBUFFER][streamindex] = 0;
        }
    }

    // 0x828591F8 (#line: the assert reports line 53, as in the binary)
    // The PDB lists a __dflt_ctor_closure: poolIndex had a default argument (value unknown, not added).
    BlendPoseBuffer(BlendPoseBuffer::BufferType poolIndex)
    {
#line 53
        XCORE_ASSERT_MSG(poolIndex == E_TEMPBUFFER || poolIndex == E_MAINBUFFER, "\nBlendPosebuffer: invalid poolIndex\n");
        mPoolIndex = poolIndex;
        Init();
    }

    // 0x8283C580
    // The other buffer type (main <-> temp).
    BlendPoseBuffer::BufferType GetAlternateBufferType()
    {
        return (BlendPoseBuffer::BufferType)((mPoolIndex - 1) & 1);
    }

    void Blend(BlendPoseBuffer &buffer, float coef);

    // 0x828594D0 (#line: the assert reports line 80, as in the binary)
    // Index of the stream named partname; a new stream (with its mirror name) when there is none.
    int CreateStream(const Util::FastString<36> &partname, const Util::FastString<36> &mirrorPartName)
    {
        int streamindex;
        for (streamindex = 0; streamindex < mNbStreams; streamindex++)
        {
            if (mPartName[mIndex][streamindex] == partname)
                return streamindex;
        }
#line 80
        XCORE_ASSERT(mNbStreams < MAX_BLENDPOSE_PARTS);
        // Creating a stream switches back to the unmirrored names.
        mIndex = 0;
        mPartName[1][mNbStreams] = mirrorPartName;
        mPartName[mIndex][mNbStreams++] = partname;
        return streamindex;
    }

    // 0x8283C598 (#line: the assert reports line 89, as in the binary)
    unsigned int *GetStream(int streamindex)
    {
#line 89
        XCORE_ASSERT(streamindex < mNbStreams);
        return mBuffer[streamindex];
    }

    // 0x82E8C650 (#line: the assert reports line 95, as in the binary)
    const unsigned int *GetStream(int streamindex) const
    {
#line 95
        XCORE_ASSERT(streamindex < mNbStreams);
        return mBuffer[streamindex];
    }

    // 0x8283C620 (#line: the assert reports line 101, as in the binary)
    int GetNbTokens(int streamindex) const
    {
#line 101
        XCORE_ASSERT(streamindex<MAX_BLENDPOSE_PARTS);
        return mTop[streamindex] + 1;
    }

    // 0x82859768
    // Index of the stream named partname, -1 when there is none.
    int GetStreamIndex(const Util::FastString<36> &partname) const
    {
        for (int streamindex = 0; streamindex < mNbStreams; streamindex++)
        {
            if (mPartName[mIndex][streamindex] == partname)
                return streamindex;
        }
        return -1;
    }

    // 0x8283C6A8
    int GetNbStreams()
    {
        return mNbStreams;
    }

    // 0x8283C6B8, 0x8283C758 (#line: the asserts report lines 115 and 116, as in the binary)
#line 115
    Util::FastString<36> &GetStreamName(int streamindex) { XCORE_ASSERT(streamindex<mNbStreams); return mPartName[mIndex][streamindex]; }
    Util::FastString<36> &GetMirrorStreamName(int streamindex) { XCORE_ASSERT(streamindex<mNbStreams); return mPartName[(mIndex - 1) & 1][streamindex]; }

    // 0x8283C800 (#line: the assert reports line 120, as in the binary)
    // Appends a KEY token: push the pose of index pose.
    void PushPose(int streamindex, int pose)
    {
#line 120
        XCORE_ASSERT(sTokenPoolTop[mPoolIndex][streamindex]<TOKENPOOLSIZE-1);
        mBuffer[streamindex][++mTop[streamindex]] = 0;
        sTokenPoolTop[mPoolIndex][streamindex]++;
        SET_TYPE(mBuffer[streamindex][mTop[streamindex]], KEY);
        SET_POSE(mBuffer[streamindex][mTop[streamindex]], pose);
    }

    void PushPoseAllStreams(int);

    // 0x8283C928 (#line: the asserts report lines 143 and 144, as in the binary)
    // Appends a BLENDCOEF token with coef to every stream.
    void PushBlendCoefAllStreams(float coef)
    {
        for (int streamindex = 0; streamindex < MAX_BLENDPOSE_PARTS; streamindex++)
        {
#line 143
            XCORE_ASSERT(sTokenPoolTop[mPoolIndex][streamindex]<TOKENPOOLSIZE-1);
            XCORE_ASSERT(mTop[streamindex]>=1);
            mBuffer[streamindex][++mTop[streamindex]] = 0;
            sTokenPoolTop[mPoolIndex][streamindex]++;
            SET_TYPE(mBuffer[streamindex][mTop[streamindex]], BLENDCOEF);
            SET_COEF(mBuffer[streamindex][mTop[streamindex]], coef);
        }
    }

    // 0x8283CAB0 (#line: the asserts report lines 156 and 157, as in the binary)
    // Appends a BLENDN token (blend the last nbKeysToBlend keys) to every stream.
    void PushBlendCommandAllStreams(int nbKeysToBlend)
    {
        for (int streamindex = 0; streamindex < MAX_BLENDPOSE_PARTS; streamindex++)
        {
#line 156
            XCORE_ASSERT(sTokenPoolTop[mPoolIndex][streamindex]<TOKENPOOLSIZE-1);
            XCORE_ASSERT(mTop[streamindex]>1);
            mBuffer[streamindex][++mTop[streamindex]] = 0;
            sTokenPoolTop[mPoolIndex][streamindex]++;
            SET_TYPE(mBuffer[streamindex][mTop[streamindex]], BLENDN);
            SET_NBLEND(mBuffer[streamindex][mTop[streamindex]], nbKeysToBlend);
        }
    }

    // 0x8283CC18 (#line: the asserts report lines 168 and 169, as in the binary)
    // Appends a BLENDCOEF token with coef.
    void PushBlendCoef(int streamindex, float coef)
    {
#line 168
        XCORE_ASSERT(sTokenPoolTop[mPoolIndex][streamindex]<TOKENPOOLSIZE-1);
        XCORE_ASSERT(mTop[streamindex]>=1);
        mBuffer[streamindex][++mTop[streamindex]] = 0;
        sTokenPoolTop[mPoolIndex][streamindex]++;
        SET_TYPE(mBuffer[streamindex][mTop[streamindex]], BLENDCOEF);
        SET_COEF(mBuffer[streamindex][mTop[streamindex]], coef);
    }

    // 0x8283CDA0 (#line: the asserts report lines 178 and 179, as in the binary)
    // Appends a BLENDN token: blend the last nbKeysToBlend keys.
    void PushBlendCommand(int streamindex, int nbKeysToBlend)
    {
#line 178
        XCORE_ASSERT(sTokenPoolTop[mPoolIndex][streamindex]<TOKENPOOLSIZE-1);
        XCORE_ASSERT(mTop[streamindex]>1);
        mBuffer[streamindex][++mTop[streamindex]] = 0;
        sTokenPoolTop[mPoolIndex][streamindex]++;
        SET_TYPE(mBuffer[streamindex][mTop[streamindex]], BLENDN);
        SET_NBLEND(mBuffer[streamindex][mTop[streamindex]], nbKeysToBlend);
    }

    // 0x82842EA0
    // Starts every stream at the current top of its pool; no streams named yet.
    void Init()
    {
        for (int streamindex = 0; streamindex < MAX_BLENDPOSE_PARTS; streamindex++)
            InitStream(streamindex);
        mNbStreams = 0;
        mIndex = 0;
    }

    void ClearStream(int);

    // 0x8283CF00
    // Empties the stream: it starts at the current top of its pool.
    void InitStream(int streamindex)
    {
        mTop[streamindex] = -1;
        mBuffer[streamindex] = &sTokenPool[mPoolIndex][streamindex][sTokenPoolTop[mPoolIndex][streamindex]];
    }

    // 0x82845FF8
    // Swaps the stream names with their mirror names.
    void Mirror()
    {
        mIndex = (mIndex - 1) & 1;
    }
};

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_BLENDPOSEBUFFER_H
