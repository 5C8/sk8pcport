// (c) Electronic Arts. All Rights Reserved.
/// \file RenderPresentation.cpp
/// Sk8::RenderPresentation: the render views a presentation draws into, and adding or removing its
/// entities in them.

#include "renderpresentation.h"

namespace Sk8 {

// 0x82E53498
#line 12
RenderPresentation::RenderPresentation()
{

    m_RenderVeiwList.clear();
}

// 0x82E534E0
#line 19
RenderPresentation::~RenderPresentation()
{
}

/**
  \brief Adds a render view to the list.
*/
// 0x82E82D80
#line 25
void RenderPresentation::AddRenderView(Render::RenderView *pView)
{
    XCORE_ASSERT(pView != NULL);

    m_RenderVeiwList.push_back(pView);
}

/**
  \brief Removes a render view from the list (nothing if it is not there).
*/
// 0x82E5C988
#line 34
void RenderPresentation::RemoveRenderView(Render::RenderView *pView)
{
    XCORE_ASSERT(pView != NULL);

    renderViewList_t::iterator it = m_RenderVeiwList.begin();

    while (it != m_RenderVeiwList.end())
    {
        if (*it == pView)
        {
            m_RenderVeiwList.erase(it);
            break;
        }

        ++it;
    }
}

/**
  \brief Adds an entity to every render view of a type (all of them for eRenderViewAll).
*/
// 0x82E4CB08
#line 54
void RenderPresentation::AddEntityToRenderViews(PresentationEntity *pPresEntity, Render::eRenderViewType renderViewType)
{
    XCORE_ASSERT(pPresEntity != NULL);


    for (unsigned int i = 0; i < m_RenderVeiwList.size(); ++i)
    {
        if (renderViewType == Render::eRenderViewAll || m_RenderVeiwList[i]->GetViewType() == renderViewType)
            m_RenderVeiwList[i]->AddEntity(pPresEntity);
    }
}

/**
  \brief Removes an entity from every render view of a type (all of them for eRenderViewAll).
*/
// 0x82E4CC38
#line 68
void RenderPresentation::RmvEntityFrmRenderViews(PresentationEntity *pPresEntity, Render::eRenderViewType renderViewType)
{
    XCORE_ASSERT(pPresEntity != NULL);


    for (unsigned int i = 0; i < m_RenderVeiwList.size(); ++i)
    {
        if (renderViewType == Render::eRenderViewAll || m_RenderVeiwList[i]->GetViewType() == renderViewType)
            m_RenderVeiwList[i]->RemoveEntity(pPresEntity);
    }
}

} // namespace Sk8
