// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorld::RAIN::IRAINItem: the base interface of the road network's items.

#ifndef LIVINGWORLD_RAIN_IRAINITEM_H
#define LIVINGWORLD_RAIN_IRAINITEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/datatypes.h"

namespace Sk8 {
namespace LivingWorld {
namespace RAIN {

/// Base of the items of the RAIN road network (roads and intersections); GetType says which one an item is.
class IRAINItem
{
public:
    virtual ~IRAINItem()
    {
    }

    virtual Sk8::LivingWorld::eRAINItemType GetType() const = 0;
};

} // namespace RAIN
} // namespace LivingWorld
} // namespace Sk8

#endif // LIVINGWORLD_RAIN_IRAINITEM_H
