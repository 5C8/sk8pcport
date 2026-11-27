// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::ShoppingCart: the parts in the create-a-skater shopping cart.

#ifndef BE_CAC_BE_CAC_CART_H
#define BE_CAC_BE_CAC_CART_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/vector.h"
#include "cacpart.h"

namespace Sk8 {
namespace BE {

/// Create-a-skater shopping cart: the parts picked for purchase. AddPartToCart replaces a part of the
/// same model, FindItemBySlot finds the part for a slot, Checkout empties the cart (ClearCart).
class ShoppingCart
{
    eastl::vector<CACPart,eastl::allocator> mVector;

public:
    ShoppingCart();

    virtual ~ShoppingCart();

    bool AddPartToCart(CACPart *part);

    const CACPart *FindItemBySlot(PARTSLOT slot);

    bool Checkout();

    bool ClearCart();
};

} // namespace BE
} // namespace Sk8

#endif // BE_CAC_BE_CAC_CART_H
