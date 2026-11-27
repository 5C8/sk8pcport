// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The ICE runtime's bulk-build unit (ICESource): compiles the ICE runtime common and channel
/// sources as one translation unit. Below: the compiler-generated functions the PDB attributes to
/// it.

// The original is packages\ice\2.95.00\ice\runtime\icesource.cpp (PDB). The include order is the
// one the binary shows (.rdata order of the sources' __FILE__ strings, dynamic initializer order,
// function addresses; Rewrite\bulkunits.tsv).
#include "packages/ICE/2.95.00/ICE/runtime/common/icemath.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/icepoint.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/icelist.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ICEData.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/icecameramover.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/icechannelmanager.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ICEManager.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ICEContextManager.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/iceelementmanager.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/ICEElement.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/channels/icechannelsim.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/channels/icechannelshake.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/channels/icechannelmain.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/channels/icechannelassembly.cpp"
#include "packages/ICE/2.95.00/ICE/runtime/common/icedatachannels.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit destructor of ICEList and the implicit default constructors of four ICETList instances
// (they run ICEList's constructor, which points the head node at itself).
// 0x83934820: ICEList::~ICEList (compiler-generated)
// 0x839359A0: ICETList<ICEChannelHandler>::ICETList (compiler-generated)
// 0x83936180: ICETList<ICEContext>::ICETList (compiler-generated)
// 0x83936198: ICETList<ICEGroup>::ICETList (compiler-generated)
// 0x839376D0: ICETList<ICETakeData>::ICETList (compiler-generated)
// The unit's other compiler output: the default constructor closure of ICE::Cubic1D, the scalar and
// vector deleting destructors of the ICE runtime classes (controller, elements, takes, groups,
// channels, managers, context, camera mover) and the atexit destructors of TheICEElementManager,
// TheICEManager and TheICEContextManager.
