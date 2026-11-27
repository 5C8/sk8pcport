// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Pegasus RAIN road network data (intersections, roads, super roads, passages, curves); the material, location,
/// spline, trigger, waypoint, roller and TOC types are in their tXData headers, included at the end.

#ifndef PEGASUS_RAINDATA_H
#define PEGASUS_RAINDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "pegasus/collisionsurfacetypes.h"   // tAudioSurfaceType, tPhysicsSurfaceType, tSurfacePatternType
#include "pegasus/pegasus.h"
#include "rw/core/resource/resourcetarget.h"
#include "rw/math/vpu/matrix44.h"
#include "rw/math/vpu/matrix44affine.h"

namespace rw {
namespace core {
namespace arena {

class ArenaIterator;
struct SizeAndAlignment;

} // namespace arena
} // namespace core
} // namespace rw

namespace pegasus {

struct tRAINIntersection;
struct tRAINPassage;
struct tRAINRoad;
struct tRAINRoadSegment;
struct tRAINSuperRoad;

/// What a RAIN pin belongs to: an intersection or a road.
enum eRAINItemType
{
    RIT_INTERSECTION = 0,
    RIT_ROAD = 1,
    RIT_NUMRITS = 2,
};

/// Curve of the RAIN road network: a matrix, its length and a table of arc lengths along it.
struct tRAINCurve
{
    /// Precision of the curve: the number of parametric samples.
    enum
    {
        ePrecision = 16,
    };

    rw::math::vpu::Matrix44 m_CurveMat;
    float m_fLength;
    unsigned int m_iNumParametricPoints;
    float *m_pParameterArcLengths;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINCurve();

    static tRAINCurve *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// The RAIN road network resource that traffic and pedestrians follow: bounds, intersections, roads and super roads.
struct tRAINData
{
    /// Size and alignment the resource is created with.
    struct Parameters
    {
        unsigned int m_uiSize;
        unsigned int m_uiAlignment;

        Parameters(unsigned int);
    };

    tAABB m_BBox;
    unsigned int m_iNumIntersections;
    unsigned int m_iNumRoads;
    unsigned int m_iNumSuperRoads;
    tRAINIntersection *m_pIntersections;
    tRAINRoad *m_pRoads;
    tRAINSuperRoad *m_pSuperRoads;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINData();

    static tRAINData *Initialize(const rw::Resource &, const tRAINData::Parameters &);

    static tRAINData *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(const tRAINData::Parameters &);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *pV, void *pOffset, rw::core::arena::ArenaIterator *pIterator);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// Connection point of a road or an intersection in the RAIN network: the item, its pin index, lane count and available passages.
struct tRAINPin
{
    /// Most lanes a pin can have.
    enum
    {
        eMaxNumOfLanes = 4,
    };

    unsigned __int64 m_ItemID;
    eRAINItemType m_ItemType;
    unsigned int m_ItemPinIndex;
    unsigned int m_uiNumLanes;
    unsigned int m_iNumAvailablePassages[4];
    int *m_AvailablePassages[4];

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINPin();

    static tRAINPin *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// A RAIN intersection: corner vertices, incoming and outgoing roads, speed limit, traffic light flag and the passages through it.
struct tRAINIntersection
{
    /// Most passages an intersection can have.
    enum
    {
        eMaxPassages = 64,
    };

    rw::math::vpu::Vector3 m_InnerVertices[4];
    rw::math::vpu::Vector3 m_OuterVertices[4];
    tRAINPin m_IncomingRoads[4];
    tRAINPin m_OutgoingRoads[4];
    float m_fSpeedLimit;
    unsigned int m_bLightControlled;
    unsigned __int64 m_NameID;
    tRAINPassage *m_pPassages;
    unsigned int m_iNumPassages;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINIntersection();

    static tRAINIntersection *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// A path through an intersection from an origin pin and lane to a destination pin and lane, as a curve with a maximum speed.
struct tRAINPassage
{
    tRAINCurve m_Curve;
    float m_fMaxPassageSpeed;
    unsigned int m_iOriginPinIndex;
    unsigned int m_iOriginLane;
    unsigned int m_iDestPinIndex;
    unsigned int m_iDestLane;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINPassage();

    static tRAINPassage *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// A RAIN road between two pins: segments, lanes, width, length, speed limit and the super road it belongs to.
struct tRAINRoad
{
    unsigned __int64 m_NameID;
    tRAINPin m_OriginPin;
    tRAINPin m_DestinationPin;
    unsigned int m_iNumSegments;
    tRAINRoadSegment *m_pSegments;
    float m_fSpeedLimit;
    unsigned int m_iNumLanes;
    float m_fWidth;
    float m_fLength;
    float m_fAggregateLength;
    unsigned int m_iStartSegment;
    unsigned __int64 m_SuperRoadID;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINRoad();

    static tRAINRoad *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// One curved segment of a RAIN road, with the length of the road up to it.
struct tRAINRoadSegment
{
    tRAINCurve m_Curve;
    rw::math::vpu::Vector3 m_Vertices[4];
    rw::math::vpu::Vector3 m_Tangents[4];
    float m_fAggregateLength;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINRoadSegment();

    static tRAINRoadSegment *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

/// A run of roads between two intersections with a common width, lane count, parking lane and flags.
struct tRAINSuperRoad
{
    /// Properties of a super road: has a parking lane, allows lane changing.
    enum eFlags
    {
        eParkingLane = 1,
        eLaneChanging = 2,
    };

    unsigned __int64 m_NameID;
    unsigned __int64 m_DestinationIntersectionID;
    unsigned int m_DestinationPinIndex;
    unsigned __int64 m_OriginIntersectionID;
    unsigned int m_OriginPinIndex;
    float m_fLength;
    float m_fWidth;
    float m_fParkingLaneWidth;
    float m_fSpeedLimit;
    unsigned int m_uiNumLanes;
    unsigned int m_uiFlags;

    static rw::ResourceDescriptor GetResourceDescriptor();

    void Release();

    tRAINSuperRoad();

    static tRAINSuperRoad *Initialize(const rw::Resource &);

    static RwObjectType GetRwType();

    static unsigned int GetAlignment(unsigned int);

    static unsigned int GetSize(unsigned int);

    static rw::core::arena::SizeAndAlignment *Unfix(void *pV, rw::core::arena::SizeAndAlignment *pOffset);

    static void Refix(void *, void *, rw::core::arena::ArenaIterator *);

    static unsigned int Fixup(void *pV, rw::core::arena::ArenaIterator *pIterator);

    static void RegisterArenaReadCallbacks();

    static void RegisterArenaWriteCallbacks();
};

} // namespace pegasus

#include "pegasus/cmaterialdata.h"
#include "pegasus/instancedata.h"
#include "pegasus/locationdescdata.h"
#include "pegasus/rmaterialdata.h"
#include "pegasus/rollerdescdata.h"
#include "pegasus/splinedata.h"
#include "pegasus/tableofcontents.h"
#include "pegasus/triggerinstancedata.h"
#include "pegasus/waypointdata.h"

#endif // PEGASUS_RAINDATA_H
