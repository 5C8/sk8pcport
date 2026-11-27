// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::SceneGraph: the list of render objects the renderer draws each frame.

#ifndef RENDER_SCENEGRAPH_H
#define RENDER_SCENEGRAPH_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/list.h"
#include "eathread/eathread_mutex.h"
#include "scaffold/core/memory/eastl_allocator.h"

namespace Sk8 {
namespace Render {

class IRenderObject;

/// The render objects of the scene (Add, Remove and Draw lock mLock; mLastDrawn is the last object drawn).
class SceneGraph
{
    typedef eastl::list<IRenderObject *,xcore::eastl_alloc<18> > SceneList;
    typedef eastl::ListIterator<IRenderObject *,IRenderObject * *,IRenderObject * &> SceneListIterator;
    EA::Thread::Mutex mLock;
    bool mDrawing;
    eastl::list<IRenderObject *,xcore::eastl_alloc<18> > mScene;
    IRenderObject *mLastDrawn;

public:
    /// An empty scene, not drawing.
    // 0x82F33F50
    SceneGraph()
        : mLock(NULL, true), mDrawing(false), mLastDrawn(NULL)
#line 15
    {
    }
#line 42 // back to this file's own line numbers

    void Add(IRenderObject *obj);

    void Remove(IRenderObject *obj);

    void Draw();
};

} // namespace Render
} // namespace Sk8

#endif // RENDER_SCENEGRAPH_H
