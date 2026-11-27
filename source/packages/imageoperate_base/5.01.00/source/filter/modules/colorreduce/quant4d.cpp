// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The 4D vector clusterer behind ColorReduce's PQ technique: principal-axis splitting of byte
/// vectors (red, green, blue, alpha) into at most a given number of clusters.
///
/// Clusters are ranges [startIndex, endIndex] of the vectors, which are reordered in place. The
/// cluster with the largest error is split next: its vectors are projected onto the principal axis
/// of their covariance, sorted into 64 buckets along it, the split point that maximises the
/// between-cluster variance is found, and the vectors are partitioned there.
///
/// The 4D dot products over a vector's components add them from the last component to the first
/// (Dot4(x3, y3, x2, y2, ...)), the order the game rounds them in.

#include "private_quantize.h"

#include <math.h>
#include <string.h>

namespace Gst {

/// The number of buckets the vectors of a cluster are sorted into along its principal axis.
enum { kNumBuckets = 64 };

/**
  \brief Gathers the bounds and the covariance matrix of a range of vectors.

  The sums are accumulated in blocks of 128 vectors, then added to the totals, to limit the
  rounding error of the float sums. A component whose bounds are equal gets a zero row and column
  in the covariance, and negative variances are set to zero.
  \param v           The vectors.
  \param startIndex  The first vector.
  \param count       The number of vectors.
  \param ci          Receives the bounds and the covariance matrix.
  \return            Whether the vectors vary at all (the trace of the covariance is above zero).
*/
// 0x8344B668
static bool GatherClusterInfo(InputVector v, int startIndex, int count, ClusterInfo *ci)
{
    int min0 = 255, min1 = 255, min2 = 255, min3 = 255;
    int max0 = 0, max1 = 0, max2 = 0, max3 = 0;

    float sum0 = 0.0f, sum1 = 0.0f, sum2 = 0.0f, sum3 = 0.0f;
    float sum00 = 0.0f, sum01 = 0.0f, sum02 = 0.0f, sum03 = 0.0f;
    float sum11 = 0.0f, sum12 = 0.0f, sum13 = 0.0f;
    float sum22 = 0.0f, sum23 = 0.0f;
    float sum33 = 0.0f;

    const unsigned char *val = v.val + startIndex * v.valstride;

    int remaining = count;
    while (remaining > 0)
    {
        int blockCount = IntMin(128, remaining);
        remaining -= blockCount;

        float block0 = 0.0f, block1 = 0.0f, block2 = 0.0f, block3 = 0.0f;
        float block00 = 0.0f, block01 = 0.0f, block02 = 0.0f, block03 = 0.0f;
        float block11 = 0.0f, block12 = 0.0f, block13 = 0.0f;
        float block22 = 0.0f, block23 = 0.0f;
        float block33 = 0.0f;

        do
        {
            const int x0 = val[0];
            const int x1 = val[1];
            const int x2 = val[2];
            const int x3 = val[3];
            val += v.valstride;

            min0 = IntMin(min0, x0);
            min1 = IntMin(min1, x1);
            min2 = IntMin(min2, x2);
            min3 = IntMin(min3, x3);
            max0 = IntMax(max0, x0);
            max1 = IntMax(max1, x1);
            max2 = IntMax(max2, x2);
            max3 = IntMax(max3, x3);

            const float f0 = (float)x0;
            const float f1 = (float)x1;
            const float f2 = (float)x2;
            const float f3 = (float)x3;

            block0 += f0;
            block1 += f1;
            block2 += f2;
            block3 += f3;
            block00 += f0 * f0;
            block01 += f1 * f0;
            block02 += f2 * f0;
            block03 += f3 * f0;
            block11 += f1 * f1;
            block12 += f2 * f1;
            block13 += f3 * f1;
            block22 += f2 * f2;
            block23 += f3 * f2;
            block33 += f3 * f3;
        }
        while (--blockCount != 0);

        sum0 += block0;
        sum1 += block1;
        sum2 += block2;
        sum3 += block3;
        sum00 += block00;
        sum01 += block01;
        sum02 += block02;
        sum03 += block03;
        sum11 += block11;
        sum12 += block12;
        sum13 += block13;
        sum22 += block22;
        sum23 += block23;
        sum33 += block33;
    }

    ci->min[0] = min0;
    ci->min[1] = min1;
    ci->min[2] = min2;
    ci->min[3] = min3;
    ci->max[0] = max0;
    ci->max[1] = max1;
    ci->max[2] = max2;
    ci->max[3] = max3;

    // cov[i][j] = E[xi xj] - E[xi] E[xj] = (n sum(xi xj) - sum(xi) sum(xj)) / n^2.
    const float n = (float)count;
    const float invN2 = 1.0f / (n * n);

    const float cov01 = (n * sum01 - sum1 * sum0) * invN2;
    const float cov02 = (n * sum02 - sum2 * sum0) * invN2;
    const float cov03 = (n * sum03 - sum3 * sum0) * invN2;
    const float cov12 = (n * sum12 - sum2 * sum1) * invN2;
    const float cov13 = (n * sum13 - sum3 * sum1) * invN2;
    const float cov23 = (n * sum23 - sum3 * sum2) * invN2;

    ci->cov[0][0] = (n * sum00 - sum0 * sum0) * invN2;
    ci->cov[1][1] = (n * sum11 - sum1 * sum1) * invN2;
    ci->cov[2][2] = (n * sum22 - sum2 * sum2) * invN2;
    ci->cov[0][2] = cov02;
    ci->cov[2][0] = cov02;
    ci->cov[0][1] = cov01;
    ci->cov[1][0] = cov01;
    ci->cov[0][3] = cov03;
    ci->cov[1][2] = cov12;
    ci->cov[1][3] = cov13;
    ci->cov[3][0] = cov03;
    ci->cov[2][1] = cov12;
    ci->cov[3][1] = cov13;
    ci->cov[2][3] = cov23;
    ci->cov[3][2] = cov23;
    ci->cov[3][3] = (n * sum33 - sum3 * sum3) * invN2;

    for (int i = 0; i < 4; ++i)
    {
        if (ci->cov[i][i] < 0.0f)
        {
            ci->cov[i][i] = 0.0f;
        }

        // A constant component does not vary with any other.
        if (ci->min[i] == ci->max[i])
        {
            for (int j = 0; j < 4; ++j)
            {
                ci->cov[j][i] = 0.0f;
                ci->cov[i][j] = 0.0f;
            }
        }
    }

    return ci->cov[3][3] + ci->cov[2][2] + ci->cov[1][1] + ci->cov[0][0] > 0.0f;
}

/**
  \brief Finds the principal axis (the eigenvector of the largest eigenvalue) of a covariance
         matrix by 20 power iterations, starting from the component with the largest range.
  \param ci    The cluster's bounds and covariance matrix.
  \param axis  Receives the unit axis (4 floats).
*/
// 0x8344BA50
static void ComputePrincipalAxis(ClusterInfo &ci, float *axis)
{
    int widest = 0;
    int widestRange = ci.max[0] - ci.min[0];
    for (int i = 1; i < 4; ++i)
    {
        if (ci.max[i] - ci.min[i] > widestRange)
        {
            widest = i;
            widestRange = ci.max[i] - ci.min[i];
        }
    }

    memset(axis, 0, 4 * sizeof(float));
    axis[widest] = 1.0f;

    for (int iteration = 0; iteration < 20; ++iteration)
    {
        // axis = cov * axis, normalised. The terms of each row are summed in the order the game
        // sums them (Dot4 adds its first two products, then the third, then the fourth), which
        // decides the rounding.
        const float x0 = Dot4(axis[0], ci.cov[0][0], axis[1], ci.cov[0][1], axis[2], ci.cov[0][2], ci.cov[0][3], axis[3]);
        const float x1 = Dot4(axis[1], ci.cov[1][1], axis[2], ci.cov[1][2], axis[3], ci.cov[1][3], ci.cov[1][0], axis[0]);
        const float x2 = Dot4(axis[0], ci.cov[2][0], ci.cov[2][2], axis[2], ci.cov[2][3], axis[3], axis[1], ci.cov[2][1]);
        const float x3 = Dot4(ci.cov[3][1], axis[1], axis[0], ci.cov[3][0], ci.cov[3][2], axis[2], ci.cov[3][3], axis[3]);

        const float invLength = 1.0f / sqrtf(Dot4(x3, x3, x2, x2, x1, x1, x0, x0));

        axis[0] = invLength * x0;
        axis[1] = invLength * x1;
        axis[2] = invLength * x2;
        axis[3] = invLength * x3;
    }
}

/**
  \brief Sorts a range of vectors into the 64 buckets along the principal axis of their
         covariance: the projections of the cluster's bounding box span the buckets, and each
         vector's bucket index is also stored in v.bucket.
  \param v           The vectors.
  \param startIndex  The first vector.
  \param count       The number of vectors.
  \param ci          The cluster's bounds and covariance matrix.
  \param bucket      The 64 buckets, cleared and filled.
*/
// 0x8344BBD0
static void FillBuckets(InputVector v, int startIndex, int count, ClusterInfo &ci, BucketInfo *bucket)
{
    float axis[4];
    ComputePrincipalAxis(ci, axis);

    // The range of the projection of the cluster's bounding box onto the axis.
    float minProj;
    float maxProj;
    {
        const float lo = (float)ci.min[0] * axis[0];
        const float hi = (float)ci.max[0] * axis[0];
        minProj = FloatMin(lo, hi);
        maxProj = FloatMax(lo, hi);
    }
    for (int i = 1; i < 4; ++i)
    {
        const float lo = (float)ci.min[i] * axis[i];
        const float hi = (float)ci.max[i] * axis[i];
        minProj += FloatMin(lo, hi);
        maxProj += FloatMax(lo, hi);
    }

    // Bucket index = (projection - minProj) * scale, rounded.
    const float scale = 63.0f / (maxProj - minProj);
    const float axis0 = axis[0] * scale;
    const float axis1 = axis[1] * scale;
    const float axis2 = axis[2] * scale;
    const float axis3 = axis[3] * scale;
    const float offset = 0.5f - scale * minProj;

    memset(bucket, 0, kNumBuckets * sizeof(BucketInfo));

    const unsigned char *val = v.val + startIndex * v.valstride;
    for (int i = startIndex; i < startIndex + count; ++i)
    {
        const float x0 = (float)val[0];
        const float x1 = (float)val[1];
        const float x2 = (float)val[2];
        const float x3 = (float)val[3];
        val += v.valstride;

        const int index = IntFast(Dot4(x3, axis3, x2, axis2, x1, axis1, x0, axis0) + offset);
        v.bucket[i] = (unsigned char)index;

        BucketInfo &b = bucket[index];
        b.sum[0] += x0;
        b.sum[1] += x1;
        b.sum[2] += x2;
        b.sum[3] += x3;
        b.sum2 += Dot4(x3, x3, x2, x2, x1, x1, x0, x0);
        ++b.count;
    }
}

/**
  \brief As FillBuckets, with the bucket index clamped to the 64 buckets: used when the axis and
         range came from a sample of the vectors, so other vectors can project outside it.
  \param v           The vectors.
  \param startIndex  The first vector.
  \param count       The number of vectors.
  \param ci          The bounds and covariance matrix of the sample.
  \param bucket      The 64 buckets, cleared and filled.
*/
// 0x8344C0E8
static void FillBucketsClamp(InputVector v, int startIndex, int count, ClusterInfo &ci, BucketInfo *bucket)
{
    float axis[4];
    ComputePrincipalAxis(ci, axis);

    float minProj;
    float maxProj;
    {
        const float lo = (float)ci.min[0] * axis[0];
        const float hi = (float)ci.max[0] * axis[0];
        minProj = FloatMin(lo, hi);
        maxProj = FloatMax(lo, hi);
    }
    for (int i = 1; i < 4; ++i)
    {
        const float lo = (float)ci.min[i] * axis[i];
        const float hi = (float)ci.max[i] * axis[i];
        minProj += FloatMin(lo, hi);
        maxProj += FloatMax(lo, hi);
    }

    const float scale = 63.0f / (maxProj - minProj);
    const float axis0 = axis[0] * scale;
    const float axis1 = axis[1] * scale;
    const float axis2 = axis[2] * scale;
    const float axis3 = axis[3] * scale;
    const float offset = 0.5f - scale * minProj;

    memset(bucket, 0, kNumBuckets * sizeof(BucketInfo));

    const unsigned char *val = v.val + startIndex * v.valstride;
    for (int i = startIndex; i < startIndex + count; ++i)
    {
        const float x0 = (float)val[0];
        const float x1 = (float)val[1];
        const float x2 = (float)val[2];
        const float x3 = (float)val[3];
        val += v.valstride;

        const int index = IntMinMax(IntFast(Dot4(x3, axis3, x2, axis2, x1, axis1, x0, axis0) + offset), 0, kNumBuckets - 1);
        v.bucket[i] = (unsigned char)index;

        BucketInfo &b = bucket[index];
        b.sum[0] += x0;
        b.sum[1] += x1;
        b.sum[2] += x2;
        b.sum[3] += x3;
        b.sum2 += Dot4(x3, x3, x2, x2, x1, x1, x0, x0);
        ++b.count;
    }
}

/**
  \brief Finds the bucket at which splitting a cluster in two separates it best: the split that
         maximises |sum1|^2 / n1 + |sum2|^2 / n2 (the between-cluster part of the variance).
  \param bucket  The 64 filled buckets.
  \return        The number of buckets that go to the first cluster.
*/
// 0x8344C650
static int FindSplitPoint(BucketInfo *bucket)
{
    // The second cluster's sums start as the totals, the first's at zero; each bucket then
    // moves from the second to the first.
    float sum1[4];
    float sum2[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    int count1 = 0;
    int count2 = 0;
    int i;
    int k;

    sum1[0] = 0.0f;
    sum1[1] = 0.0f;
    sum1[2] = 0.0f;
    sum1[3] = 0.0f;

    for (i = 0; i < kNumBuckets; ++i)
    {
        sum2[0] += bucket[i].sum[0];
        sum2[1] += bucket[i].sum[1];
        sum2[2] += bucket[i].sum[2];
        sum2[3] += bucket[i].sum[3];
        count2 += bucket[i].count;
    }

    int splitpoint = 0;
    float bestScore = 0.0f;

    for (i = 0; i < kNumBuckets; ++i)
    {
        if (bucket[i].count != 0)
        {
            count2 -= bucket[i].count;
            count1 += bucket[i].count;

            for (k = 0; k < 4; ++k)
            {
                sum1[k] += bucket[i].sum[k];
                sum2[k] -= bucket[i].sum[k];
            }

            // The epsilon keeps an empty side from dividing by zero.
            const float score2 = Dot4(sum2[3], sum2[3], sum2[2], sum2[2], sum2[1], sum2[1], sum2[0], sum2[0]) / ((float)count2 + 0.00001f);
            const float score1 = Dot4(sum1[3], sum1[3], sum1[2], sum1[2], sum1[1], sum1[1], sum1[0], sum1[0]) / ((float)count1 + 0.00001f);
            const float score = score2 + score1;

            if (score > bestScore)
            {
                splitpoint = i + 1;
                bestScore = score;
            }
        }
    }

    return splitpoint;
}

/**
  \brief Rounds a colour channel mean to a byte, snapping near-black to 0 and near-white to 255.
  \param v  The mean.
  \return   The byte.
*/
// 0x8344C8E8
static unsigned char RGB_snap(float v)
{
    int i = IntFast(v + 0.5f);
    if (i < 4)
    {
        i = 0;
    }
    else if (i > 251)
    {
        i = 255;
    }
    return (unsigned char)i;
}

/**
  \brief Rounds an alpha mean to a byte, snapping near-transparent to 0, near-opaque to 255 and
         125..131 to 128 (half transparent).
  \param v  The mean.
  \return   The byte.
*/
// 0x8344C930
static unsigned char ALPHA_snap(float v)
{
    int i = IntFast(v + 0.5f);
    if (i < 4)
    {
        i = 0;
    }
    else if (i >= 125 && i <= 131)
    {
        i = 128;
    }
    else if (i > 251)
    {
        i = 255;
    }
    return (unsigned char)i;
}

/**
  \brief Sets the means (snapped to bytes) and the errors of the two clusters of a split from the
         buckets on either side of the split point.
  \param bucket      The 64 filled buckets.
  \param splitpoint  The first bucket of the second cluster.
  \param c1          The first cluster.
  \param c2          The second cluster.
*/
// 0x8344C990
static void UpdateClusterStats(BucketInfo *bucket, int splitpoint, Cluster4 *c1, Cluster4 *c2)
{
    float sum0 = 0.0f, sum1 = 0.0f, sum2 = 0.0f, sum3 = 0.0f;
    float sumSquares = 0.0f;
    int count = 0;

    int i;
    for (i = 0; i < splitpoint; ++i)
    {
        sum0 += bucket[i].sum[0];
        sum1 += bucket[i].sum[1];
        sum2 += bucket[i].sum[2];
        sum3 += bucket[i].sum[3];
        sumSquares += bucket[i].sum2;
        count += bucket[i].count;
    }

    // The error is the sum of the squared distances to the mean: sum(x^2) - |sum(x)|^2 / n.
    float n = (float)count;
    c1->error = sumSquares - Dot4(sum3, sum3, sum2, sum2, sum1, sum1, sum0, sum0) / n;
    float invN = 1.0f / n;
    c1->val[0] = RGB_snap(invN * sum0);
    c1->val[1] = RGB_snap(invN * sum1);
    c1->val[2] = RGB_snap(invN * sum2);
    c1->val[3] = ALPHA_snap(invN * sum3);

    sum0 = 0.0f;
    sum1 = 0.0f;
    sum2 = 0.0f;
    sum3 = 0.0f;
    sumSquares = 0.0f;
    count = 0;

    for (i = splitpoint; i < kNumBuckets; ++i)
    {
        sum0 += bucket[i].sum[0];
        sum1 += bucket[i].sum[1];
        sum2 += bucket[i].sum[2];
        sum3 += bucket[i].sum[3];
        sumSquares += bucket[i].sum2;
        count += bucket[i].count;
    }

    n = (float)count;
    c2->error = sumSquares - Dot4(sum3, sum3, sum2, sum2, sum1, sum1, sum0, sum0) / n;
    invN = 1.0f / n;
    c2->val[0] = RGB_snap(invN * sum0);
    c2->val[1] = RGB_snap(invN * sum1);
    c2->val[2] = RGB_snap(invN * sum2);
    c2->val[3] = ALPHA_snap(invN * sum3);
}

/**
  \brief Swaps two 4 byte vectors.
  \param v1  The first vector.
  \param v2  The second vector.
*/
// 0x8344CED8
static void SwapVal(unsigned char *v1, unsigned char *v2)
{
    ValSwap *a = reinterpret_cast<ValSwap *>(v1);
    ValSwap *b = reinterpret_cast<ValSwap *>(v2);

    const ValSwap t = *a;
    a->v0 = b->v0;
    a->v1 = b->v1;
    *b = t;
}

/**
  \brief Partitions a range of vectors (with their ids) at a split point: the vectors whose
         bucket is below it move to the front and get bucket value cluster1, the others to the
         back with cluster2.
  \param v           The vectors (v.sizeofid 0, 2 or 4 bytes per id).
  \param startIndex  The first vector.
  \param count       The number of vectors.
  \param splitpoint  The first bucket of the second cluster.
  \param cluster1    The bucket value of the vectors of the first cluster.
  \param cluster2    The bucket value of the vectors of the second cluster.
  \return            The number of vectors in the first cluster (0 for an unsupported id size).
*/
// 0x8344CEF8
static int SortVectors(InputVector v, int startIndex, int count, int splitpoint, int cluster1, int cluster2)
{
    int i = startIndex;
    int j = startIndex + count - 1;
    unsigned char *vi = v.val + i * v.valstride;
    unsigned char *vj = v.val + j * v.valstride;

    // The same partition three times, for each id size (none, 16 bit, 32 bit).
    if (v.sizeofid == 0)
    {
        do
        {
            while (v.bucket[i] < splitpoint)
            {
                v.bucket[i] = (unsigned char)cluster1;
                ++i;
                vi += v.valstride;
                if (i >= j)
                    break;
            }
            while (v.bucket[j] >= splitpoint)
            {
                v.bucket[j] = (unsigned char)cluster2;
                --j;
                vj -= v.valstride;
                if (i >= j)
                    break;
            }
            if (i < j)
            {
                SwapVal(vi, vj);
                v.bucket[i++] = (unsigned char)cluster1;
                v.bucket[j--] = (unsigned char)cluster2;
                vi += v.valstride;
                vj -= v.valstride;
            }
        }
        while (i <= j);
    }
    else if (v.sizeofid == 2)
    {
        unsigned short *id = reinterpret_cast<unsigned short *>(v.id);

        do
        {
            while (v.bucket[i] < splitpoint)
            {
                v.bucket[i] = (unsigned char)cluster1;
                ++i;
                vi += v.valstride;
                if (i >= j)
                    break;
            }
            while (v.bucket[j] >= splitpoint)
            {
                v.bucket[j] = (unsigned char)cluster2;
                --j;
                vj -= v.valstride;
                if (i >= j)
                    break;
            }
            if (i < j)
            {
                const unsigned short t = id[i];
                id[i] = id[j];
                id[j] = t;
                SwapVal(vi, vj);
                v.bucket[i++] = (unsigned char)cluster1;
                v.bucket[j--] = (unsigned char)cluster2;
                vi += v.valstride;
                vj -= v.valstride;
            }
        }
        while (i <= j);
    }
    else if (v.sizeofid == 4)
    {
        unsigned int *id = v.id;

        do
        {
            while (v.bucket[i] < splitpoint)
            {
                v.bucket[i] = (unsigned char)cluster1;
                ++i;
                vi += v.valstride;
                if (i >= j)
                    break;
            }
            while (v.bucket[j] >= splitpoint)
            {
                v.bucket[j] = (unsigned char)cluster2;
                --j;
                vj -= v.valstride;
                if (i >= j)
                    break;
            }
            if (i < j)
            {
                const unsigned int t = id[i];
                id[i] = id[j];
                id[j] = t;
                SwapVal(vi, vj);
                v.bucket[i++] = (unsigned char)cluster1;
                v.bucket[j--] = (unsigned char)cluster2;
                vi += v.valstride;
                vj -= v.valstride;
            }
        }
        while (i <= j);
    }

    return i - startIndex;
}

/**
  \brief Splits a cluster in two along its principal axis. A cluster of more than prunecount
         vectors takes its axis and range from a sample of prunecount vectors from its middle.
  \param v           The vectors.
  \param c           The clusters.
  \param cluster1    The cluster to split; keeps the first part.
  \param cluster2    The new cluster; gets the second part.
  \param prunecount  The most vectors the axis is computed from.
  \return            Whether the cluster was split (false when its vectors are all equal; the new
                     cluster is then left empty).
*/
// 0x8344D1C8
static bool SplitCluster(InputVector v, Cluster4 *c, int cluster1, int cluster2, int prunecount)
{
    Cluster4 &c1 = c[cluster1];
    const int startIndex = c1.startIndex;
    const int endIndex = c1.endIndex;
    const int count = endIndex - startIndex + 1;

    int sampleStart = startIndex;
    int sampleCount = count;
    if (count > prunecount)
    {
        sampleCount = prunecount;
        sampleStart = startIndex + (count - prunecount) / 3;
    }

    ClusterInfo ci;
    if (!GatherClusterInfo(v, sampleStart, sampleCount, &ci))
    {
        c[cluster2].endIndex = 0;
        c[cluster2].startIndex = 0;
        return false;
    }

    BucketInfo bucket[kNumBuckets];
    if (sampleCount >= prunecount)
    {
        FillBucketsClamp(v, startIndex, count, ci, bucket);
    }
    else
    {
        FillBuckets(v, startIndex, count, ci, bucket);
    }

    const int splitpoint = FindSplitPoint(bucket);
    const int count1 = SortVectors(v, startIndex, count, splitpoint, cluster1, cluster2);

    c1.endIndex = startIndex + count1 - 1;
    c[cluster2].startIndex = startIndex + count1;
    c[cluster2].endIndex = endIndex;

    UpdateClusterStats(bucket, splitpoint, &c1, &c[cluster2]);

    return true;
}

/**
  \brief Clusters 4D byte vectors: starting from one cluster of all vectors, the cluster with the
         largest error is split until there are maxclusters clusters or no cluster can be split.
         The vectors are reordered so that each cluster is a range of them.
  \param v            The vectors.
  \param count        The number of vectors.
  \param c            Receives the clusters (maxclusters entries): mean, range and error.
  \param maxclusters  The most clusters to make.
  \param prunecount   The most vectors a split computes its axis from.
  \return             The number of clusters made (0 for no vectors).
*/
// 0x8344D330
int Cluster4DVectors(InputVector v, int count, Cluster4 c[], int maxclusters, int prunecount)
{
    if (count < 1)
    {
        return 0;
    }

    if (maxclusters < 2)
    {
        // One cluster: the first vector stands for all of them.
        c[0].val[0] = v.val[0];
        c[0].val[1] = v.val[1];
        c[0].val[2] = v.val[2];
        c[0].val[3] = v.val[3];
        return 1;
    }

    c[0].startIndex = 0;
    c[0].endIndex = count - 1;

    if (!SplitCluster(v, c, 0, 1, prunecount))
    {
        // All the vectors are equal.
        c[0].val[0] = v.val[0];
        c[0].val[1] = v.val[1];
        c[0].val[2] = v.val[2];
        c[0].val[3] = v.val[3];
        return 1;
    }

    int numClusters;
    for (numClusters = 2; numClusters < maxclusters; ++numClusters)
    {
        // Split the cluster with the largest error, unless every error is zero.
        int worst = 0;
        float worstError = c[0].error;
        for (int i = 1; i < numClusters; ++i)
        {
            if (c[i].error > worstError)
            {
                worst = i;
                worstError = c[i].error;
            }
        }

        if (worstError == 0.0f)
        {
            break;
        }

        if (!SplitCluster(v, c, worst, numClusters, prunecount))
        {
            break;
        }
    }

    return numClusters;
}

/**
  \brief Clusters 4D byte vectors, computing each split's axis from up to 100000000 vectors.
  \param v            The vectors.
  \param count        The number of vectors.
  \param c            Receives the clusters.
  \param maxclusters  The most clusters to make.
  \return             The number of clusters made.
*/
// 0x8344D510
int Cluster4DVectors(InputVector v, int count, Cluster4 c[], int maxclusters)
{
    return Cluster4DVectors(v, count, c, maxclusters, 100000000);
}

} // namespace Gst
