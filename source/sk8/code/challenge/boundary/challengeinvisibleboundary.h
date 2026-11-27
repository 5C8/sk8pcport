// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Invisible challenge boundaries: polygons loaded from XML files that keep the skater inside a challenge area.

#ifndef CHALLENGE_BOUNDARY_CHALLENGEINVISIBLEBOUNDARY_H
#define CHALLENGE_BOUNDARY_CHALLENGEINVISIBLEBOUNDARY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/fixed_map.h"
#include "EASTL/fixed_string.h"
#include "EASTL/fixed_vector.h"
#include "rw/collision/volume.h"
#include "rw/core/xml/xml.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"
#include "util/Inventory.h"
#include "xcore/impl/fileloader.h"

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Challenge {

class Polygon;

/// Loads one invisible boundary: reads its XML file asynchronously (the points of the boundary) and
/// builds a collision volume and a polygon from them.
class InvisibleBoundaryLoader : public rw::core::xml::ICallback, public xcore::ASyncLoadCallback
{
    typedef eastl::fixed_vector<rw::math::vpu::Vector3,32,1,eastl::allocator> BoundaryPoints;
    typedef eastl::fixed_string<char,128,1,eastl::allocator> ParseString;
    eastl::fixed_vector<rw::math::vpu::Vector3,32,1,eastl::allocator> mPoints;
    Util::FastString<60> mKey;
    Sk8::Inventory::Ref<rw::collision::Volume> mVolume;
    bool mInPoint;
    volatile bool mDone;

public:
    InvisibleBoundaryLoader(unsigned __int64 challengeKey);

    virtual ~InvisibleBoundaryLoader();

    Sk8::Inventory::Ref<rw::collision::Volume> GetVolume();

    Polygon *GetPolygon();

    bool IsDone() const;

private:
    void BuildVolume();

    virtual void OnComplete(xcore::ASyncLoadOp *op);

    virtual void StartDocument();

    virtual void EndDocument();

    virtual void StartElement(const char *name, unsigned int nameLen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int nameLen);

    virtual void Cdata(const char *data, unsigned int dataLen);

    virtual unsigned int GetErrorCount() const;

    virtual void Characters(const char *characters, unsigned int charLen);
};

/// Loads, unloads and updates the invisible boundaries of challenges and tells whether a position is
/// inside them.
class InvisibleBoundaryManager
{
public:
    /// One boundary: its loader while loading, then its polygon and collision volume.
    struct Info
    {
        InvisibleBoundaryLoader *loader;
        Polygon *boundary;
        Sk8::Inventory::Ref<rw::collision::Volume> volume;

        // 0x829F60D8
        Info()
        : loader(NULL),
          boundary(NULL)
        {
        }
    };

    typedef eastl::fixed_map<unsigned __int64,InvisibleBoundaryManager::Info,4,1,eastl::less<unsigned __int64>,eastl::allocator> InfoMap;
private:
    eastl::fixed_map<unsigned __int64,InvisibleBoundaryManager::Info,4,1,eastl::less<unsigned __int64>,eastl::allocator> mInfoMap;

public:
    InvisibleBoundaryManager();

    ~InvisibleBoundaryManager();

    void Update();

    void LoadBoundary(unsigned __int64 challengeKey);

    void UnloadBoundary(unsigned __int64 challengeKey);

    void UnloadAll();

    bool IsBoundaryLoaded(unsigned __int64 challengeKey);

    bool IsBoundaryLoading(unsigned __int64 challengeKey) const;

    bool IsPositionOk(rw::math::vpu::Vector3 pos) const;
};

/// A boundary polygon in the ground plane (x, z): distance tests and debug drawing.
class Polygon
{
    typedef eastl::fixed_vector<rw::math::vpu::Vector2,32,1,eastl::allocator> Points;
    eastl::fixed_vector<rw::math::vpu::Vector2,32,1,eastl::allocator> mPoints;

public:
    Polygon();

    void AddPoint(const rw::math::vpu::Vector2 &p);

    rw::math::vpu::VecFloat DistanceSquared(const rw::math::vpu::Vector2 &p) const;

    void DebugDraw(float y) const;
};

rw::math::vpu::Vector2 ClosestPoint(const rw::math::vpu::Vector2 &p, const rw::math::vpu::Vector2 &a, const rw::math::vpu::Vector2 &b);

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_BOUNDARY_CHALLENGEINVISIBLEBOUNDARY_H
