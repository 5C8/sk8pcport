// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimTree::BlendSpace: the animation tree node that blends the clips of a blend space by
/// the barycentric coordinates of its attributes in the volume (simplex) that contains them.

#include "blendspace.h"

#include "animationevalparams.h"
#include "animproperty.h"
#include "attribute.h"
#include "blendposebuffer.h"
#include "clip.h"
#include "anim/animtree/settableatt.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "xcore/containers/xcontainer_common.h"
#include "EASTL/fixed_map.h"
#include "rw/math/vpu/quaternion.h"
#include "rw/math/vpu/vector3.h"
#include "anim/animdebugdumper.h"
#include "anim/shared/animformats.h"
#include "anim/shared/ls.h"
#include "debug/debugoverlay.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"

static cVarBoolRef cv_EnableBlendspacePrint("Animation", "cv_EnableBlendspacePrint", "Enable blendspace print info", false, NULL);

namespace Anim {
namespace AnimTree {

namespace {

enum
{
    /// Attribute status flags that accept an attribute whatever its status (Clip::GetAttributeStatus).
    kAllAttributeFlags = 15,
    /// Attribute::mType of a blended attribute that one of the clips lacks: it is dropped.
    kDroppedAttributeType = 0xFF,
    /// Bytes of the scratch vector stack of a blend space.
    kVectorStackSize = 200,
    /// Bytes of the scratch vector stack of Projection.
    kProjectionStackSize = 50,
    /// Coordinates Projection can keep.
    kMaxProjectionCoords = 10
};

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

} // namespace

/**
  \brief Creates an empty blend space (Init gives it its data).
*/
// 0x82846B00
BlendSpace::BlendSpace()
: mCurrentVolumeSet(NULL),
  mCurrentVolume(NULL),
  mAnimProperties(NULL),
  mClips(NULL),
  mTime(0.0f)
{
}

/**
  \brief Sets the blend space's data: the first volume of its first volume set is current, the
         attribute point is the origin and the first clip has all the weight. Allocates the
         scratch vectors, the clip table and the clips' animation properties.
  \param hdr  The blend space's database item (HT_BLENDSPACE).
*/
// 0x82846B40
void BlendSpace::Init(Anim::DataHeaderSt *hdr)
{
    mHeader = hdr;
    mBSD = static_cast<const BlendSpaceData *>(hdr->GetData());
    mCurrentVolumeSet = mBSD->GetVolumeSet(0);
    mCurrentVolume = mCurrentVolumeSet->GetVolume(0);
    mVectorStack = new (kMemCategory_Anim, "AnimTree::BlendSpace::mVectorStack", EA::Allocator::MEM_PERM) NVectorStack(kVectorStackSize);

    // The attributes and the weights have one coordinate more than the dimensions (homogeneous).
    const unsigned int nbCoords = mBSD->GetMaxNbDimensions() + 1;
    mAttributes = mVectorStack->PushNVector(nbCoords);
    (*mAttributes)[mCurrentVolumeSet->GetNbDimensions()] = 1.0f;
    mBlendcoefs = mVectorStack->PushNVector(nbCoords);
    (*mBlendcoefs)[0] = 1.0f;

    mClips = new (kMemCategory_Anim, "AnimTree::BlendSpace::mClips", EA::Allocator::MEM_PERM) Clip *[mBSD->GetNbAnimations()];
    mAnimProperties = new (kMemCategory_Anim, "AnimTree::BlendSpace::mAnimProperties", EA::Allocator::MEM_PERM) AnimProperty[mCurrentVolumeSet->GetNbDimensions() + 1];
}

/**
  \brief Frees the scratch vectors, the clip table and the animation properties.
*/
// 0x82846E88
BlendSpace::~BlendSpace()
{
    if (mVectorStack != NULL)
        delete mVectorStack;
    if (mClips != NULL)
        delete[] mClips;
    if (mAnimProperties != NULL)
        delete[] mAnimProperties;
}

/**
  \brief Collects the vertices of a volume whose coordinates are not negative (an unfinished
         projection: result is not written).
  \param vol     The volume.
  \param coords  Barycentric coordinates in the volume.
  \param result  Not used.
*/
// 0x82846F38
void BlendSpace::Projection(const Anim::BlendSpaceVolumeData_ *vol, const Anim::NVector *coords, Anim::NVector *result)
{
    unsigned int i = 0;
    int nbPositiveCoords = 0;
    const NMatrix *matrix = vol->GetMatrix();
    const int nbCoords = coords->GetNbCoords() - 1;
    NVectorStack vstack(kProjectionStackSize);
    NVector *positiveVertices[kMaxProjectionCoords];

    for (; (int)i < nbCoords; ++i)
    {
        if ((*coords)[i] >= -0.0001f)
        {
            NVector *vertex = vstack.PushNVector(nbCoords);
            positiveVertices[nbPositiveCoords++] = vertex;
            vertex->Set(matrix->GetVector(i));
        }
    }
#line 84
    XCORE_ASSERT(nbPositiveCoords > 0);
}

/**
  \brief Computes the barycentric coordinates of the attribute point in a volume: per face, its
         distance to the face (along the face normal) relative to the opposite vertex's height.
  \param vol          The volume.
  \param mAttributes  The attribute point.
  \param coords       Receives the coordinates.
  \param temp         Scratch vector of the attribute point's size.
  \return             Whether the point is inside the volume (every coordinate positive).
*/
// 0x82852A10
bool BlendSpace::SolveVolume(const Anim::BlendSpaceVolumeData_ *vol, Anim::NVector *mAttributes, Anim::NVector *coords, Anim::NVector *temp)
{
#line 91
    PROFILE_SCOPE(SolveVolume);

    const int nbCoords = mAttributes->GetNbCoords();
    const NMatrix *matrix = vol->GetMatrix();
    bool inside = true;
    const float *heights = vol->GetHeights();
    const NVector *normal = vol->GetNormals();

    for (int i = 0; i < nbCoords; ++i)
    {
        // The point relative to a vertex of face i (the next vertex), along the face's normal.
        *temp = *mAttributes;
        temp->Sub(matrix->GetVector((i + 1) % nbCoords));
        const float coord = temp->Dot(normal) * heights[i];
        if (coord <= 0.0f)
            inside = false;
        (*coords)[i] = coord;

        // The normals are packed: a coordinate count, then nbCoords - 1 coordinates.
        normal = reinterpret_cast<const NVector *>(reinterpret_cast<const char *>(normal) + nbCoords * sizeof(float));
    }
    return inside;
}

/**
  \brief Finds the volume of the current volume set that contains the attribute point and sets
         the clips' weights to its barycentric coordinates. When no volume contains it, the point
         is projected onto every volume and the closest projection is used. The weights are
         clamped to [0, 1] and normalized; on a volume change the new clips take the phase of the
         old volume's first clip.
*/
// 0x8285F4A0
void BlendSpace::UpdateParametrisation()
{
#line 130
    PROFILE_FUNCTION();
#line 132
    PROFILE_SCOPE(BlendSpaceUpdateParam);
    XCORE_ASSERT(mCurrentVolumeSet);

    bool found = false;
    bool projected = false;
    const unsigned int nbDimensions = mCurrentVolumeSet->GetNbDimensions();
    float bestDistance = 10000.0f;
    const unsigned int nbVolumes = mCurrentVolumeSet->GetNbVolumes();
    const unsigned int nbCoords = nbDimensions + 1;
    NVector *coords = mVectorStack->PushNVector(nbCoords);
    const BlendSpaceVolumeData_ *volume = mCurrentVolumeSet->GetVolume(0);
    const BlendSpaceVolumeData_ *bestVolume = NULL;
    NVector *bestPoint = mVectorStack->PushNVector(nbDimensions);
    NVector *point = mVectorStack->PushNVector(nbDimensions);
    NVector *vertex = mVectorStack->PushNVector(nbDimensions);
    int nbVolumesFound = 0;
    unsigned int volumeIndex = 0;

    do
    {
        if (volumeIndex >= nbVolumes)
            break;

        const NMatrix *matrix = volume->GetMatrix();
        if (SolveVolume(volume, mAttributes, coords, point))
        {
            ++nbVolumesFound;
            found = true;
            bestVolume = volume;
            *mBlendcoefs = *coords;
            projected = false;
        }
        else if (!found)
        {
            // Outside so far: the point's projection onto this volume, from the clamped and
            // normalized coordinates; the closest projection wins.
            coords->Projection();
            point->SetZero();
            for (unsigned int i = 0; i < nbCoords; ++i)
            {
                vertex->Set(matrix->GetVector(i));
                vertex->Mult((*coords)[i]);
                point->Add(vertex);
            }

            float distance = 0.0f;
            for (unsigned int i = 0; i < nbDimensions; ++i)
            {
                const float delta = (*point)[i] - (*mAttributes)[i];
                distance += delta * delta;
            }

            if (distance < bestDistance)
            {
                bestVolume = volume;
                *bestPoint = *point;
                projected = true;
                bestDistance = distance;
                *mBlendcoefs = *coords;
            }
        }

        ++volumeIndex;
        volume = volume->GetNext();
    }
    while (!found);

    if (projected && cv_EnableBlendspacePrint)
        TheDebugOverlay::Get().DrawText2DOutlined(500, 500, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "PROJECTING");

    mVectorStack->PopNVector(nbDimensions);
    mVectorStack->PopNVector(nbDimensions);

    float sum = 0.0f;
    for (unsigned int i = 0; i < nbCoords; ++i)
    {
        if ((*mBlendcoefs)[i] > 1.0f)
            (*mBlendcoefs)[i] = 1.0f;
        else if ((*mBlendcoefs)[i] < 0.0f)
            (*mBlendcoefs)[i] = 0.0f;
        sum += (*mBlendcoefs)[i];
    }
    for (unsigned int i = 0; i < nbCoords; ++i)
        (*mBlendcoefs)[i] = 1.0f / sum * (*mBlendcoefs)[i];

    mVectorStack->PopNVector(nbDimensions);

    if (bestVolume != NULL && bestVolume != mCurrentVolume)
    {
        // The clips of the new volume continue at the phase of the old volume's first clip.
        Clip *oldClip = mClips[mCurrentVolume->GetAnimIndexes()[0]];
        const float phase = oldClip->GetTime() / oldClip->GetLength();
        for (unsigned int i = 0; i < nbCoords; ++i)
        {
            Clip *clip = mClips[bestVolume->GetAnimIndexes()[i]];
            clip->SetTime(clip->GetLength() * phase);
        }
        mCurrentVolume = bestVolume;
    }

    mVectorStack->PopNVector(nbCoords);

    if (cv_EnableBlendspacePrint && bestVolume != NULL)
    {
        if (nbVolumesFound > 1)
            TheDebugOverlay::Get().DrawText2DPersistent(500, 520, xcore::tRGBA::kWhite, true, 20, "%d Volumes found!", nbVolumesFound);
        TheDebugOverlay::Get().DrawText2DOutlined(500, 520, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "Current Volume");

        int y = 540;
        for (unsigned int i = 0; i <= nbDimensions; ++i, y += 20)
        {
            const unsigned int animIndex = bestVolume->GetAnimIndexes()[i];
            char animName[37];
            mBSD->GetAnimationNames()[animIndex].ToUpperString(animName);
            TheDebugOverlay::Get().DrawText2DOutlined(500, y, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, "%d %f %s", animIndex, (*mBlendcoefs)[i], animName);
        }
    }
}

/**
  \brief Looks for a volume set by name (the set found is not used: the current set stays).
  \param volumeSetName  The volume set's name.
*/
// 0x82860350
void BlendSpace::SetVolumeSet(const Util::FastString<36> &volumeSetName)
{
    if (volumeSetName == mCurrentVolumeSet->GetName())
        return;

    unsigned int volumeSetIndex = 0;
    bool found = false;
    const unsigned int nbVolumeSets = mBSD->GetNbVolumeSets();
    const BlendSpaceVolumeSetData_ *volumeSet = mBSD->GetVolumeSet(0);
    while (volumeSetIndex < nbVolumeSets)
    {
        if (found)
            break;
        if (volumeSet->GetName() == volumeSetName)
            found = true;
        else
            ++volumeSetIndex;
        volumeSet = volumeSet->GetNext();
    }
}

/**
  \brief Sets the clip that plays an animation of the blend space.
  \param clipIdx  The animation's index in the blend space.
  \param clip     The clip.
*/
// 0x8283F270
void BlendSpace::SetClip(unsigned int clipIdx, Clip *clip)
{
#line 339
    XCORE_ASSERT(mClips);
    XCORE_ASSERT(clipIdx < mBSD->GetNbAnimations());
    mClips[clipIdx] = clip;
}

/**
  \brief Evaluates the clips of the current volume and blends them by their weights.
  \param params  The evaluation parameters.
  \param doEval  Not used: the clips are always evaluated.
*/
// 0x82852C60
void BlendSpace::Eval(const tAnimationEvalParams &params, bool doEval)
{
#line 354
    PROFILE_FUNCTION();
#line 356
    PROFILE_SCOPE(BlendSpaceEval);

    const unsigned int nbDimensions = mCurrentVolumeSet->GetNbDimensions();
    const unsigned int *animIndexes = mCurrentVolume->GetAnimIndexes();
    for (unsigned int i = 0; i <= nbDimensions; ++i)
        mClips[animIndexes[i]]->Eval(params, true);
    params.ACS->NBlend(&(*mBlendcoefs)[0], nbDimensions + 1);
}

/**
  \brief Pushes the blend poses of the clips of the current volume, then their weights and the
         blend command.
  \param buffer  The blend pose buffer.
*/
// 0x8283F308
void BlendSpace::EvalBlendPose(BlendPoseBuffer &buffer)
{
    const int nbClips = mCurrentVolumeSet->GetNbDimensions() + 1;
    const unsigned int *animIndexes = mCurrentVolume->GetAnimIndexes();
    for (int i = 0; i < nbClips; ++i)
        mClips[animIndexes[i]]->EvalBlendPose(buffer);
    for (int i = 0; i < nbClips; ++i)
        buffer.PushBlendCoefAllStreams((*mBlendcoefs)[i]);
    buffer.PushBlendCommandAllStreams(nbClips);
}

/**
  \brief Takes the values of the attributes named like the dimensions as the attribute point,
         then updates the weights.
  \param atts  The attributes set this frame (not normalized).
  \return      true.
*/
// 0x82860590
bool BlendSpace::SetAttributes(const SettableAtts &atts)
{
    const unsigned int nbDimensions = mCurrentVolumeSet->GetNbDimensions();
    const Util::FastString<30> *dimensionNames = mCurrentVolumeSet->GetDimensionNames();
    for (SettableAtts::const_iterator it = atts.begin(), end = atts.end(); it != end; ++it)
    {
#line 400
        XCORE_ASSERT(!it->mIsNorm);
        for (unsigned int dimension = 0; dimension < nbDimensions; ++dimension)
        {
            if (it->mAttr.GetName() == dimensionNames[dimension])
                (*mAttributes)[dimension] = it->mAttr.AsReal();
        }
    }
    UpdateParametrisation();
    return true;
}

/**
  \brief Appends the attributes all the clips of the current volume have, blended by the weights.
  \param attributes  The list to append to.
  \param f           Status flags for the attributes (Clip::GetAttributes).
*/
// 0x82878DC0
void BlendSpace::GetAttributes(Attributes &attributes, unsigned char f) const
{
    const unsigned int nbDimensions = mCurrentVolumeSet->GetNbDimensions();
    const unsigned int *animIndexes = mCurrentVolume->GetAnimIndexes();

    Attributes blended;
    mClips[animIndexes[0]]->GetAttributes(blended, f);
    // The clips only add to their own lists: the end of the blended list stays.
    const Attributes::iterator blendedEnd = blended.end();
    for (Attributes::iterator it = blended.begin(); it != blendedEnd; ++it)
        it->MultBy((*mBlendcoefs)[0]);

    Attributes clipAttributes;
    for (unsigned int i = 1; i <= nbDimensions; ++i)
    {
        clipAttributes.clear();
        mClips[animIndexes[i]]->GetAttributes(clipAttributes, f);

        // Both lists are sorted by name: walk them together.
        Attributes::iterator clipIt = clipAttributes.begin();
        const Attributes::iterator clipEnd = clipAttributes.end();
        for (Attributes::iterator it = blended.begin(); it != blendedEnd; ++it)
        {
            if ((unsigned char)it->GetType() == kDroppedAttributeType)
                continue;

            bool atEnd = false;
            while (clipIt->GetName() < it->GetName() && !atEnd)
            {
                if (++clipIt == clipEnd)
                    atEnd = true;
            }

            if (it->GetName() == clipIt->GetName())
                it->MultAdd(*clipIt, (*mBlendcoefs)[i]);
            else
                it->SetType((char)kDroppedAttributeType);
        }
    }

    for (Attributes::iterator it = blended.begin(); it != blendedEnd; ++it)
    {
        if ((unsigned char)it->GetType() != kDroppedAttributeType)
            attributes.push_back(*it);
    }
}

/**
  \brief Finds an attribute and blends it over the clips by their weights.
  \param attName    The attribute name.
  \param attribute  Receives the attribute.
  \param f          Status flags for the first clip's attribute (Clip::GetAttribute).
  \return           Whether the first clip has the attribute (every clip must have it).
*/
// 0x82852DA0
bool BlendSpace::GetAttribute(const Util::FastString<30> &attName, Attribute &attribute, unsigned char f) const
{
    Attribute attrTemp;
    if (mClips[0]->GetAttribute(attName, attribute, f))
    {
        attribute.MultBy((*mBlendcoefs)[0]);
        for (unsigned int i = 1; i <= mCurrentVolumeSet->GetNbDimensions(); ++i)
        {
            bool found = mClips[i]->GetAttribute(attName, attrTemp, kAllAttributeFlags);
#line 495
            XCORE_ASSERT_MSG(found, "Blendspace clip: all the clip should have the attributes in phase");
            if (!found)
                return false;
            attribute.MultAdd(attrTemp, (*mBlendcoefs)[i]);
        }
        return true;
    }
    return false;
}

/**
  \brief The blend of the lengths of the current volume's clips by their weights.
*/
// 0x8283F428
float BlendSpace::GetLength() const
{
    float length = 0.0f;
    const unsigned int *animIndexes = mCurrentVolume->GetAnimIndexes();
    const unsigned int nbDimensions = mCurrentVolumeSet->GetNbDimensions();
    for (unsigned int i = 0; i <= nbDimensions; ++i)
        length += mClips[animIndexes[i]]->GetLength() * (*mBlendcoefs)[i];
    return length;
}

/**
  \brief Advances the clips of the current volume, each by dt scaled by its share of the blended
         length so that they stay at the same phase; reports the first clip's expiry scaled to the
         blended length.
  \param dt        Elapsed time in seconds.
  \param animProp  Receives whether the first clip expired or looped, and when.
*/
// 0x828470F0
void BlendSpace::AddTime(float dt, AnimProperty *animProp)
{
    float length = 0.0f;
    const unsigned int nbClips = mCurrentVolumeSet->GetNbDimensions() + 1;
    const unsigned int *animIndexes = mCurrentVolume->GetAnimIndexes();
    NVector *clipLengths = mVectorStack->PushNVector(nbClips);

    for (unsigned int i = 0; i < nbClips; ++i)
    {
        const float clipLength = mClips[animIndexes[i]]->GetLength();
        (*clipLengths)[i] = clipLength;
        length += (*mBlendcoefs)[i] * clipLength;
        // Only the first clip's properties are reset.
        mAnimProperties->Reset();
    }
    for (unsigned int i = 0; i < nbClips; ++i)
    {
        const float share = rw::math::fpu::Clamp(1.0f / length * (*clipLengths)[i], 0.0f, 1.0f);
        mClips[animIndexes[i]]->AddTime(share * dt, &mAnimProperties[i]);
    }

    const float scale = length / (*clipLengths)[0];
    animProp->mHasExpiredOrLooped = mAnimProperties->mHasExpiredOrLooped;
    animProp->mTimeToExpireOrLoop = mAnimProperties->mTimeToExpireOrLoop * scale;
    animProp->mHasExpiredOrLoopedByTime = mAnimProperties->mHasExpiredOrLoopedByTime * scale;
    mTime = mClips[animIndexes[0]]->GetTime() * scale;
    mVectorStack->PopNVector(nbClips);
}

/**
  \brief Writes the blend space's name, its attribute point, then each clip of the current volume
         with its weight (the clips at the lite dump level).
  \param indentLevel  Indentation of the lines.
  \param dumper       The dumper.
*/
// 0x82860760
void BlendSpace::DebugDump(int indentLevel, Anim::cAnimDebugDumper &dumper) const
{
    const unsigned int nbDimensions = mCurrentVolumeSet->GetNbDimensions();
    char blendSpaceName[37];
    mHeader->GetName().ToUpperString(blendSpaceName);
    dumper.DrawText(indentLevel, "BlendSpace: %s ", blendSpaceName);

    const Util::FastString<30> *dimensionNames = mCurrentVolumeSet->GetDimensionNames();
    for (unsigned int i = 0; i < nbDimensions; ++i)
    {
        char dimensionName[31];
        dimensionNames[i].ToUpperString(dimensionName);
        dumper.DrawText(indentLevel + 1, "Dimension: %s %f", dimensionName, (*mAttributes)[i]);
    }

    const unsigned int *animIndexes = mCurrentVolume->GetAnimIndexes();
    for (unsigned int i = 0; i <= nbDimensions; ++i)
    {
        Clip *clip = mClips[animIndexes[i]];
        dumper.DrawText(indentLevel + 2, "Contribution: %f", (*mBlendcoefs)[i]);
        dumper.PushDumpLevel(Anim::cAnimDebugDumper::eAnimDebugDumpLevel_Lite);
        clip->DebugDump(indentLevel + 3, dumper);
        dumper.PopDumpLevel();
    }

    ++dumper.GetSummary().blendSpaces;
    ++dumper.GetSummary().total;
}

// 0x8283F510
float BlendSpace::GetTime() const
{
    return mTime;
}

/**
  \brief Moves the clips of the current volume to the phase of time in the blended length (the
         blend space's own time is not changed).
  \param time  The time in seconds.
*/
// 0x8283F520
void BlendSpace::SetTime(float time)
{
    const unsigned int *animIndexes = mCurrentVolume->GetAnimIndexes();
    const unsigned int nbDimensions = mCurrentVolumeSet->GetNbDimensions();
    const float phase = time / GetLength();
    for (unsigned int i = 0; i <= nbDimensions; ++i)
    {
        Clip *clip = mClips[animIndexes[i]];
        clip->SetTime(clip->GetLength() * phase);
    }
}

/**
  \brief Sets the speed of every clip of the blend space.
  \param speed  Play speed.
*/
// 0x8283F5E0
void BlendSpace::SetSpeed(float speed)
{
    const unsigned int nbAnimations = mBSD->GetNbAnimations();
    for (unsigned int i = 0; i < nbAnimations; ++i)
        mClips[i]->SetSpeed(speed);
}

} // namespace AnimTree
} // namespace Anim
