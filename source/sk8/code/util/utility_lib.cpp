// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The utility library's bulk-build unit (utility_lib.obj): data the PDB gives no source line (the
/// WorldPainter layer type constants, region data and palette, the Pegasus stats names), and the list of the compiler-generated functions it attributes to the unit.

// Member list recovered from the final build's PDB: sk8_na_f_na_f.pdb (Oct 11 2007) gives
// module utility_lib.obj the source files below (DBI module source list); sk8_na_f_na_f.map places
// their functions in utility_lib.obj. Order: the address of each member's first function in the
// module's line table (a bulk unit emits its members' code in include order); members
// with no code in the final build sit at their alphabetical place. On the Xbox these
// sources were one translation unit, so file-static data is shared between them.
#include "sk8/code/main/debugmenus/consolevarmenu.cpp"   // no code in the final build
#include "sk8/code/util/arenastatsman.cpp"   // no code in the final build
#include "sk8/code/util/menu/menu.cpp"
#include "sk8/code/util/menu/menusys.cpp"
#include "sk8/code/util/menu/menuitem/alphabetenum.cpp"
#include "sk8/code/util/menu/menuitem/angle.cpp"
#include "sk8/code/util/menu/menuitem/argb.cpp"
#include "sk8/code/util/menu/menuitem/bool.cpp"
#include "sk8/code/util/menu/menuitem/callback.cpp"
#include "sk8/code/util/menu/menuitem/char.cpp"
#include "sk8/code/util/menu/menuitem/color.cpp"
#include "sk8/code/util/menu/menuitem/command.cpp"
#include "sk8/code/util/menu/menuitem/dynamicenum.cpp"
#include "sk8/code/util/menu/menuitem/enum.cpp"
#include "sk8/code/util/menu/menuitem/error.cpp"
#include "sk8/code/util/menu/menuitem/expand.cpp"
#include "sk8/code/util/menu/menuitem/float.cpp"
#include "sk8/code/util/menu/menuitem/graph.cpp"
#include "sk8/code/util/menu/menuitem/int.cpp"
#include "sk8/code/util/menu/menuitem/list.cpp"
#include "sk8/code/util/menu/menuitem/menuitem.cpp"
#include "sk8/code/util/menu/menuitem/null.cpp"
#include "sk8/code/util/menu/menuitem/popmenu.cpp"
#include "sk8/code/util/menu/menuitem/rgbtitle.cpp"
#include "sk8/code/util/menu/menuitem/space.cpp"
#include "sk8/code/util/menu/menuitem/submenu.cpp"
#include "sk8/code/util/menu/menuitem/text.cpp"
#include "sk8/code/util/menu/menuitem/vector.cpp"
#include "sk8/code/util/menu/menuutil.cpp"
#include "sk8/code/util/globalattributecollection.cpp"
#include "sk8/code/util/Random.cpp"
#include "sk8/code/util/arenasystem.cpp"
#include "sk8/code/util/asserthandler.cpp"
#include "sk8/code/util/hashname.cpp"
#include "sk8/code/util/SyncLog.cpp"
#include "sk8/code/util/synctoken.cpp"
#include "sk8/code/util/sk8xmlparser.cpp"
#include "sk8/code/util/WorldPainter/quadtree.cpp"
#include "sk8/code/util/WorldPainter/worldpainterpalette.cpp"   // no code in the final build
#include "sk8/code/util/WorldPainter/LayerMan.cpp"
#include "sk8/code/util/xml/wrappedattribute.cpp"
#include "sk8/code/util/xml/xmlfiledevice.cpp"
#include "sk8/code/util/xml/xmlwriter.cpp"
#include "sk8/code/util/MemStore.cpp"
#include "sk8/code/util/inventory.cpp"
#include "sk8/code/util/debuggraphxy.cpp"
#include "sk8/code/util/debugstringref.cpp"   // no code in the final build
#include "sk8/code/util/debuggraphsignal.cpp"
#include "sk8/code/util/stringutils.cpp"
#include "sk8/code/util/ILogfile.cpp"

