// (c) Electronic Arts. All Rights Reserved.

/// \file
/// StateGraph::Base: name, path and enabled state of every state graph element.

#include "statebase.h"

#include "StateState.h"

namespace StateGraph {

/**
  \brief Reads the element's "name" (default "__unknown__") and, when its parent is enabled, "enabled"
         (default true); the path is the parent's path, ".", and the name.
  \param parent  The enclosing element, or NULL for a root.
  \param attr    The definition's attributes.
*/
// 0x82FF5F78
Base::Base(Base *parent, IAttributeMap &attr)
    : mName(attr.GetString("name", "__unknown__")), mParent(parent)
{
    // A child of a disabled element is disabled whatever it says.
    mEnabled = (parent == NULL || parent->mEnabled) ? attr.GetBool("enabled", true) : false;

    if (mParent != NULL)
    {
        mPath = parent->mPath + "." + mName;
    }
    else
    {
        mPath = mName;
    }
}

/**
  \brief Releases the name and path.
*/
// 0x82FF1658
Base::~Base()
{
}

/**
  \brief Parameters are not supported by this element kind (asserts).
*/
// 0x82FE4DD0
void Base::AddParam(IAttributeMap &attr)
{
#line 36
    XCORE_ASSERT(0);
}

/**
  \brief The nearest enclosing state.
  \return  The first ancestor that is a state, or NULL.
*/
// 0x82FE4E18
const State *Base::GetParentState() const
{
    for (const Base *parent = mParent; parent != NULL; parent = parent->mParent)
    {
        const State *state = parent->CastToState();
        if (state != NULL)
            return state;
    }
    return NULL;
}

} // namespace StateGraph
