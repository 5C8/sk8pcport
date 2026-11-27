// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RenderWare target pointers on a host whose pointers match the target's (xbox2): an RwPtr is
/// the native T *, and the RwPtr functions are plain pointer and offset arithmetic.

#ifndef RW_CORE_BASE_RWPTR_PTRNATIVE_H
#define RW_CORE_BASE_RWPTR_PTRNATIVE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace rw {

/**
  \brief Converts a target pointer to an offset (its address as a 32 bit integer).
  \param ptr  The pointer.
  \return     The offset.
*/
// 0x833E13D8: RwPtrToOffset<void> (one of 47 instantiations)
template <typename T>
inline unsigned int RwPtrToOffset(const T *ptr)
{
    return reinterpret_cast<unsigned int>(ptr);
}

/**
  \brief Converts an offset back to a target pointer.
  \param offset  The offset.
  \return        The pointer.
*/
// 0x833E14C8: RwPtrFromOffset<void> (one of 49 instantiations)
template <typename T>
inline T *RwPtrFromOffset(unsigned int offset)
{
    return reinterpret_cast<T *>(offset);
}

/**
  \brief Adds a byte offset to a target pointer.
  \param ptr     The pointer.
  \param offset  The number of bytes to add.
  \return        The moved pointer.
*/
// 0x833E1680: RwPtrAddOffset<void> (one of 19 instantiations)
template <typename T>
inline T *RwPtrAddOffset(T *ptr, unsigned int offset)
{
    return RwPtrFromOffset<T>(RwPtrToOffset(ptr) + offset);
}

/**
  \brief Subtracts a byte offset from a target pointer.
  \param ptr     The pointer.
  \param offset  The number of bytes to subtract.
  \return        The moved pointer.
*/
// 0x833E1688: RwPtrSubtractOffset<void> (one of 18 instantiations)
template <typename T>
inline T *RwPtrSubtractOffset(T *ptr, unsigned int offset)
{
    return RwPtrFromOffset<T>(RwPtrToOffset(ptr) - offset);
}

/**
  \brief Turns a pointer relative to a base (an offset) into an absolute pointer.
  \param ptr   The relative pointer.
  \param base  The base it is relative to.
  \return      base + ptr.
*/
// 0x833E3988: RwPtrAddBasePtr<void> (one of 14 instantiations)
template <typename ValueType>
ValueType *RwPtrAddBasePtr(ValueType *ptr, const void *base)
{
    return RwPtrAddOffset(ptr, RwPtrToOffset(base));
}

/**
  \brief Turns an absolute pointer into one relative to a base (an offset).
  \param ptr   The absolute pointer.
  \param base  The base to make it relative to.
  \return      ptr - base.
*/
// 0x833E3990: RwPtrSubtractBasePtr<void> (one of 13 instantiations)
template <typename ValueType>
ValueType *RwPtrSubtractBasePtr(ValueType *ptr, const void *base)
{
    return RwPtrSubtractOffset(ptr, RwPtrToOffset(base));
}

/**
  \brief Converts a target pointer to a host pointer (the same pointer here).
  \param ptr  The target pointer.
  \return     The host pointer.
*/
// 0x828812A0: RwPtrToHostPtr<void> (one of 40 instantiations)
template <typename T>
inline T *RwPtrToHostPtr(T *ptr)
{
    return ptr;
}

/// A target pointer reinterpreted as a pointer to another type (a plain reinterpret_cast here).
template <typename T>
class RwPtrReinterpretCast
{
public:
    /**
      \brief Takes the pointer to reinterpret.
      \param other  The pointer, of any type.
    */
    // 0x833E1558: RwPtrReinterpretCast<ArenaTypeReg *>::RwPtrReinterpretCast<ArenaSectionTypes>
    // 0x833E1570: RwPtrReinterpretCast<ArenaDictEntry *>::RwPtrReinterpretCast<void>
    template <typename U>
    RwPtrReinterpretCast(U *other)
      : m_ptr(reinterpret_cast<T *>(other))
    {
    }

    /**
      \brief Yields the pointer as a T *.
    */
    // 0x833E13A0: RwPtrReinterpretCast<ArenaTypeReg *>
    // 0x833E13A8: RwPtrReinterpretCast<ArenaDictEntry *>
    operator T *() const
    {
        return m_ptr;
    }

private:
    T *m_ptr;
};

} // namespace rw

#endif // RW_CORE_BASE_RWPTR_PTRNATIVE_H
