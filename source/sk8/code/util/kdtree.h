// (c) Electronic Arts. All Rights Reserved.

/// \file
/// KDTree: a k-d tree of objects placed at points, searched for the nearest object or for the
/// objects within a radius (the living world's RAIN items and entities, the particle waypoints).

#ifndef UTIL_KDTREE_H
#define UTIL_KDTREE_H

#if defined _MSC_VER
    #pragma once
#endif

#include <new>
#include "tlistproxy.h"
#include "tmemstore.h"
#include "EASTL/fixed_set.h"
#include "EASTL/fixed_vector.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/detail/vector2_operation_inline.h"
#include "xcore/impl/assert.h"
#include "sk8extern/reflect/animreflect.h"
#include "util/hashname.h"
#line 23
/// Capacity of the result buffers of a radius search: the most objects KDTree::FindNear returns.
enum { MAXSIZE = 256 };

/// An object stored in the tree with its point: T is the object (a tListProxy, i.e. a pointer), U
/// the point type and N its number of dimensions.
template <typename T, typename U, int N>
class KDObject
{
public:
    const T mObject;
    U mCoord;

    KDObject(const KDObject<T,U,N> &toStore);

    KDObject(const U &coord, const T &object);

    KDObject(const T &);

    virtual ~KDObject();

    float &operator[](int);

    float operator[](int i) const;

    float SquareDistance(const U &) const;

    float Distance(const U &point) const;
};

/// An object found by a search with its distance from the search point; ordered by distance (the
/// sorted set of a radius search).
template <typename T>
class KDObjDist
{
public:
    float mDistance;
    T mObject;

    KDObjDist(const KDObjDist<T> &rhs);

    KDObjDist(const KDObject<T,rw::math::vpu::Vector2,2> &object, float distance);

    KDObjDist(const T &object, float distance);

    KDObjDist();

    const KDObjDist<T> &operator=(const KDObjDist<T> &rhs);

    bool operator<(const KDObjDist<T> &rhs) const;
};

/// A node of the tree: the stored object and the links. The node's level decides the dimension it
/// splits on (level % N): the left subtree holds the points whose coordinate in that dimension is
/// not greater than the node's. The searches walk a subtree without recursion through the parent
/// links.
template <typename T, typename U, int N>
class KDNode
{
public:
    KDNode<T,U,N> *mLeft;
    KDNode<T,U,N> *mRight;
    KDNode<T,U,N> *mParent;
private:
    const KDObject<T,U,N> mObject;

public:
    KDNode(const KDObject<T,U,N> &object);

    virtual ~KDNode();

    const KDObject<T,U,N> &GetObject() const;

    bool Insert(short dimstart, KDNode<T,U,N> *node);

    unsigned int Count();

    void Minmax(U &min, U &max);

    KDNode<T,U,N> *Pivot(short dimstart);

    bool FindNearestNeighbour(short dimstart, const U &point, KDNode<T,U,N> *&neighbour, float &dist);

    bool FindNear(short dimstart, const U &point, const float radius, const int maxnear, eastl::fixed_vector<const KDNode<T,U,N> *,MAXSIZE,true,eastl::allocator> &neighbours, eastl::fixed_vector<float,MAXSIZE,true,eastl::allocator> &dist);
};

/// k-d tree whose nodes come from a fixed pool (AllocBuffer sizes it, Clear empties the tree).
/// Insert adds below the existing nodes, so the tree is rebuilt with Balance once filled.
template <typename T, typename U, int N>
class KDTree
{
    Sk8::util::tMemStore<KDNode<T,U,N> > mMemStore;
    KDNode<T,U,N> *mRootNode;

public:
    KDTree();

    virtual ~KDTree();

    void AllocBuffer(unsigned int numNodes, xcore::MemCategoryID catID, const char *debug_name);

    void DeAllocBuffer();

    void Clear();

    bool Insert(const KDObject<T,U,N> &object);

    bool Minmax(U &, U &);

    KDObjDist<T> FindNearestNeighbour(const U &point);

    void FindNear(const U &point, const float radius, T *pDataArray, float *pDistanceArray, unsigned int &numItems, unsigned int maxItems);

    void Balance();

    unsigned int Count();

    bool IsFull() const;

