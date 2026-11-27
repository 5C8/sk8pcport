// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Stimulus filter expressions: the stack machine that evaluates an Expression's opcodes and the
/// float functions expressions can call by name.

#include "eventsysinternal.h"
#include "eventsys/runtime/eventsys.h"
#include "EASTL/map.h"
#include "EASTL/vector.h"

#include "eventsysdata.h"
#include "EASTL/algorithm.h"
#include "EASTL/sort.h"

#include <math.h>

static bool gInited;
namespace EventSys {
namespace Internal {

/// A function expressions can call by name (the kExpOpCode_Func1..4 opcodes): the hash of its
/// name and the function, which takes one to four values. Function tables are sorted by name hash.
struct FuncDesc
{
    typedef ExprValType (*Func_t)(ExprValType);
    EventSys::Hash32 mNameHash;
    ExprValType (*mFunc)(ExprValType);

    ExprValType Call(ExprValType, ExprValType, ExprValType, ExprValType);

    ExprValType Call(ExprValType, ExprValType, ExprValType);

    ExprValType Call(ExprValType, ExprValType);

    ExprValType Call(ExprValType);

    FuncDesc(const FuncDesc &src);

    FuncDesc(const char *, ExprValType (*)(ExprValType, ExprValType, ExprValType, ExprValType));

    FuncDesc(const char *name, ExprValType (*func)(ExprValType, ExprValType, ExprValType));

    FuncDesc(const char *name, ExprValType (*func)(ExprValType, ExprValType));

    FuncDesc(const char *name, ExprValType (*func)(ExprValType));

    FuncDesc(unsigned int nameHash);

