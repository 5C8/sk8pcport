// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Invisible challenge boundaries: InvisibleBoundaryLoader reads a boundary's points from
/// data\boundary\<challenge>.xml and builds a wall of collision triangles and a ground polygon from
/// them; InvisibleBoundaryManager adds the walls to the physics world and warns the local skater
/// (cMsgOutOfBoundaryAmount) as he comes close to a boundary.

#include "challengeinvisibleboundary.h"

#include <float.h>

#include "debug/debugoverlay.h"
#include "eathread/eathread.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "generated/attribsys/classes/challenges.h"
#include "generated/eventsys/messages/cmsgoutofboundaryamount.h"
#include "physics/physicsinventory.h"
#include "physics/physicsworld.h"
#include "rw/collision/aggregatevolume.h"
#include "rw/collision/mappedarray.h"
#include "rw/collision/simplemappedarray.h"
#include "rw/collision/triangle.h"
#include "rw/core/stdc/string.h"
#include "rw/core/xml/parser.h"
#include "sim/sim.h"
#include "xcore/impl/print.h"

namespace Sk8 {
namespace Challenge {

typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > SimulationSingleton;
typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > DebugOverlaySingleton;
typedef SingletonHolder<xcore::XAllocator, StaticMemorySingletonTypeTraits<xcore::XAllocator> > XAllocatorSingleton;
typedef SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> > FileLoaderSingleton;

enum
{
    /// Surface ID of the boundary wall triangles (meaning not known).
    kBoundarySurfaceID = 0x300
};

/// Half the height of the boundary walls: each wall runs from 500 below to 500 above the points.
#define BOUNDARY_HALF_HEIGHT 500.0f

static cVarFloatRef kBoundaryMinWarningDistance("Challenge_Boundary", "kBoundaryMinWarningDistance", "Invisible Boundary Min Effect Warning Distance", 13.0f, 1.0f, 10000.0f, NULL);
static cVarFloatRef kBoundaryMaxWarningDistance("Challenge_Boundary", "kBoundaryMaxWarningDistance", "Invisible Boundary Max Effect Warning Distance", 5.0f, 1.0f, 10000.0f, NULL);
static cVarFloatRef kBoundaryMinWarningAmount("Challenge_Boundary", "kBoundaryMinWarningAmount", "Invisible Boundary Warning Min Amount", 0.1f, 0.0f, 1.0f, NULL);
static cVarFloatRef kBoundaryMaxWarningAmount("Challenge_Boundary", "kBoundaryMaxWarningAmount", "Invisible Boundary Warning Max Amount", 0.5f, 0.0f, 1.0f, NULL);
static cVarBoolRef kBoundaryDraw("Challenge_Boundary", "kBoundaryDraw", "Draw Boundary", false, NULL);

/**
  \brief The point of the segment [a, b] closest to p.
  \param p  The point.
  \param a  Start of the segment.
  \param b  End of the segment.
  \return   a + (b - a) * t, t the projection of p on the segment, clamped to [0, 1].
*/
// 0x829E7BC8
rw::math::vpu::Vector2 ClosestPoint(const rw::math::vpu::Vector2 &p, const rw::math::vpu::Vector2 &a, const rw::math::vpu::Vector2 &b)
{
    const rw::math::vpu::Vector2 ab = b - a;
    const rw::math::vpu::VecFloat t = rw::math::vpu::Clamp(rw::math::vpu::Dot(p - a, ab) / rw::math::vpu::Dot(ab, ab), rw::math::vpu::VecFloat(0.0f), rw::math::vpu::VecFloat(1.0f));
    return a + ab * t;
}

/**
  \brief Creates an empty polygon.
*/
// 0x829FB630
Polygon::Polygon()
{
}

/**
  \brief Adds a point (x, z of the world) to the end of the polygon.
  \param p  The point.
*/
// 0x82A02838
void Polygon::AddPoint(const rw::math::vpu::Vector2 &p)
{
    mPoints.push_back(p);
}

/**
  \brief The squared distance from p to the closest edge of the polygon (the last point joins
         the first).
  \param p  The point (x, z of the world).
  \return   The smallest squared distance, MAX_FLOAT if there is no edge.
*/
// 0x829EC118
rw::math::vpu::VecFloat Polygon::DistanceSquared(const rw::math::vpu::Vector2 &p) const
#line 52
{
    rw::math::vpu::VecFloat minDistanceSq(FLT_MAX);
    XCORE_ASSERT(mPoints.size() > 2);

    // Each point with the next one, the last point with the first.
    const unsigned int count = mPoints.size();
    for (unsigned int i = 0; i < count; ++i)
    {
        const unsigned int next = (i == count - 1) ? 0 : i + 1;
        const rw::math::vpu::Vector2 closest = ClosestPoint(p, mPoints[i], mPoints[next]);

        minDistanceSq = rw::math::vpu::Min(rw::math::vpu::MagnitudeSquared(p - closest), minDistanceSq);
    }

    return minDistanceSq;
}

/**
  \brief Draws the edges of the polygon in red at the height y.
  \param y  Height of the lines.
*/
// 0x829F2148
void Polygon::DebugDraw(float y) const
{
    Sk8::Debug::DebugOverlay &overlay = DebugOverlaySingleton::Get();

    const unsigned int count = mPoints.size();
    for (unsigned int i = 0; i < count; ++i)
    {
        const unsigned int next = (i == count - 1) ? 0 : i + 1;
        overlay.DrawLine3D(rw::math::vpu::Vector3(mPoints[i].GetX(), y, mPoints[i].GetY()),
                           rw::math::vpu::Vector3(mPoints[next].GetX(), y, mPoints[next].GetY()),
                           1, xcore::tRGBA::kRed, 1);
    }
}

/**
  \brief Starts loading the boundary of a challenge: the file named for the challenge, read
         asynchronously (OnComplete parses it); the volume is kept under the key
         "<challenge name>_bounds".
  \param challengeKey  Collection key of the challenge (Attrib::Gen::challenges).
*/
// 0x82A0EBA0
InvisibleBoundaryLoader::InvisibleBoundaryLoader(unsigned __int64 challengeKey)
#line 96
: mInPoint(false), mDone(false)
{
    Attrib::Gen::challenges challenge(challengeKey, 0);
    XCORE_ASSERT(challenge.IsValid());
    XCORE_ASSERT(challenge.Name() != NULL);
    XCORE_ASSERT(*challenge.Name() != 0);

    char filename[256];
    rw::core::stdc::Snprintf(filename, sizeof(filename), "data\\boundary\\%s.xml", challenge.Name());

    FileLoaderSingleton::Get().ASyncLoad(filename, EA::Allocator::MEM_TEMP, 16, this, &XAllocatorSingleton::Get().GetCoreAllocator(kMemCategory_Challenge), 0);

    char keyName[Util::FastString<60>::MAX_SIZE];
    rw::core::stdc::Snprintf(keyName, sizeof(keyName), "%s_bounds", challenge.Name());
    mKey = keyName;
}

/**
  \brief Waits for the file load to finish (its callback still points at the loader).
*/
// 0x82A10988
InvisibleBoundaryLoader::~InvisibleBoundaryLoader()
#line 114
{
    while (!mDone)
    {
        XCORE_SPAM("Warning: Waiting for AsyncOp in Boundary Loader\n");
        EA::Thread::ThreadSleep(1);
    }
}

/**
  \brief The collision volume of the boundary, built on the first call once points are loaded.
  \return  The volume (invalid when the file had no points).
*/
// 0x82A14B98
Sk8::Inventory::Ref<rw::collision::Volume> InvisibleBoundaryLoader::GetVolume()
#line 123
{
    if (!mVolume.IsValid() && !mPoints.empty())
    {
        BuildVolume();
        XCORE_ASSERT(mVolume.IsValid());
    }

    return mVolume;
}

/**
  \brief Makes a new polygon of the loaded points (their x and z); the caller owns it.
  \return  The polygon, NULL when the file had no points.
*/
// 0x82A02880
Polygon *InvisibleBoundaryLoader::GetPolygon()
{
    if (!mPoints.empty())
    {
        Polygon *polygon = new (kMemCategory_Challenge, "Polygon", EA::Allocator::MEM_PERM) Polygon;

        for (BoundaryPoints::const_iterator it = mPoints.begin(), itEnd = mPoints.end(); it != itEnd; ++it)
        {
            polygon->AddPoint(rw::math::vpu::Vector2(it->GetX(), it->GetZ()));
        }

        return polygon;
    }

    return NULL;
}

/**
  \brief Whether the file load has finished (parsed or failed).
*/
// 0x829E7C90
bool InvisibleBoundaryLoader::IsDone() const
{
    return mDone;
}

/**
  \brief Builds the collision volume: for each edge (each point with the one before it, the
         first with the last) two one-sided triangles make a wall BOUNDARY_HALF_HEIGHT below to
         BOUNDARY_HALF_HEIGHT above the points. The triangles go into a SimpleMappedArray held by
         an AggregateVolume, which the inventory keeps under mKey.
*/
// 0x82A13DB8
void InvisibleBoundaryLoader::BuildVolume()
#line 154
{
    XCORE_ASSERT_MSG(mPoints.size() > 2, "Invalid Boundary Definition File!");

    const unsigned int numTriangles = mPoints.size() * 2;
    rw::IResourceAllocator &allocator = XAllocatorSingleton::Get().GetResourceAllocator(kMemCategory_Physics);

    // The mapped array that holds the triangles.
    rw::ResourceDescriptor aggDesc = rw::collision::SimpleMappedArray::GetResourceDescriptor(numTriangles);
    rw::collision::SimpleMappedArray *mappedArray = rw::collision::SimpleMappedArray::Initialize(allocator.Allocate(aggDesc), numTriangles);

    // Two triangles per edge, between the previous point and the current one:
    //
    //   previous + up  +------+  current + up
    //                  |\     |
    //                  | \  1 |
    //                  |  \   |
    //                  | 2 \  |
    //                  |    \ |
    //   previous - up  +------+  current - up
    const rw::math::vpu::Vector3 up(0.0f, BOUNDARY_HALF_HEIGHT, 0.0f);
    rw::math::vpu::Vector3 previous = mPoints.back();
    unsigned short volumeCounter = 0;
    for (unsigned int i = 0; i < mPoints.size(); ++i)
    {
        const rw::math::vpu::Vector3 current = mPoints[i];
        const rw::math::vpu::Vector3 previousTop = previous + up;
        const rw::math::vpu::Vector3 previousBottom = previous - up;
        const rw::math::vpu::Vector3 currentTop = current + up;
        const rw::math::vpu::Vector3 currentBottom = current - up;

        rw::collision::TriangleVolume *triangle;

        // Triangle 1: previous top, current bottom, current top.
        triangle = rw::collision::TriangleVolume::Initialize(rw::Resource(mappedArray->GetVolume(volumeCounter++)), previousTop, currentBottom, currentTop);
        triangle->SetSurface(kBoundarySurfaceID);
        triangle->SetFlags(triangle->GetFlags() | rw::collision::VOLUMEFLAG_TRIANGLEONESIDED);
        // Triangle 2: previous bottom, current bottom, previous top.
        triangle = rw::collision::TriangleVolume::Initialize(rw::Resource(mappedArray->GetVolume(volumeCounter++)), previousBottom, currentBottom, previousTop);
        triangle->SetSurface(kBoundarySurfaceID);
        triangle->SetFlags(triangle->GetFlags() | rw::collision::VOLUMEFLAG_TRIANGLEONESIDED);

        previous = current;
    }
    XCORE_ASSERT(volumeCounter == numTriangles);

    mappedArray->Update();
    SimulationSingleton::Get().GetInventory().AddHiddenResource<rw::collision::Aggregate>(mappedArray);

    // The aggregate volume that stands for the whole wall.
    rw::ResourceDescriptor volDesc = rw::collision::AggregateVolume::GetResourceDescriptor(mappedArray);
    rw::collision::AggregateVolume *aggregateVolume = rw::collision::AggregateVolume::Initialize(allocator.Allocate(volDesc), mappedArray);

    mVolume = SimulationSingleton::Get().GetInventory().AddResource<rw::collision::Volume>(aggregateVolume, mKey);
}

/**
  \brief The file load finished: parses the XML (StartElement/Characters collect the points),
         frees the file data and marks the loader done.
  \param op  The load operation.
*/
// 0x82A0FF00
void InvisibleBoundaryLoader::OnComplete(xcore::ASyncLoadOp *op)
#line 211
{
    char *data = NULL;
    unsigned int size = 0;

    if (op->GetStatus() == xcore::kASyncLoadStatus_Complete)
    {
        op->Release(reinterpret_cast<void **>(&data), &size);
        if (data != NULL && size != 0)
        {
            rw::core::xml::Parser parser(this);
            parser.Parse(data);

            delete[] data;
        }
    }
    else
    {
        op->Release(reinterpret_cast<void **>(&data), &size);
        XCORE_ASSERT(xFAIL);
    }

    // Set last: the destructor waits for it.
    mDone = true;
}

// 0x82A0FFF8
void InvisibleBoundaryLoader::StartDocument()
{
}

// 0x82A10000
void InvisibleBoundaryLoader::EndDocument()
{
}

/**
  \brief An element starts: the characters that follow are a point when it is a "Point".
*/
// 0x82A10E20
void InvisibleBoundaryLoader::StartElement(const char *name, unsigned int nameLen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    ParseString element(name, name + nameLen);
    mInPoint = (element == "Point");
}

// 0x82A10008
void InvisibleBoundaryLoader::EndElement(const char *name, unsigned int nameLen)
{
    mInPoint = false;
}

// 0x82A10018
void InvisibleBoundaryLoader::Cdata(const char *data, unsigned int dataLen)
{
}

// 0x82A10020
unsigned int InvisibleBoundaryLoader::GetErrorCount() const
{
    return 0;
}

/**
  \brief The text of an element: inside a "Point" it is "x,z", added as the point (x, 0, z).
  \param characters  The text (not 0-terminated).
  \param charLen     Its length.
*/
// 0x82A10F08
void InvisibleBoundaryLoader::Characters(const char *characters, unsigned int charLen)
#line 252
{
    if (mInPoint)
    {
        ParseString point(characters, charLen);
        const size_t commaIndex = point.find(',');
        XCORE_ASSERT(commaIndex != (size_t)ParseString::npos);

        ParseString strX(characters, commaIndex);

        const size_t yIndex = commaIndex + 1;
        ParseString strY(characters + yIndex, charLen - yIndex);

        const float x = rw::core::stdc::ConvertAToF(strX.c_str());
        // The points lie in the ground plane: the file's y is the world's z.

        mPoints.push_back(rw::math::vpu::Vector3(x, 0.0f, rw::core::stdc::ConvertAToF(strY.c_str())));
    }
}

/**
  \brief Creates the manager with no boundaries.
*/
// 0x82A110F8
InvisibleBoundaryManager::InvisibleBoundaryManager()
{
}

/**
  \brief The boundaries must have been unloaded (UnloadAll) before.
*/
// 0x82A0AFE0
InvisibleBoundaryManager::~InvisibleBoundaryManager()
#line 291
{
    XCORE_ASSERT(mInfoMap.empty());
}

/**
  \brief Takes over the boundaries whose loaders have finished (their volumes go into the physics
         world), then warns the local skater by how close he is to the nearest boundary:
         between kBoundaryMinWarningDistance and kBoundaryMaxWarningDistance the
         cMsgOutOfBoundaryAmount amount runs from kBoundaryMinWarningAmount up to
         kBoundaryMaxWarningAmount, closer than that it stays at kBoundaryMaxWarningAmount.
*/
// 0x82A14CA8
void InvisibleBoundaryManager::Update()
{
    Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Always);

