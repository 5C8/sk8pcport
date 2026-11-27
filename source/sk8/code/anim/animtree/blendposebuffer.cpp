// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BlendPoseBuffer: the token pools, and blending one buffer's streams into another's.

#include "blendposebuffer.h"

namespace Anim {
namespace AnimTree {

unsigned int BlendPoseBuffer::sTokenPool[2][MAX_BLENDPOSE_PARTS][TOKENPOOLSIZE];
int BlendPoseBuffer::sTokenPoolTop[2][MAX_BLENDPOSE_PARTS];

/**
  \brief Appends the tokens of each of buffer's streams to this buffer's stream of the same part, blended over
         the pose already there.
  \param buffer  The buffer to blend in (usually a temporary one an animation was evaluated into).
  \param coef    Weight of buffer's pose in the blend.
*/
// 0x82861948
void BlendPoseBuffer::Blend(BlendPoseBuffer &buffer, float coef)
{
    int nbStreams = buffer.GetNbStreams();
    for (int streamindex = 0; streamindex < nbStreams; streamindex++)
    {
        const Util::FastString<36> &partname = buffer.GetStreamName(streamindex);
        int dstStreamIndex = GetStreamIndex(partname);

        // A part this buffer has no stream for yet only gets buffer's tokens: there is no pose to blend with.
        bool blend = true;
        if (dstStreamIndex < 0)
        {
            dstStreamIndex = CreateStream(partname, buffer.GetMirrorStreamName(streamindex));
            blend = false;
        }

        int nbTokens = buffer.GetNbTokens(streamindex);
        unsigned int *stream = buffer.GetStream(streamindex);
        for (int i = 0; i < nbTokens; i++)
        {
            switch (GET_TYPE(stream[i]))
            {
            case KEY:
                PushPose(dstStreamIndex, GET_POSE(stream[i]));
                break;

            case BLENDCOEF:
                PushBlendCoef(dstStreamIndex, GET_COEF(stream[i]));
                break;

            case BLENDN:
                PushBlendCommand(dstStreamIndex, GET_NBLEND(stream[i]));
                break;
            }
        }

        // Blend the two last poses: the one that was there and buffer's.
        if (blend)
        {
            PushBlendCoef(dstStreamIndex, coef);
            PushBlendCommand(dstStreamIndex, 2);
        }
    }
}

} // namespace AnimTree
} // namespace Anim
