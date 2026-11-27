// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::ShoppingCart: the create-a-skater shopping cart.
#include "be_cac_cart.h"

namespace Sk8 {
namespace BE {

// 0x83883080
bool ShoppingCart::AddPartToCart(CACPart *part)
{
    // A part of the same model already in the cart is replaced.


    for (CACPart *iter = mVector.begin(); iter != mVector.end();)
    {
        if (iter->GetModelID() == part->GetModelID())
        {
            mVector.erase(iter);
        }
        else
        {
            ++iter;
        }
    }
    mVector.push_back(*part);
    return true;
}
// 0x83883138
const CACPart *ShoppingCart::FindItemBySlot(PARTSLOT slot)
{
    // The first part for the slot, or NULL.
    for (CACPart *iter = mVector.begin(); iter != mVector.end(); ++iter)
    {
        if (iter->GetSlot() == slot)
        {
            return iter;
        }
    }
    return NULL;
}
// 0x838831B8
bool ShoppingCart::Checkout()
{

    for (CACPart *iter = mVector.begin(); iter != mVector.end(); ++iter)
    {
        // Nothing is bought per part here (the loop is empty in the binary).
    }
    ClearCart();
    return true;
}
// 0x83883220
bool ShoppingCart::ClearCart()
{
    mVector.clear();
    return true;
}

} // namespace BE
} // namespace Sk8
