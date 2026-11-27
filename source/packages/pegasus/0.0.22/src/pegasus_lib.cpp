// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The pegasus library's bulk-build unit (pegasus_lib.obj): compiles the package's .cpp files as one
/// translation unit.

// The original is packages\pegasus\0.0.22\src\pegasus_lib.cpp (PDB). It sat next to the sources, whose
// __FILE__ strings read c:\sk82\branches\prepro\packages\pegasus\0.0.22\src\<name>.cpp; here they resolve as src/<name>.cpp
// through the packages\pegasus\0.0.22 include root. The include order is the one the binary shows
// (Rewrite\bulkunits.tsv; unity check _tests/game304_peglib.py). Built /Ox /D_DEBUG, no /GF (pkgflags.json).
#include "src/arenadictionary.cpp"
#include "src/arenadictionarybuilder.cpp"
#include "src/cmaterialdata.cpp"
#include "src/cmodeldata.cpp"
#include "src/collisionBezier.cpp"
#include "src/pegasus.cpp"
#include "src/instancedata.cpp"
#include "src/triggerinstancedata.cpp"
#include "src/locationdescdata.cpp"
#include "src/massivedata.cpp"
#include "src/raindata.cpp"
#include "src/rblendshapedata.cpp"
#include "src/rmaterialdata.cpp"
#include "src/rmeshdata.cpp"
#include "src/rmodeldata.cpp"
#include "src/rollerdescdata.cpp"
#include "src/simpletrimeshdata.cpp"
#include "src/splinedata.cpp"
#include "src/statsdata.cpp"
#include "src/tableofcontents.cpp"
#include "src/versiondata.cpp"
#include "src/waypointdata.cpp"
#include "src/wpdictionarydata.cpp"
#include "src/wplayerdata.cpp"
#include "src/wpquadtreedata.cpp"
#include "src/navmeshdata.cpp"
#include "src/aipathdata.cpp"
#include "src/liondata.cpp"
#include "src/depthmapcpudata.cpp"
#include "src/instancetypes.cpp"

