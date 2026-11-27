// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Anim::AnimTree::Attribute, a timed, named animation attribute value (float, vector or contact), and
/// Attributes, a short list of them that two lists can be blended into.

#ifndef ANIM_ANIMTREE_ATTRIBUTE_H
#define ANIM_ANIMTREE_ATTRIBUTE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_vector.h"
#include "anim/posebufferext.h"
#include "EASTL/fixed_vector.h"
#include "entity/iskatermotiongraph.h"
#include "rw/math/vpu/matrix44affine.h"
#include "anim/shared/animformats.h"
#include "rw/math/vpu/detail/vector3_operation_inline.h"
#include "EASTL/internal/fixed_pool.h"
#include "xcore/containers/xcontainer_common.h"
#include "xcore/impl/assert.h"
#include "rw/core/xml/xml.h"            // rw::core::xml::Attribute, which files including this header use

// Attribute::ListOfAttributeTypes only names this type list (the PDB has no definition of it).
namespace Typelists {

class NullType;

template <class T, class U>
struct Typelist;

} // namespace Typelists

namespace Anim {
namespace AnimTree {

/// The value types of an Attribute (Attribute::mType, from AttributeHeader_::mAttributeType). ATT_REAL and
/// ATT_CONTACT are the original names (assert strings in skateranimshared.cpp and MotionGraphConditions.cpp);
/// the names of 1 and 2 are not in the binary.
enum
{
    ATT_REAL = 0,           ///< float (AttributeReal)
    ATT_VECTOR = 1,         ///< rw::math::vpu::Vector3 (AttributeVec)
    ATT_UNSUPPORTED = 2,    ///< not handled at run time (Init asserts)
    ATT_CONTACT = 3         ///< Anim::ContactAttr (AttributeContact)
};

/// Bits of Attribute::mFlags (the status the attribute was initialized with).
enum
{
    /// No time range: the begin and end times are -1 and are neither scaled nor blended.
    kAttributeFlagNoTimeRange = 2,
    /// The flags of an attribute made from a value rather than read from an animation.
    kAttributeFlagsDefault = 6
};

/// A timed, named animation attribute: a float, vector or contact value (mType) in mAttrBuffer, the
/// begin and end times it spans in its animation, and its flags.
class Attribute
{
    typedef unsigned char Flags;
    typedef Typelists::Typelist<float,Typelists::Typelist<rw::math::vpu::Vector3,Typelists::Typelist<Anim::ContactAttr,Typelists::NullType> > > ListOfAttributeTypes;
    // Holds a value of one of ListOfAttributeTypes; 16-byte aligned for the Vector3 (the PDB size is 64).
    __declspec(align(16)) char mAttrBuffer[24];
    float mBeginTime;
    float mEndTime;
    Util::FastString<30> mName;
    unsigned char mFlags;
    char mType;

public:
    // 0x82850C18
    Attribute()
        : mBeginTime(-1.0f),
          mEndTime(-1.0f)
    {
        AsReal() = 0.0f;
        mFlags = kAttributeFlagsDefault;
        mType = ATT_REAL;
    }

    // 0x82850C98
    Attribute(const Util::FastString<30> &name, float value)
        : mBeginTime(-1.0f),
          mEndTime(-1.0f),
          mName(name)
    {
        AsReal() = value;
        mFlags = kAttributeFlagsDefault;
        mType = ATT_REAL;
    }

    Attribute(const Anim::AttributeHeader_ *attr, float time, float length, unsigned char status);

    // 0x82863A88
    Attribute(const Attribute &rhs)
    {
        *this = rhs;
    }

    Attribute &operator=(const Attribute &rhs);

    void Init(const Anim::AttributeHeader_ *attr, float time, float length, unsigned char flags);

    void SetMultBy(const Attribute &, float);

    void MultBy(float coef);

    void MultAdd(const Attribute &rhs, float coef);

    void Mirror(const Anim::HierarchyData *hir);

    // 0x8283C418
    const Util::FastString<30> &GetName() const
    {
        return mName;
    }

