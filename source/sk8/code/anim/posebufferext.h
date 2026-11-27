// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::PoseBufferExt<T>: a pose buffer, one T per bone of an animation hierarchy.

#ifndef ANIM_POSEBUFFEREXT_H
#define ANIM_POSEBUFFEREXT_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/animformats.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/memory/memcategories.h"
#include "anim/rawcurve.h"
namespace xcore {

class MemCategoryID;

} // namespace xcore

namespace Anim {

/**
  \brief A pose buffer of an animation hierarchy: one T per bone, allocated by Init from the
         animation memory category and freed by Clear or the destructor. The binary has it for
         AnimCmdSys::SQTExt, rw::math::vpu::Matrix44 and rw::math::vpu::Matrix44Affine.
*/
template <typename T>
class PoseBufferExt
{
    const HierarchyData *mHir;
    T *mPoseBuffer;

public:
    // 0x82840928: <Matrix44Affine> (0x828409E8 <SQTExt>, 0x82DF2F30 <Matrix44>)
    PoseBufferExt()
        : mPoseBuffer(NULL)
    {
    }

    // 0x82840938: <Matrix44Affine> (0x828409F8 <SQTExt>, 0x82DF2F40 <Matrix44>)
    ~PoseBufferExt()
    {
        if (mPoseBuffer != NULL)
            delete[] mPoseBuffer;
    }

    /**
      \brief Allocates the buffer for a hierarchy, one T per bone (not initialized).
      \param h         The hierarchy; kept for GetHierarchy and OverrideWith.
      \param memFlags  Allocation flags (EA::Allocator::MEM_PERM or MEM_TEMP).
    */
    // 0x82848DE0: <Matrix44Affine> (0x828495A0 <SQTExt>, 0x82DF37D8 <Matrix44>)
    void Init(const HierarchyData *h, unsigned int memFlags)
    {
        mHir = h;
        mPoseBuffer = new (kMemCategory_Anim, "PoseBuffer", memFlags) T[h->mNbBones];
    }

    /// Frees the buffer.
    // 0x82840958: <Matrix44Affine>
    void Clear()
    {
        if (mPoseBuffer != NULL)
            delete[] mPoseBuffer;
        mPoseBuffer = NULL;
    }

    // 0x828409A8: <Matrix44Affine> (0x82A3D0C8 <SQTExt>, 0x82DF2F60 <Matrix44>)
    T *GetBuffer()
    {
        return mPoseBuffer;
    }

    // 0x82DF2F20: <Matrix44Affine> (0x82DF2F80 <SQTExt>, 0x82E0B1B0 <Matrix44>)
    const T *GetBuffer() const
    {
        return mPoseBuffer;
    }

    unsigned int GetNbBones() const;

    T &operator[](int);

    // 0x82D8D118: <Matrix44Affine> (0x82CAE700 <Matrix44>)
    const T &operator[](int index) const
    {
        return mPoseBuffer[index];
    }

    // 0x82DF2F70: <Matrix44> (0x82DF2F90 <SQTExt>)
    const HierarchyData *GetHierarchy() const
    {
        return mHir;
    }

    /**
      \brief Copies the bones of every part of p's hierarchy that this hierarchy also has (by part
             name) from p's buffer into this one; other bones keep their values.
      \param p  A pose buffer, usually of another hierarchy.
    */
    // 0x82E17918: <SQTExt>
    void OverrideWith(const PoseBufferExt<T> &p)
    {
        const HierarchyData *hir = p.GetHierarchy();
        const T *poseBuffer = p.GetBuffer();
        for (unsigned int part = 0; part < hir->GetNbParts(); ++part)
        {
            unsigned int partIndex;
            if (GetHierarchy()->GetPartIndex(hir->GetPartName(part), partIndex))
            {
                rw::core::stdc::MemCopy(&GetBuffer()[GetHierarchy()->GetPartOffset(partIndex)], &poseBuffer[hir->GetPartOffset(part)],
                                        hir->GetNbPartBones(part) * sizeof(T));
            }
        }
    }

    void OverrideWith(const T *, const Util::FastString<36> &);

    T *GetPartBuffer(const Util::FastString<36> &);
};

} // namespace Anim

#endif // ANIM_POSEBUFFEREXT_H
