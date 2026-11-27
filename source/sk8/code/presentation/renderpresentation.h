// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::RenderPresentation: base of the presentations that show their entities in render views.

#ifndef PRESENTATION_RENDERPRESENTATION_H
#define PRESENTATION_RENDERPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "render/RenderView.h"

namespace Sk8 {

class PresentationEntity;

/// Base class of presentations that draw into render views (24 bytes): keeps the list of RenderViews and the
/// wireframe flag; AddRenderView and RemoveRenderView edit the list, AddEntityToRenderViews and
/// RmvEntityFrmRenderViews add or remove a PresentationEntity in every view of a render view type (or all of them).
class RenderPresentation
{
    typedef eastl::vector<Render::RenderView *,eastl::allocator> renderViewList_t;
protected:
    eastl::vector<Render::RenderView *,eastl::allocator> m_RenderVeiwList;
    bool m_bWireframe;

public:
    RenderPresentation();

    virtual ~RenderPresentation();

    void AddRenderView(Render::RenderView *pView);

    void RemoveRenderView(Render::RenderView *pView);

    const bool *GetWireframe();

    void SetWireframe(bool);

protected:
    void AddEntityToRenderViews(PresentationEntity *pPresEntity, Render::eRenderViewType renderViewType);

    void RmvEntityFrmRenderViews(PresentationEntity *pPresEntity, Render::eRenderViewType renderViewType);
};

} // namespace Sk8

#endif // PRESENTATION_RENDERPRESENTATION_H
