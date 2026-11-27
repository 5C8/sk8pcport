// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IAnimInfo, the UCOM interface through which an entity answers animation info queries (attributes by key or tag).

#ifndef INTERFACES_IANIMINFO_H
#define INTERFACES_IANIMINFO_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/animformats.h"
#include "attribsys/runtime/attribsys.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Anim {

/// UCOM interface of an entity that holds animation info attributes (pedestrians, the living world anim viewer
/// test entity): the attribute for an info key, typed values by key or tag, and the special-tag float lookup
/// implementers can override.
struct IAnimInfo : public UCOM::IUnknown
{
    // 0x82AC80C8
    static const char *_IName()
    {
        return "IAnimInfo";
    }

    // 0x82AC80D8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82AD5D00
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IAnimInfo()
    {
    }

private:
    IAnimInfo(const IAnimInfo &);

protected:
    // 0x82AD5D20
    // Registers the interface with owner under _IName.
    IAnimInfo(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IAnimInfo &operator=(const IAnimInfo &);

public:
    virtual void SetAnimFrameOffset(float) = 0;

    virtual Attrib::Attribute GetAnimInfoAttribute(unsigned __int64 key) const = 0;

    /**
      \brief The value of the animation info named infoTag.
      \param infoTag  Info name; its attribute key is Attrib::StringToKey(infoTag).
      \return         The value, or the attribute system's zeroed default when the entity has none.
    */
    // 0x83073BB8: GetAnimInfo<tAnimBranchInfo>
    // 0x83073F88: GetAnimInfo<tAnimTransitionInfo>
    template <typename T>
    const T &GetAnimInfo(const char *infoTag) const
    {
        return GetAnimInfo<T>(Attrib::StringToKey(infoTag));
    }

    /**
      \brief The value of the animation info with attribute key key.
      \param key  Attribute key of the info.
      \return     The attribute's first element, or the attribute system's zeroed default when the entity has
                  none (the reference stays valid after the temporary Attribute is gone: it points into the
                  attribute data).
    */
    // 0x82AD9B98: GetAnimInfo<float>
    // 0x83073B20: GetAnimInfo<tAnimBranchInfo>
    // 0x83073EF0: GetAnimInfo<tAnimTransitionInfo>
    template <typename T>
    const T &GetAnimInfo(unsigned __int64 key) const
    {
        // A named local: Get reads the attribute from its stack slot as the binary does (on the returned
        // temporary it reads through the call's result register).
        const Attrib::Attribute attribute = GetAnimInfoAttribute(key);
        return attribute.Get<T>(0);
    }

    /**
      \brief The float animation info named infoTag, special tags included.
      \param infoTag  Info name.
      \return         The value GetAnimInfoWithSpecialTags returns for its attribute key.
    */
    // 0x82AD5E10
    virtual float GetAnimInfoWithSpecialTags(const char *infoTag) const
    {
        // The key is computed before the virtual call loads its target (the binary's order).
        const unsigned __int64 key = Attrib::StringToKey(infoTag);
        return GetAnimInfoWithSpecialTags(key);
    }

    /**
      \brief The float animation info with attribute key key; implementers override it to answer special tags.
      \param key  Attribute key of the info.
      \return     The info's value (here plainly GetAnimInfo<float>).
    */
    // 0x82AE2050
    virtual float GetAnimInfoWithSpecialTags(unsigned __int64 key) const
    {
        return GetAnimInfo<float>(key);
    }
};

} // namespace Anim

#endif // INTERFACES_IANIMINFO_H
