// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Prop: a living world prop that hands transferable behaviours to its behaviour sinks.
#include "prop.h"

#include "debug/debugoverlay.h"
#include "entity/aigraph.h"
#include "generated/attribsys/classes/livingworld_entities.h"
#include "generated/attribsys/classes/livingworld_props.h"
#include "livingworld/livingworldmanager.h"
#include "state/statehierarchicalcontroller.h"

static cVarBoolRef kDebugProp("AI_Prop", "kDebugProp", "Debug Prop locators", false, NULL);
static cVarBoolRef kShowPropSinks("AI_Prop", "kShowPropSinks", "Debug Prop source and sinks", false, NULL);

namespace Sk8 {

typedef SingletonHolder<Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Debug::DebugOverlay> > DebugOverlayHolder;

/**
  \brief Constructs the prop from its living world entity attributes: loads a copy of its transferable
         behaviour (and registers the prop as a behaviour source), creates its action graph and takes
         its initial activity.
  \param entityKey  The prop's livingworld_entities collection key (also the living entity's key).
  \param modelKey   The living entity's model key.
*/
// 0x82B52E70
Prop::Prop(unsigned __int64 entityKey, unsigned __int64 modelKey)
    : ILivingEntity(LivingWorld::eBaseEntityType_PROPTYPE, entityKey, modelKey)
    , LivingWorld::IBehaviourSource(this)
    , IProp(this)
    , mpAIGraph(NULL)
    , mpContainingEntity(NULL)
    , mLocalGUID(static_cast<unsigned __int64>(-1))
    , mIsActive(false)
{
#line 40
    PROFILE_FUNCTION();

    Attrib::Gen::livingworld_entities targetEntity(entityKey, 0);
    Attrib::Gen::livingworld_props prop_attrib(targetEntity.PropCharacteristic(), 0);

    if (prop_attrib.HasTransferable())
    {
#line 49
        PROFILE_SCOPE(ADDTRANSFERABLE);
        LivingWorld::BehaviourMan &behaviourMan = LivingWorld::Manager::GetBehaviourMan();

        // The loaded behaviour is the shared original; the prop owns a copy bound to itself.
        eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> pTBOrig = behaviourMan.Load(prop_attrib.TransferableBehaviourFileName());
        eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> pTB = pTBOrig->Copy();
        pTB->SetBehaviourSource(this);
        AddTransferableBehaviour(pTB);
        behaviourMan.AddBehaviourSource(this);
    }

    if (prop_attrib.HasActionGraph())
    {
#line 59
        PROFILE_SCOPE(NEWACTIONGRAPH);
        mpAIGraph = new (kMemCategory_LivingWorld, "AIGraph", EA::Allocator::MEM_PERM) AIGraph(this);
        mpAIGraph->GetHierarchicalController()->Load(prop_attrib.ActionGraphFileName());
    }

    mIsActive = prop_attrib.ActiveByDefault();
}

/**
  \brief Unregisters the prop as a behaviour source and releases every registered sink.
*/
// 0x82B519A8
Prop::~Prop()
{
    LivingWorld::Manager::GetBehaviourMan().RemoveBehaviourSource(this);
    ForceUnRegisterOfAllSinks();
}

/**
  \brief Releases every registered sink.
*/
// 0x82B24438
void Prop::Reload()
{
    ForceUnRegisterOfAllSinks();
}

/**
  \brief Adds a behaviour to the prop's transferable behaviours.
  \param pTransferable  The behaviour.
*/
// 0x82B51F18
void Prop::AddTransferableBehaviour(eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> pTransferable)
{
    mBehaviourList.push_back(pTransferable);
}

/**
  \brief Returns the number of transferable behaviours.
*/
// 0x82B2B740
unsigned int Prop::GetNumTransferableBehaviours()
{
    return mBehaviourList.size();
}

/**
  \brief Returns one transferable behaviour.
  \param idx  Its index, less than GetNumTransferableBehaviours().
*/
// 0x82B35938
eastl::intrusive_ptr< ::BehaviourGraph::TransferableBehaviour> Prop::GetTransferableBehaviour(unsigned int idx)
{
    return mBehaviourList[idx];
}

/**
  \brief Props accept every simulation rate change.
*/
// 0x82B24458
bool Prop::OnLOSimFrameRateSwitch(LivingWorld::eLOSimType fromType, LivingWorld::eLOSimType toType)
{
    return true;
}

/**
  \brief Whether the prop may hand its behaviour plugin on: always.
*/
// 0x82B24468
bool Prop::CanTransferBehaviourPlugin() const
{
    if (mpContainingEntity != NULL)
    {
        // The binary still asks the containing entity for its plugin but ignores the answer.
        mpContainingEntity->GetBehaviourPlugin();
    }
    return true;
}

// 0x82B244C0
void Prop::SetContainingEntity(ILivingEntity *pEntity)
{
    mpContainingEntity = pEntity;
}

// 0x82B244D0
ILivingEntity *Prop::GetContainingEntity()
{
    return mpContainingEntity;
}

// 0x82B244E0
const ILivingEntity *Prop::GetContainingEntity() const
{
    return mpContainingEntity;
}

/**
  \brief Makes every registered sink drop its plugin; each sink removes itself from the list as it does.
*/
// 0x82B359D8
void Prop::ForceUnRegisterOfAllSinks()
{
    while (!mBehaviourSinksList.empty())
    {
        mBehaviourSinksList.front()->ForceUnRegisterOfPlugin();
    }
}

/**
  \brief Debug drawing: with kDebugProp a locator (an upright line and the facing direction) above the prop,
         with kShowPropSinks a sphere above the prop and an arrow from each registered sink to it.
*/
// 0x82B35A48
void Prop::FullFPSDebugDraw()
{
    using rw::math::vpu::Vector3;

    Debug::DebugOverlay &debugOverlay = DebugOverlayHolder::Get();

    if (kDebugProp)
    {
        const Vector3 offset(0.0f, 3.0f, 0.0f);
        debugOverlay.DrawLine3D(GetPosition(), GetPosition() + offset, 1, xcore::tRGBA::kYellow, 1);
        debugOverlay.DrawLine3D(GetPosition() + offset, GetPosition() + offset + GetTransform().ZAxis(), 1, xcore::tRGBA::kYellow, 1);
    }

    if (kShowPropSinks && !mBehaviourSinksList.empty())
    {
        const Vector3 offset(0.0f, 3.0f, 0.0f);
        debugOverlay.DrawSphere(GetPosition() + offset, 0.1f, xcore::tRGBA::kGray, xcore::tRGBA::kYellow, 1);

        for (eastl::list<LivingWorld::IBehaviourSink *>::iterator it = mBehaviourSinksList.begin(); it != mBehaviourSinksList.end(); ++it)
        {
            debugOverlay.DrawArrow((*it)->GetPosition() + offset, GetPosition() + offset, xcore::tRGBA::kGray, xcore::tRGBA::kYellow, 1);
            debugOverlay.DrawSphere((*it)->GetPosition() + offset, 0.1f, xcore::tRGBA::kGray, xcore::tRGBA::kYellow, 1);
        }
    }
}

} // namespace Sk8
