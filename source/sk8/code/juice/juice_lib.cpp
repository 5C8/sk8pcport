// (c) Electronic Arts. All Rights Reserved.

/// \file
/// juice_lib: the game's Juice (EA's telemetry and remote scripting console) integration sources compiled as
/// one translation unit.

// The original is sk8\code\juice\juice_lib.cpp
// (PDB). The include order is the one the binary shows (.rdata order of the sources' __FILE__
// strings, dynamic initializer order, function addresses; Rewrite\bulkunits.tsv).
#include "sk8/code/juice/juicexnet.cpp"
#include "sk8/code/juice/juicedata.cpp"
#include "sk8/code/juice/juicedebugrpc.cpp"
#include "sk8/code/juice/juiceutils.cpp"
#include "sk8/code/juice/juicegamescripting.cpp"
#include "sk8/code/juice/commonrpc.cpp"
#include "sk8/code/juice/juiceutilscripting.cpp"
#include "sk8/code/juice/skatejuiceextension.cpp"
#include "sk8/code/juice/inireader.cpp"
#include "sk8/code/juice/juiceinireadermanager.cpp"
#include "sk8/code/juice/juicehookmanager.cpp"
#include "sk8/code/juice/juicememlogger.cpp"
#include "sk8/code/juice/skatejuicemessaging.cpp"
#include "sk8/code/juice/juicescriptingmanager.cpp"
#include "sk8/code/juice/juiceskatepresmanager.cpp"
#include "sk8/code/juice/juiceskatesimmanager.cpp"
#include "sk8/code/juice/juiceskatefemanager.cpp"

// The functions below were emitted by the compiler from the class declarations (PDB: compiler
// generated, no source line), so they have no source and the classes do not declare them. The std
// ones are members of the XDK's Dinkumware library templates (<xutility>, <xstring>, <istream>,
// <streambuf>), declared by its own headers.
// 0x82A911F0: Juice::Scripting::Debug::~Debug (compiler-generated)
// 0x82A93920: xcore::IPrintManger::IPrintManger (compiler-generated)
// 0x82A93D98: Sk8::JuiceThreadBroadcaster::~JuiceThreadBroadcaster (compiler-generated)
// 0x82A98C58: Sk8::Physics::GrindPrimitive::GrindPrimitive(const Sk8::Physics::GrindPrimitive &) (compiler-generated)
// 0x82A9AE10: Juice::Scripting::JuiceDebugLines::JuiceDebugLine::operator=(const Juice::Scripting::JuiceDebugLines::JuiceDebugLine &) (compiler-generated)
// 0x82A9AE40: Juice::Scripting::JuiceDebugTexts::JuiceDebugText::operator=(const Juice::Scripting::JuiceDebugTexts::JuiceDebugText &) (compiler-generated)
// 0x82A9C4E8: std::_String_base::~_String_base (compiler-generated)
// 0x82A9C4F0: std::_Iterator_with_base<std::output_iterator_tag,void,void,void,void,std::_Iterator_base>::~_Iterator_with_base (compiler-generated)
// 0x82A9C900: std::_String_base::_String_base (compiler-generated)
// 0x82A9C910: std::_Iterator_with_base<std::output_iterator_tag,void,void,void,void,std::_Iterator_base>::_Iterator_with_base (compiler-generated)
// 0x82A9DD60: std::basic_istream<char,std::char_traits<char> >::sentry::~sentry (compiler-generated)
// 0x82AA4C90: std::_String_val<char,std::allocator<char> >::~_String_val (compiler-generated)
// 0x82AA4C98: std::_Outit_with_base<std::_Iterator_base>::~_Outit_with_base (compiler-generated)
// 0x82AA4D98: std::_Outit_with_base<std::_Iterator_base>::_Outit_with_base (compiler-generated)
// 0x82AB4518: std::ostreambuf_iterator<char,std::char_traits<char> >::~ostreambuf_iterator (compiler-generated)
// 0x82AB4770: std::_Iterator_with_base<std::output_iterator_tag,void,void,void,void,std::_Iterator_base>::_Iterator_with_base(const std::_Iterator_with_base<std::output_iterator_tag,void,void,void,void,std::_Iterator_base> &) (compiler-generated)
// 0x82AB7920: eastl::fixed_string<char,64,0,xcore::eastl_allocator<9,1> >::~fixed_string (compiler-generated)
// 0x82AB7928: eastl::fixed_string<char,100,0,xcore::eastl_allocator<9,1> >::~fixed_string (compiler-generated)
// 0x82AB8938: eastl::fixed_string<char,128,0,xcore::eastl_allocator<9,0> >::~fixed_string (compiler-generated)
// 0x82AB9110: std::_Outit_with_base<std::_Iterator_base>::_Outit_with_base(const std::_Outit_with_base<std::_Iterator_base> &) (compiler-generated)
// 0x82ABD610: xcore::xfixed_string<char,64,9,1,0>::~xfixed_string (compiler-generated)
// 0x82ABD618: xcore::xfixed_string<char,100,9,1,0>::~xfixed_string (compiler-generated)
// 0x82ABD738: xcore::xfixed_string<char,128,9,0,0>::~xfixed_string (compiler-generated)
// 0x82ABDA68: std::ostreambuf_iterator<char,std::char_traits<char> >::ostreambuf_iterator(const std::ostreambuf_iterator<char,std::char_traits<char> > &) (compiler-generated)
// 0x82ABF818: xcore::xfixed_string<char,64,9,1,0>::xfixed_string(const xcore::xfixed_string<char,64,9,1,0> &) (compiler-generated)
// 0x82ABF8A0: xcore::xfixed_string<char,100,9,1,0>::xfixed_string(const xcore::xfixed_string<char,100,9,1,0> &) (compiler-generated)
// 0x82AC1E20: std::_Iterator_with_base<std::output_iterator_tag,void,void,void,void,std::_Iterator_base>::operator=(const std::_Iterator_with_base<std::output_iterator_tag,void,void,void,void,std::_Iterator_base> &) (compiler-generated)
// 0x82AC1EB0: std::_Outit_with_base<std::_Iterator_base>::operator=(const std::_Outit_with_base<std::_Iterator_base> &) (compiler-generated)
// 0x82AC22F8: std::ostreambuf_iterator<char,std::char_traits<char> >::operator=(const std::ostreambuf_iterator<char,std::char_traits<char> > &) (compiler-generated)
// The unit's other compiler output: the scalar/vector deleting destructors of its classes, the vbase
// destructors of the std streams, and the atexit destructors of the console variables its sources
// define (and of the function-local static juicePrintManager in Juice::JuiceUtils::SetCustomXPrintManager).
