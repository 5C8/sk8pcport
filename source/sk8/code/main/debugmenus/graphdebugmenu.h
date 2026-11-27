// (c) Electronic Arts. All Rights Reserved.

/// \file
/// GraphMenu: debug menu that switches the debug graph (Sk8::Debug::Graph) and its channels on and off.

#ifndef MAIN_DEBUGMENUS_GRAPHDEBUGMENU_H
#define MAIN_DEBUGMENUS_GRAPHDEBUGMENU_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"  // xcore::xvector
#include "EASTL/shared_ptr.h"
#include "EASTL/vector.h"
#include "util/menu/menu.h"
#include "util/menu/menuitem/bool.h"
#include "util/menu/menuitem/null.h"
#include "xcore/containers/xstring.h"

class cMenuItem;

namespace Sk8 {
namespace Debug {

/// Debug menu ("Debug Graph Menu"): an "Enable Graph" switch and one on/off item per channel of the
/// debug graph; Setup rebuilds the channel items from Graph::GetChannelNames (mNames), and onChange
/// passes an item's new state to Graph::EnableChannel.
class GraphMenu : public cMenu
{
public:
    /// On/off item of one debug graph channel: mName is the channel name (also the caption), mEnabled
    /// the state the bool item edits.
    class ChannelMenuItem : public cBoolMenuItem
    {
    public:
        const char *mName;
        bool mEnabled;

        ChannelMenuItem(int id, const char *name, bool enabled);
    };

    typedef eastl::shared_ptr<GraphMenu::ChannelMenuItem,eastl::allocator,eastl::smart_ptr_deleter<GraphMenu::ChannelMenuItem> > ItemPtr;
    typedef eastl::vector<eastl::shared_ptr<GraphMenu::ChannelMenuItem,eastl::allocator,eastl::smart_ptr_deleter<GraphMenu::ChannelMenuItem> >,eastl::allocator> ItemPtrCont;
private:
    cNullMenuItem mTitleItem;
    cBoolMenuItem mEnabledItem;
    xcore::xvector<xcore::xstring<18,0>,18,0> mNames;
    eastl::vector<eastl::shared_ptr<GraphMenu::ChannelMenuItem,eastl::allocator,eastl::smart_ptr_deleter<GraphMenu::ChannelMenuItem> >,eastl::allocator> mItems;

public:
    GraphMenu();

    virtual ~GraphMenu();

    void Setup();

private:
    virtual void onChange(cMenuItem *item);
};

} // namespace Debug
} // namespace Sk8

#endif // MAIN_DEBUGMENUS_GRAPHDEBUGMENU_H