    bool operator<(const FuncDesc &rhs) const;
};

/// One table of expression functions (eventexpressions.cpp keeps one per argument count), sorted
/// by name hash.
class FuncMap : public eastl::vector<FuncDesc,eastl_alloc>
{
};

/// Function types of the expression functions that take two, three and four values.
typedef ExprValType (*Func2_t)(ExprValType, ExprValType);
typedef ExprValType (*Func3_t)(ExprValType, ExprValType, ExprValType);
typedef ExprValType (*Func4_t)(ExprValType, ExprValType, ExprValType, ExprValType);

/// The deepest an expression's value stack can get.
enum { kMaxStackDepth = 128 };

/**
  \brief Reinterprets a value as another type of the same size (FuncDesc stores every function
         as the one-value type Func_t).
  \param from  The value.
  \return      Its bits as a To.
*/
// 0x83721DC8: NastyCast<ExprValType (*)(ExprValType), ExprValType (*)(ExprValType, ExprValType)>
// 0x83721DD0: NastyCast<ExprValType (*)(ExprValType), ExprValType (*)(ExprValType, ExprValType, ExprValType)>
template <typename To, typename From>
To NastyCast(From from)
{
    union
    {
        From in;
        To out;
    } value;

    value.in = from;
    return value.out;
}

/**
  \brief Calls the function with one value.
*/
// 0x8371FAA0
ExprValType FuncDesc::Call(ExprValType a)
{
    return mFunc(a);
}

/**
  \brief Calls the function (registered as taking two values) with two values.
*/
// 0x8371FAE8
ExprValType FuncDesc::Call(ExprValType a, ExprValType b)
{
    return reinterpret_cast<Func2_t>(mFunc)(a, b);
}

/**
  \brief Calls the function (registered as taking three values) with three values.
*/
// 0x8371FB38
ExprValType FuncDesc::Call(ExprValType a, ExprValType b, ExprValType c)
{
    return reinterpret_cast<Func3_t>(mFunc)(a, b, c);
}

/**
  \brief Calls the function (registered as taking four values) with four values.
*/
// 0x8371FB88
ExprValType FuncDesc::Call(ExprValType a, ExprValType b, ExprValType c, ExprValType d)
{
    return reinterpret_cast<Func4_t>(mFunc)(a, b, c, d);
}

/**
  \brief Constructs the search key for a function name hash (the function is left unset).
*/
// 0x8371FBE0
FuncDesc::FuncDesc(unsigned int nameHash)
: mNameHash(nameHash)
{
}

/**
  \brief Constructs the entry of a function that takes one value.
*/
// 0x8371FBE8
FuncDesc::FuncDesc(const char *name, ExprValType (*func)(ExprValType))
: mNameHash(name)
, mFunc(func)
{
}

/**
  \brief Constructs the entry of a function that takes two values.
*/
// 0x837238C8
FuncDesc::FuncDesc(const char *name, ExprValType (*func)(ExprValType, ExprValType))
: mNameHash(name)
, mFunc(NastyCast<Func_t>(func))
{
}

/**
  \brief Constructs the entry of a function that takes three values.
*/
// 0x83723908
FuncDesc::FuncDesc(const char *name, ExprValType (*func)(ExprValType, ExprValType, ExprValType))
: mNameHash(name)
, mFunc(NastyCast<Func_t>(func))
{
}

// 0x8371FC28
FuncDesc::FuncDesc(const FuncDesc &src)
: mNameHash(src.mNameHash)
, mFunc(src.mFunc)
{
}

/**
  \brief Orders the entries by name hash (the function tables are sorted by it).
*/
// 0x8371FC40
bool FuncDesc::operator<(const FuncDesc &rhs) const
{
    return mNameHash < rhs.mNameHash;
}

/// The function tables, indexed by the number of values the functions take (1 to 4; 0 is unused).
static FuncMap gFunctions[5];

/// sin of the value.
// 0x8371FC58
static ExprValType eval_sinf(ExprValType v)
{
    ExprValType result;
    result.f = sinf(v.f);
    return result;
}

/// cos of the value.
// 0x8371FC90
static ExprValType eval_cosf(ExprValType v)
{
    ExprValType result;
    result.f = cosf(v.f);
    return result;
}

/// tan of the value.
// 0x8371FCC8
static ExprValType eval_tanf(ExprValType v)
{
    ExprValType result;
    result.f = tanf(v.f);
    return result;
}

/// asin of the value.
// 0x8371FD00
static ExprValType eval_asinf(ExprValType v)
{
    ExprValType result;
    result.f = asinf(v.f);
    return result;
}

/// acos of the value.
// 0x8371FD38
static ExprValType eval_acosf(ExprValType v)
{
    ExprValType result;
    result.f = acosf(v.f);
    return result;
}

/// atan of the value.
// 0x8371FD70
static ExprValType eval_atanf(ExprValType v)
{
    ExprValType result;
    result.f = atanf(v.f);
    return result;
}

/// atan2(v1, v2).
// 0x8371FDA8
static ExprValType eval_atan2f(ExprValType v1, ExprValType v2)
{
    ExprValType result;
    result.f = atan2f(v1.f, v2.f);
    return result;
}

/// sinh of the value.
// 0x8371FDE8
static ExprValType eval_sinhf(ExprValType v)
{
    ExprValType result;
    result.f = sinhf(v.f);
    return result;
}

/// cosh of the value.
// 0x8371FE20
static ExprValType eval_coshf(ExprValType v)
{
    ExprValType result;
    result.f = coshf(v.f);
    return result;
}

/// tanh of the value.
// 0x8371FE58
static ExprValType eval_tanhf(ExprValType v)
{
    ExprValType result;
    result.f = tanhf(v.f);
    return result;
}

/// e to the power of the value.
// 0x8371FE90
static ExprValType eval_expf(ExprValType v)
{
    ExprValType result;
    result.f = expf(v.f);
    return result;
}

/// Natural logarithm of the value.
// 0x8371FEC8
static ExprValType eval_logf(ExprValType v)
{
    ExprValType result;
    result.f = logf(v.f);
    return result;
}

/// Base-10 logarithm of the value.
// 0x8371FF00
static ExprValType eval_log10f(ExprValType v)
{
    ExprValType result;
    result.f = log10f(v.f);
    return result;
}

/// Remainder of v1 / v2.
// 0x8371FF38
static ExprValType eval_fmodf(ExprValType v1, ExprValType v2)
{
    ExprValType result;
    result.f = fmodf(v1.f, v2.f);
    return result;
}

/// v1 to the power of v2.
// 0x8371FF78
static ExprValType eval_powf(ExprValType v1, ExprValType v2)
{
    ExprValType result;
    result.f = powf(v1.f, v2.f);
    return result;
}

/// Square root of the value.
// 0x8371FFB8
static ExprValType eval_sqrtf(ExprValType v)
{
    ExprValType result;
    result.f = sqrtf(v.f);
    return result;
}

/// The value rounded up.
// 0x8371FFD0
static ExprValType eval_ceilf(ExprValType v)
{
    ExprValType result;
    result.f = ceilf(v.f);
    return result;
}

/// Absolute value.
// 0x83720008
static ExprValType eval_fabsf(ExprValType v)
{
    ExprValType result;
    result.f = fabsf(v.f);
    return result;
}

/// The value rounded down.
// 0x83720020
static ExprValType eval_floorf(ExprValType v)
{
    ExprValType result;
    result.f = floorf(v.f);
    return result;
}

/// The value rounded to the nearest integer, halves away from zero for positive values. Negative
/// values are rounded with floor as well (floor(v - 0.5)), so -1.2 gives -2.
// 0x83720058
static ExprValType eval_roundf(ExprValType v)
{
    ExprValType result;
    result.f = floorf(v.f + ((v.f >= 0.0f) ? 0.5f : -0.5f));
    return result;
}

/// Length of the 2D vector (x, y).
// 0x837200A8
static ExprValType eval_hypotf(ExprValType x, ExprValType y)
{
    ExprValType result;
    result.f = sqrtf(x.f * x.f + y.f * y.f);
    return result;
}

/// Length of the 3D vector (x, y, z).
// 0x837200D0
static ExprValType eval_hypot3d(ExprValType x, ExprValType y, ExprValType z)
{
    ExprValType result;
    result.f = sqrtf(x.f * x.f + y.f * y.f + z.f * z.f);
    return result;
}

/**
  \brief Fills the function tables on first use: each function goes into the table of its value
         count under the hash of its expression name, then every table is sorted by name hash.
*/
// 0x837308A0
static void InitializeTables()
{
    if (gInited)
        return;

    gFunctions[1].push_back(FuncDesc("sin", eval_sinf));
    gFunctions[1].push_back(FuncDesc("cos", eval_cosf));
    gFunctions[1].push_back(FuncDesc("tan", eval_tanf));
    gFunctions[1].push_back(FuncDesc("asin", eval_asinf));
    gFunctions[1].push_back(FuncDesc("acos", eval_acosf));
    gFunctions[1].push_back(FuncDesc("atan", eval_atanf));
    gFunctions[2].push_back(FuncDesc("atan2", eval_atan2f));
    gFunctions[1].push_back(FuncDesc("sinh", eval_sinhf));
    gFunctions[1].push_back(FuncDesc("cosh", eval_coshf));
    gFunctions[1].push_back(FuncDesc("tanh", eval_tanhf));
    gFunctions[1].push_back(FuncDesc("exp", eval_expf));
    gFunctions[1].push_back(FuncDesc("log", eval_logf));
    gFunctions[1].push_back(FuncDesc("log10", eval_log10f));
    gFunctions[2].push_back(FuncDesc("mod", eval_fmodf));
    gFunctions[2].push_back(FuncDesc("pow", eval_powf));
    gFunctions[1].push_back(FuncDesc("sqrt", eval_sqrtf));
    gFunctions[1].push_back(FuncDesc("ceil", eval_ceilf));
    gFunctions[1].push_back(FuncDesc("abs", eval_fabsf));
    gFunctions[1].push_back(FuncDesc("floor", eval_floorf));
    gFunctions[1].push_back(FuncDesc("round", eval_roundf));
    gFunctions[2].push_back(FuncDesc("hypot", eval_hypotf));
    gFunctions[3].push_back(FuncDesc("hypot3d", eval_hypot3d));

    // The call opcodes find functions by binary search.
    for (int table = 0; table < 5; ++table)
        eastl::sort(gFunctions[table].begin(), gFunctions[table].end());

    gInited = true;
}

/**
  \brief Calls the one-value function with name hash f (kExpOpCode_Func1).
  \param f   Name hash of the function; it must be in the table.
  \param p1  The value.
  \return    The function's result.
*/
// 0x8372A320
// (#line: the shipped file has this function on line 132, the assert on line 134.)
#line 131
ExprValType func1f(unsigned int f, ExprValType p1)
{
    FuncMap::iterator iter = eastl::lower_bound(gFunctions[1].begin(), gFunctions[1].end(), FuncDesc(f));
    XCORE_ASSERT((iter != gFunctions[1].end()) && ((*iter).mNameHash.Value == f));
    return (*iter).Call(p1);
}

/**
  \brief Calls the two-value function with name hash f (kExpOpCode_Func2).

  As in func3f and func4f, the assert compares the search result with the end of the one-value
  table (gFunctions[1]), not with the end of the table searched.
*/
// 0x8372A3E8
// (#line: the shipped file has this function on line 139, the assert on line 141.)
#line 138
ExprValType func2f(unsigned int f, ExprValType p1, ExprValType p2)
{
    FuncMap::iterator iter = eastl::lower_bound(gFunctions[2].begin(), gFunctions[2].end(), FuncDesc(f));
    XCORE_ASSERT((iter != gFunctions[1].end()) && ((*iter).mNameHash.Value == f));
    return (*iter).Call(p1, p2);
}

/**
  \brief Calls the three-value function with name hash f (kExpOpCode_Func3).
*/
// 0x8372A4A0
// (#line: the shipped file has this function on line 146, the assert on line 148.)
#line 145
ExprValType func3f(unsigned int f, ExprValType p1, ExprValType p2, ExprValType p3)
{
    FuncMap::iterator iter = eastl::lower_bound(gFunctions[3].begin(), gFunctions[3].end(), FuncDesc(f));
    XCORE_ASSERT((iter != gFunctions[1].end()) && ((*iter).mNameHash.Value == f));
    return (*iter).Call(p1, p2, p3);
}

/**
  \brief Calls the four-value function with name hash f (kExpOpCode_Func4).
*/
// 0x8372A560
// (#line: the shipped file has this function on line 153, the assert on line 155.)
#line 152
ExprValType func4f(unsigned int f, ExprValType p1, ExprValType p2, ExprValType p3, ExprValType p4)
{
    FuncMap::iterator iter = eastl::lower_bound(gFunctions[4].begin(), gFunctions[4].end(), FuncDesc(f));
    XCORE_ASSERT((iter != gFunctions[1].end()) && ((*iter).mNameHash.Value == f));
    return (*iter).Call(p1, p2, p3, p4);
}

/**
  \brief Logical and of two values (non-zero is true).
  \return  1.0 when both values are non-zero, else 0.0.
*/
// 0x83720108
ExprValType andf(ExprValType a, ExprValType b)
{
    ExprValType result;
    result.f = (a.f != 0.0f && b.f != 0.0f) ? 1.0f : 0.0f;
    return result;
}

/**
  \brief Logical or of two values (non-zero is true).
  \return  1.0 when either value is non-zero, else 0.0.
*/
// 0x83720170
ExprValType orf(ExprValType a, ExprValType b)
{
    ExprValType result;
    result.f = (a.f != 0.0f || b.f != 0.0f) ? 1.0f : 0.0f;
    return result;
}

/**
  \brief Runs an expression's opcodes on a value stack.

  Literal, Input and the call opcodes each take the next word of the expression's parameter list
  (a literal's bits, an input's name, a function's name hash); the other opcodes work on the stack
  alone. Booleans are 1.0 and 0.0.

  \param expr     The expression.
  \param lookup   Returns the value of an input: called with the input's name, 0, context and
                  values.
  \param context  Passed to lookup.
  \param values   Passed to lookup.
  \return         The stack slot above the last value computed: the shipped code returns *top
                  where top is the next free slot, not the value on top of the stack.
*/
// 0x837310E0
ExprValType EvaluateExpression(const EventSys::Data::Expression *expr, ExprValType (*lookup)(unsigned int, unsigned int, const void *, const ExprValType *), const void *context, const ExprValType *values)
{
    InitializeTables();

    const unsigned int *operand = expr->ParamNames();
    const unsigned char *opCode = expr->OpCodes();

    ExprValType stack[kMaxStackDepth];
    ExprValType *top = stack;   // the next free slot

    for (unsigned int remaining = expr->mNumOpCodes; remaining != 0; --remaining)
    {
        switch (*opCode++)
        {
            case EventSys::Data::kExpOpCode_Literal:
                top->u = *operand++;
                ++top;
                break;

            case EventSys::Data::kExpOpCode_Input:
                *top = lookup(*operand++, 0, context, values);
                ++top;
                break;

            case EventSys::Data::kExpOpCode_Add:
                top[-2].f = top[-2].f + top[-1].f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_Sub:
                top[-2].f = top[-2].f - top[-1].f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_Mul:
                top[-2].f = top[-2].f * top[-1].f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_Div:
                top[-2].f = top[-2].f / top[-1].f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_Pow:
                top[-2].f = powf(top[-2].f, top[-1].f);
                --top;
                break;

            case EventSys::Data::kExpOpCode_Negate:
                top[-1].f = -top[-1].f;
                break;

            case EventSys::Data::kExpOpCode_Not:
                top[-1].f = (top[-1].f == 0.0f) ? 1.0f : 0.0f;
                break;

            case EventSys::Data::kExpOpCode_And:
                top[-2] = andf(top[-2], top[-1]);
                --top;
                break;

            case EventSys::Data::kExpOpCode_Or:
                top[-2] = orf(top[-2], top[-1]);
                --top;
                break;

            // NotEqual shares Equal's code in the shipped binary: it also gives 1.0 for equal values.
            case EventSys::Data::kExpOpCode_Equal:
            case EventSys::Data::kExpOpCode_NotEqual:
                top[-2].f = (top[-2].f == top[-1].f) ? 1.0f : 0.0f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_Less:
                top[-2].f = (top[-2].f < top[-1].f) ? 1.0f : 0.0f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_LessEqual:
                top[-2].f = (top[-2].f <= top[-1].f) ? 1.0f : 0.0f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_Greater:
                top[-2].f = (top[-2].f > top[-1].f) ? 1.0f : 0.0f;
                --top;
                break;

            case EventSys::Data::kExpOpCode_GreaterEqual:
                top[-2].f = (top[-2].f >= top[-1].f) ? 1.0f : 0.0f;
                --top;
                break;

            // condition, value if true, value if false
            case EventSys::Data::kExpOpCode_Select:
                top[-3] = (top[-3].f != 0.0f) ? top[-2] : top[-1];
                top -= 2;
                break;

            case EventSys::Data::kExpOpCode_Func1:
                top[-1] = func1f(*operand++, top[-1]);
                break;

            case EventSys::Data::kExpOpCode_Func2:
                top[-2] = func2f(*operand++, top[-2], top[-1]);
                top -= 1;
                break;

            case EventSys::Data::kExpOpCode_Func3:
                top[-3] = func3f(*operand++, top[-3], top[-2], top[-1]);
                top -= 2;
                break;

            case EventSys::Data::kExpOpCode_Func4:
                top[-4] = func4f(*operand++, top[-4], top[-3], top[-2], top[-1]);
                top -= 3;
                break;

            default:    // kExpOpCode_Nop
                break;
        }
    }

    return *top;
}

} // namespace Internal
} // namespace EventSys
