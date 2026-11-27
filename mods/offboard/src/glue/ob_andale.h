// glue/ob_andale.h - the sk83 Andale::Attribute the physics port copies read (decomp support/guest_ea/andale/
// andaleattribute.h), bound to Skate 1's Anim::AnimTree::Attribute (same 0x40-byte layout and field order: value buffer,
// begin / end time, name, flags, type). A view: no member is added, so a pointer into Skate 1's AnimOutPhysInAtts array
// is walked as-is.
#pragma once

#include "anim/animtree/attribute.h"
#include "anim/shared/animformats.h"

namespace Andale {

typedef ::Anim::ContactAttr ContactAttr;

struct Attribute : public ::Anim::AnimTree::Attribute
{
    enum AttributeType
    {
        ATT_REAL = ::Anim::AnimTree::ATT_REAL,
        ATT_VECTOR = ::Anim::AnimTree::ATT_VECTOR,
        ATT_UNSUPPORTED = ::Anim::AnimTree::ATT_UNSUPPORTED,
        ATT_CONTACT = ::Anim::AnimTree::ATT_CONTACT
    };
    /// sk83 mLength (+0x1C) = Skate 1's mEndTime (private; Skate 1 declares GetEndTime but never defines it).
    float GetLength() const { return *reinterpret_cast<const float *>(reinterpret_cast<const unsigned char *>(this) + 0x1C); }
    void SetLength(float length) { *reinterpret_cast<float *>(reinterpret_cast<unsigned char *>(this) + 0x1C) = length; }
};

static_assert(sizeof(Attribute) == sizeof(::Anim::AnimTree::Attribute), "Andale::Attribute must stay a view");

/// sk83 0x82FFC288 (name by behaviour, external): the clip attribute `attribute` of clip `clip` in database `dataBase`
/// (value + clip length in the end time). glue/ob_views_anim.cpp: through the graph lane's Andale::GetClipAttribute
/// (graph/sk83_anim_iface.h, the OffBoard database). false when missing (result untouched).
bool GetClipAttribute(const char *dataBase, const char *clip, const char *attribute, Attribute *result);

} // namespace Andale
