// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The ICE package's editor bulk-build unit (ICEEditor.obj): the ICE editor UI sources (the
/// controller, the author and the widgets) compiled as one translation unit.

// The original is packages\ice\2.95.00\ice\runtime\iceeditor.cpp (PDB). The include order is the
// one the binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer order,
// function addresses; Rewrite\bulkunits.tsv).
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/icecontroller.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/iceauthor.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgetmenu.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgettimebar.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgeticon.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgetwidescrmarker.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgetinfolist.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgetlogo.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgetcolorpicker.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgettargetbox.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ui/widgets/icewidgetavatarpointer.cpp"

// The PDB attributes no named function to the unit itself, only compiler output: the scalar deleting
// destructors of ICEWidgetMenu (0x83947868) and ICEAuthor (0x8394FE90).
