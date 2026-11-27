// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Point graphs: attribute tuning curves given as 4, 8 or 16 (x, y) points, evaluated linearly.

#ifndef UTIL_POINTGRAPH_H
#define UTIL_POINTGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"
#include "reflect/graphreflect.h"
namespace Sk8 {

/// Piecewise-linear evaluation shared by the point graph structs below (its friends: Evaluate is
/// private to them).
class PointGraphEval
{
    /**
      \brief Evaluates a graph at xVal, interpolating linearly between the two points around it.

      The graph is clamped at its ends: y[0] left of the first point, y[numPoints - 1] from the
      last point on.

      \param numPoints  Number of points.
      \param x          The points' x values, ascending.
      \param y          The points' y values.
      \param xVal       Where to evaluate the graph.
      \return           The graph's y at xVal.
    */
    static float Evaluate(const int numPoints, const float *x, const float *y, const float xVal)
    {
        // The graph is clamped at its ends.
        if (xVal < x[0])
        {
            return y[0];
        }

        if (xVal >= x[numPoints - 1])
        {
            return y[numPoints - 1];
        }

        // Find the segment that holds xVal: x[i] is the first point right of xVal, and its left
        // neighbour x[prev] is at or left of it (the first point is, as checked above).
        for (int i = 1; i < numPoints; ++i)
        {
            if (xVal < x[i])
            {
                // Linear interpolation between the points prev and i.
                const int prev = i - 1;
                const float dx = x[i] - x[prev];

                if (dx > 0.0f)
                {
                    // Slope first, then a multiply-add (as the binary computes it).
                    const float slope = (y[i] - y[prev]) / dx;
                    return slope * (xVal - x[prev]) + y[prev];
                }

                // Zero-width segment (guards the division; ascending x never gives one here,
                // since x[prev] <= xVal < x[i]).
                return y[i];
            }
        }

        // Not reached for a valid graph (numPoints >= 1): the loop always finds the segment,
        // since xVal < x[numPoints - 1] here.
        XCORE_ASSERT(0);
        return y[0];
    }

    friend struct PointGraphData16;
    friend struct PointGraphData4;
    friend struct PointGraphData8;
    friend struct PointNegGraphData16;
    friend struct PointNegGraphData4;
    friend struct PointNegGraphData8;
};

/// Point graph of 16 points (x ascending).
struct PointGraphData16
{
    enum
    {
        kNumPoints = 16,
    };

    float x[16];
    float y[16];

    float Evaluate(const float xVal) const
    {
        return PointGraphEval::Evaluate(kNumPoints, x, y, xVal);
    }
};

/// Point graph of 4 points (x ascending).
struct PointGraphData4
{
    enum
    {
        kNumPoints = 4,
    };

    float x[4];
    float y[4];

    float Evaluate(const float xVal) const
    {
        return PointGraphEval::Evaluate(kNumPoints, x, y, xVal);
    }
};

/// Point graph of 8 points (x ascending).
struct PointGraphData8
{
    enum
    {
        kNumPoints = 8,
    };

    float x[8];
    float y[8];

    float Evaluate(const float xVal) const
    {
        return PointGraphEval::Evaluate(kNumPoints, x, y, xVal);
    }
};

/// Point graph of 16 points with its bounds (min_x/min_y/max_x/max_y, which may be negative);
/// Evaluate uses only the points.
struct PointNegGraphData16
{
    enum
    {
        kNumPoints = 16,
    };

    float min_x;
    float min_y;
    float max_x;
    float max_y;
    float x[16];
    float y[16];

    float Evaluate(const float xVal) const
    {
        return PointGraphEval::Evaluate(kNumPoints, x, y, xVal);
    }
};

/// Point graph of 4 points with its bounds (see PointNegGraphData16).
struct PointNegGraphData4
{
    enum
    {
        kNumPoints = 4,
    };

    float min_x;
    float min_y;
    float max_x;
    float max_y;
    float x[4];
    float y[4];

    float Evaluate(const float xVal) const
    {
        return PointGraphEval::Evaluate(kNumPoints, x, y, xVal);
    }
};

/// Point graph of 8 points with its bounds (see PointNegGraphData16).
struct PointNegGraphData8
{
    enum
    {
        kNumPoints = 8,
    };

    float min_x;
    float min_y;
    float max_x;
    float max_y;
    float x[8];
    float y[8];

    float Evaluate(const float xVal) const
    {
        return PointGraphEval::Evaluate(kNumPoints, x, y, xVal);
    }
};

} // namespace Sk8

#endif // UTIL_POINTGRAPH_H
