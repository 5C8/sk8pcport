// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Macro template of a PhysOut_* block's inline accessors, constructor, Reset and SetResetValues.
/// No include guard: each physout_*.h defines PHYSOUT_CLASS and the block's member lists, then
/// includes this file. List entries, in member order (a comma inside a type is PHYSOUT_COMMA):
///   PHYSOUT_VALUES(X)  X(type, name, reset value)     Get by const reference, Set, reset by assignment
///   PHYSOUT_BOOLS(X)   X(bool, name, reset value)     Get by value, Set, reset by assignment
///   PHYSOUT_STRUCTS(X) X(type, name, reset action)    Get, Manage, Set; PHYSOUT_CALL_RESET or PHYSOUT_NO_RESET
///   PHYSOUT_ARRAYS(X)  X(type, name, index type, count, reset value)  element Get and Set, reset per element
/// The code of each list expansion is on the line of its invocation, as in the PDB: getters 25-44,
/// setters 50-58, constructor 62, Reset 72, SetResetValues 92.

namespace Sk8 {
namespace Physics {

#define PHYSOUT_COMMA ,
#define PHYSOUT_GETTER(type, name, reset) \
    inline const type &PHYSOUT_CLASS::Get##name() const \
    { \
        return m##name; \
    }

// Getters: values and structs by const reference, bools by value, array elements by index.
PHYSOUT_VALUES(PHYSOUT_GETTER)
PHYSOUT_STRUCTS(PHYSOUT_GETTER)
#define PHYSOUT_BOOL_GETTER(type, name, reset) \
    inline const bool PHYSOUT_CLASS::Get##name() const \
    { \
        return m##name; \
    }
PHYSOUT_BOOLS(PHYSOUT_BOOL_GETTER)
#define PHYSOUT_ELEMENT_GETTER(type, name, index, count, reset) \
    inline const type &PHYSOUT_CLASS::Get##name(index i) const \
    { \
        return m##name[i]; \
    }
PHYSOUT_ARRAYS(PHYSOUT_ELEMENT_GETTER)
#define PHYSOUT_MANAGER(type, name, reset) \
    inline type &PHYSOUT_CLASS::Manage##name() \
    { \
        return m##name; \
    }
PHYSOUT_STRUCTS(PHYSOUT_MANAGER)
#define PHYSOUT_SETTER(type, name, reset) \
    inline void PHYSOUT_CLASS::Set##name(const type &val) \
    { \
        m##name = val; \
    }
PHYSOUT_VALUES(PHYSOUT_SETTER)
PHYSOUT_BOOLS(PHYSOUT_SETTER)
PHYSOUT_STRUCTS(PHYSOUT_SETTER)
#define PHYSOUT_ELEMENT_SETTER(type, name, index, count, reset) \
    inline void PHYSOUT_CLASS::Set##name(index i, const type &val) \
    { \
        m##name[i] = val; \
    }
PHYSOUT_ARRAYS(PHYSOUT_ELEMENT_SETTER)

/// Constructs the members, then gives them their reset values.
inline PHYSOUT_CLASS::PHYSOUT_CLASS()
{
    // The struct members are built by their own constructors before the body (that code is on
    // the opening brace); then every member gets the value Reset gives it.


    SetResetValues();

}
/// Restores every member to its reset value.
inline void PHYSOUT_CLASS::Reset()
{
    SetResetValues();


}

#define PHYSOUT_SET_RESET_VALUE(type, name, reset) \
    m##name = reset;
#define PHYSOUT_SET_RESET_ELEMENTS(type, name, index, count, reset) \
    for (unsigned int i = 0; i < count; ++i) \
    { \
        m##name[i] = reset; \
    }
#define PHYSOUT_RESET_STRUCT(type, name, reset) \
    reset(m##name)
#define PHYSOUT_CALL_RESET(member) member.Reset();
#define PHYSOUT_NO_RESET(member)
/// Sets every member to its reset value: values and bools by assignment, arrays element by
/// element, structs through their own Reset (those whose entry says PHYSOUT_CALL_RESET).
inline void PHYSOUT_CLASS::SetResetValues()
{


    PHYSOUT_VALUES(PHYSOUT_SET_RESET_VALUE)
    PHYSOUT_BOOLS(PHYSOUT_SET_RESET_VALUE)




    PHYSOUT_ARRAYS(PHYSOUT_SET_RESET_ELEMENTS)




    PHYSOUT_STRUCTS(PHYSOUT_RESET_STRUCT)

}

} // namespace Physics
} // namespace Sk8

#undef PHYSOUT_COMMA
#undef PHYSOUT_GETTER
#undef PHYSOUT_BOOL_GETTER
#undef PHYSOUT_ELEMENT_GETTER
#undef PHYSOUT_MANAGER
#undef PHYSOUT_SETTER
#undef PHYSOUT_ELEMENT_SETTER
#undef PHYSOUT_SET_RESET_VALUE
#undef PHYSOUT_SET_RESET_ELEMENTS
#undef PHYSOUT_RESET_STRUCT
#undef PHYSOUT_CALL_RESET
#undef PHYSOUT_NO_RESET
#undef PHYSOUT_CLASS
#undef PHYSOUT_VALUES
#undef PHYSOUT_BOOLS
#undef PHYSOUT_STRUCTS
#undef PHYSOUT_ARRAYS