    bool HasSpaceFor(unsigned int more) const;

private:
    KDNode<T,U,N> *BalanceNode(KDNode<T,U,N> *node, short dimstart);
};

// The members are defined in the order of the original header (PDB lines 24-565). Every instance
// in the binary is <Sk8::util::tListProxy<X>, rw::math::vpu::Vector2, 2> (KDObjDist<tListProxy<X> >);
// the address comments name X. Members with no copy in the binary (KDObject(const T &), the
// non-const operator[], SquareDistance, KDNode::Count, KDTree::Minmax and KDTree::Count) are
// declared only.

//------------------------------------------------------------------------------------------------
// KDObject
//------------------------------------------------------------------------------------------------

// 0x82AD8C10: <LivingWorld::tRAINItemData> (0x82AD8D68 <ILivingEntity>, 0x82E3DBD0 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline KDObject<T,U,N>::KDObject(const U &coord, const T &object)
: mObject(object),
  mCoord(coord)
{
}

// 0x82ACCBC0: <LivingWorld::tRAINItemData> (0x82ACCCB0 <ILivingEntity>, 0x82E3C6E8 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline KDObject<T,U,N>::KDObject(const KDObject<T,U,N> &toStore)
: mObject(toStore.mObject),
  mCoord(toStore.mCoord)
{
}

// 0x82ACBF88: <LivingWorld::tRAINItemData> (0x82ACBFC0 <ILivingEntity>, 0x82E3C3B0 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline KDObject<T,U,N>::~KDObject()
{
}

/// \return  Coordinate i of the object's point.
// 0x82ACCBF0: <LivingWorld::tRAINItemData> (0x82ACCCE0 <ILivingEntity>, 0x82E3C718 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline float KDObject<T,U,N>::operator[](int i) const
{
    return mCoord[i];
}

/// \return  The distance from the object's point to point.
// 0x82ACCC18: <LivingWorld::tRAINItemData> (0x82ACCD08 <ILivingEntity>, 0x82E3C740 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline float KDObject<T,U,N>::Distance(const U &point) const
{
    return Magnitude(mCoord - point);
}

//------------------------------------------------------------------------------------------------
// KDObjDist
//------------------------------------------------------------------------------------------------

// 0x82ACC970: <LivingWorld::tRAINItemData>
/// No object, distance -1.
template <typename T>
inline KDObjDist<T>::KDObjDist()
: mDistance(-1.0f),
  mObject()
{
}

// 0x82ACC990: <LivingWorld::tRAINItemData> (0x82ACCB78 <ILivingEntity>, 0x82E3C658 <pegasus::tWayPoint>)
template <typename T>
inline KDObjDist<T>::KDObjDist(const T &object, float distance)
: mDistance(distance),
  mObject(object)
{
}

// 0x82ACC9A8: <LivingWorld::tRAINItemData>
template <typename T>
inline KDObjDist<T>::KDObjDist(const KDObject<T,rw::math::vpu::Vector2,2> &object, float distance)
: mDistance(distance),
  mObject(object.mObject)
{
}

// 0x82ACC9C0: <LivingWorld::tRAINItemData> (0x82ACCB90 <ILivingEntity>, 0x82E3C670 <pegasus::tWayPoint>)
template <typename T>
inline KDObjDist<T>::KDObjDist(const KDObjDist<T> &rhs)
: mDistance(rhs.mDistance),
  mObject(rhs.mObject)
{
}

// 0x82ACC9E0: <LivingWorld::tRAINItemData>
template <typename T>
inline const KDObjDist<T> &KDObjDist<T>::operator=(const KDObjDist<T> &rhs)
{
    if (this != &rhs)
    {
        mDistance = rhs.mDistance;
        mObject = rhs.mObject;
    }
    return *this;
}

/// Orders by distance.
// 0x82AD12F0: <LivingWorld::tRAINItemData> (0x82AD1318 <ILivingEntity>, 0x82E3D3C0 <pegasus::tWayPoint>)
template <typename T>
inline bool KDObjDist<T>::operator<(const KDObjDist<T> &rhs) const
{
    return mDistance < rhs.mDistance;
}

//------------------------------------------------------------------------------------------------
// KDNode
//------------------------------------------------------------------------------------------------

