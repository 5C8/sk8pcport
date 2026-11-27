// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The Lua Crowd module: reads the crowd graph (a 16-point PointNegGraphData16 attribute) of the crowd meter
/// challenges.

#include "script/LuaBinding.h"
#include "util/pointgraph.h"

namespace Lua {
namespace ModuleCrowd {

/**
  \brief Crowd.GetTimeLimit(graph): the challenge's time limit, the graph's max_x.
  \param lua  The Lua state.
  \return     1: the time limit.
*/
// 0x82FAB678
int GetTimeLimit(lua_State *lua)
{
    const Sk8::PointNegGraphData16 *crowdGraph = Binding::GetData<const Sk8::PointNegGraphData16>(lua, 1);
    Binding::PushFloat(lua, crowdGraph->max_x);
    return 1;
}

/**
  \brief Crowd.GetPointsGoal(graph): the challenge's points goal, the graph's max_y.
  \param lua  The Lua state.
  \return     1: the points goal.
*/
// 0x82FAB708
int GetPointsGoal(lua_State *lua)
{
    const Sk8::PointNegGraphData16 *crowdGraph = Binding::GetData<const Sk8::PointNegGraphData16>(lua, 1);
    Binding::PushFloat(lua, crowdGraph->max_y);
    return 1;
}

/**
  \brief Crowd.CheckCrowdGraph(graph): checks that the graph's times ascend, from min_x on.
  \param lua  The Lua state.
  \return     1: the index of the first point earlier than the one before it, or -1 when the graph is valid.
*/
// 0x82FAB798
int CheckCrowdGraph(lua_State *lua)
{
    int badIndex = -1;
    const Sk8::PointNegGraphData16 *crowdGraph = Binding::GetData<const Sk8::PointNegGraphData16>(lua, 1);
    float lastTime = crowdGraph->min_x;
    for (int i = 0; i < Sk8::PointNegGraphData16::kNumPoints; ++i)
    {
        if (crowdGraph->x[i] < lastTime)
        {
            badIndex = i;
            break;
        }
        lastTime = crowdGraph->x[i];
    }
    Binding::PushInt(lua, badIndex);
    return 1;
}

/**
  \brief Crowd.GetCrowdValueAtTime(graph, time): the crowd value at a time, interpolated linearly between the graph
         points around it (before the first point, from (min_x, min_y)).
  \param lua  The Lua state.
  \return     1: the value.
*/
// 0x82FAB888
int GetCrowdValueAtTime(lua_State *lua)
{
    const Sk8::PointNegGraphData16 *crowdGraph = Binding::GetData<const Sk8::PointNegGraphData16>(lua, 1);
    int time = Binding::GetInt(lua, 2);

    // The points around time: the first point at or after it, and the one before (-1: min_x/min_y). A time past
    // the last point leaves both at -2, which the original reads as indices (x[-2], y[-2]).
    int nextIndex = -2;
    int prevIndex = -2;
    for (int i = 0; i < Sk8::PointNegGraphData16::kNumPoints; ++i)
    {
        if (prevIndex == -2 && crowdGraph->x[i] >= time)
        {
            prevIndex = i - 1;
            nextIndex = i;
            i = Sk8::PointNegGraphData16::kNumPoints;
        }
    }

    // Linear interpolation between the two points.
    float value;
    if (prevIndex == -1)
    {
        value = (time - crowdGraph->min_x) / (crowdGraph->x[0] - crowdGraph->min_x)
              * (crowdGraph->y[0] - crowdGraph->min_y) + crowdGraph->min_y;
    }
    else if (prevIndex == Sk8::PointNegGraphData16::kNumPoints)
    {
        // Never taken (prevIndex stays below 15). The original uses x values for both coordinates here.
        const int last = Sk8::PointNegGraphData16::kNumPoints - 1;
        value = (time - crowdGraph->x[last]) / (crowdGraph->max_x - crowdGraph->x[last])
              * (crowdGraph->max_x - crowdGraph->x[last]) + crowdGraph->x[last];
    }
    else
    {
        value = (time - crowdGraph->x[prevIndex]) / (crowdGraph->x[nextIndex] - crowdGraph->x[prevIndex])
              * (crowdGraph->y[nextIndex] - crowdGraph->y[prevIndex]) + crowdGraph->y[prevIndex];
    }
    Binding::PushFloat(lua, value);
    return 1;
}

} // namespace ModuleCrowd

/**
  \brief Registers the Crowd module's functions in the global table Crowd.
  \param lua  The Lua state.
*/
// 0x82FABA70
void BindModuleCrowd(lua_State *lua)
{
    static const Binding::BIND binding[] =
    {
        { Binding::BIND::TYPE_FUNC, "GetTimeLimit", ModuleCrowd::GetTimeLimit },
        { Binding::BIND::TYPE_FUNC, "GetPointsGoal", ModuleCrowd::GetPointsGoal },
        { Binding::BIND::TYPE_FUNC, "CheckCrowdGraph", ModuleCrowd::CheckCrowdGraph },
        { Binding::BIND::TYPE_FUNC, "GetCrowdValueAtTime", ModuleCrowd::GetCrowdValueAtTime },
        { Binding::BIND::TYPE_END, NULL, NULL }
    };
    Binding::BindModule(lua, "Crowd", binding);
}

} // namespace Lua
