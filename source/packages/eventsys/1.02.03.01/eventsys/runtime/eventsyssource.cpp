// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The eventsys package's bulk-build unit (eventsyssource.obj): compiles the EventSys runtime's
/// .cpp files as one translation unit. Below: the compiler-generated functions the PDB attributes
/// to the unit.

// The original is packages\eventsys\1.02.03.01\eventsys\runtime\eventsyssource.cpp (PDB). The
// include order is the one the binary shows (function addresses and dynamic initializer order;
// Rewrite\bulkunits.tsv).
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsysdebug.cpp"
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsys.cpp"
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsequencer.cpp"
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsyshash.cpp"
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsysdata.cpp"
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/eventexpressions.cpp"
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/eventsyspipe.cpp"
#include "packages/eventsys/1.02.03.01/eventsys/runtime/common/hermes.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit copy operations of FuncDesc, Hermes::Handler and two pair instances, and the implicit
// constructors and destructors of the event system's containers (the function and sequence maps,
// the Hermes port tables and handler vectors, the data and tag resolver maps).
// 0x83722320: EventSys::Internal::FuncDesc::operator=(const EventSys::Internal::FuncDesc &) (compiler-generated)
// 0x83722338: Hermes::Handler::operator=(const Hermes::Handler &) (compiler-generated)
// 0x83722B40: eastl::pair<EventSys::Hash32 const ,int>::pair(const eastl::pair<EventSys::Hash32 const ,int> &) (compiler-generated)
// 0x83722B58: eastl::pair<EventSys::Hash32 const ,EventSys::Pipe::Data const *>::pair(const eastl::pair<EventSys::Hash32 const ,EventSys::Pipe::Data const *> &) (compiler-generated)
// 0x837275F8: eastl::multimap<unsigned int,char const *,eastl::less<unsigned int>,EventSys::Internal::eastl_alloc>::~multimap (compiler-generated)
// 0x83727850: EventSys::Internal::FuncMap::FuncMap (compiler-generated)
// 0x83727868: EventSys::Internal::FuncMap::~FuncMap (compiler-generated)
// 0x83728368: Hermes::PortMessage::Handlers::~Handlers (compiler-generated)
// 0x837283C0: eastl::map<Hermes::_h_HHANDLER__ *,Hermes::PortKey,eastl::less<Hermes::_h_HHANDLER__ *>,EventSys::Internal::eastl_alloc>::~map (compiler-generated)
// 0x837283C8: EventSys::Internal::vechashmap64<Hermes::PortMessage,Hermes::System::TablePolicy,64>::~vechashmap64 (compiler-generated)
// 0x837283D0: Hermes::System::PortKeyMap::~PortKeyMap (compiler-generated)
// 0x83729450: eastl::map<EventSys::Hash32,int,eastl::less<EventSys::Hash32>,EventSys::Internal::eastl_alloc>::~map (compiler-generated)
// 0x83729458: EventSys::Debug::SequenceMap::~SequenceMap (compiler-generated)
// 0x83729460: eastl::map<EventSys::Hash32,EventSys::Pipe::Data const *,eastl::less<EventSys::Hash32>,EventSys::Internal::eastl_alloc>::~map (compiler-generated)
// 0x83729D80: eastl::fixed_vector<EventSys::Data::TagResolverNode,16,0,eastl::allocator>::~fixed_vector (compiler-generated)
// 0x8372B348: EventSys::Debug::SequenceMap::SequenceMap (compiler-generated)
// 0x8372BCB0: EventSequencer::DataMap::DataMap (compiler-generated)
// The unit's other compiler output: the scalar and vector deleting destructors of the event system
// classes and the atexit destructors of EventSys::Internal::gFunctions and
// EventSys::Data::gDataResolverMap.
