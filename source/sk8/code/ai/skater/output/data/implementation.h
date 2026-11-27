// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Macro template of an AIOut_* block's inline accessors, constructor, Reset, SetValidation and
/// SetResetValues. No include guard: aiout_audio.h defines AIOUT_CLASS and the block's member lists,
/// then includes this file. List entries, in member order (each member has an m<name>_IsValid bit):
///   AIOUT_VALUES(X)  X(type, name, reset value)   Get by const reference, Set, reset by assignment
///   AIOUT_BOOLS(X)   X(bool, name, reset value)   bit-field flags: Get by value, Set, reset likewise
/// Set marks the member valid. The code of each list expansion is on the line of its invocation,
/// as in the PDB: getters 25 and 32, setters 50 and 51, constructor 62, Reset 72, SetValidation 81,
/// SetResetValues 97.

namespace Sk8 {
namespace AI {

#define AIOUT_GETTER(type, name, reset) \
    inline const type &AIOUT_CLASS::Get##name() const \
    { \
        return m##name; \
    }

// Getters: values by const reference, bit-field flags by value.


AIOUT_VALUES(AIOUT_GETTER)
#define AIOUT_BOOL_GETTER(type, name, reset) \
    inline const bool AIOUT_CLASS::Get##name() const \
    { \
        return m##name; \
    }

AIOUT_BOOLS(AIOUT_BOOL_GETTER)

// Setters: store the value and mark it valid.








#define AIOUT_SETTER(type, name, reset) \
    inline void AIOUT_CLASS::Set##name(const type &val) \
    { \
        m##name = val; \
        m##name##_IsValid = true; \
    }

AIOUT_VALUES(AIOUT_SETTER)
AIOUT_BOOLS(AIOUT_SETTER)








/// Marks every member valid and gives it its reset value.
inline AIOUT_CLASS::AIOUT_CLASS()
{
    SetResetValues();
    SetValidation(true);
}




/// Marks every member invalid and gives it its reset value.
inline void AIOUT_CLASS::Reset()
{
    SetResetValues();
    SetValidation(false);
}

#define AIOUT_SET_VALIDATION(type, name, reset) \
    m##name##_IsValid = val;
/// Sets the IsValid bit of every member to val.
inline void AIOUT_CLASS::SetValidation(bool val)
{
    AIOUT_VALUES(AIOUT_SET_VALIDATION)
    AIOUT_BOOLS(AIOUT_SET_VALIDATION)
}








#define AIOUT_SET_RESET_VALUE(type, name, reset) \
    m##name = reset;
/// Gives every member its reset value; the IsValid bits are left as they are.
inline void AIOUT_CLASS::SetResetValues()
{
    AIOUT_VALUES(AIOUT_SET_RESET_VALUE)
    AIOUT_BOOLS(AIOUT_SET_RESET_VALUE)
}

} // namespace AI
} // namespace Sk8

#undef AIOUT_GETTER
#undef AIOUT_BOOL_GETTER
#undef AIOUT_SETTER
#undef AIOUT_SET_VALIDATION
#undef AIOUT_SET_RESET_VALUE
#undef AIOUT_CLASS
#undef AIOUT_VALUES
#undef AIOUT_BOOLS
