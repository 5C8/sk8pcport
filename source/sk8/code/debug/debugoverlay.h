// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Debug::DebugOverlay: debug drawing (lines, shapes, text) over the game view; each shape
/// is kept for a number of updates under the task block (DebugOverlayScope) that drew it.

#ifndef DEBUG_DEBUGOVERLAY_H
#define DEBUG_DEBUGOVERLAY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/array.h"
#include "rw/collision/aabbox.h"
#include "xcore/impl/colour.h"

#include "EASTL/vector.h"
#include "debugshapes.h"                    // eDebugShapeType
#include "xcore/containers/xlist.h"
#include "EASTL/list.h"
#include "rw/core/resource/resourcetarget.h"
#include "xcore/containers/xcontainer_common.h"
#include "attribsys/runtime/attribsys.h"
#include "be/be_unlockables.h"
#include "presentation/visualdirector/vddata.h"
#include "render/jpeg.h"
#include "render/lighting/lightman.h"
#include "render/renderreflecttypes.h"
#include "rw/math/vpu/matrix44.h"
#include "xcore/containers/xhash_map.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace pegasus {

struct tCModelData;

} // namespace pegasus

namespace rw {
namespace collision {

struct AABBoxMemoryDumpPolicy;
class Aggregate;
class Volume;

} // namespace collision

namespace math {
namespace vpu {

class Matrix44Affine;
class Quaternion;
class Vector2;
class Vector3;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {
namespace Debug {

class Shape;
class ShapeCollection;

// The longest debug text line (PDB constant; the living world anim dumper asserts against it).
const unsigned int kMaxTextLength = 128;

/// The debug overlay (one, held by SingletonHolder): the Draw functions add a shape for life
/// updates (1 for the text functions without a life) to the block of the task on top of the
/// task stack; a shape drawn outside any block is deleted at once.
class DebugOverlay
{
    ShapeCollection *mShapeCollection;

public:
    DebugOverlay();

    ~DebugOverlay();

    void DrawLine3D(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, int lineWidth, xcore::tRGBA rgba, int life);

    void DrawLine3DScreen(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, int lineWidth, xcore::tRGBA rgba, int life);

    void DrawLine2D(const rw::math::vpu::Vector2 &start, const rw::math::vpu::Vector2 &end, int lineWidth, xcore::tRGBA rgba, int life);