// 0x82AD90D8: <LivingWorld::tRAINItemData> (0x82AD9730 <ILivingEntity>, 0x82E3DCF0 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline KDNode<T,U,N>::KDNode(const KDObject<T,U,N> &object)
: mLeft(NULL),
  mRight(NULL),
  mParent(NULL),
  mObject(object)
{
}

/// Deletes the subtrees (the tree's pool nodes are never destroyed: KDTree drops them with the pool).
// 0x82AD9130: ~<LivingWorld::tRAINItemData> (0x82AD9788 <ILivingEntity>, 0x82E3DD48 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline KDNode<T,U,N>::~KDNode()
{
    if (mLeft != NULL)
        delete mLeft;
    if (mRight != NULL)
        delete mRight;
}

// 0x82ACCB48: GetObject<LivingWorld::tRAINItemData> (0x82ACCB68 <ILivingEntity>, 0x82E3C648 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline const KDObject<T,U,N> &KDNode<T,U,N>::GetObject() const
{
    return mObject;
}

/**
  \brief Moves every node of the subtree under node into this subtree, one at a time from the
         bottom up (each is unlinked from its children, whose own move has already been done,
         and put below the leaf its point leads to).
  \param dimstart  Dimension this node splits on.
  \param node      Root of the subtree to move (its parent link is cleared).
  \return          true.
*/
// 0x82AD9238: Insert<LivingWorld::tRAINItemData> (0x82AD9890 <ILivingEntity>, 0x82E3DE50 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline bool KDNode<T,U,N>::Insert(short dimstart, KDNode<T,U,N> *node)
{
    KDNode<T,U,N> *current = node;
    KDNode<T,U,N> *prev = node;
    bool goingUp = false;

    node->mParent = NULL;
    do
    {
        // Next step of a depth-first walk of the subtree: down the left branch, then the right
        // branch, then back up to the parent (goingUp); prev is the node just left.
        if (current->mLeft != NULL && !goingUp)
        {
            prev = current;
            current = current->mLeft;
            goingUp = false;
        }
        else if (current->mRight != NULL && (!goingUp || prev == current->mLeft))
        {
            prev = current;
            current = current->mRight;
            goingUp = false;
        }
        else
        {
            prev = current;
            current = current->mParent;
            goingUp = true;
        }

        if (goingUp)
        {
            // prev's subtree is done: descend from this node to the leaf where prev belongs.
            short dim = dimstart;
            unsigned char side = ' ';
            KDNode<T,U,N> *parent = this;
            KDNode<T,U,N> *child = this;

            while (child != NULL)
            {
                parent = child;
                if (prev->mObject[dim] <= child->mObject[dim])
                {
                    child = child->mLeft;
                    side = 'l';
                }
                else
                {
                    child = child->mRight;
                    side = 'r';
                }
                dim = (dim + 1) % N;
            }

            switch (side)
            {
            case 'l':
                parent->mLeft = prev;
                break;
            case 'r':
                parent->mRight = prev;
                break;
            }

            prev->mParent = parent;
            prev->mLeft = NULL;
            prev->mRight = NULL;
        }
    }
    while (current != NULL);

    return true;
}

/**
  \brief Bounding box of the points of this subtree.
  \param min  Receives the smallest coordinates.
  \param max  Receives the largest coordinates.
*/
// 0x82ACCEF0: Minmax<LivingWorld::tRAINItemData>
template <typename T, typename U, int N>
inline void KDNode<T,U,N>::Minmax(U &min, U &max)
{
    KDNode<T,U,N> *current = this;
    KDNode<T,U,N> *prev = this;
    bool goingUp = false;

    min = mObject.mCoord;
    max = mObject.mCoord;

    while (current != mParent)
    {
        // The walk visits prev, the node it has just come down from: this node first, then
        // every node that has children (the leaves themselves are never taken into account).
        if (!goingUp)
        {
            for (short dim = 0; dim < N; dim++)
            {
                if (min[dim] > prev->mObject[dim])
                    min[dim] = prev->mObject[dim];
                if (max[dim] < prev->mObject[dim])
                    max[dim] = prev->mObject[dim];
            }
        }

        if (current->mLeft != NULL && !goingUp)
        {
            prev = current;
            current = current->mLeft;
            goingUp = false;
        }
        else if (current->mRight != NULL && (!goingUp || prev == current->mLeft))
        {
            prev = current;
            current = current->mRight;
            goingUp = false;
        }
        else
        {
            prev = current;
            current = current->mParent;
            goingUp = true;
        }
    }
}

