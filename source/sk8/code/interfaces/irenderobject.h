// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The Sk8::Render::IRenderObject interface: an object the render scene graph draws.

#ifndef INTERFACES_IRENDEROBJECT_H
#define INTERFACES_IRENDEROBJECT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace Render {

/// An object in the render SceneGraph's list, drawn by a call to Draw() (cameras, debug tracers
/// and text, the profiler, Massive, challenge presentation); the default draws nothing.
class IRenderObject
{
public:
    // 0x82961318
    virtual ~IRenderObject()
    {
    }

    // 0x82961330
    virtual void Draw()
    {
    }
};

} // namespace Render
} // namespace Sk8

#endif // INTERFACES_IRENDEROBJECT_H
