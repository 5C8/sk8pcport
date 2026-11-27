// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::InviteChyron: the invite/latency chyron (a timed or persistent header and body banner).

#include "invite_chyron.h"

#include "fe/apt/aptintegration.h"
#include "fe/fe.h"
#include "main/modules/gamemodule.h"
#include "net/NetUtil.h"
#include "sim/simcontroller.h"

namespace Sk8 {
namespace FE {
namespace {
cVarIntRef kInviteChyronTimeout("FE", "kInviteChyronTimeout", "PS3 Invite timeout", 5000, 0, 15000, NULL);
}
// 0x838224A8
InviteChyron::InviteChyron() : mTimeDisplayed(0), mbShowing(false), mbPersistent(false)
{

}
// 0x838224D8
InviteChyron::~InviteChyron()
{

}
// 0x838224E0
void InviteChyron::Update(unsigned int dT)
{
    // Online: a persistent latency banner while the simulation is stalled.


    if (Sk8::Net::IsInOnlineGame())
    {
        Sk8::GameModule *module = QueryModule<Sk8::GameModule>(Sk8::SK8App->GetActiveModule());
        if (module != NULL && module->GetSimController() != NULL)
        {
            bool isStalled = module->GetSimController()->IsSimulationStalled();
            if (isStalled && !mbShowing && !mbPersistent)
            {
                DisplayPersistent("ID_EANATION", "ID_ONLINE_LATENCY");
            }
            else if (!isStalled && mbShowing && mbPersistent)
            {
                PlayOutro();
            }
        }
    }
    // A timed banner goes after kInviteChyronTimeout milliseconds.
    if (!mbShowing)
        return;

    if (mbPersistent)
        return;

    mTimeDisplayed += dT;

    if (mTimeDisplayed >= kInviteChyronTimeout)
    {
        PlayOutro();
    }
}
// 0x83822638
void InviteChyron::Display(const char *headerText, const char *bodyText)
{
    AptIntegration &aptInt = SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> >::Get();

    aptInt.CallFunction(eASCall_ShowPS3InviteChyron, true, NULL, NULL, 2, headerText, bodyText);
    mbShowing = true;
    mTimeDisplayed = 0;
}
// 0x838226A8
void InviteChyron::Display(eSk8FEPopup popupTemplate)
{
    Display(gPopupTemplate[popupTemplate].mTitle, gPopupTemplate[popupTemplate].mDescription);
}
// 0x83822708
void InviteChyron::DisplayPersistent(const char *headerText, const char *bodyText)
{
    Display(headerText, bodyText);
    mbPersistent = true;
}
// 0x83822750
void InviteChyron::PlayOutro()
{
    AptIntegration &aptInt = SingletonHolder<AptIntegration, DynamicMemorySingletonTypeTraits<AptIntegration> >::Get();
    aptInt.CallFunction(eASCall_ClosePS3InviteChyron, true, NULL, NULL, 0);
    mbShowing = false;
    mbPersistent = false;
}

} // namespace FE
} // namespace Sk8