    void DrawTriangle(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawTriangle3DScreen(const rw::math::vpu::Vector3 &p1, const rw::math::vpu::Vector3 &p2, const rw::math::vpu::Vector3 &p3, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawSphere(const rw::math::vpu::Vector3 &pos, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawSphere(const rw::math::vpu::Matrix44Affine &mtx, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawQuarterSphere(const rw::math::vpu::Vector3 &pos, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawQuarterSphere(const rw::math::vpu::Matrix44Affine &mtx, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawCircle(const rw::math::vpu::Vector3 &pos, float radius, int nbSlices, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawCircle(const rw::math::vpu::Matrix44Affine &mtx, float radius, int nbSlices, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawBox(const rw::math::vpu::Matrix44Affine &mtx, const rw::math::vpu::Vector3 &size, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawAABox(AABBoxTemplate<rw::math::vpu::Matrix44Affine,rw::math::vpu::Vector3,rw::collision::AABBoxMemoryDumpPolicy> &aabbox, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    // An array parameter (the symbol has Vector3 *const: QAV), copied whole into the shape.
    void DrawNonUniformBox(rw::math::vpu::Vector3 verts[8], xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawRectangle(const rw::math::vpu::Vector2 &topLeft, const rw::math::vpu::Vector2 &bottomRight, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawArrow(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawCylinder(const rw::math::vpu::Matrix44Affine &mtx, float radius, float length, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawCylinder(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawCapsule(const rw::math::vpu::Matrix44Affine &mtx, float radius, float length, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawCapsule(const rw::math::vpu::Vector3 &start, const rw::math::vpu::Vector3 &end, float radius, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawAxes(const rw::math::vpu::Quaternion &quat, const rw::math::vpu::Vector3 &pos, float axisLength, int life);

    void DrawAxes(const rw::math::vpu::Matrix44Affine &mtx, float axisLength, int life);

    void DrawCollisionModel(const rw::math::vpu::Matrix44Affine &mtx, pegasus::tCModelData &collisionModel, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawPhysicsVolume(const rw::math::vpu::Matrix44Affine &mtx, const rw::collision::Volume &volume, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawPhysicsAggregate(const rw::math::vpu::Matrix44Affine &mtx, rw::collision::Aggregate &aggregate, xcore::tRGBA wireRGBA, xcore::tRGBA flatRGBA, int life);

    void DrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, ...);

    void VDrawText3D(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, const char *fmt, char *arguments);

    void DrawText3DPersistent(const rw::math::vpu::Vector3 &pos, float cullDist, xcore::tRGBA rgba, int life, const char *fmt, ...);

    void DrawText2D(int x, int y, xcore::tRGBA rgba, bool shadow, const char *fmt, ...);

    void VDrawText2D(int x, int y, xcore::tRGBA rgba, bool shadow, const char *fmt, char *arguments);

    void DrawScaledText2D(int x, int y, xcore::tRGBA rgba, bool shadow, float scale, const char *fmt, ...);

    void VDrawScaledText2D(int x, int y, xcore::tRGBA rgba, bool shadow, float scale, const char *fmt, char *arguments);

    void DrawText2DPersistent(int x, int y, xcore::tRGBA rgba, bool shadow, int life, const char *fmt, ...);

    Shape *DrawText2DPermanent(int x, int y, xcore::tRGBA rgba, bool shadow, const char *fmt, ...);

    void VDrawText2DOutlined(int x, int y, xcore::tRGBA textColor, xcore::tRGBA outlineColor, const char *fmt, char *arguments);

    void DrawText2DOutlined(int x, int y, xcore::tRGBA textColor, xcore::tRGBA outlineColor, const char *fmt, ...);

    void PrintTextLine(int x, int &y, xcore::tRGBA col, xcore::tRGBA shadowCol, const char *fmt, ...);

    void PrintTextLine(int x, int &y, const char *fmt, ...);

    void Remove2DPermanent(Shape *shape);

    void BeginBlock(const void *task);

    void EndBlock(const void *task);

    void DestroyBlock(const void *task);

    void Update();

    void Reset();

    void Serialize(DataSystem::DataProvider *dp) const;

    int GetTextHeight() const;

    void JuiceEnableDebugOverlay(bool enabled);

private:
    void InitDebugObjects();

    void AddShape(Shape *shape);

    void RemoveShape(Shape *shape);
};

/// A debug overlay block for context while in scope (when ET_Always, or the console variable
/// Debug/kbEnableDebugOverlay is on).
class DebugOverlayScope
{
public:
    enum EnableType
    {
        ET_Default = 0,
        ET_Always = 1,
    };

private:
    bool mEnabled;
    const void *mContext;

public:
    DebugOverlayScope(const void *context, DebugOverlayScope::EnableType enable);

    ~DebugOverlayScope();
};

/// The stack of task blocks the overlay draws into (Pop and GetTop give NULL when empty).
class TaskStack
{
    typedef eastl::vector<void const *,eastl::allocator> StackList;
    eastl::vector<void const *,eastl::allocator> mStackList;
    int mItemCount;

public:
    TaskStack();

    void Push(const void *task);

    const void *Pop();

    const void *GetTop();
};

/// The overlay's shapes: per shape type, the list of shapes of each task block.
class ShapeCollection
{
    typedef xcore::xlist<Shape *,18,0> tShapeList;
    typedef xcore::xhash_map<void const *,xcore::xlist<Shape *,18,0>,18,0,eastl::hash<void const *>,eastl::equal_to<void const *>,0> tTaskToShapeList;
    typedef eastl::array<xcore::xhash_map<void const *,xcore::xlist<Shape *,18,0>,18,0,eastl::hash<void const *>,eastl::equal_to<void const *>,0>,18> ShapeCollection_t;
    TaskStack mTaskStack;
    eastl::array<xcore::xhash_map<void const *,xcore::xlist<Shape *,18,0>,18,0,eastl::hash<void const *>,eastl::equal_to<void const *>,0>,18> mShapeCollection;

public:
    void AddShape(Shape *shape);

    void UpdateShapes(eDebugShapeType shapetype);

    void BeginBlock(const void *task);

    void EndBlock(const void *task);

    void DestroyBlock(const void *task);

    void Serialize(eDebugShapeType shapetype, DataSystem::DataProvider *dataprovider) const;

    void Reset();
};

} // namespace Debug
} // namespace Sk8

#endif // DEBUG_DEBUGOVERLAY_H