/**
  \brief The node to make the root of this subtree when balancing: the one nearest the centre of
         the subtree's bounding box.
  \param dimstart  Dimension this node splits on.
  \return          The pivot node.
*/
// 0x82AD9A48: Pivot<LivingWorld::tRAINItemData>
template <typename T, typename U, int N>
inline KDNode<T,U,N> *KDNode<T,U,N>::Pivot(short dimstart)
{
    KDNode<T,U,N> *pivot = NULL;
    U min;
    U max;

    Minmax(min, max);

    U centre = (min + max) * 0.5f;
    float dist = -1.0f;
    FindNearestNeighbour(dimstart, centre, pivot, dist);
    return pivot;
}

/**
  \brief Finds the node of this subtree nearest to point, skipping the branches that cannot hold
         a node nearer than the best one so far.
  \param dimstart   Dimension this node splits on.
  \param point      Search point.
  \param neighbour  Nearest node so far (NULL for none); receives the nearest node.
  \param dist       Its distance (negative for none); receives the nearest distance.
  \return           true.
*/
// 0x82AD93F0: FindNearestNeighbour<LivingWorld::tRAINItemData>
template <typename T, typename U, int N>
inline bool KDNode<T,U,N>::FindNearestNeighbour(short dimstart, const U &point, KDNode<T,U,N> *&neighbour, float &dist)
{
    KDNode<T,U,N> *current = this;
    KDNode<T,U,N> *prev = this;
    bool goingUp = false;
    short dim = dimstart;

    while (current != mParent)
    {
        if (!goingUp)
        {
            float distance = current->mObject.Distance(point);
            if (distance < dist || neighbour == NULL)
            {
                dist = distance;
                neighbour = current;
            }
        }

        // A branch is entered only while the sphere of the best distance reaches across the
        // node's splitting plane into it (never before a distance has been found).
        if (current->mLeft != NULL && !goingUp && dist >= 0.0f && current->mObject[dim] >= point[dim] - dist)
        {
            prev = current;
            current = current->mLeft;
            goingUp = false;
        }
        else if (current->mRight != NULL && (!goingUp || prev == current->mLeft) && dist >= 0.0f
                 && point[dim] + dist > current->mObject[dim])
        {
            prev = current;
            current = current->mRight;
            goingUp = false;
        }
        else
        {
            prev = current;
            current = current->mParent;
            goingUp = true;
        }

        dim = (dim + 1) % N;
    }

    return true;
}

/**
  \brief Collects the nodes of this subtree within radius of point, in walk order, until maxnear
         of them (or the buffers' capacity) are found.
  \param dimstart    Dimension this node splits on.
  \param point       Search point.
  \param radius      Search radius.
  \param maxnear     Most nodes to collect.
  \param neighbours  Receives the nodes.
  \param dist        Receives their distances.
  \return            true.
*/
// 0x82B11BF0: FindNear<LivingWorld::tRAINItemData> (0x82B11FF0 <ILivingEntity>, 0x82E45E70 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline bool KDNode<T,U,N>::FindNear(short dimstart, const U &point, const float radius, const int maxnear, eastl::fixed_vector<const KDNode<T,U,N> *,MAXSIZE,true,eastl::allocator> &neighbours, eastl::fixed_vector<float,MAXSIZE,true,eastl::allocator> &dist)
{
    const KDNode<T,U,N> *current = this;
    const KDNode<T,U,N> *prev = this;
    bool goingUp = false;
    const int capacity = (int)neighbours.capacity();
    const int maxCount = maxnear < capacity ? maxnear : capacity;

    while (current != mParent && (int)neighbours.size() < maxCount)
    {
        if (!goingUp)
        {
            float sum = current->mObject.Distance(point);
            if (sum <= radius)
            {
                dist.push_back(sum);
                neighbours.push_back(current);
            }
        }

        // The walk enters a branch only when the search circle reaches across the splitting plane.
        if (current->mLeft != NULL && !goingUp && current->mObject[dimstart] >= point[dimstart] - radius)
        {
            prev = current;
            current = current->mLeft;
            goingUp = false;
        }
        else if (current->mRight != NULL && (!goingUp || prev == current->mLeft)
                 && point[dimstart] + radius > current->mObject[dimstart])
        {
            prev = current;
            current = current->mRight;
            goingUp = false;
        }
        else
        {
            prev = current;
            current = current->mParent;
            goingUp = true;
        }

        dimstart = (dimstart + 1) % N;
    }

    return true;
}

