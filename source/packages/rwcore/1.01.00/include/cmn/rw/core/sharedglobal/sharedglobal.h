// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Definition of SharedGlobal template.

#ifndef RW_CORE_SHAREDGLOBAL_SHAREDGLOBAL_H
#define RW_CORE_SHAREDGLOBAL_SHAREDGLOBAL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw
{

/// A global object of type T, identified by ID, created on first use. This is the native build's
/// form (rwcore 1.04.02's cross builds share it between modules through an OS global instead): the
/// data is a function-local static.
template <class T, unsigned int ID>
class SharedGlobal
{
public:
    /**
      \brief Gets the global object, constructing it on the first call.
      \return  The object.
    */
    // 0x833C0468: SharedGlobal<rw::DocMessageData, 6>
    // 0x833E8D78: SharedGlobal<rw::core::arena::ArenaManagerData, 1161361742>
    // 0x834577A8: SharedGlobal<rw::graphics::imageoperate::Manager::ManagerPtrWrapper, 1383774869>
    T &Data()
    {
        // In native builds we simply hold the data
        static T sData;
        return sData;
    }
};

} // namespace rw

#endif // RW_CORE_SHAREDGLOBAL_SHAREDGLOBAL_H
