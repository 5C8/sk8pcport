// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Inertia utilities: the inertia tensors and volumes of the primitive collision volumes, the
/// volume integral matrices of composite volumes, and the mass properties of part definitions.
///
/// Written as the reference (rwphysics_parts 6.08.04 rwpinertiautils.cpp) where this version
/// matches; this older version diagonalizes the inertia tensor itself (cyclic Jacobi, below)
/// where the reference calls rwmath. The #line directives put the assertions on the lines of the
/// original source (they pass __LINE__).

#include "rw/collision/aggregatevolume.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/cylinder.h"
#include "rw/collision/mappedarray.h"
#include "rw/core/debug/debug.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/math.h"
#include "rw/physics/inertiautils.h"
#include "rw/physics/partdefinition.h"

#include <time.h>

using namespace rw::math::vpu;
using rw::collision::Volume;

namespace rw {
namespace physics {

static const float InertiaIdentityTolerance = 0.001f;

/**
  \internal
  The minimum radius is the smallest radius that can be used to compute a feasible inertia tensor.
  Since the volume of a sphere is proportional to radius cubed, and the inertia is proportional to
  radius squared, and with unit density, they are multiplied, so the smallest radius must be
  greater than the fifth root of the minimum reciprocal.
*/
#define MINIMUM_RADIUS (1.0e-7f)

/**
  \internal
  The minimum length ratio is the smallest ratio of two dimensions of a volume that can be used to
  compute a feasible inertia tensor. The tensor values are proportional to length squared, so a
  ratio of .05 will produce inertia diag components that differ by a factor of up to 400. Too large
  inertia ratios make the solver converge slower.
*/
#define MINIMUM_LENGTH_RATIO (0.05f)

static unsigned int ComputeVolumeIntegral(const Volume &vol, Matrix44 &result);

unsigned int JacobiRowCyclic(Matrix33 &tensor, Matrix33 &rotation, unsigned int maxiter, float tolerance);

/**
  \internal
  \brief The moment of inertia of a fat box about one axis, per unit mass.
  \param x  Half the box size along one of the other two axes, not including fatness.
  \param y  Half the box size along the other one.
  \param r  The fatness (radius) of the box.
  \return   The moment of inertia.
*/
// 0x8343A5B8
static float FatBoxMoment(float x, float y, float r)
{
    return ((x + y) * r * 2.0f + x * x + y * y) * (1.0f / 3.0f) + r * r * 0.5f;
}

/**
  \internal
  \brief Computes the inertia properties of a box.

  This returns the total volume of the box and the diagonal inertia tensor, assuming unit mass.

  \param x     One half x dimension of the box not including fatness (must not be negative).
  \param y     One half y dimension of the box not including fatness (must not be negative).
  \param z     One half z dimension of the box not including fatness (must not be negative).
  \param r     The fatness of the box (zero or positive).
  \param diag  Receives the inertia moments about the principal axes.
  \return      The volume.
*/
// 0x8343A5F8
float ComputeFatBoxInertia(float x, float y, float z, float r, Vector3 &diag)
{
#line 125
    rwASSERTM(x >= 0.0f && y >= 0.0f && z >= 0.0f && r >= 0.0f, ("All dimensions of the box "
        "(%g %g %g) and the radius (%g) must be not negative.", x, y, z, r));

    // Compute the smallest legal dimension. To do this, first find the longest dimension plus
    // radius. Then multiply it by the minimum ratio (and make sure it is at least the minimum
    // radius) and subtract the radius.
    float v = rw::math::fpu::Max((rw::math::fpu::Max(x, rw::math::fpu::Max(y, z)) + r) * MINIMUM_LENGTH_RATIO, MINIMUM_RADIUS) - r;

    x = rw::math::fpu::Max(x, v);
    y = rw::math::fpu::Max(y, v);
    z = rw::math::fpu::Max(z, v);

    diag = Vector3(FatBoxMoment(z, y, r), FatBoxMoment(x, z, r), FatBoxMoment(x, y, r));

    // The box, its six faces extruded by r, its twelve edges as quarter cylinders and its eight
    // corners as sphere octants.
    return ((x * (y + z) + y * z) * 8.0f + (r * (2.0f / 3.0f) + x + y + z) * r * 6.28318548f) * r +
           x * y * z * 8.0f;
}

/**
  \brief Builds the volume integral matrix of a body from its principal moments of inertia.
  \param result  Receives the integral matrix.
  \param diag    The principal moments of inertia per unit mass.
  \param volint  The volume.
*/
// 0x8343E388
void ConstructIntegral(Matrix44 &result, const Vector3 &diag, float volint)
{
    float x = diag.GetX();
    float y = diag.GetY();
    float z = diag.GetZ();

    result = Matrix44((y + z - x) * volint * 0.5f, 0.0f, 0.0f, 0.0f,
                      0.0f, (x + z - y) * volint * 0.5f, 0.0f, 0.0f,
                      0.0f, 0.0f, (x + y - z) * volint * 0.5f, 0.0f,
                      0.0f, 0.0f, 0.0f, volint);
}

/**
  \brief Transforms a volume integral matrix: integral = Transpose(tm) * integral * tm.
  \param integral  The integral matrix.
  \param tm        The transform, or NULL for none.
*/
// 0x8343E470
void TransformIntegral(Matrix44 &integral, const Matrix44Affine *tm)
{
    if (tm != NULL)
    {
        // The 4x4 matrix of tm.
        Matrix44 temp;
        temp.XAxis().Set(tm->GetX().GetX(), tm->GetX().GetY(), tm->GetX().GetZ(), 0.0f);
        temp.YAxis().Set(tm->GetY().GetX(), tm->GetY().GetY(), tm->GetY().GetZ(), 0.0f);
        temp.ZAxis().Set(tm->GetZ().GetX(), tm->GetZ().GetY(), tm->GetZ().GetZ(), 0.0f);
        temp.WAxis().Set(tm->GetW().GetX(), tm->GetW().GetY(), tm->GetW().GetZ(), 1.0f);

        integral *= temp;
        temp = Transpose(temp);
        integral = Mult(temp, integral);
    }
}

/**
  \internal
  \brief Computes the integral matrix of a mapped array: the sum of its child volumes' integrals.
  \param map     A mapped array.
  \param result  Receives the integral matrix.
  \return        Whether any child volume had an integral.
*/
// 0x8343A808
static unsigned int ComputeMappedArrayIntegral(rw::collision::MappedArray &map, Matrix44 &result)
{
    unsigned int i, numfound;
    Matrix44 childIntegral;

    unsigned int numchild = map.GetVolumeCount();
    Volume *child = map.GetVolumeArray();

    numfound = 0;
    result = GetMatrix44_Zero();

    for (i = 0; i < numchild; ++i)
    {
        if (ComputeVolumeIntegral(child[i], childIntegral))
        {
            numfound++;
            result += childIntegral;
        }
    }

    return static_cast<unsigned int>(numfound > 0);
}

/**
  \internal
  \brief Computes the integral matrix of a volume.

  Called by ComputeMassProperties for the part's volume; the integrals of the volumes of an
  aggregate are added together.

  \param vol     A volume.
  \param result  Receives the integral matrix.
  \return        Whether the integral could be computed.
*/
// 0x8343F608
static unsigned int ComputeVolumeIntegral(const Volume &vol, Matrix44 &result)
{
    float volint;
    Vector3 diag, temp;
    Matrix44Affine tm;
    AABBoxTemplate<Matrix44Affine, Vector3, rw::collision::AABBoxMemoryDumpPolicy> bbox;
    rw::collision::VolumeType voltype = vol.GetType();

    // A null volume has no integral.
    if (voltype == rw::collision::VOLUMETYPENULL)
    {
        return FALSE;
    }

    // A simple volume: its inertia moved by its relative transform.
    if (ComputeSimpleInertia(vol, diag, volint))
    {
        ConstructIntegral(result, diag, volint);
        TransformIntegral(result, vol.GetRelativeTransform());
        return TRUE;
    }

    // A mapped array: the sum of its children, moved by its relative transform.
    if (voltype == rw::collision::VOLUMETYPEAGGREGATE)
    {
        rw::collision::Aggregate *aggregate = static_cast<const rw::collision::AggregateVolume &>(vol).GetAggregate();
        rw::collision::ObjectType aggregatetype = aggregate->GetType();

        if (aggregatetype == rw::collision::RWCOBJECTTYPE_SIMPLEMAPPEDARRAY ||
            aggregatetype == rw::collision::RWCOBJECTTYPE_KDTREEMAPPEDARRAY)
        {
            if (ComputeMappedArrayIntegral(*static_cast<rw::collision::MappedArray *>(aggregate), result))
            {
                TransformIntegral(result, vol.GetRelativeTransform());
            }
            return TRUE;
        }
    }

    // Any other volume: estimate the inertia from its bounding box (a triangle's in its own
    // frame first).
    if ((voltype == rw::collision::VOLUMETYPETRIANGLE && vol.GetBBox(NULL, FALSE, bbox)) ||
        vol.GetBBox(vol.GetRelativeTransform(), FALSE, bbox))
    {
        temp = (bbox.Max() - bbox.Min()) * VecFloat(0.5f);   // BBox half size

        volint = ComputeFatBoxInertia(temp.GetX(), temp.GetY(), temp.GetZ(), 0.0f, diag);

        tm = GetMatrix44Affine_Identity();
        tm.WAxis() = bbox.Min() + temp;                         // BBox center point

        ConstructIntegral(result, diag, volint);
        TransformIntegral(result, &tm);
        return TRUE;
    }
    return FALSE;
}

/**
  \brief Computes the inertia of a sphere. The radius is clamped to a small positive value.
  \param radius  The radius.
  \param diag    Receives the principal moments of inertia per unit mass.
  \return        The volume.
*/
// 0x8343A8E0
float ComputeSphereInertia(float radius, Vector3 &diag)
{
    radius = rw::math::fpu::Max(radius, MINIMUM_RADIUS);
    float moment = radius * radius * 0.4f;
    diag = Vector3(moment, moment, moment);
    return radius * radius * radius * 4.18879032f;
}

/**
  \brief Computes the inertia of a capsule. The radius is clamped to a small positive value and to
         a minimum ratio of the half height.
  \param radius      The radius.
  \param halfHeight  Half the length of the capsule's axis.
  \param diag        Receives the principal moments of inertia per unit mass.
  \return            The volume.
*/
// 0x8343A938
float ComputeCapsuleInertia(float radius, float halfHeight, Vector3 &diag)
{
    radius = rw::math::fpu::Max(radius, MINIMUM_RADIUS);
    radius = rw::math::fpu::Max(radius, halfHeight * MINIMUM_LENGTH_RATIO);

    float r = radius;
    float h = halfHeight;
    float moment = ((((r * 1.6f + h * 0.75f) * r + h * h * 4.0f) * r + h * h * h) / (r * 4.0f + h * 3.0f));
    diag = Vector3(moment, moment, r * r * 0.4f);
    return (r * 1.33333337f + h * 2.0f) * r * r * rw::math::fpu::PI;
}

/**
  \brief Computes the inertia of a (hollow, fat) cylinder.
  \param innerRadius  The radius of the cylinder's core.
  \param outerRadius  The fatness added around it.
  \param halfHeight   Half the length of the cylinder's axis.
  \param diag         Receives the principal moments of inertia per unit mass.
  \return             The volume.
*/
// 0x8343AA08
float ComputeCylinderInertia(float innerRadius, float outerRadius, float halfHeight, Vector3 &diag)
{
    float r = innerRadius + outerRadius;    // total radius
    float h = outerRadius + halfHeight;     // total half height
    float moment = (h * h * 4.0f + r * r * 3.0f) * (1.0f / 12.0f);
    diag.SetX(moment);
    diag.SetY(moment);
    diag.SetZ(r * r * 0.5f);
    return h * r * r * 6.28318548f;
}

/**
  \brief Computes the inertia of a volume without its relative transform.

  If the volume is not "simple" this returns false. All simple volumes (box, sphere, capsule,
  cylinder) have axis-aligned inertia and their center of mass at the center of the volume.

  \note The moments of inertia assume the mass of the volume is 1; the caller should scale diag by
        the actual mass of the part.

  \param vol     A volume.
  \param diag    Receives the inertia moments about the principal axes, for unit mass.
  \param volint  Receives the volume integral.
  \return        TRUE on success, or FALSE if the volume type is not simple.
*/
// 0x8343E658
unsigned int ComputeSimpleInertia(const Volume &vol, Vector3 &diag, float &volint)
{
    float r, h, r2;
    Vector3 dim;

    r = vol.GetRadius();

    switch (vol.GetType())
    {
    case rw::collision::VOLUMETYPESPHERE:
        volint = ComputeSphereInertia(r, diag);
        break;
    case rw::collision::VOLUMETYPECAPSULE:
        h = static_cast<const rw::collision::CapsuleVolume &>(vol).GetHalfHeight();
        volint = ComputeCapsuleInertia(r, h, diag);
        break;
    case rw::collision::VOLUMETYPEBOX:
        static_cast<const rw::collision::BoxVolume &>(vol).GetDimensions(dim);
        volint = ComputeFatBoxInertia(dim.GetX(), dim.GetY(), dim.GetZ(), r, diag);
        break;
    case rw::collision::VOLUMETYPECYLINDER:
        h = static_cast<const rw::collision::CylinderVolume &>(vol).GetHalfHeight();
        r2 = static_cast<const rw::collision::CylinderVolume &>(vol).GetInnerRadius();
        volint = ComputeCylinderInertia(r2, r, h, diag);
        break;

    default:
        return FALSE;
    }
    return TRUE;
}

/**
  \brief Diagonalizes a volume integral matrix: the principal moments of inertia, and the frame of
         the principal axes about the center of mass.
  \param integral   The integral matrix; it is moved to the center of mass.
  \param body2part  Receives the transform from the principal axes frame to the part frame.
  \param diag       Receives the principal moments of inertia per unit mass.
  \param volint     Receives the volume.
*/
// 0x8343E808
void DiagonaliseVolumeIntegral(Matrix44 &integral, Matrix44Affine &body2part, Vector3 &diag, float &volint)
{
    volint = integral.GetW().GetW();
#line 446
    rwASSERTM(volint > MINIMUM_RECIPROCAL, ("The volume integral is too small.\n"));

    // Move the integral to the center of mass.
    Vector3 com = Vector3(integral.GetW().GetX(), integral.GetW().GetY(), integral.GetW().GetZ()) / VecFloat(volint);
    body2part = GetMatrix44Affine_Identity();
    body2part.WAxis() = -com;
    TransformIntegral(integral, &body2part);

    // The inertia tensor from the second moments (read from a copy of the moved integral).
    Matrix44 m(integral);
    float xx = static_cast<float>(m(2, 2)) + static_cast<float>(m(1, 1));
    float yy = static_cast<float>(m(0, 0)) + static_cast<float>(m(2, 2));
    float zz = static_cast<float>(m(1, 1)) + static_cast<float>(m(0, 0));
    float xy = (static_cast<float>(m(1, 0)) + static_cast<float>(m(0, 1))) * -0.5f;
    float yz = (static_cast<float>(m(2, 1)) + static_cast<float>(m(1, 2))) * -0.5f;
    float xz = (static_cast<float>(m(0, 2)) + static_cast<float>(m(2, 0))) * -0.5f;
    Matrix33 tensor(xx, xy, xz, xy, yy, yz, xz, yz, zz);
    Matrix33 rotation;
    JacobiRowCyclic(tensor, rotation, 10, 1.0e-12f);

    // The principal moments, the smallest kept above a minimum ratio of the largest (the binary's
    // constant is 0.05f * 0.1f folded: 0.0050000004f, not 0.005f).
    float momentX = tensor.GetX().GetX();
    float momentY = tensor.GetY().GetY();
    float momentZ = tensor.GetZ().GetZ();
    float minimum = rw::math::fpu::Max(momentX, rw::math::fpu::Max(momentY, momentZ)) * (MINIMUM_LENGTH_RATIO * 0.1f);

    // The principal axes are the columns of the rotation.
    Matrix33 axes = Transpose(rotation);
    body2part = Matrix44Affine(axes.GetX(), axes.GetY(), axes.GetZ(), com);
    diag = Vector3(rw::math::fpu::Max(momentX, minimum), rw::math::fpu::Max(momentY, minimum), rw::math::fpu::Max(momentZ, minimum));
    diag = diag / VecFloat(volint);
}

/**
  \brief Sets up all the mass related properties of a part definition.

  Computes and sets the mass related properties of a part definition from its shape: the inverse
  mass and the inverse angular inertia tensor. If the reference frame of the part definition does
  not match the inertia reference frame, because the center of mass is not at the origin or the
  principal axes of inertia are not aligned to the coordinate axes, the inverseBodyLTM of the part
  definition is set to the mapping from the part definition reference frame to the inertia
  reference frame.

  If an error occurs computing the mass properties (like the volume is zero or NULL), this sets
  the mass properties of the part definition as if it were a unit cube, and FALSE is returned.

  \param partdef  The part definition whose inertia properties are computed.
  \param mass     The mass of the part definition; zero to use density instead.
  \param density  The density of the material of the part; used only when no mass is given.
  \param pvolint  Receives the volume of the part definition (optional).
  \return         TRUE on success, or FALSE if the mass properties were set to a unit cube.
*/
// 0x8343F820
unsigned int ComputeMassProperties(PartDefinition &partdef, float mass, float density, float *pvolint)
{
    Matrix44 integral;
    Matrix44Affine body2part;
    Vector3 diag;
    unsigned int ok;
    Volume *vol;
    float volint;

    // Set default values in case of failure.
    diag.Set(1.0f / 6.0f, 1.0f / 6.0f, 1.0f / 6.0f);
    volint = 1.0f;
    body2part = GetMatrix44Affine_Identity();

    ok = FALSE;
    vol = partdef.GetVolume();

    if (vol && ComputeSimpleInertia(*vol, diag, volint))
    {
        ok = TRUE;
        body2part = *vol->GetRelativeTransform();
    }
    else if (vol && ComputeVolumeIntegral(*vol, integral))
    {
        ok = TRUE;
        DiagonaliseVolumeIntegral(integral, body2part, diag, volint);
    }

    // Set up the body to part space transform, checking whether it can be left out.
    Matrix33 rot(body2part.GetX(), body2part.GetY(), body2part.GetZ());
    float diagSum = static_cast<float>(diag.GetX()) + static_cast<float>(diag.GetY()) + static_cast<float>(diag.GetZ());
    if (static_cast<float>(MagnitudeSquared(body2part.GetW())) < diagSum * (InertiaIdentityTolerance * InertiaIdentityTolerance) &&
        IsSimilar(rot, GetMatrix33_Identity(), VecFloat(InertiaIdentityTolerance)))
    {
        // No transform between body and part space
        partdef.SetInverseBodyLTM(NULL);
    }
    else
    {
        const Matrix44Affine part2body = InverseOfMatrixWithOrthonormal3x3(body2part);
        partdef.SetInverseBodyLTM(&part2body);
    }

    // At this point diag and volint are known: compute the mass and set up the part definition.
    if (mass < rw::math::fpu::MIN_FLOAT)
    {
        mass = density * volint;
#line 593
        rwASSERTM(mass >= MIN_FLOAT, ("The mass or volume cannot be zero."));
    }

    diag *= VecFloat(mass);
    diag = Vector3(Reciprocal(diag.GetX()), Reciprocal(diag.GetY()), Reciprocal(diag.GetZ()));
    partdef.Inertia().SetInverseMass(Reciprocal(VecFloat(mass)));
    partdef.Inertia().SetInverseInertia(diag);

    // Return the optional volume data
    if (pvolint)
    {
        *pvolint = volint;
    }
    return ok;
}

/**
  \internal
  \brief Computes the Jacobi rotation (c, s) that zeroes the symmetric element a(p, q) (Golub and
         Van Loan, sym.schur2).
  \param a  A symmetric matrix.
  \param p  Row of the element.
  \param q  Column of the element.
  \param s  Receives the sine of the rotation.
  \param c  Receives the cosine of the rotation.
*/
// 0x8343AAA8
static void sym_schur2(Matrix33 &a, int p, int q, float *s, float *c)
{
    *c = 1.0f;
    *s = 0.0f;
    if (a(p, q) != 0.0f)
    {
        float t;
        float tau = (a(q, q) - a(p, p)) * 0.5f / a(p, q);
        if (tau > 0.0f)
        {
            t = 1.0f / (tau + rw::math::fpu::Sqrt(1.0f + tau * tau));
        }
        else
        {
            t = -1.0f / (rw::math::fpu::Sqrt(1.0f + tau * tau) - tau);
        }
        *c = 1.0f / rw::math::fpu::Sqrt(1.0f + t * t);
        *s = t * *c;
    }
}

/**
  \internal
  \brief Applies a Jacobi rotation to columns i and j of a matrix (a = a * J).
  \param a  The matrix.
  \param i  The first column.
  \param j  The second column.
  \param c  The cosine of the rotation.
  \param s  The sine of the rotation.
*/
// 0x8343AC08
static void jacobi_update_cols(Matrix33 &a, int i, int j, float c, float s)
{
    float a0i = a(0, i) * c - a(0, j) * s;
    float a1i = a(1, i) * c - a(1, j) * s;
    float a2i = a(2, i) * c - a(2, j) * s;
    float a0j = a(0, i) * s + a(0, j) * c;
    float a1j = a(1, i) * s + a(1, j) * c;
    float a2j = a(2, i) * s + a(2, j) * c;
    a(0, i) = a0i;
    a(1, i) = a1i;
    a(2, i) = a2i;
    a(0, j) = a0j;
    a(1, j) = a1j;
    a(2, j) = a2j;
}

/**
  \internal
  \brief Applies a Jacobi rotation to rows i and j of a matrix (a = Transpose(J) * a).
  \param a  The matrix.
  \param i  The first row.
  \param j  The second row.
  \param c  The cosine of the rotation.
  \param s  The sine of the rotation.
*/
// 0x8343AFB0
static void jacobi_update_rows(Matrix33 &a, int i, int j, float c, float s)
{
    float ai0 = a(i, 0) * c - a(j, 0) * s;
    float ai1 = a(i, 1) * c - a(j, 1) * s;
    float ai2 = a(i, 2) * c - a(j, 2) * s;
    float aj0 = a(i, 0) * s + a(j, 0) * c;
    float aj1 = a(i, 1) * s + a(j, 1) * c;
    float aj2 = a(i, 2) * s + a(j, 2) * c;
    a(i, 0) = ai0;
    a(i, 1) = ai1;
    a(i, 2) = ai2;
    a(j, 0) = aj0;
    a(j, 1) = aj1;
    a(j, 2) = aj2;
}

/**
  \brief Diagonalizes a symmetric positive definite matrix by cyclic Jacobi rotations, row by row
         (Golub and Van Loan, cyclic Jacobi).
  \param tensor     The matrix; it receives the diagonal matrix.
  \param rotation   Receives the rotation whose columns are the eigenvectors.
  \param maxiter    The maximum number of sweeps.
  \param tolerance  The convergence tolerance: the sweeps stop when the off-diagonal elements are
                    smaller than tolerance times the smallest diagonal element.
  \return           The number of sweeps left (zero if it did not converge).
*/
// 0x8343B358
unsigned int JacobiRowCyclic(Matrix33 &tensor, Matrix33 &rotation, unsigned int maxiter, float tolerance)
{
    // c is the asymmetry of the matrix, s the size of its diagonal (both later hold the cosine
    // and sine of each rotation).
    float c = rw::math::fpu::Abs(static_cast<float>(tensor(1, 0) - tensor(0, 1))) +
              rw::math::fpu::Abs(static_cast<float>(tensor(2, 0) - tensor(0, 2))) +
              static_cast<float>(Abs(tensor(2, 1) - tensor(1, 2)));
    float s = rw::math::fpu::Abs(static_cast<float>(tensor(0, 0))) +
              rw::math::fpu::Abs(static_cast<float>(tensor(1, 1))) +
              rw::math::fpu::Abs(static_cast<float>(tensor(2, 2)));
#line 814
    rwASSERTM(c < s*0.0001f, ("JacobiRowCyclic - the matrix does not appear to be symetric-positive-definite."));

    rotation(0, 0) = 1.0f;
    rotation(1, 1) = 1.0f;
    rotation(2, 2) = 1.0f;
    rotation(1, 0) = 0.0f;
    rotation(2, 0) = 0.0f;
    rotation(2, 1) = 0.0f;
    rotation(0, 1) = 0.0f;
    rotation(0, 2) = 0.0f;
    rotation(1, 2) = 0.0f;

    float tolerance2 = tolerance * tolerance;
    int sweepsLeft = maxiter;
    // Sweep until the off-diagonal elements are small against the smallest diagonal element.
    while (tensor(1, 0) * tensor(1, 0) + tensor(2, 0) * tensor(2, 0) + tensor(2, 1) * tensor(2, 1) >
               ((tensor(0, 0) * tensor(0, 0) < tensor(1, 1) * tensor(1, 1))
                    ? ((tensor(0, 0) * tensor(0, 0) < tensor(2, 2) * tensor(2, 2)) ? tensor(0, 0) * tensor(0, 0) : tensor(2, 2) * tensor(2, 2))
                    : ((tensor(1, 1) * tensor(1, 1) < tensor(2, 2) * tensor(2, 2)) ? tensor(1, 1) * tensor(1, 1) : tensor(2, 2) * tensor(2, 2))) *
                   tolerance2 &&
           sweepsLeft != 0)
    {
        for (int p = 1; p < 3; ++p)
        {
            for (int q = 0; q < p; ++q)
            {
                sym_schur2(tensor, p, q, &s, &c);
                jacobi_update_cols(rotation, p, q, c, s);
                jacobi_update_cols(tensor, p, q, c, s);
                jacobi_update_rows(tensor, p, q, c, s);
            }
        }
        --sweepsLeft;
    }
    return sweepsLeft;
}

} // namespace physics
} // namespace rw
