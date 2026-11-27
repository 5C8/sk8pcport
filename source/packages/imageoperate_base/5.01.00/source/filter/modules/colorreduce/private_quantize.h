// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Clustering types and small numeric helpers (float to int, clamping, 4D dot product) of the color reduction quantizer.

#ifndef SOURCE_FILTER_MODULES_COLORREDUCE_PRIVATE_QUANTIZE_H
#define SOURCE_FILTER_MODULES_COLORREDUCE_PRIVATE_QUANTIZE_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Gst {

/// Clustering records: per-bucket sums, sum of squares and count (BucketInfo); a 4 component cluster as a range of the
/// sorted input with its error (Cluster4); cluster bounds and covariance matrix (ClusterInfo); the strided input values
/// with their bucket and id arrays (InputVector); a pair of 16-bit values (ValSwap).
struct BucketInfo
{
    float sum[4];
    int pad[2];
    float sum2;
    int count;
};

struct Cluster4
{
    unsigned char val[4];
    unsigned char pad[4];
    unsigned int startIndex;
    unsigned int endIndex;
    float error;
};

struct ClusterInfo
{
    int min[4];
    int max[4];
    float cov[4][4];
};

struct InputVector
{
    unsigned char *val;
    unsigned char *bucket;
    unsigned int *id;
    int valstride;
    int sizeofid;
};

struct ValSwap
{
    unsigned short v0;
    unsigned short v1;
};

// The 4D vector clusterer (quant4d.cpp), used by ColorReduce's PQ technique (pq.cpp).
int Cluster4DVectors(InputVector v, int count, Cluster4 c[], int maxclusters, int prunecount);
int Cluster4DVectors(InputVector v, int count, Cluster4 c[], int maxclusters);

// 0x8344B5D8
/**
  \brief Converts a float to an int, truncating toward zero.
  \param x  The value to convert.
  \return   The integer part of x.
*/
static int IntFast(float x)
{
    return (int)x;
}

// 0x8344B5F0
/**
  \brief Returns the smaller of two ints.
*/
static int IntMin(int a, int b)
{
    return (a < b) ? a : b;
}

// 0x8344B600
/**
  \brief Returns the larger of two ints.
*/
static int IntMax(int a, int b)
{
    return (a > b) ? a : b;
}

// 0x8344B610
/**
  \brief Clamps an int to a range.
  \param v  The value to clamp.
  \param a  The lower bound.
  \param b  The upper bound.
  \return   v limited to [a, b] (the upper bound wins when a > b).
*/
static int IntMinMax(int v, int a, int b)
{
    if (v < a)
        v = a;
    if (v > b)
        v = b;
    return v;
}

// 0x8344B630
/**
  \brief Returns the smaller of two floats.
*/
static float FloatMin(float a, float b)
{
    return (a < b) ? a : b;
}

// 0x8344B640
/**
  \brief Returns the larger of two floats.
*/
static float FloatMax(float a, float b)
{
    return (a > b) ? a : b;
}

// 0x8344B650
/**
  \brief Dot product of a 4D axis with a 4D point, given as interleaved components.
  \return  axis0 * x0 + axis1 * x1 + axis2 * x2 + axis3 * x3.
*/
static float Dot4(float axis0, float x0, float axis1, float x1, float axis2, float x2, float axis3, float x3)
{
    return axis0 * x0 + axis1 * x1 + axis2 * x2 + axis3 * x3;
}

} // namespace Gst

#endif // SOURCE_FILTER_MODULES_COLORREDUCE_PRIVATE_QUANTIZE_H