// The functions below were emitted by the compiler (PDB: compiler generated, no source line): the
// implicit members of the Dinkumware std::vector and std::basic_string internals (_Ranit,
// _Vector_val, _Vector_iterator, _Vector_const_iterator, _String_val; their destructors orphan the
// checked iterators under the debug lock) for the RwVector<void *>, RwVector<RwObjectType> and
// RwVector<RwString> instances of rw/core/stltypes.h, and the implicit RwVector destructors.
// 0x83762530: std::_Ranit<void *,int,void * const *,void * const &>::~_Ranit (compiler-generated)
// 0x83765AD0: std::_Vector_val<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,RwAllocator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > >::~_Vector_val (compiler-generated)
// 0x83765AD8: std::_Vector_val<void *,RwAllocator<void *> >::~_Vector_val (compiler-generated)
// 0x83765AE0: std::_Vector_val<enum RwObjectType,RwAllocator<enum RwObjectType> >::~_Vector_val (compiler-generated)
// 0x83765AE8: std::_Ranit<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,int,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const *,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const &>::~_Ranit (compiler-generated)
// 0x83765B30: std::_Ranit<enum RwObjectType,int,enum RwObjectType const *,enum RwObjectType const &>::~_Ranit (compiler-generated)
// 0x83765D58: std::_Ranit<void *,int,void * const *,void * const &>::_Ranit (compiler-generated)
// 0x83766050: std::_Ranit<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,int,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const *,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const &>::_Ranit (compiler-generated)
// 0x83766060: std::_Ranit<enum RwObjectType,int,enum RwObjectType const *,enum RwObjectType const &>::_Ranit (compiler-generated)
// 0x83766CA8: std::_Vector_const_iterator<void *,RwAllocator<void *> >::~_Vector_const_iterator (compiler-generated)
// 0x83769788: std::_String_val<char,RwAllocator<char> >::~_String_val (compiler-generated)
// 0x83769790: std::_Vector_const_iterator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,RwAllocator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > >::~_Vector_const_iterator (compiler-generated)
// 0x837697D8: std::_Vector_const_iterator<enum RwObjectType,RwAllocator<enum RwObjectType> >::~_Vector_const_iterator (compiler-generated)
// 0x83769D10: std::_Ranit<void *,int,void * const *,void * const &>::operator=(const std::_Ranit<void *,int,void * const *,void * const &> &) (compiler-generated)
// 0x8376A080: std::_Vector_iterator<void *,RwAllocator<void *> >::~_Vector_iterator (compiler-generated)
// 0x8376A698: std::_Vector_iterator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,RwAllocator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > >::~_Vector_iterator (compiler-generated)
// 0x8376A6E0: std::_Vector_iterator<enum RwObjectType,RwAllocator<enum RwObjectType> >::~_Vector_iterator (compiler-generated)
// 0x8376A818: std::_Ranit<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,int,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const *,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const &>::_Ranit(const std::_Ranit<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,int,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const *,std::basic_string<char,std::char_traits<char>,RwAllocator<char> > const &> &) (compiler-generated)
// 0x8376A848: std::_Ranit<void *,int,void * const *,void * const &>::_Ranit(const std::_Ranit<void *,int,void * const *,void * const &> &) (compiler-generated)
// 0x8376A878: std::_Ranit<enum RwObjectType,int,enum RwObjectType const *,enum RwObjectType const &>::_Ranit(const std::_Ranit<enum RwObjectType,int,enum RwObjectType const *,enum RwObjectType const &> &) (compiler-generated)
// 0x8376AAF0: std::_Vector_const_iterator<void *,RwAllocator<void *> >::operator=(const std::_Vector_const_iterator<void *,RwAllocator<void *> > &) (compiler-generated)
// 0x8376AC98: std::pair<std::_Vector_iterator<void *,RwAllocator<void *> >,std::_Vector_iterator<void *,RwAllocator<void *> > >::~pair (compiler-generated)
// 0x8376BA00: std::_Vector_const_iterator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,RwAllocator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > >::_Vector_const_iterator(const std::_Vector_const_iterator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,RwAllocator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > > &) (compiler-generated)
// 0x8376BA48: std::_Vector_const_iterator<void *,RwAllocator<void *> >::_Vector_const_iterator(const std::_Vector_const_iterator<void *,RwAllocator<void *> > &) (compiler-generated)
// 0x8376BA90: std::_Vector_const_iterator<enum RwObjectType,RwAllocator<enum RwObjectType> >::_Vector_const_iterator(const std::_Vector_const_iterator<enum RwObjectType,RwAllocator<enum RwObjectType> > &) (compiler-generated)
// 0x8376BCD0: std::_Vector_iterator<void *,RwAllocator<void *> >::operator=(const std::_Vector_iterator<void *,RwAllocator<void *> > &) (compiler-generated)
// 0x8376BDA0: RwVector<void *>::~RwVector (compiler-generated)
// 0x8376C2B8: std::_Vector_iterator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,RwAllocator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > >::_Vector_iterator(const std::_Vector_iterator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> >,RwAllocator<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > > > &) (compiler-generated)
// 0x8376C300: std::_Vector_iterator<void *,RwAllocator<void *> >::_Vector_iterator(const std::_Vector_iterator<void *,RwAllocator<void *> > &) (compiler-generated)
// 0x8376C348: std::_Vector_iterator<enum RwObjectType,RwAllocator<enum RwObjectType> >::_Vector_iterator(const std::_Vector_iterator<enum RwObjectType,RwAllocator<enum RwObjectType> > &) (compiler-generated)
// 0x8376D2F8: RwVector<enum RwObjectType>::~RwVector (compiler-generated)
// 0x837737E0: RwVector<std::basic_string<char,std::char_traits<char>,RwAllocator<char> > >::~RwVector (compiler-generated)
// The unit's other compiler output: the scalar deleting destructor of the RwAllocator basic_string and
// the vector deleting destructor of std::out_of_range.
