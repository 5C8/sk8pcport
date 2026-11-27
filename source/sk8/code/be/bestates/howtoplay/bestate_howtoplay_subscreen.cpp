// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_HowToPlaySubscreen: one page of the How to Play menu (mSubscreenIndex).

#include "bestate_howtoplay_subscreen.h"

#include "be/bestates/bestate_manager.h"

namespace Sk8 {

#line 9
// 0x838D42B8
void BackEndState_HowToPlaySubscreen::OnEnter()
{
}























/// Closes the subscreen.
// 0x838D42C0
void BackEndState_HowToPlaySubscreen::OnLeave()
{
    CloseScreen(true);
}
/// Sets the How to Play entry the subscreen shows.
// 0x838D4300
void BackEndState_HowToPlaySubscreen::SetSubscreenIndex(int index)
{
    mSubscreenIndex = index;
}
/// The How to Play entry the subscreen shows.
// 0x838D4318
int BackEndState_HowToPlaySubscreen::GetSubscreenIndex() const
{
    return mSubscreenIndex;
}
/// Back pops the subscreen.
// 0x838D4328
bool BackEndState_HowToPlaySubscreen::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        XCORE_PRINT("FE", "How to Play Subscreen pop");
        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
    }

    return false;
}

} // namespace Sk8