// The definitions the PDB gives this unit without a source line are in their sources: the WorldPainter
// layer type constants, region data and palette to sk8/code/util/WorldPainter/worldpainterpalette.cpp;
// Sk8::PegasusStatsNames to sk8/code/util/arenastatsman.cpp.

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them.
// 0x830A0680: Sk8::Render::SimpleDraw::TriStrip::~TriStrip (compiler-generated)
// 0x830A0688: Sk8::Render::SimpleDraw::TriStripC::~TriStripC (compiler-generated)
// 0x830A0A98: Sk8::Render::SimpleDraw::Draw_TriStrip::~Draw_TriStrip (compiler-generated)
// 0x830A11F8: cExpandMenuItemMenu::~cExpandMenuItemMenu (compiler-generated)
// 0x830A12C8: Sk8::Render::SimpleDraw::Draw_TriStripC::~Draw_TriStripC (compiler-generated)
// 0x830A13C0: cExpandMenuItemMenu::cExpandMenuItemMenu (compiler-generated)
// 0x830A1E60: cVectorTitleMenuItem::~cVectorTitleMenuItem (compiler-generated)
// 0x830A3650: rw::core::xml::Writer::IOutput::IOutput (compiler-generated)
// 0x830A3D00: EA::Allocator::FixedAllocator<Sk8::Inventory::Resource,4>::~FixedAllocator (compiler-generated)
// 0x830A4BB0: Sk8::ILogfile::ILogfile (compiler-generated)
// 0x830A66E0: cAngleMenuItem::~cAngleMenuItem (compiler-generated)
// 0x830A66F8: cExpandMenuItem::~cExpandMenuItem (compiler-generated)
// 0x830A6720: cColorMenuItem::~cColorMenuItem (compiler-generated)
// 0x830A6738: cRGBTitleMenuItem::~cRGBTitleMenuItem (compiler-generated)
// 0x830A6C48: cCallbackMenuItem::~cCallbackMenuItem (compiler-generated)
// 0x830A6CF8: cCharMenuItem::~cCharMenuItem (compiler-generated)
// 0x830A7150: cPopMenuItem::~cPopMenuItem (compiler-generated)
// 0x830A7278: cErrorMenu::~cErrorMenu (compiler-generated)
// 0x830A7C20: cFloatMenuItem::~cFloatMenuItem (compiler-generated)
// 0x830A7F50: cListMenuItemMenu::~cListMenuItemMenu (compiler-generated)
// 0x830A8168: cListMenuItem::~cListMenuItem (compiler-generated)
// 0x830B3D00: SmallObjectAllocator<Sk8::Inventory::Resource>::SmallObjectAllocator (compiler-generated)
// 0x830B3D70: `anonymous namespace'::InvResourceAllocator::~InvResourceAllocator (compiler-generated)
// 0x830B53D8: cAlphabetEnumMenuItem::~cAlphabetEnumMenuItem (compiler-generated)
// 0x830B58A8: cRGBAMenuItem::~cRGBAMenuItem (compiler-generated)
// 0x830B71C8: cGraphMenuItem::~cGraphMenuItem (compiler-generated)
// 0x830B9138: cVectorMenuItem::~cVectorMenuItem (compiler-generated)
// 0x830BE9D0: Sk8::MenuUtil::tCreateLocationEnumMenuData::tLocationTagData::~tLocationTagData (compiler-generated)
// 0x830BEB10: eastl::fixed_vector<void *,32,1,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x830BFFE8: Sk8::MenuUtil::tCreateLocationEnumMenuData::tLocationTagData::tLocationTagData (compiler-generated)
// 0x830C5A58: eastl::rbtree_node<eastl::pair<Sk8::IResourceTypeInfo * const,eastl::list<eastl::intrusive_ptr<Sk8::Inventory::Resource>,eastl::allocator> > >::~rbtree_node (compiler-generated)
// 0x830C7748: eastl::map<Sk8::IResourceTypeInfo *,eastl::list<eastl::intrusive_ptr<Sk8::Inventory::Resource>,eastl::allocator>,eastl::less<Sk8::IResourceTypeInfo *>,eastl::fixed_node_pool<36,16,4,0,1,eastl::allocator> >::~map (compiler-generated)
// 0x830C77C8: eastl::fixed_map<Sk8::IResourceTypeInfo *,eastl::list<eastl::intrusive_ptr<Sk8::Inventory::Resource>,eastl::allocator>,16,1,eastl::less<Sk8::IResourceTypeInfo *>,eastl::allocator>::~fixed_map (compiler-generated)
