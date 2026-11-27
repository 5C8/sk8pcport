// glue/ob_externals_util.cpp - sk83 PhysicsUtility helpers, debug output stubs and debug colours the physics port copies
// call (decomp src/port/inc/obshared/physics/physicsutility.h; externals_map "missing": Skate 1 lacks them). Each is
// written from the sk83_na_m listing (address given), in the decomp's numeric conventions: Normalize = vrsqrtefp + 2
// Newton steps with the zero select (rw::math::vpu::Normalize(v, magnitude)), fallback when |v| is not above
// Math::kBadMagnitude; cross products as the vpermwi/vnmsubfp pair (rw::math::vpu::Cross).

#include "glue/port_prelude.h"
#include "physics/physicsutility.h"
#include "debug/debugoverlay.h"
#include "scaffold/core/math/math.h"

#include <math.h>

using rw::math::vpu::Matrix44Affine;
using rw::math::vpu::Vector3;
using rw::math::vpu::Vector4;
using rw::math::vpu::VecFloat;

namespace {

/// v / |v| when |v| > Math::kBadMagnitude, else `fallback` (the listing's vsel on vcmpgtfp against 0x8337D440).
inline Vector3 NormalizeOrFallback(const Vector3 &v, const Vector3 &fallback)
{
    VecFloat magnitude;
    const Vector3 n = rw::math::vpu::Normalize(v, magnitude);
    return rw::math::vpu::Select(rw::math::vpu::CompGreaterThan(magnitude, ::Math::kBadMagnitude), n, fallback);
}

} // namespace

