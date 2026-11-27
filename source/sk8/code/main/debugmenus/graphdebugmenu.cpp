// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Debug::GraphMenu: debug menu that switches the debug graph and its channels on and off.

#include "graphdebugmenu.h"

#include "debug/debuggraph.h"
#include "EASTL/shared_ptr.h"
#include "scaffold/profiling/impl/profileimpl.h"

namespace Sk8 {
namespace Debug {
/// \brief Makes the on/off item of one graph channel (captioned with the channel name).
// 0x838376A8
GraphMenu::ChannelMenuItem::ChannelMenuItem(int id, const char *name, bool enabled)
    : cBoolMenuItem(id, &mEnabled, name, "On", "Off"), mName(name), mEnabled(enabled)
{
    // The bool item edits mEnabled; GraphMenu::onChange passes it on to the graph.
}

/**
  \brief Builds the fixed items: the title and the "Enable Graph" switch, which edits the graph's
         own enabled flag (creating the graph if it does not exist yet). Setup adds the channels.
*/
// 0x83804CE0
GraphMenu::GraphMenu()
    : mTitleItem("Debug Graph Menu"),
      mEnabledItem(-1, &SingletonHolder<Graph, DynamicMemorySingletonTypeTraits<Graph> >::Instance().mEnabled,
                   "Enable Graph", "On", "Off")
{
    // The channel items are made by Setup, once the graph has its channels.
}
// 0x83804D90
GraphMenu::~GraphMenu()
{
    // The channel items are owned by mItems.
}

/// \brief Rebuilds the menu: the fixed items, then one on/off item per channel the graph has now.
#line 39
// 0x83804DF8
void GraphMenu::Setup()
{
    remAllItems();

    addItem(&mTitleItem, -1);  // -1: append
    addItem(&mEnabledItem, -1);

    mItems.clear();
    mNames.clear();

    Graph *graph = &SingletonHolder<Graph, DynamicMemorySingletonTypeTraits<Graph> >::Instance();
    graph->GetChannelNames(mNames);

    xcore::xvector<xcore::xstring<18,0>,18,0>::iterator it = mNames.begin(), end = mNames.end();
    for (int i = 0; it != end; ++it, ++i)
    {
        const char *name = it->c_str();  // mNames keeps the strings alive for the item captions
        ItemPtr ptr(new (kMemCategory_Debug, "ChannelMenuItem", 1) ChannelMenuItem(i, name, graph->IsChannelEnabled(name)));
        mItems.push_back(ptr);
        addItem(mItems.back().get(), -1);
    }
}

/// \brief Passes a channel item's new state to the graph (the item ID is its index in mItems).
#line 62
// 0x83804F80
void GraphMenu::onChange(cMenuItem *item)
{
    if (item->getID() >= 0 && item->getID() < (int)mItems.size())
    {
        ItemPtr itemPtr = mItems[item->getID()];
        XCORE_ASSERT(itemPtr.get() == item);
        SingletonHolder<Graph, DynamicMemorySingletonTypeTraits<Graph> >::Get().EnableChannel(itemPtr->mName, itemPtr->mEnabled);
    }
}

} // namespace Debug
} // namespace Sk8
