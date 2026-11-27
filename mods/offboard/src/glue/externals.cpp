// glue/externals.cpp - sk83 functions the decomp calls but did not decompile (src/externals/*.tsv in the decomp
// repo) and Skate 1 lacks. Each is written from the sk83 listing (address given); STATUS: draft unless noted.

#include "glue/port_prelude.h"
#include "physics/states/physstates_externals.h"

namespace Sk8 {
namespace OB {
namespace Physics {
namespace PhysicsUtility {

// 0x830FE6C0 (sk83_na_m) Sk8::Physics::PhysicsUtility::CalcClosestPointOnLine: the point of segment a..b nearest p.
// dir = b - a normalised when |b - a| > VECFLOAT_SMALL_SQ (rsqrte + 2 Newton, vrefp + 2 Newton), else left as is;
// t = clamp(dot(dir, p - a), 0, |b - a|) (vminfp / vmaxfp against VECFLOAT_ZERO); result = a + dir * t (vmaddcfp).
rw::math::vpu::Vector3 CalcClosestPointOnLine(const rw::math::vpu::Vector3 &p, const rw::math::vpu::Vector3 &a,
                                              const rw::math::vpu::Vector3 &b)
{
    using namespace rw::math::vpu;
    Vector3 dir = b - a;
    const VecFloat length = Magnitude(dir);
    if (length > ::Math::VECFLOAT_SMALL_SQ)
    {
        dir = dir / length;
    }
    VecFloat t = Dot(dir, p - a);
    t = Min(t, length);
    t = Max(t, VecFloat(0.0f));
    return MultAdd(dir, t, a);
}

} // namespace PhysicsUtility
} // namespace Physics
} // namespace OB
} // namespace Sk8

// ---- allocation (biped_ground ctor: the GrindGeometryAnalyzer) ------------------------------------------------------
// sk83 XCore::EASTL::Category::Alloc 0x82A3F690 allocates in a memory category; the object is freed with delete
// (~PhysState_Biped_Ground), so the port allocates with the global operator new (PORT-FIX: no sk83 heap categories).
#include <new>

namespace XCore {
namespace EASTL {
namespace Category {
void *Alloc(unsigned int size, int category, const char *name, int flags)
{
    (void)category;
    (void)name;
    (void)flags;
    return ::operator new(size);
}
} // namespace Category
} // namespace EASTL
} // namespace XCore

namespace Sk8 {
namespace OB {
namespace Physics {
int gPhysicsHeapCategory = 0;   // 0x832D87F8 (sk83 physics heap category; unused by the port's Alloc)
} // namespace Physics
} // namespace OB
} // namespace Sk8