namespace Sk8 {
namespace OB {
namespace Physics {

// ---- debug colours (runtime-initialised sk83 globals; only debug draws read them) ----------------------------------------
extern const Vector4 kDebugColourRed; const Vector4 kDebugColourRed(1.0f, 0.0f, 0.0f, 1.0f);       // 0x8337E110 (init 0x8324FC38)
extern const Vector4 kLOD_DebugColour_E110; const Vector4 kLOD_DebugColour_E110(1.0f, 0.0f, 0.0f, 1.0f); // 0x8337E110: the same object as kDebugColourRed
// 0x8337E100 / 0x8337E120 / 0x8337E180: values not recovered (debug text colours only; the draw calls are empty in
// sk83_na_m and in the mod): white.
extern const Vector4 kLOD_DebugColour_E100; const Vector4 kLOD_DebugColour_E100(1.0f, 1.0f, 1.0f, 1.0f);
extern const Vector4 kLOD_DebugColour_E120; const Vector4 kLOD_DebugColour_E120(1.0f, 1.0f, 1.0f, 1.0f);
extern const Vector4 kLOD_DebugColour_E180; const Vector4 kLOD_DebugColour_E180(1.0f, 1.0f, 1.0f, 1.0f);

namespace PhysicsUtility {

// 0x82E6CF88 / 0x82E6D0D8 / 0x82E6D408 = Skate 1 PhysicsUtility::ClampVectorWithinMaxLength / ClampVectorWithinAngleRange /
// ClampVectorAWithinRangeOfVectorB (externals_map: same; physicsutility_inline.h in sk83, out of line in this build).
// PORT-FIX (session 20): the two length clamps below compute the length from the three components in scalar float.
// Skate 1's versions (rw::math::vpu::Magnitude) return NaN for a vector whose squared length is denormal (PC vector
// code sees IEEE denormals; the console's VMX flushes them): a walking skater whose desired velocity converged on its
// velocity (difference ~1e-21 m/s) got a NaN velocity in Biped::UpdateVelocity (2 of 3 half-stick walks of 2 s, 800 ->
// 502). Same results otherwise: within range / short -> unchanged, else scaled to the limit.
Vector3 ClampVectorWithinMaxLength(const Vector3 &vect, float maxLength)
{
    XCORE_ASSERT(maxLength >= 0.0f);
    const float x = (float)vect.GetX(), y = (float)vect.GetY(), z = (float)vect.GetZ();
    const float length = sqrtf(x * x + y * y + z * z);
    if (!(length >= rw::math::SMALL_FLOAT))
        return vect;
    const float clampedLength = length < maxLength ? length : maxLength;
    return vect * rw::math::vpu::VecFloat(clampedLength / length);
}

Vector3 ClampVectorWithinAngleRange(const Vector3 &vect, const Vector3 &target, float range)
{
    return ::Sk8::Physics::PhysicsUtility::ClampVectorWithinAngleRange(vect, target, range);
}

Vector3 ClampVectorAWithinRangeOfVectorB(const Vector3 &vectA, const Vector3 &vectB, float range)
{
    XCORE_ASSERT(range >= 0.0f);
    const Vector3 delta = vectA - vectB;
    const float x = (float)delta.GetX(), y = (float)delta.GetY(), z = (float)delta.GetZ();
    const float dist = sqrtf(x * x + y * y + z * z);
    if (!(dist > range))
        return vectA;
    return vectB + delta * rw::math::vpu::VecFloat(range / dist);
}

// 0x82ECAAA0 (sk83_na_m): n = normal normalised (0 when too short); d = v . n; v - n d when d > 0, else v.
Vector3 RemovePositiveComponent(const Vector3 &v, const Vector3 &normal)
{
    const Vector3 n = NormalizeOrFallback(normal, rw::math::vpu::GetVector3_Zero());
    const VecFloat d = rw::math::vpu::Dot(v, n);
    if (d > VecFloat(0.0f))   // vcmpgtfp. against 0x8337D470 (splat 0)
        return v - n * d;
    return v;
}

// 0x830FE788 (sk83_na_m): the point where segment a..b crosses the plane (planePos, planeNormal); false when both ends
// are on the same side (da * db >= 0: bge, so a NaN product goes on). out = a |db| / s + b |da| / s, s = |da| + |db|
// (b * wb first, then fused a * wa).
bool IntersectSegmentPlane(const Vector3 &planePos, const Vector3 &planeNormal, const Vector3 &a, const Vector3 &b,
                           Vector3 &out)
{
    const float da = rw::math::vpu::Dot(planeNormal, a - planePos).GetFloat();
    const float db = rw::math::vpu::Dot(planeNormal, b - planePos).GetFloat();
    if (db * da >= 0.0f)
        return false;
    const float fa = fabsf(da);
    const float fb = fabsf(db);
    const float s = fb + fa;
    const float wa = fb / s;
    const float wb = fa / s;
    out = rw::math::vpu::MultAdd(a, Vector3(VecFloat(wa)), b * VecFloat(wb));
    return true;
}

// 0x830FE848 (sk83_na_m; returns a bool the callers ignore): keeps the direction n between a and b: n projected into
// the plane of a and b (normal c = normalize(a x b)), normalised (p); when |a|^2 |b|^2 |c|^2 |p|^2 < 0.1 (degenerate)
// n is left alone. When p is inside the wedge ((a x p) . c > 0 and (p x b) . c > 0, a NaN counts as inside) n = p,
// else n = whichever of a / b p is closer to (p . a > p . b: a, else b; normalised).
void ClampDirectionBetween(const Vector3 &a, const Vector3 &b, Vector3 &n)
{
    const Vector3 zero = rw::math::vpu::GetVector3_Zero();
    const Vector3 nb = NormalizeOrFallback(b, zero);
    const Vector3 na = NormalizeOrFallback(a, zero);
    const VecFloat nbSq = rw::math::vpu::Dot(nb, nb);
    const VecFloat naSq = rw::math::vpu::Dot(na, na);
    const Vector3 c = NormalizeOrFallback(rw::math::vpu::Cross(na, nb), zero);
    const Vector3 projected = n - c * rw::math::vpu::Dot(c, n);
    const Vector3 p = NormalizeOrFallback(projected, zero);
    const float degenerate = (rw::math::vpu::Dot(c, c) * rw::math::vpu::Dot(p, p) * naSq * nbSq).GetFloat();
    if (!(degenerate >= 0.1f))   // bge to the work, so < 0.1 or NaN returns
        return;
    const float pb = rw::math::vpu::Dot(p, nb).GetFloat();
    const float pa = rw::math::vpu::Dot(p, na).GetFloat();
    const float sideB = rw::math::vpu::Dot(rw::math::vpu::Cross(p, nb), c).GetFloat();
    const float sideA = rw::math::vpu::Dot(rw::math::vpu::Cross(na, p), c).GetFloat();
    if (!(sideA <= 0.0f) && !(sideB <= 0.0f))
    {
        n = p;
        return;
    }
    n = (pa > pb) ? na : nb;
}

// 0x830FF100 (sk83_na_m): debug draw of a trajectory. Skate 1 has no such helper and the mod draws no debug: empty.
void DebugDrawTrajectory(const tTrajectory &trajectory, float time, const Vector4 &colour, int frames)
{
    (void)trajectory;
    (void)time;
    (void)colour;
    (void)frames;
}

// 0x830FF148 (sk83_na_m): where the trajectory crosses the vertical plane through segment p1..p2 (plane normal =
// normalize((p2 - p1) x up x (p2 - p1)), (0,1,0) when degenerate), last crossing (CalcGreatestTimeToIntersectPlane).
// Outputs: the trajectory point at that time, the closest point of the segment, the plane normal, the distance between
// the two points (the decomp's "segmentParam" slot), the time. false when the trajectory never crosses.
bool TrajLinePlaneIntersectTest(const tTrajectory &trajectory, const Vector3 &p1, const Vector3 &p2,
                                Vector3 *trajectoryPoint, Vector3 *segmentPoint, Vector3 *normal, float *segmentParam,
                                float *time)
{
    const Vector3 up(0.0f, 1.0f, 0.0f);
    const Vector3 seg = p2 - p1;
    const Vector3 side = rw::math::vpu::Cross(seg, up);
    const Vector3 planeNormal = NormalizeOrFallback(rw::math::vpu::Cross(side, seg), up);
    tTrajectory::tVecFloat t(0.0f);
    if (!trajectory.CalcGreatestTimeToIntersectPlane(p1, planeNormal, t))
        return false;
    *trajectoryPoint = trajectory.GetPositionAtT(t);
    const Vector3 closest = CalcClosestPointOnLine(*trajectoryPoint, p1, p2);
    *segmentPoint = closest;
    const VecFloat distance = rw::math::vpu::Magnitude(*trajectoryPoint - closest);
    *segmentParam = distance.GetFloat();
    *time = t.GetFloat();
    *normal = planeNormal;
    return true;
}

// 0x830FF3B8 (sk83_na_m; the toml names it CalcDistFromTrajectoryToGroundPlane, the decomp by behaviour): the unit
// vector perpendicular to dir in the vertical plane containing dir, pointing up: n = dir x (up x dir), negated when
// n.y < 0 (VECFLOAT_MINUSONE, else splat(1)), normalised ((0,1,0) when too short).
Vector3 CalcUpNormalPerpendicularTo(const Vector3 &dir)
{
    const Vector3 up(0.0f, 1.0f, 0.0f);
    const Vector3 c1 = rw::math::vpu::Cross(up, dir);
    Vector3 n = rw::math::vpu::Cross(dir, c1);
    const VecFloat sign = (VecFloat(0.0f) > n.GetY()) ? ::Math::VECFLOAT_MINUSONE : VecFloat(1.0f);
    n = n * sign;
    return NormalizeOrFallback(n, up);
}

// 0x83100108 (sk83_na_m): rotation = rw::math::vpu::SLerp(a, b, t) (0x82E7EFF0, the angle output unused); position =
// a.w (1 - t) + b.w t (b.w * t, then fused a.w * (1 - t)).
Matrix44Affine InterpolateMatrix44Affine(const Matrix44Affine &a, const Matrix44Affine &b, const VecFloat &t)
{
    const Vector3 bw = b.wAxis * t;
    const Vector3 w = rw::math::vpu::MultAdd(a.wAxis, Vector3(VecFloat(1.0f) - t), bw);
    VecFloat angle;
    Matrix44Affine result = rw::math::vpu::SLerp(a, b, t, angle);
    result.wAxis = w;
    return result;
}

} // namespace PhysicsUtility
} // namespace Physics

// ---- debug text (sk83 0x831F4B98: an empty function in sk83_na_m) -------------------------------------------------------
namespace Debug {

void DebugPrintVector3(const char *, const Vector3 &, int, int, bool) {}
void DebugOverlayPrintf(::Sk8::Debug::DebugOverlay &, int, int, const Vector4 &, int, const char *, ...) {}
void DrawText2D(::Sk8::Debug::DebugOverlay &, int, int, const Vector4 &, bool, const char *, ...) {}

} // namespace Debug
} // namespace OB
} // namespace Sk8