    for (InfoMap::iterator it = mInfoMap.begin(); it != mInfoMap.end(); ++it)
    {
        Info &info = it->second;
        if (info.loader != NULL && info.loader->IsDone())
        {
            info.volume = info.loader->GetVolume();
            info.boundary = info.loader->GetPolygon();
            if (info.volume.IsValid())
            {
                SimulationSingleton::Get().GetPhysicsWorld().AddBoundaryVolume(info.volume);
            }

            delete info.loader;
            info.loader = NULL;
        }
    }

    const Sk8::Actor *local = SimulationSingleton::Get().GetSkaterManager().GetLocal();
    if (local != NULL && !mInfoMap.empty())
    {
        rw::math::vpu::VecFloat minDistanceSq(FLT_MAX);
        const rw::math::vpu::Vector2 position(local->GetPosition().GetX(), local->GetPosition().GetZ());
        for (InfoMap::iterator it = mInfoMap.begin(); it != mInfoMap.end(); ++it)
        {
            const Info &info = it->second;
            if (info.boundary != NULL)
            {
                minDistanceSq = rw::math::vpu::Min(info.boundary->DistanceSquared(position), minDistanceSq);
                if (kBoundaryDraw)
                {
                    info.boundary->DebugDraw(local->GetPosition().GetY());
                }
            }
        }

        if (minDistanceSq < kBoundaryMinWarningDistance * kBoundaryMinWarningDistance)
        {
            const rw::math::vpu::VecFloat distance = rw::math::vpu::Sqrt(minDistanceSq);

            float amount;
            if (distance <= kBoundaryMaxWarningDistance)
            {
                amount = kBoundaryMaxWarningAmount;
            }
            else
            {
                // 0 at the max distance, 1 at the min distance.
                const rw::math::vpu::VecFloat closeness = (distance - rw::math::vpu::VecFloat(kBoundaryMaxWarningDistance)) / rw::math::vpu::VecFloat(kBoundaryMinWarningDistance - kBoundaryMaxWarningDistance);
                amount = kBoundaryMaxWarningAmount - closeness * (kBoundaryMaxWarningAmount - kBoundaryMinWarningAmount);
            }

            cMsgOutOfBoundaryAmount msg(amount);
            SimulationSingleton::Get().GetBroadcaster().SendMsg(msg);
        }
    }
}

/**
  \brief Whether a position is farther than kBoundaryMinWarningDistance from every boundary.
  \param pos  The position (only x and z count).
*/
// 0x829F23A8
bool InvisibleBoundaryManager::IsPositionOk(rw::math::vpu::Vector3 pos) const
{
    rw::math::vpu::VecFloat minDistanceSq(FLT_MAX);
    const rw::math::vpu::VecFloat warningDistanceSq(kBoundaryMinWarningDistance * kBoundaryMinWarningDistance);

    const rw::math::vpu::Vector2 position(pos.GetX(), pos.GetZ());
    for (InfoMap::const_iterator it = mInfoMap.begin(); it != mInfoMap.end(); ++it)
    {
        const Polygon *boundary = it->second.boundary;
        if (boundary != NULL)
        {
            minDistanceSq = rw::math::vpu::Min(boundary->DistanceSquared(position), minDistanceSq);
        }
    }

    return minDistanceSq >= warningDistanceSq;
}

/**
  \brief Starts loading the boundary of a challenge, unless it is loaded or loading already.
  \param challengeKey  Collection key of the challenge.
*/
// 0x82A11178
void InvisibleBoundaryManager::LoadBoundary(unsigned __int64 challengeKey)
{
    if (mInfoMap.find(challengeKey) == mInfoMap.end())
    {
        Info info;
        info.loader = new (kMemCategory_Challenge, "BoundaryLoader", EA::Allocator::MEM_TEMP) InvisibleBoundaryLoader(challengeKey);
        mInfoMap.insert(eastl::make_pair(challengeKey, info));
    }
}

/**
  \brief Unloads the boundary of a challenge: deletes its loader and polygon, takes its volume
         out of the physics world and flushes the inventory resources no one holds any more.
  \param challengeKey  Collection key of the challenge.
*/
// 0x82A055D0
void InvisibleBoundaryManager::UnloadBoundary(unsigned __int64 challengeKey)
{
    InfoMap::iterator it = mInfoMap.find(challengeKey);
    if (it != mInfoMap.end())
    {
        Info &info = it->second;
        delete info.loader;
        info.loader = NULL;

        delete info.boundary;
        info.boundary = NULL;

        if (info.volume.IsValid())
        {
            SimulationSingleton::Get().GetPhysicsWorld().RemoveBoundaryVolume(info.volume);
        }

        mInfoMap.erase(it);

        SimulationSingleton::Get().GetInventory().FlushUnreferenced();
    }
}

/**
  \brief Unloads every boundary.
*/
// 0x82A057B0
void InvisibleBoundaryManager::UnloadAll()
{
    while (!mInfoMap.empty())
    {
        UnloadBoundary(mInfoMap.begin()->first);
    }
}

/**
  \brief Whether the boundary of a challenge has finished loading (Update runs first, so a
         loader that just finished counts).
  \param challengeKey  Collection key of the challenge.
*/
// 0x82A15348
bool InvisibleBoundaryManager::IsBoundaryLoaded(unsigned __int64 challengeKey)
{
    Update();

    InfoMap::const_iterator it = mInfoMap.find(challengeKey);
    if (it != mInfoMap.end())
    {
        return it->second.loader == NULL;
    }

    return false;
}

/**
  \brief Whether the boundary of a challenge is still loading.
  \param challengeKey  Collection key of the challenge.
*/
// 0x829F7BA8
bool InvisibleBoundaryManager::IsBoundaryLoading(unsigned __int64 challengeKey) const
{
    InfoMap::const_iterator it = mInfoMap.find(challengeKey);
    if (it != mInfoMap.end())
    {
        return it->second.loader != NULL;
    }

    return false;
}

} // namespace Challenge
} // namespace Sk8