    // 0x8283C428
    char GetType() const
    {
        return mType;
    }

    // 0x8302F308
    float GetBeginTime() const
    {
        return mBeginTime;
    }

    float GetEndTime() const;

    void GetRange(float &, float &) const;

    // 0x82D8BF78
    unsigned char GetFlags() const
    {
        return mFlags;
    }

    // 0x8283C438
    void SetType(char t)
    {
        mType = t;
    }

    // 0x8283C448
    float &AsReal()
    {
        return *reinterpret_cast<float *>(mAttrBuffer);
    }

    // 0x8283C450
    rw::math::vpu::Vector3 &AsVector()
    {
        return *reinterpret_cast<rw::math::vpu::Vector3 *>(mAttrBuffer);
    }

    // 0x8283C458
    Anim::ContactAttr &AsContact()
    {
        return *reinterpret_cast<Anim::ContactAttr *>(mAttrBuffer);
    }

    // 0x8283C460
    const float &AsReal() const
    {
        return *reinterpret_cast<const float *>(mAttrBuffer);
    }

    // 0x8283C468
    const rw::math::vpu::Vector3 &AsVector() const
    {
        return *reinterpret_cast<const rw::math::vpu::Vector3 *>(mAttrBuffer);
    }

    // 0x8283C470
    const Anim::ContactAttr &AsContact() const
    {
        return *reinterpret_cast<const Anim::ContactAttr *>(mAttrBuffer);
    }
};

/// A list of up to 8 attributes, sorted by name.
class Attributes : public xcore::xfixed_vector<Attribute,8,2,0,0 SK8_MOD_offboard(+ 1)>  // MOD(offboard): HC4 overflow to the heap past 8 (OffBoard clips carry up to 19 attributes)
{
public:
    /**
      \brief Appends to this list the blend of the attributes atts1 and atts2 have in common: each
             attribute of atts1 whose name atts2 also has is scaled by 1 - coef, gets atts2's value
             added with weight coef, and is appended. Both lists must be sorted by name.
      \param atts1  The first list; its common attributes are blended in place.
      \param atts2  The second list.
      \param coef   The weight of atts2's values (0 keeps atts1's).
    */
    // 0x82878570
    void Blend(Attributes &atts1, const Attributes &atts2, float coef)
    {
        iterator it1 = atts1.begin();
        iterator end1 = atts1.end();
        const_iterator it2 = atts2.begin();
        const_iterator end2 = atts2.end();

        for (; it1 != end1; ++it1)
        {
            if (it2 == end2)
                break;

            // Skip the attributes of atts2 that sort before this one.
            Util::FastString<30> name = it1->GetName();
            Util::FastString<30> otherName = it2->GetName();
            bool atEnd = false;

            while (otherName < name && !atEnd)
            {
                ++it2;
                if (it2 != end2)
                    otherName = it2->GetName();
                else
                    atEnd = true;
            }

            if (name == otherName)
            {
                it1->MultBy(1.0f - coef);
                it1->MultAdd(*it2, coef);
                push_back(*it1);
            }
        }
    }
};

/**
  \brief Scales the attribute by coef: its value, and its times unless it has no time range.
  \param coef  The scale.
*/
// 0x82842C38
inline void Attribute::MultBy(float coef)
{
    mBeginTime = (mFlags & kAttributeFlagNoTimeRange) ? -1.0f : mBeginTime * coef;
    mEndTime = (mFlags & kAttributeFlagNoTimeRange) ? -1.0f : mEndTime * coef;

    switch (mType)
    {
        case ATT_REAL:
            AsReal() *= coef;
            break;
        case ATT_VECTOR:
            AsVector() = rw::math::vpu::Mult(AsVector(), coef);
            break;
        case ATT_CONTACT:
            AsContact().mInContact = coef * AsContact().mInContact;
            break;
    }
}

/**
  \brief Adds rhs scaled by coef to the attribute: its value, and its times unless it has no time
         range. Both attributes must have the same type.
  \param rhs   The attribute added.
  \param coef  The weight of rhs.
*/
// 0x82842D18
inline void Attribute::MultAdd(const Attribute &rhs, float coef)
{
    mBeginTime += (mFlags & kAttributeFlagNoTimeRange) ? 0.0f : rhs.mBeginTime * coef;
    mEndTime += (mFlags & kAttributeFlagNoTimeRange) ? 0.0f : rhs.mEndTime * coef;
#line 193
    XCORE_ASSERT(mType == rhs.GetType());

    switch (mType)
    {
        case ATT_REAL:
            AsReal() += rhs.AsReal() * coef;
            break;
        case ATT_VECTOR:
            AsVector() += rw::math::vpu::Mult(rhs.AsVector(), coef);
            break;
        case ATT_CONTACT:
            AsContact().mInContact += rhs.AsContact().mInContact * coef;
            break;
    }
}

/**
  \brief Sets the attribute from an animation's attribute data.
  \param attr    The attribute in the animation data.
  \param time    Not used.
  \param length  The animation's length: attr's begin and end times are fractions of it.
  \param flags   The flags (kAttributeFlagNoTimeRange: no begin and end times).
*/
// 0x82850D48
inline void Attribute::Init(const Anim::AttributeHeader_ *attr, float time, float length, unsigned char flags)
{
    mName = attr->GetName();
    mType = attr->GetType();
    mFlags = flags;
    mBeginTime = (flags & kAttributeFlagNoTimeRange) ? -1.0f : attr->GetBeginTime() * length;
    mEndTime = (flags & kAttributeFlagNoTimeRange) ? -1.0f : attr->GetEndTime() * length;

    switch (mType)
    {
        case ATT_REAL:
            static_cast<const Anim::AttributeReal *>(attr->GetData())->GetValue(AsReal());
            break;
        case ATT_VECTOR:
            static_cast<const Anim::AttributeVec *>(attr->GetData())->GetValue(AsVector());
            break;
        case ATT_CONTACT:
            static_cast<const Anim::AttributeContact *>(attr->GetData())->GetValue(AsContact());
            break;
        case ATT_UNSUPPORTED:
#line 240
            XCORE_ASSERT(0);
            break;
        default:
#line 248
            XCORE_ASSERT_MSG(false, "Anim::Attribute: Trying to initialize an attribute with an unknown type");
            break;
    }
}

// 0x82850F80
inline Attribute::Attribute(const Anim::AttributeHeader_ *attr, float time, float length, unsigned char status)
{
    Init(attr, time, length, status);
}

/**
  \brief Mirrors the attribute (left and right swapped): a vector's x is negated, a contact moves to
         the mirror bone of hir; floats are unchanged.
  \param hir  The hierarchy giving the mirror bones.
*/
// 0x82851008
inline void Attribute::Mirror(const Anim::HierarchyData *hir)
{
    switch (mType)
    {
        case ATT_REAL:
        case ATT_UNSUPPORTED:
            break;
        case ATT_VECTOR:
            AsVector().SetX(-AsVector().GetX());
            break;
        case ATT_CONTACT:
            AsContact().mBoneInContact = hir->GetName(hir->GetMirror(hir->GetBone(AsContact().mBoneInContact)));
            break;
        default:
#line 281
            XCORE_ASSERT_MSG(false, "Anim::Attribute: trying to mirror an attribute of unknown type");
            break;
    }
}

// 0x828590E8
inline Attribute &Attribute::operator=(const Attribute &rhs)
{
    mType = rhs.mType;
    mName = rhs.mName;
    mBeginTime = rhs.mBeginTime;
    mEndTime = rhs.mEndTime;
    mFlags = rhs.mFlags;

    switch (mType)
    {
        case ATT_REAL:
            AsReal() = rhs.AsReal();
            break;
        case ATT_VECTOR:
            AsVector() = rhs.AsVector();
            break;
        case ATT_CONTACT:
            AsContact() = rhs.AsContact();
            break;
    }

    return *this;
}

} // namespace AnimTree
} // namespace Anim

#endif // ANIM_ANIMTREE_ATTRIBUTE_H
