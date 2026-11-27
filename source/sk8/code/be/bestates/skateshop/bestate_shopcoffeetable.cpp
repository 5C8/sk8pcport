// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_ShopCoffeeTable: the coffee table screen of the skate shop (magazines and sponsors).

#include "bestate_shopcoffeetable.h"

#include "be/be_fe.h"
#include "be/bestates/bestate_manager.h"
#include "be/map/be_logbook.h"
#include "fe/fe.h"
#include "fe/fe_audio.h"

namespace Sk8 {

#line 8
// 0x838C7A68
void BackEndState_ShopCoffeeTable::OnEnter()
{
    mMode = 0;

    BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);

    switch (feBackEnd->GetSkateShopType())
    {
    case BE::eFESkateShopTypes_Street:
        OpenScreen(FE::eSk8FEScreenState_SkateShop_CoffeeTable_Street, NULL);
        break;

    case BE::eFESkateShopTypes_Punk:
        OpenScreen(FE::eSk8FEScreenState_SkateShop_CoffeeTable_Punk, NULL);
        break;

    // The Adidas shop has no coffee table.
    case BE::eFESkateShopTypes_None:
    case BE::eFESkateShopTypes_Adidas:
    case BE::eFESkateShopTypes_Count:
        XCORE_ASSERT(0);
        break;
    }
}



// 0x838C7B50
void BackEndState_ShopCoffeeTable::OnLoaded()
{
    Refresh();
}
/// Shows the selected item (mMode) on the screen.
// 0x838C7B88
void BackEndState_ShopCoffeeTable::Refresh()
{
    FE::FrontEndManager &fe = SingletonHolder<FE::FrontEndManager, DynamicMemorySingletonTypeTraits<FE::FrontEndManager> >::Instance();
    fe.SetScreenState(mScreenId, mMode);
}


// 0x838C7BC8
void BackEndState_ShopCoffeeTable::OnLeave()
{
    CloseScreen(false);
}

// 0x838C7C08
bool BackEndState_ShopCoffeeTable::ReceiveInput(int ScreenId, int keycode, int controller)
{
    switch (keycode)
    {
    case FE::eAptInput_AptUp:
        {
            AllowInput(false);
            mMode--;

            if (mMode < 0)
                mMode = 1;

            FE::GlobalFEPlaySound(FE::FE_SOUND_COFFEETABLE_UP);
            Refresh();
        }
        break;

    case FE::eAptInput_AptDown:
        {
            AllowInput(false);
            mMode++;

            if (mMode > 1)
                mMode = 0;

            FE::GlobalFEPlaySound(FE::FE_SOUND_COFFEETABLE_DOWN);
            Refresh();
        }
        break;

    case FE::eAptInput_AptPrevious:
        {
            AllowInput(false);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        }
        break;

    case FE::eAptInput_AptNext:
        {
            AllowInput(false);
            if (mMode == 0)
            {
                BE::FEBackEnd *feBackEnd = (BE::FEBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_FE);
                BE::LogBookBackend *pLogBookBE = (BE::LogBookBackend *)BE::BackEndManager::GetInterface(BE::BE_MODULE_LOGBOOK);
                BE::eCoverageStatus coverageState = pLogBookBE->GetCoverageStatus();

                // The street shop sells the skate magazine, the punk shop Thrasher.
                switch (feBackEnd->GetSkateShopType())
                {
                case BE::eFESkateShopTypes_Street:
                    if (coverageState == BE::eCoverageStatus_OnlySkater || coverageState == BE::eCoverageStatus_MoreThanOne)
                    {
                        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SkateShopMagazines);
                    }
                    break;

                case BE::eFESkateShopTypes_Punk:
                    if (coverageState == BE::eCoverageStatus_OnlyThrasher || coverageState == BE::eCoverageStatus_MoreThanOne)
                    {
                        SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SkateShopMagazines);
                    }
                    break;
                }
            }
            else
            {
                SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PushState(FE::eSk8HUDState_SkateShopSponsers);
            }
        }
        break;
    }




    return false;
}

} // namespace Sk8