//------------------------------------------------------------------------------------------------
// KDTree
//------------------------------------------------------------------------------------------------

// 0x82AD8908: <LivingWorld::tRAINItemData> (0x82AD89E0 <ILivingEntity>, 0x82E3DAB0 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline KDTree<T,U,N>::KDTree()
: mRootNode(NULL)
{
}

// 0x82AE7FF8: ~<LivingWorld::tRAINItemData> (0x82AE8368 <ILivingEntity>, 0x82E3EC90 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline KDTree<T,U,N>::~KDTree()
{
    Clear();
    DeAllocBuffer();
}

/**
  \brief Allocates the pool of numNodes nodes (nothing for 0).
  \param numNodes    Number of nodes.
  \param catID       Memory category of the pool.
  \param debug_name  Allocation name.
*/
// 0x82AD8948: AllocBuffer<LivingWorld::tRAINItemData> (0x82AD8A20 <ILivingEntity>, 0x82E3DAF0 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline void KDTree<T,U,N>::AllocBuffer(unsigned int numNodes, xcore::MemCategoryID catID, const char *debug_name)
{
    if (numNodes != 0)
        mMemStore.AllocBuffer(numNodes, catID, debug_name);
}

// 0x82AD8968: DeAllocBuffer<LivingWorld::tRAINItemData> (0x82AD8A40 <ILivingEntity>, 0x82E3DB10 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline void KDTree<T,U,N>::DeAllocBuffer()
{
    mMemStore.DeAllocBuffer();
}

/// Empties the tree (the nodes go back to the pool).
// 0x82AD89C8: Clear<LivingWorld::tRAINItemData> (0x82AD8AA0 <ILivingEntity>, 0x82E3DB70 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline void KDTree<T,U,N>::Clear()
{
    mMemStore.Clear();
    mRootNode = NULL;
}

/**
  \brief Adds object in a node from the pool.
  \param object  The object and its point.
  \return        false when the pool is full.
*/
// 0x82AE8098: Insert<LivingWorld::tRAINItemData> (0x82AE8408 <ILivingEntity>, 0x82E3ED30 <pegasus::tWayPoint>)
template <typename T, typename U, int N>
inline bool KDTree<T,U,N>::Insert(const KDObject<T,U,N> &object)
{
    KDNode<T,U,N> *node = mMemStore.Alloc();
    bool inserted = false;

    if (node != NULL)
    {
        new (node) KDNode<T,U,N>(object);
        if (mRootNode != NULL)
            mRootNode->Insert(0, node);
        else
            mRootNode = node;
        inserted = true;
    }

    return inserted;
}

/**
  \brief Finds the object nearest to point.
  \param point  Search point.
  \return       The object and its distance (no object and distance -1 for an empty tree).
*/
// 0x82AE8170: FindNearestNeighbour<LivingWorld::tRAINItemData>
template <typename T, typename U, int N>
inline KDObjDist<T> KDTree<T,U,N>::FindNearestNeighbour(const U &point)
{
    KDObjDist<T> nearest;
    float dist = -1.0f;
    KDNode<T,U,N> *neighbour = NULL;

    if (mRootNode != NULL && mRootNode->FindNearestNeighbour(0, point, neighbour, dist))
    {
        nearest = KDObjDist<T>(neighbour->GetObject(), -1.0f);
        nearest.mDistance = dist;
    }

    return nearest;
}

