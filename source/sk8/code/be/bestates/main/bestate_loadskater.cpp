// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_LoadSkater: the load skater screen; a selection starts the memory card load of that file.

#include "bestate_loadskater.h"

#include "be/beMemoryCard/dev/include/memcardmanager.hpp"
#include "be/bestates/bestate_manager.h"
#include "main/flow/flowman.h"
#include "main/modules/gamemodule.h"
#include "main/sk8appman.h"

namespace Sk8 {

// 0x838B25D0
void BackEndState_LoadSkater::OnEnter()
{
    OpenScreen(FE::eSk8FEScreenState_LoadSkater, NULL);
}

// 0x838B2610
void BackEndState_LoadSkater::OnLeave()
{
}

/// Back pops the state.
// 0x838B2618
bool BackEndState_LoadSkater::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptPrevious)
    {
        StateManagerBackEnd &be = SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance();
        be.PopState();
    }

    return false;
}

/**
  \brief Starts the memory card flow that loads the selected skater into the active profile's file.
  \param pItemText  The menu item's text: one marker character, then the file name.
*/
// 0x838B2668
void BackEndState_LoadSkater::OnMenuSelect(int menuId, int index, const char *pItemText)
{
    Flow::Manager &manager = SK8App->GetFlowMan();
    Flow::StateMessage_Memcard_Start_Flow *msg = new (kMemCategory_BE, "FlowMessage", EA::Allocator::MEM_TEMP) Flow::StateMessage_Memcard_Start_Flow();
    msg->mEntryState = EA::Memcard::MEMCARD_LOAD;
    msg->mMemcardFile = EA::Memcard::MemcardManager::Get()->GetFeMemcardInterface()->GetCurrentlyActiveProfile();

    // Skip the item text's first character.
    const char *substring = pItemText + 1;
    msg->mMemcardFile->InitFilename(substring);

    msg->mMemcardFile->SetDontLoad(false);
    manager.SendMessage(Net::Ptr<Flow::StateMessage>(msg));
}

} // namespace Sk8
