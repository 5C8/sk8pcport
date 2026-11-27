// (c) Electronic Arts. All Rights Reserved.

/// \file
/// BehaviourGraph::TransferableBehaviour: a behaviour plugin (a state graph controller loaded from a
/// behaviour file) that behaviour sources offer to the sinks within their radius.

#include "transferablebehaviour.h"

#include "transferexpressionoperator.h"
#include "interfaces/ibehavioursource.h"
#include "scaffold/core/memory/memcategories.h"
#include "state/statehierarchicalcontroller.h"

namespace BehaviourGraph {

/**
  \brief Reads the plugin's "radius" and behaviour "file"; the controller is made by Process.
  \param parent  The node the plugin belongs to.
  \param attr    The plugin's attributes.
*/
// 0x82FF3EB8
#line 9
TransferableBehaviour::TransferableBehaviour(NodeBase *parent, IAttributeMap &attr)
    : NodeBase(parent), mpBehaviour(NULL)
{
    mRadius = rw::math::vpu::VecFloat(attr.GetFloat("radius"));
    mszBehaviourFileName = attr.GetString("file");
}

/**
  \brief Copies the plugin's parent, radius, file name, expression and conditions; the copy has no
         controller yet (Copy makes one).
  \param other  The plugin copied.
*/
// 0x82FF9418
TransferableBehaviour::TransferableBehaviour(const TransferableBehaviour &other)
    : NodeBase(other.mpParent), mRadius(other.mRadius)
{
    mszBehaviourFileName = other.mszBehaviourFileName;
    mpBehaviour = NULL;
    mExpression = other.mExpression;
    mConditions = other.mConditions;
}

/**
  \brief Deletes the controller.
*/
// 0x82FF4020
TransferableBehaviour::~TransferableBehaviour()
{
    if (mpBehaviour != NULL)
    {
        delete mpBehaviour;
        mpBehaviour = NULL;
    }
}

/**
  \brief Whether two plugins run the same behaviour file.
  \param rhs  The other plugin.
  \return     true when the file names are equal.
*/
// 0x82FEDCA8
bool TransferableBehaviour::operator==(const TransferableBehaviour &rhs)
{
    return mszBehaviourFileName == rhs.mszBehaviourFileName;
}

/**
  \brief The plugin's state graph controller.
  \return  The controller (NULL before Process).
*/
// 0x82FE59C8
StateGraph::HierarchicalController *TransferableBehaviour::GetController()
{
    return mpBehaviour;
}

/**
  \brief Makes the plugin's controller (with a context of no entity) and loads its behaviour file.
*/
// 0x83088990
#line 48
void TransferableBehaviour::Process()
{
    XCORE_ASSERT(mpBehaviour==NULL);
    StateGraph::Context context(NULL);
    mpBehaviour = new StateGraph::HierarchicalController(context, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER);
    mpBehaviour->Load(mszBehaviourFileName.c_str());
}

/**
  \brief A copy of the plugin with its own controller, loaded from the same file and given the same
         behaviour source.
  \return  The copy (living world heap).
*/
// 0x83088A80
TransferableBehaviour *TransferableBehaviour::Copy()
{
    TransferableBehaviour *copy = new (kMemCategory_LivingWorld, "TransferableBehaviour", 1) TransferableBehaviour(*this);

    StateGraph::Context context(NULL);
    copy->mpBehaviour = new StateGraph::HierarchicalController(context, StateGraph::DEBUG_NONE, StateGraph::DEBUG_NO_BUFFER);
    copy->mpBehaviour->Load(mszBehaviourFileName.c_str());

    copy->SetBehaviourSource(GetBehaviourSource());

    return copy;
}

/**
  \brief Sets the behaviour source in the controller's root context.
  \param pSource  The source offering the plugin.
*/
// 0x82FE9468
void TransferableBehaviour::SetBehaviourSource(Sk8::LivingWorld::IBehaviourSource *pSource)
{
    mpBehaviour->GetRootContext().SetBehaviourSource(pSource);
}

/**
  \brief The behaviour source in the controller's root context.
  \return  The source offering the plugin.
*/
// 0x82FE94D8
Sk8::LivingWorld::IBehaviourSource *TransferableBehaviour::GetBehaviourSource()
{
    return mpBehaviour->GetRootContext().GetBehaviourSource();
}

} // namespace BehaviourGraph