/**
  \brief Finds the objects within radius of point, nearest first.
  \param point           Search point.
  \param radius          Search radius.
  \param pDataArray      Receives the objects.
  \param pDistanceArray  Receives their distances.
  \param numItems        Receives the number of objects found.
  \param maxItems        Most objects to return (at most MAXSIZE).
*/
// 0x82B13670: FindNear<LivingWorld::tRAINItemData> (0x82B139C0 <ILivingEntity>, 0x82E46270 <pegasus::tWayPoint>)
// On the original lines: the assert reports line 495.
#line 489
template <typename T, typename U, int N>
inline void KDTree<T,U,N>::FindNear(const U &point, const float radius, T *pDataArray, float *pDistanceArray, unsigned int &numItems, unsigned int maxItems)
{
    eastl::fixed_vector<const KDNode<T,U,N> *,MAXSIZE> neighbours;
    eastl::fixed_vector<float,MAXSIZE> dist;

    XCORE_ASSERT(maxItems<=MAXSIZE);
    eastl::fixed_set<KDObjDist<T>,MAXSIZE> sorted;

    numItems = 0;
    if (mRootNode != NULL && mRootNode->FindNear(0, point, radius, maxItems, neighbours, dist))
    {
        // The nodes come in walk order: sort them by distance (objects at the same distance as
        // one already in the set are dropped).
        for (unsigned int i = 0; i < neighbours.size(); i++)
        {
            if (numItems >= maxItems)
                break;
            sorted.insert(KDObjDist<T>(neighbours[i]->GetObject(), dist[i]));
        }

        unsigned int count = 0;
        for (typename eastl::fixed_set<KDObjDist<T>,MAXSIZE>::iterator it = sorted.begin(); it != sorted.end(); ++it)
        {
            if (count >= maxItems)
                break;
            KDObjDist<T> objDist = *it;
            pDataArray[count] = objDist.mObject;
            pDistanceArray[count] = objDist.mDistance;
            count++;
        }
        numItems = count;
    }
}

/// Rebuilds the tree so that every subtree's root is the node nearest the centre of its points.
// 0x82AEFB60: Balance<LivingWorld::tRAINItemData>
template <typename T, typename U, int N>
inline void KDTree<T,U,N>::Balance()
{
    if (mRootNode != NULL)
        mRootNode = BalanceNode(mRootNode, 0);
}

// 0x82E3EE08: IsFull<pegasus::tWayPoint>
template <typename T, typename U, int N>
inline bool KDTree<T,U,N>::IsFull() const
{
    return mMemStore.IsFull();
}

// 0x82E3EE28: HasSpaceFor<pegasus::tWayPoint>
/// \return  true when more than more nodes are still free in the pool.
template <typename T, typename U, int N>
inline bool KDTree<T,U,N>::HasSpaceFor(unsigned int more) const
{
    return mMemStore.HasSpaceFor(more);
}

/**
  \brief Balances the subtree under node: its pivot (KDNode::Pivot) takes node's place, the rest
         of the subtree is inserted below the pivot again, then both halves are balanced.
  \param node      Root of the subtree.
  \param dimstart  Dimension node splits on.
  \return          The new root of the subtree.
*/
// 0x82AE8650: BalanceNode<LivingWorld::tRAINItemData>
template <typename T, typename U, int N>
inline KDNode<T,U,N> *KDTree<T,U,N>::BalanceNode(KDNode<T,U,N> *node, short dimstart)
{
    if (node == NULL || (node->mLeft == NULL && node->mRight == NULL))
        return node;

    KDNode<T,U,N> *pivot = node->Pivot(dimstart);
    if (pivot != node)
    {
        KDNode<T,U,N> *parent = pivot->mParent;
        KDNode<T,U,N> *left = pivot->mLeft;
        KDNode<T,U,N> *right = pivot->mRight;

        // Unlink the pivot from its parent and children...
        if (parent != NULL)
        {
            if (parent->mLeft == pivot)
                parent->mLeft = NULL;
            else if (parent->mRight == pivot)
                parent->mRight = NULL;
        }
        pivot->mLeft = NULL;
        pivot->mRight = NULL;

        // ...put it in node's place...
        pivot->mParent = node->mParent;
        if (pivot->mParent != NULL)
        {
            if (pivot->mParent->mLeft == node)
                pivot->mParent->mLeft = pivot;
            else if (pivot->mParent->mRight == node)
                pivot->mParent->mRight = pivot;
        }

        // ...and insert the rest below it.
        pivot->Insert(dimstart, node);
        if (left != NULL)
            pivot->Insert(dimstart, left);
        if (right != NULL)
            pivot->Insert(dimstart, right);
    }

    pivot->mLeft = BalanceNode(pivot->mLeft, (dimstart + 1) % N);
    pivot->mRight = BalanceNode(pivot->mRight, (dimstart + 1) % N);
    return pivot;
}

#endif // UTIL_KDTREE_H
