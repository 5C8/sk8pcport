// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Debug::DebugOverlay: the debug drawing interface. Each Draw call allocates a shape from its
/// pool and files it under the task block on top of the task stack, where it lives for a number of
/// updates (text without a life: one update).

#include "debugoverlay.h"

#include "debugshapes.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/box.h"
#include "rw/collision/capsule.h"
#include "rw/collision/clusteredmesh.h"
#include "rw/collision/mappedarray.h"
#include "rw/collision/triangle.h"
#include "rw/math/vpu/detail/xbox2/matrix44affine_operation_platform_inline.h"
#include "scaffold/core/math/math.h"
#include "scaffold/core/memory/memcategories.h"
#include "pegasus/cmodeldata.h"
#include "xcore/impl/util.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

namespace Sk8 {
namespace Debug {

typedef SingletonHolder<DebugOverlay, DynamicMemorySingletonTypeTraits<DebugOverlay> > TheDebugOverlay;

/// Console variable Debug/kbEnableDebugOverlay: whether ET_Default overlay scopes draw.
static cVarBoolRef kbEnableDebugOverlay("Debug", "kbEnableDebugOverlay", "Enable Debug Overlay", true, NULL);

/**
  \brief The 4x4 form of an affine frame (axes with w = 0, position with w = 1), as the shapes keep it.
  \param mtx  The frame.
  \return     The 4x4 matrix.
*/
static inline rw::math::vpu::Matrix44 ToMatrix44(const rw::math::vpu::Matrix44Affine &mtx)
{
    return rw::math::vpu::Matrix44(rw::math::vpu::Vector4(mtx.XAxis(), 0.0f), rw::math::vpu::Vector4(mtx.YAxis(), 0.0f),
                                   rw::math::vpu::Vector4(mtx.ZAxis(), 0.0f), rw::math::vpu::Vector4(mtx.Pos(), 1.0f));
}

/**
  \brief Opens the overlay block of context when enable is ET_Always or the overlay is enabled.
  \param context  The task the block belongs to.
  \param enable   ET_Always to open the block whatever the console variable says.
*/
// 0x82A39D70
DebugOverlayScope::DebugOverlayScope(const void *context, DebugOverlayScope::EnableType enable)
: mEnabled(enable == ET_Default ? kbEnableDebugOverlay : true),
  mContext(context)
{
    if (mEnabled)
        TheDebugOverlay::Instance().BeginBlock(context);
}

/**
  \brief Closes the block the constructor opened.
*/
// 0x82A25AF8
DebugOverlayScope::~DebugOverlayScope()
{
    if (mEnabled)
        TheDebugOverlay::Get().EndBlock(mContext);
}

/**
  \brief An empty task stack.
*/
// 0x82A25BC8
// inline: the binary addresses its literals as COMDAT data (each with its own lis/addi).
inline TaskStack::TaskStack()
: mItemCount(0)
{
}

/**
  \brief Pushes a task block.
  \param task  The task.
*/
// 0x82A35C10
void TaskStack::Push(const void *task)
{
    mStackList.push_back(task);
    ++mItemCount;
}

/**
  \brief Pops the top task block.
  \return The task popped, NULL when the stack was empty.
*/
// 0x82A1EF18
const void *TaskStack::Pop()
{
    if (mItemCount == 0)
        return NULL;

    const void *task = mStackList.back();
    mStackList.pop_back();
    --mItemCount;
    return task;
}

/**
  \brief The top task block.
  \return The task on top, NULL when the stack is empty.
*/
// 0x82A1EFE0
const void *TaskStack::GetTop()
{
    if (mItemCount == 0)
        return NULL;

    return mStackList.back();
}

/**
  \brief Files a shape under the task block on top of the stack; outside any block the shape is
         deleted at once.
  \param shape  The new shape (may be NULL when its pool was exhausted).
*/
// 0x82A36668
void ShapeCollection::AddShape(Shape *shape)
{
    if (mTaskStack.GetTop() == NULL)
    {
        delete shape;
    }
    else
    {
        shape->SetTask(mTaskStack.GetTop());
        mShapeCollection[shape->GetShapeType()][shape->GetTask()].push_back(shape);
    }
}

/**
  \brief Counts one update off the life of every shape of a type and deletes the shapes whose
         life has run out.
  \param shapetype  The shape type.
*/
// 0x82A2B8E0
void ShapeCollection::UpdateShapes(eDebugShapeType shapetype)
{
    tTaskToShapeList &taskShapes = mShapeCollection[shapetype];

    for (tTaskToShapeList::iterator taskIt = taskShapes.begin(), taskEnd = taskShapes.end(); taskIt != taskEnd; ++taskIt)
    {
        tShapeList &shapes = taskIt->second;

        for (tShapeList::iterator shapeIt = shapes.begin(); shapeIt != shapes.end(); )
        {
            Shape *shape = *shapeIt;

            if (shape->Update())
            {
                ++shapeIt;
            }
            else
            {
                shapeIt = shapes.erase(shapeIt);
                delete shape;
            }
        }
    }
}

/**
  \brief Pushes a task block.
  \param task  The task.
*/
// 0x82A35CA0
void ShapeCollection::BeginBlock(const void *task)
{
    mTaskStack.Push(task);
}

/**
  \brief Pops the task block, which must be task.
  \param task  The task whose block ends.
*/
// 0x82A1F070
// inline: the binary addresses its literals as COMDAT data (each with its own lis/addi).
inline void ShapeCollection::EndBlock(const void *task)
{
#line 159
    XCORE_ASSERT_MSG(task == mTaskStack.Pop(), "Error: Debug overlay block begin and end mismatch.");
}

/**
  \brief Deletes the shapes of every type drawn in a task block.
  \param task  The task.
*/
// 0x82A36718
void ShapeCollection::DestroyBlock(const void *task)
{
    for (ShapeCollection_t::iterator mapIt = mShapeCollection.begin(); mapIt != mShapeCollection.end(); ++mapIt)
    {
        tShapeList &shapes = (*mapIt)[task];
        eastl::for_each(shapes.begin(), shapes.end(), xcore::DeleteItem());
        shapes.clear();
    }
}

/**
  \brief Writes every shape of a type (type, then parameters) into a data provider.
  \param shapetype     The shape type.
  \param dataprovider  The data provider receiving the frame's shapes.
*/
// 0x82A2BA48
void ShapeCollection::Serialize(eDebugShapeType shapetype, DataSystem::DataProvider *dataprovider) const
{
    const tTaskToShapeList &taskShapes = mShapeCollection[shapetype];

    for (tTaskToShapeList::const_iterator taskIt = taskShapes.begin(), taskEnd = taskShapes.end(); taskIt != taskEnd; ++taskIt)
    {
        const tShapeList &shapes = taskIt->second;

        for (tShapeList::const_iterator shapeIt = shapes.begin(); shapeIt != shapes.end(); ++shapeIt)
            (*shapeIt)->Serialize(dataprovider);
    }
}

/**
  \brief Deletes every shape (the task blocks stay, empty).
*/
// 0x82A2BB60
void ShapeCollection::Reset()
{
    for (ShapeCollection_t::iterator mapIt = mShapeCollection.begin(); mapIt != mShapeCollection.end(); ++mapIt)
    {
        for (tTaskToShapeList::iterator taskIt = mapIt->begin(), taskEnd = mapIt->end(); taskIt != taskEnd; ++taskIt)
        {
            tShapeList &shapes = taskIt->second;
            eastl::for_each(shapes.begin(), shapes.end(), xcore::DeleteItem());
            shapes.clear();
        }
    }
}

/**
  \brief Sets up the pool and render state of every shape type the overlay draws.
*/
// not in the binary (inlined into the constructor)
void DebugOverlay::InitDebugObjects()
{
    Line3D::Init();
    Line2D::Init();
    Sphere::Init();
    Circle::Init();
    Box::Init();
    NonUniformBox::Init();
    Rectangle::Init();
    Arrow::Init();
    Cylinder::Init();
    Capsule::Init();
    Triangle::Init();
    Axes::Init();
    Text3D::Init();
    Text2D::Init();
    Text2DOutlined::Init();
    Line3D_Screen_01::Init();
    Triangle3D_Screen_01::Init();
}

/**
  \brief Creates the shape collection and the shape types.
*/
// 0x82A39BE8
DebugOverlay::DebugOverlay()
{
    mShapeCollection = new (kMemCategory_Debug, "ShapeCollection", 1) ShapeCollection;
    InitDebugObjects();
}

/**
  \brief Deletes every shape and the shape collection.
*/
// 0x82A39CF8
DebugOverlay::~DebugOverlay()
{
    mShapeCollection->Reset();
    delete mShapeCollection;
}

/**
  \brief Juice hook: turns the overlay (console variable kbEnableDebugOverlay) on or off.
  \param enabled  Whether ET_Default scopes draw.
*/
// 0x82A19660
void DebugOverlay::JuiceEnableDebugOverlay(bool enabled)
{
    kbEnableDebugOverlay.Set(enabled);
}

/**
  \brief Opens a task block: shapes drawn until EndBlock go into it.
  \param task  The task.
*/
// 0x82A35D30
void DebugOverlay::BeginBlock(const void *task)
{
    mShapeCollection->BeginBlock(task);
}

/**
  \brief Closes the task block opened by BeginBlock(task).
  \param task  The task.
*/
// 0x82A1F0E0
void DebugOverlay::EndBlock(const void *task)
{
    mShapeCollection->EndBlock(task);
}

/**
  \brief Deletes the shapes drawn in a task block.
  \param task  The task.
*/
// 0x82A36830
void DebugOverlay::DestroyBlock(const void *task)
{
    mShapeCollection->DestroyBlock(task);
}

/**
  \brief Counts one update off every shape's life, deleting the expired shapes.
*/
// 0x82A2BCA0
void DebugOverlay::Update()
{
    for (unsigned int shapeType = kDebugShape_Begin; shapeType < kDebugShape_NumDebugShapes; ++shapeType)
        mShapeCollection->UpdateShapes(static_cast<eDebugShapeType>(shapeType));
}

/**
  \brief Deletes every shape.
*/
// 0x82A2BD00
void DebugOverlay::Reset()
{
    mShapeCollection->Reset();
}

/**
  \brief Writes every shape, type by type, into a data provider.
  \param dp  The data provider receiving the frame's shapes.
*/
// 0x82A2BD10
void DebugOverlay::Serialize(DataSystem::DataProvider *dp) const
{
    for (unsigned int shapeType = kDebugShape_Begin; shapeType < kDebugShape_NumDebugShapes; ++shapeType)
        mShapeCollection->Serialize(static_cast<eDebugShapeType>(shapeType), dp);
}

/**
  \brief Draws a line in the game view.
  \param start      Start point.
  \param end        End point.
  \param lineWidth  Unused.
  \param rgba       Colour.
  \param life       Number of updates the line is drawn for.
*/
// 0x82A369B0
void DebugOverlay::DrawLine3D(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, int lineWidth, xcore::tRGBA rgba, int life)
{
    AddShape(new Line3D(LineInfo(rw::math::vpu::Vector4(start, 1.0f), rw::math::vpu::Vector4(end, 1.0f), rgba), life));
}

/**
  \brief Draws a line given in screen space (x and y from 0 to 1).
  \param start      Start point.
  \param end        End point.
  \param lineWidth  Unused.
  \param rgba       Colour.
  \param life       Number of updates the line is drawn for.
*/
// 0x82A36AC8
void DebugOverlay::DrawLine3DScreen(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, int lineWidth, xcore::tRGBA rgba, int life)
{
    AddShape(new Line3D_Screen_01(LineInfo(rw::math::vpu::Vector4(start, 1.0f), rw::math::vpu::Vector4(end, 1.0f), rgba), life));
}

/**
  \brief Draws a line in screen space (pixels).
  \param start      Start point.
  \param end        End point.
  \param lineWidth  Unused.
  \param rgba       Colour.
  \param life       Number of updates the line is drawn for.
*/
// 0x82A36BE0
void DebugOverlay::DrawLine2D(const rw::math::vpu::Vector2 &start, const rw::math::vpu::Vector2 &end, int lineWidth, xcore::tRGBA rgba, int life)
{
    AddShape(new Line2D(LineInfo(rw::math::vpu::Vector4(start.GetX().GetFloat(), start.GetY().GetFloat(), 0.0f, 1.0f),
                                 rw::math::vpu::Vector4(end.GetX().GetFloat(), end.GetY().GetFloat(), 0.0f, 1.0f),
                                 rgba),
                        life));
}

/**
  \brief Draws a triangle in the game view.
  \param p1        First corner.
  \param p2        Second corner.
  \param p3        Third corner.
  \param radius    Rounding of the edges.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the triangle is drawn for.
*/
// 0x82A36D48
void DebugOverlay::DrawTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    AddShape(new Triangle(TriangleInfo(p1, p2, p3, radius, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a triangle given in screen space (x and y from 0 to 1).
  \param p1        First corner.
  \param p2        Second corner.
  \param p3        Third corner.
  \param radius    Rounding of the edges.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the triangle is drawn for.
*/
// 0x82A36E68
void DebugOverlay::DrawTriangle3DScreen(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    AddShape(new Triangle3D_Screen_01(TriangleInfo(p1, p2, p3, radius, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a sphere at a position.
  \param pos       Centre.
  \param radius    Radius.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the sphere is drawn for.
*/
// 0x82A394E8
void DebugOverlay::DrawSphere(const rw::math::vpu::Vector3 &pos, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    rw::math::vpu::Matrix44Affine mtx(rw::math::vpu::GetMatrix44Affine_Identity());
    mtx.Pos() = pos;
    DrawSphere(mtx, radius, wireRGBA, flatRGBA, life);
}

/**
  \brief Draws a sphere in a frame.
  \param mtx       Frame of the sphere (its position is the centre).
  \param radius    Radius.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the sphere is drawn for.
*/
// 0x82A36F88
void DebugOverlay::DrawSphere(const rw::math::vpu::Matrix44Affine &mtx, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Matrix44 mat(ToMatrix44(mtx));
    AddShape(new Sphere(SphereInfo(mat, radius, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a quarter sphere at a position.
  \param pos       Centre.
  \param radius    Radius.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the shape is drawn for.
*/
// 0x82A395A8
void DebugOverlay::DrawQuarterSphere(const rw::math::vpu::Vector3 &pos, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    rw::math::vpu::Matrix44Affine mtx(rw::math::vpu::GetMatrix44Affine_Identity());
    mtx.Pos() = pos;
    DrawQuarterSphere(mtx, radius, wireRGBA, flatRGBA, life);
}

/**
  \brief Draws a quarter sphere in a frame.
  \param mtx       Frame of the shape (its position is the centre).
  \param radius    Radius.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the shape is drawn for.
*/
// 0x82A37100
void DebugOverlay::DrawQuarterSphere(const rw::math::vpu::Matrix44Affine &mtx, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Matrix44 mat(ToMatrix44(mtx));
    AddShape(new QuarterSphere(SphereInfo(mat, radius, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a circle at a position.
  \param pos       Centre.
  \param radius    Radius.
  \param nbSlices  Unused.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the circle is drawn for.
*/
// 0x82A39668
void DebugOverlay::DrawCircle(const rw::math::vpu::Vector3 &pos, float radius, int nbSlices, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    rw::math::vpu::Matrix44Affine mtx(rw::math::vpu::GetMatrix44Affine_Identity());
    mtx.Pos() = pos;
    DrawCircle(mtx, radius, nbSlices, wireRGBA, flatRGBA, life);
}

/**
  \brief Draws a circle in a frame.
  \param mtx       Frame of the circle (its position is the centre).
  \param radius    Radius.
  \param nbSlices  Unused.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the circle is drawn for.
*/
// 0x82A37278
void DebugOverlay::DrawCircle(const rw::math::vpu::Matrix44Affine &mtx, float radius, int nbSlices, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Matrix44 mat(ToMatrix44(mtx));
    AddShape(new Circle(SphereInfo(mat, radius, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a box in a frame.
  \param mtx       Frame of the box (its position is the centre).
  \param size      Half extents.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the box is drawn for.
*/
// 0x82A373F0
void DebugOverlay::DrawBox(const rw::math::vpu::Matrix44Affine &mtx, const rw::math::vpu::Vector3 &size, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Matrix44 mat(ToMatrix44(mtx));
    AddShape(new Box(BoxInfo(mat, size, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws an axis-aligned box for one update.
  \param aabbox    The box.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Unused: the box is drawn for one update.
*/
// 0x82A37580
void DebugOverlay::DrawAABox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    rw::math::vpu::Matrix44Affine mat(rw::math::vpu::GetMatrix44Affine_Identity());
    const rw::math::vpu::Vector3 boxsize((aabbox.m_max - aabbox.m_min) * 0.5f);
    mat.Pos() = aabbox.m_min + boxsize;
    DrawBox(mat, boxsize, wireRGBA, flatRGBA, 1);
}

/**
  \brief Draws a box given by its eight corners.
  \param verts     The corners (copied).
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the box is drawn for.
*/
// 0x82A376A8
void DebugOverlay::DrawNonUniformBox(rw::math::vpu::Vector3 verts[8], xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    AddShape(new NonUniformBox(NonUniformBoxInfo(verts, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a rectangle in screen space.
  \param topLeft      Top left corner.
  \param bottomRight  Bottom right corner.
  \param wireRGBA     Outline colour.
  \param flatRGBA     Fill colour.
  \param life         Number of updates the rectangle is drawn for.
*/
// 0x82A37768
void DebugOverlay::DrawRectangle(const rw::math::vpu::Vector2 &topLeft, const rw::math::vpu::Vector2 &bottomRight, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    AddShape(new Rectangle(RectangleInfo(topLeft, bottomRight, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws an arrow.
  \param start     Tail.
  \param end       Head.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the arrow is drawn for.
*/
// 0x82A378C8
void DebugOverlay::DrawArrow(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    AddShape(new Arrow(ArrowInfo(start, end, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a cylinder between two points.
  \param start     Centre of one end.
  \param end       Centre of the other end.
  \param radius    Radius.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the cylinder is drawn for.
*/
// 0x82A379B8
void DebugOverlay::DrawCylinder(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Vector4 startPos(start, 0.0f);
    const rw::math::vpu::Vector4 axis(rw::math::vpu::Vector4(end, 0.0f) - startPos);

    // A frame whose z axis runs along the cylinder, centred between its ends.
    rw::math::vpu::Matrix33 orientationMtx(Math::Matrix33FromLookAtRoll(rw::math::vpu::Normalize(rw::math::vpu::Vector3(axis.mV)), 0.0f));
    const float length = rw::math::vpu::Magnitude(axis);
    const rw::math::vpu::Matrix44Affine mtx(orientationMtx.XAxis(), orientationMtx.YAxis(), orientationMtx.ZAxis(), rw::math::vpu::Vector3((startPos + axis * 0.5f).mV));
    const rw::math::vpu::Matrix44 mat(ToMatrix44(mtx));

    AddShape(new Cylinder(CylinderInfo(mat, radius, length, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a cylinder in a frame.
  \param mtx       Frame of the cylinder (centred, along its z axis).
  \param radius    Radius.
  \param length    Length.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the cylinder is drawn for.
*/
// 0x82A37C90
void DebugOverlay::DrawCylinder(const rw::math::vpu::Matrix44Affine &mtx, float radius, float length, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Matrix44 mat(ToMatrix44(mtx));
    AddShape(new Cylinder(CylinderInfo(mat, radius, length, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws a capsule between two points: a cylinder and a sphere at each end.
  \param start     Centre of one end.
  \param end       Centre of the other end.
  \param radius    Radius.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the capsule is drawn for.
*/
// 0x82A39728
void DebugOverlay::DrawCapsule(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    DrawCylinder(start, end, radius, wireRGBA, flatRGBA, life);
    DrawSphere(start, radius, wireRGBA, flatRGBA, life);
    DrawSphere(end, radius, wireRGBA, flatRGBA, life);
}

/**
  \brief Draws a capsule in a frame.
  \param mtx       Frame of the capsule (centred, along its z axis).
  \param radius    Radius.
  \param length    Length of the cylinder part.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the capsule is drawn for.
*/
// 0x82A37E08
void DebugOverlay::DrawCapsule(const rw::math::vpu::Matrix44Affine &mtx, float radius, float length, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Matrix44 mat(ToMatrix44(mtx));
    AddShape(new Capsule(CylinderInfo(mat, radius, length, wireRGBA, flatRGBA), life));
}

/**
  \brief Draws the x, y and z axes of a rotation at a position.
  \param quat        The rotation.
  \param pos         The position.
  \param axisLength  Length of the axes.
  \param life        Number of updates the axes are drawn for.
*/
// 0x82A39820
void DebugOverlay::DrawAxes(const rw::math::vpu::Quaternion &quat, const rw::math::vpu::Vector3 &pos, float axisLength, int life)
{
    DrawAxes(rw::math::vpu::Matrix44Affine(quat, pos), axisLength, life);
}

/**
  \brief Draws the x, y and z axes of a frame.
  \param mtx         The frame.
  \param axisLength  Length of the axes.
  \param life        Number of updates the axes are drawn for.
*/
// 0x82A37F80
void DebugOverlay::DrawAxes(const rw::math::vpu::Matrix44Affine &mtx, float axisLength, int life)
{
    const rw::math::vpu::Matrix44 mtxNotAffine(ToMatrix44(mtx));
    AddShape(new Axes(AxesInfo(mtxNotAffine, axisLength), life));
}

/**
  \brief Draws every mesh volume of a collision model.
  \param mtx             Frame of the model.
  \param collisionModel  The model.
  \param wireRGBA        Outline colour.
  \param flatRGBA        Fill colour.
  \param life            Number of updates the volumes are drawn for.
*/
// 0x82A39920
void DebugOverlay::DrawCollisionModel(const rw::math::vpu::Matrix44Affine &mtx, pegasus::tCModelData &collisionModel, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    for (unsigned int meshIndex = 0; meshIndex < collisionModel.m_iNumMeshes; ++meshIndex)
    {
        const rw::collision::Volume *volume = collisionModel.m_pMeshTable[meshIndex].m_Mesh.m_pVolume;

        if (volume != NULL)
            DrawPhysicsVolume(mtx, *volume, wireRGBA, flatRGBA, life);
    }
}

/**
  \brief Draws a physics volume: spheres, capsules, triangles, boxes and aggregates; other types
         are not drawn.
  \param mtx       Frame of the volume's parent.
  \param volume    The volume.
  \param wireRGBA  Outline colour.
  \param flatRGBA  Fill colour.
  \param life      Number of updates the volume is drawn for.
*/
// 0x82A38160
void DebugOverlay::DrawPhysicsVolume(const rw::math::vpu::Matrix44Affine &mtx, const rw::collision::Volume &volume, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    const rw::math::vpu::Matrix44Affine fullTransform(rw::math::vpu::Mult(*volume.GetRelativeTransform(), mtx));

    switch (volume.GetType())
    {
        case rw::collision::VOLUMETYPEBOX:
        {
            rw::math::vpu::Vector3 size;
            static_cast<const rw::collision::BoxVolume &>(volume).GetDimensions(size);
            DrawBox(fullTransform, size, wireRGBA, flatRGBA, life);
            break;
        }

        case rw::collision::VOLUMETYPECAPSULE:
            DrawCapsule(fullTransform, volume.GetRadius(), static_cast<const rw::collision::CapsuleVolume &>(volume).GetHalfHeight() * 2.0f, wireRGBA, flatRGBA, life);
            break;

        case rw::collision::VOLUMETYPESPHERE:
            DrawSphere(fullTransform, volume.GetRadius(), wireRGBA, flatRGBA, life);
            break;

        case rw::collision::VOLUMETYPETRIANGLE:
        {
            // The triangle's own corners, not moved into the frame.
            rw::math::vpu::Vector3 p1, p2, p3;
            static_cast<const rw::collision::TriangleVolume &>(volume).GetPoints(p1, p2, p3, NULL);
            DrawTriangle(p1, p2, p3, volume.GetRadius(), wireRGBA, flatRGBA, life);
            break;
        }

        case rw::collision::VOLUMETYPEAGGREGATE:
        {
            rw::collision::Aggregate *aggregate = static_cast<const rw::collision::AggregateVolume &>(volume).GetAggregate();

            if (aggregate != NULL)
                DrawPhysicsAggregate(fullTransform, *aggregate, wireRGBA, flatRGBA, life);
            break;
        }

        default:
            break;
    }
}

/**
  \brief Draws an aggregate volume: each volume of a simple mapped array, each triangle of a
         clustered mesh; other aggregate types are not drawn.
  \param mtx        Frame of the aggregate.
  \param aggregate  The aggregate.
  \param wireRGBA   Outline colour.
  \param flatRGBA   Fill colour.
  \param life       Number of updates the volumes are drawn for.
*/
// 0x82A38408
void DebugOverlay::DrawPhysicsAggregate(const rw::math::vpu::Matrix44Affine &mtx, rw::collision::Aggregate &aggregate, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life)
{
    switch (aggregate.GetType())
    {
        case rw::collision::RWCOBJECTTYPE_CLUSTEREDMESH:
        {
            rw::collision::ClusteredMesh &clusteredMesh = static_cast<rw::collision::ClusteredMesh &>(aggregate);

            for (unsigned int clusterIndex = 0; clusterIndex < clusteredMesh.GetNumCluster(); ++clusterIndex)
            {
                for (rw::collision::ClusteredMeshUnit unit(&clusteredMesh, clusterIndex); !unit.AtEnd(); unit.Next())
                {
                    // A unit is a strip: triangle i has the unit's vertices i, i + 1 and i + 2.
                    const unsigned int triangleCount = unit.GetTriangleCount();

                    for (unsigned int triangleIndex = 0; triangleIndex < triangleCount; ++triangleIndex)
                    {
                        const rw::math::vpu::Vector3 p1(rw::math::vpu::TransformPoint(unit.GetVertex(triangleIndex), mtx));
                        const rw::math::vpu::Vector3 p2(rw::math::vpu::TransformPoint(unit.GetVertex(triangleIndex + 1), mtx));
                        const rw::math::vpu::Vector3 p3(rw::math::vpu::TransformPoint(unit.GetVertex(triangleIndex + 2), mtx));
                        DrawTriangle(p1, p2, p3, 0.0f, wireRGBA, flatRGBA, life);
                    }
                }
            }
            break;
        }

        case rw::collision::RWCOBJECTTYPE_SIMPLEMAPPEDARRAY:
        {
            rw::collision::MappedArray &mappedArray = static_cast<rw::collision::MappedArray &>(aggregate);

            for (unsigned int volumeIndex = 0; volumeIndex < mappedArray.GetVolumeCount(); ++volumeIndex)
            {
                const rw::collision::Volume *volume = mappedArray.GetVolume(static_cast<unsigned short>(volumeIndex));

                if (volume != NULL)
                    DrawPhysicsVolume(mtx, *volume, wireRGBA, flatRGBA, life);
            }
            break;
        }

        default:
            break;
    }
}

/**
  \brief Draws text in screen space for one update.
  \param x          Left, in pixels.
  \param y          Top, in pixels.
  \param rgba       Colour.
  \param shadow     Whether the text has a drop shadow.
  \param fmt        printf format.
  \param arguments  The format's arguments.
*/
// 0x82A399E0
void DebugOverlay::VDrawText2D(int x, int y, xcore::tRGBA rgba, bool shadow, const char *fmt, char *arguments)
{
    VDrawScaledText2D(x, y, rgba, shadow, 1.0f, fmt, arguments);
}

/**
  \brief Draws formatted text in screen space for one update.
  \param x       Left, in pixels.
  \param y       Top, in pixels.
  \param rgba    Colour.
  \param shadow  Whether the text has a drop shadow.
  \param fmt     printf format, followed by its arguments.
*/
// 0x82A39A30
void DebugOverlay::DrawText2D(int x, int y, xcore::tRGBA rgba, bool shadow, const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    VDrawScaledText2D(x, y, rgba, shadow, 1.0f, fmt, arguments);
    va_end(arguments);
}

/**
  \brief Draws scaled formatted text in screen space for one update.
  \param x       Left, in pixels.
  \param y       Top, in pixels.
  \param rgba    Colour.
  \param shadow  Whether the text has a drop shadow.
  \param scale   Text scale.
  \param fmt     printf format, followed by its arguments.
*/
// 0x82A39AA0
void DebugOverlay::DrawScaledText2D(int x, int y, xcore::tRGBA rgba, bool shadow, float scale, const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    VDrawScaledText2D(x, y, rgba, shadow, scale, fmt, arguments);
    va_end(arguments);
}

/**
  \brief Draws scaled text in screen space for one update.
  \param x          Left, in pixels.
  \param y          Top, in pixels.
  \param rgba       Colour.
  \param shadow     Whether the text has a drop shadow.
  \param scale      Text scale.
  \param fmt        printf format.
  \param arguments  The format's arguments.
*/
// 0x82A38750
void DebugOverlay::VDrawScaledText2D(int x, int y, xcore::tRGBA rgba, bool shadow, float scale, const char *fmt, char *arguments)
{
    char text[128];
    vsnprintf(text, sizeof(text), fmt, arguments);
    AddShape(new Text2D(Text2DInfo(x, y, rgba, shadow, scale, text), 1));
}

/**
  \brief Draws formatted text in screen space for a number of updates.
  \param x       Left, in pixels.
  \param y       Top, in pixels.
  \param rgba    Colour.
  \param shadow  Whether the text has a drop shadow.
  \param life    Number of updates the text is drawn for.
  \param fmt     printf format, followed by its arguments.
*/
// 0x82A38840
void DebugOverlay::DrawText2DPersistent(int x, int y, xcore::tRGBA rgba, bool shadow, int life, const char *fmt, ...)
{
    char text[128];
    va_list arguments;
    va_start(arguments, fmt);
    vsnprintf(text, sizeof(text), fmt, arguments);
    va_end(arguments);
    AddShape(new Text2D(Text2DInfo(x, y, rgba, shadow, 1.0f, text), life));
}

/**
  \brief Draws formatted text in screen space until Remove2DPermanent.
  \param x       Left, in pixels.
  \param y       Top, in pixels.
  \param rgba    Colour.
  \param shadow  Whether the text has a drop shadow.
  \param fmt     printf format, followed by its arguments.
  \return        The text shape, for Remove2DPermanent.
*/
// 0x82A38938
Shape *DebugOverlay::DrawText2DPermanent(int x, int y, xcore::tRGBA rgba, bool shadow, const char *fmt, ...)
{
    char text[128];
    va_list arguments;
    va_start(arguments, fmt);
    vsnprintf(text, sizeof(text), fmt, arguments);
    va_end(arguments);

    Shape *shape = new Text2D(Text2DInfo(x, y, rgba, shadow, 1.0f, text), Shape::LIFE_INFINITE);
    AddShape(shape);
    return shape;
}

/**
  \brief Draws outlined text in screen space for one update.
  \param x             Left, in pixels.
  \param y             Top, in pixels.
  \param textColor     Text colour.
  \param outlineColor  Outline colour.
  \param fmt           printf format.
  \param arguments     The format's arguments.
*/
// 0x82A38A38
void DebugOverlay::VDrawText2DOutlined(int x, int y, xcore::tRGBA textColor, xcore::tRGBA outlineColor, const char *fmt, char *arguments)
{
    char text[128];
    vsnprintf(text, sizeof(text), fmt, arguments);
    AddShape(new Text2DOutlined(Text2DOutlinedInfo(x, y, textColor, outlineColor, text), 1));
}

/**
  \brief Draws formatted outlined text in screen space for one update.
  \param x             Left, in pixels.
  \param y             Top, in pixels.
  \param textColor     Text colour.
  \param outlineColor  Outline colour.
  \param fmt           printf format, followed by its arguments.
*/
// 0x82A38B20
void DebugOverlay::DrawText2DOutlined(int x, int y, xcore::tRGBA textColor, xcore::tRGBA outlineColor, const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    VDrawText2DOutlined(x, y, textColor, outlineColor, fmt, arguments);
    va_end(arguments);
}

/**
  \brief Height of a line of text.
  \return 16 pixels.
*/
// 0x82A19670
int DebugOverlay::GetTextHeight() const
{
    return 16;
}

/**
  \brief Draws a line of white text outlined in black and moves y down one line.
  \param x    Left, in pixels.
  \param y    Top, in pixels; advanced by the text height.
  \param fmt  printf format, followed by its arguments.
*/
// 0x82A38B90
void DebugOverlay::PrintTextLine(int x, int &y, const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    VDrawText2DOutlined(x, y, xcore::tRGBA::kWhite, xcore::tRGBA::kBlack, fmt, arguments);
    va_end(arguments);
    y += GetTextHeight();
}

/**
  \brief Draws a line of outlined text and moves y down one line.
  \param x          Left, in pixels.
  \param y          Top, in pixels; advanced by the text height.
  \param col        Text colour.
  \param shadowCol  Outline colour.
  \param fmt        printf format, followed by its arguments.
*/
// 0x82A38C48
void DebugOverlay::PrintTextLine(int x, int &y, xcore::tRGBA col, xcore::tRGBA shadowCol, const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    VDrawText2DOutlined(x, y, col, shadowCol, fmt, arguments);
    va_end(arguments);
    y += GetTextHeight();
}

/**
  \brief Ends a text drawn by DrawText2DPermanent (it is deleted at the next update).
  \param shape  The text shape.
*/
// 0x82A1F158
void DebugOverlay::Remove2DPermanent(Shape *shape)
{
    shape->Kill();
}

/**
  \brief Draws text at a point in the game view for one update.
  \param pos        The point.
  \param cullDist   Distance from the camera beyond which the text is not drawn.
  \param rgba       Colour.
  \param fmt        printf format.
  \param arguments  The format's arguments.
*/
// 0x82A38CE0
void DebugOverlay::VDrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, char *arguments)
{
    char text[128];
    vsnprintf(text, sizeof(text), fmt, arguments);
    AddShape(new Text3D(Text3DInfo(rw::math::vpu::Vector4(pos, 1.0f), cullDist, rgba, text), 1));
}

/**
  \brief Draws formatted text at a point in the game view for one update.
  \param pos       The point.
  \param cullDist  Distance from the camera beyond which the text is not drawn.
  \param rgba      Colour.
  \param fmt       printf format, followed by its arguments.
*/
// 0x82A38E68
void DebugOverlay::DrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, ...)
{
    va_list arguments;
    va_start(arguments, fmt);
    VDrawText3D(pos, cullDist, rgba, fmt, arguments);
    va_end(arguments);
}

/**
  \brief Draws formatted text at a point in the game view for a number of updates.
  \param pos       The point.
  \param cullDist  Distance from the camera beyond which the text is not drawn.
  \param rgba      Colour.
  \param life      Number of updates the text is drawn for.
  \param fmt       printf format, followed by its arguments.
*/
// 0x82A38EC8
void DebugOverlay::DrawText3DPersistent(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, int life, const char *fmt, ...)
{
    char text[128];
    va_list arguments;
    va_start(arguments, fmt);
    vsnprintf(text, sizeof(text), fmt, arguments);
    va_end(arguments);
    AddShape(new Text3D(Text3DInfo(rw::math::vpu::Vector4(pos, 1.0f), cullDist, rgba, text), life));
}

/**
  \brief Files a shape under the current task block.
  \param shape  The shape.
*/
// 0x82A36840
void DebugOverlay::AddShape(Shape *shape)
{
    mShapeCollection->AddShape(shape);
}

/**
  \brief Ends a shape (it is deleted at the next update).
  \param shape  The shape.
*/
// 0x82A19680
void DebugOverlay::RemoveShape(Shape *shape)
{
    shape->Kill();
}

} // namespace Debug
} // namespace Sk8
