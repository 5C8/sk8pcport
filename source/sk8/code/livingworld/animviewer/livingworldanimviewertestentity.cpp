// (c) Electronic Arts. All Rights Reserved.
/// \file
/// cLivingWorldAnimViewerTestingEntity: the animation viewer's test entity and its animation remapping.
#include "livingworldanimviewertestentity.h"

namespace Sk8 {
namespace LivingWorld {

/**
  \brief Constructs the entity with its animation info.
  \param animInfo  The livingworld_entity_animation collection.
*/
// 0x82AD7C38
cLivingWorldAnimViewerTestingEntity::cLivingWorldAnimViewerTestingEntity(const Attrib::RefSpec &animInfo)
    : Anim::IAnimInfo(this)
    , Anim::IAnimRemap(this)
    , EntityAnimInfo(animInfo, 0)
{
}

// 0x82AD7DA0
cLivingWorldAnimViewerTestingEntity::~cLivingWorldAnimViewerTestingEntity()
{
}

/**
  \brief Switches the entity to another animation info collection.
  \param animInfo  The livingworld_entity_animation collection.
*/
// 0x82ACB878
void cLivingWorldAnimViewerTestingEntity::ChangeAnimInfo(const Attrib::RefSpec &animInfo)
{
    EntityAnimInfo.Change(animInfo);
}

/**
  \brief Returns an attribute of the animation info.
  \param key  The attribute key.
*/
// 0x82ACB888
Attrib::Attribute cLivingWorldAnimViewerTestingEntity::GetAnimInfoAttribute(unsigned __int64 key) const
{
    return EntityAnimInfo.GetBase().Get(key);
}

/**
  \brief Remaps an animation through the animation info: an attribute named after the animation gives the
         animation to play instead; without one the animation plays as it is.
  \param originalAnimName  The animation asked for.
  \param remappedAnim      Receives the animation to play.
*/
// 0x82B03B18
void cLivingWorldAnimViewerTestingEntity::RemapAnim(const char *originalAnimName, Util::FastString<36> &remappedAnim)
{
    Attrib::Attribute attribute = EntityAnimInfo.GetBase().Get(Attrib::StringToKey(originalAnimName));
    if (attribute.IsValid())
    {
        remappedAnim = attribute.Get<const char *>(0);
    }
    else
    {
        remappedAnim = originalAnimName;
    }
}

} // namespace LivingWorld
} // namespace Sk8
