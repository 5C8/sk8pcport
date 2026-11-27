// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Render::SceneGraph: adding, removing and drawing the scene's render objects (under the scene lock).
#include "scenegraph.h"
#include "interfaces/irenderobject.h"
#include "scaffold/profiling/impl/profileimpl.h"
namespace Sk8 {
namespace Render {
// 0x82F3C1E0
#line 8
void SceneGraph::Add(IRenderObject *obj)
{
    mLock.Lock();
    XCORE_ASSERT(!mDrawing);    // the list must not change while it is drawn
    mScene.push_back(obj);
    mLock.Unlock();
}

// 0x82F2E1C0
#line 15
void SceneGraph::Remove(IRenderObject *obj)
{
    mLock.Lock();
    XCORE_ASSERT(!mDrawing);
    mScene.remove(obj);
    mLock.Unlock();
}

/**
  \brief Draws every render object in the order they were added (mLastDrawn is the one being drawn).
*/
// 0x82F2E250
#line 22
void SceneGraph::Draw()
{
    PROFILE_SCOPE(SceneGraph);
    mLock.Lock();

    mDrawing = true;
    for (SceneListIterator it = mScene.begin(); it != mScene.end(); ++it)
    {
        mLastDrawn = *it;
        mLastDrawn->Draw();
    }
    mDrawing = false;

    mLock.Unlock();
}

} // namespace Render
} // namespace Sk8
