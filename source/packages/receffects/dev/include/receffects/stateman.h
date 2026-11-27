// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Render state handles and factories of receffects: cStateHandle (a renderengine state object built from
/// a state definition, named and reference counted), StateFactory (creates and shares the handles of one
/// state type) and StateMan (the factories of the depth/stencil, blend, rasterizer and sampler states).

#ifndef RECEFFECTS_STATEMAN_H
#define RECEFFECTS_STATEMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "statedefinitions.h"
#include "stateshadow.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/fileloader.h"

#include <string.h>

class cBlendStateHandle;
class cDepthStencilStateHandle;
class cRasterizerStateHandle;

namespace assman {

class cAssetRegistry;

} // namespace assman

/// Handle of a renderengine state object (StateType) built from a state definition (DefinitionType): the
/// definition, the state object, the state's name and a reference count. mCurrent is the handle of this
/// type that was dispatched last; Restore sets its state again.
template <typename DefinitionType, typename StateType>
class cStateHandle
{
public:
    /// Sets a handle's state for the lifetime of the object, then sets the current handle's state again.
    class AutoSetAndRestore
    {
    public:
        // 0x82893C88: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
        // 0x82893CF8: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
        // 0x82A78740: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
        AutoSetAndRestore(cStateHandle *stateHandle)
        {
            StateShadow::SetState(stateHandle->mRecState);
        }

        // 0x82893CD0: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
        // 0x82893D40: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
        // 0x82A78788: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
        ~AutoSetAndRestore()
        {
            cStateHandle::Restore();
        }
    };

protected:
    unsigned int mRefCount;
    unsigned int mHash;
    DefinitionType mStateDefinition;
    StateType *mRecState;
    char mStateName[256];
    static cStateHandle *mCurrent;

public:
    /**
      \brief Makes a handle of no references holding a copy of the definition; the state object is
             created by SetupState (in the derived handle's constructor).
      \param def        The state definition (copied).
      \param stateName  Name of the state (shorter than xcore::kMaxFilenameSize).
    */
    // 0x83958F68: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x83959078: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x83959188: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x83959298: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    cStateHandle(const DefinitionType *def, const char *stateName)
        : mRefCount(0),
          mStateDefinition(*def),
          mRecState(NULL)
    {
#line 28
        XCORE_ASSERT(stateName);
        XCORE_ASSERT(strlen(stateName) < (uint32_t)xcore::kMaxFilenameSize);
        strcpy(mStateName, stateName);
    }

    /// Asserts that the handle is no longer referenced.
    // 0x83959030: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x83959140: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x83959250: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x83959360: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    ~cStateHandle()
    {
#line 35
        XCORE_ASSERT(mRefCount == 0);
    }

    /**
      \brief Sets the state up again from a (changed) definition.
      \param def        The new state definition.
      \param stateName  Name of the state.
    */
    // 0x8395DC50: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8395DCA8: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x8395DD00: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x8395DD58: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    void Reload(DefinitionType *def, char *stateName)
    {
#line 41
        XCORE_ASSERT(mRecState);
        SetupState(def, stateName);
    }

    // 0x82BEE800: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x82BEE818: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x82BEE830: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x82BEE848: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    static void Init()
    {
        mCurrent = NULL;
    }

    static void Purge();

    // 0x83959FF8: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8395A088: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x8395A118: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x8395A1A8: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    DefinitionType *GetStateDefinition() { return &mStateDefinition; }

    // 0x828829C0: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x828829D0: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x82A70D00: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x82EECE88: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    StateType *GetRecState() { return mRecState; }

    // 0x8395A000: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8395A090: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x8395A120: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x8395A1B0: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    const char *GetStateName() { return mStateName; }

    // 0x8395A008: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8395A098: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x8395A128: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x8395A1B8: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    unsigned int GetHash() { return mHash; }

    /// Sets the state on the device (through the state shadow) and makes this handle the current one.
    // 0x82EFFB00: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x82EFFB48: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x82EECE40: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    void Dispatch()
    {
        StateShadow::SetState(mRecState);
        mCurrent = this;
    }

    /// Sets the state on the device without making this handle the current one.
    // 0x8288C1C8: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8288C200: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x82A75078: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    void DispatchNoSave()
    {
        StateShadow::SetState(mRecState);
    }

    /// Sets the state of the current handle again, if there is one.
    // 0x8288C1D8: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8288C210: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x82A75088: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    static void Restore()
    {
        if (mCurrent != NULL)
            StateShadow::SetState(mCurrent->mRecState);
    }

    // 0x8395A010: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8395A0A0: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x8395A130: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x8395A1C0: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
    int IncRef() { return ++mRefCount; }

    // 0x8395A028: cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
    // 0x8395A0B8: cStateHandle<cBlendStateDefinition,renderengine::BlendState>
    // 0x8395A148: cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
    // 0x8395A1D8: cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
#line 97
    int DecRef() { XCORE_ASSERT(mRefCount != 0); return --mRefCount; }

protected:
    void SetupState(const DefinitionType *def, const char *stateName);
};

template <typename DefinitionType, typename StateType>
cStateHandle<DefinitionType, StateType> *cStateHandle<DefinitionType, StateType>::mCurrent;

// The blend, depth/stencil and rasterizer state handles (cBlendStateHandle, cDepthStencilStateHandle,
// cRasterizerStateHandle): StateMan::Init initializes them through their factories, which needs them
// complete.

/// Handle of a blend state built from a cBlendStateDefinition (assets in "States/Blend/", attribute
/// class "state_blend").
class cBlendStateHandle : public cStateHandle<cBlendStateDefinition,renderengine::BlendState>
{
public:
    cBlendStateHandle(const cBlendStateDefinition *def, const char *stateName);

    static unsigned __int64 GetAttribulatorBaseKey();

    static const char *GetAssmanPath();
};

/// Handle of a depth/stencil state built from a cDepthStateDefinition (assets in "States/DepthStencil/",
/// attribute class "state_depthstencil").
class cDepthStencilStateHandle : public cStateHandle<cDepthStateDefinition,renderengine::DepthStencilState>
{
public:
    cDepthStencilStateHandle(const cDepthStateDefinition *def, const char *stateName);

    static unsigned __int64 GetAttribulatorBaseKey();

    static const char *GetAssmanPath();
};

/// Handle of a rasterizer state built from a cRasterizerStateDefinition (assets in "States/Rasterizer/",
/// attribute class "state_rasterizer").
class cRasterizerStateHandle : public cStateHandle<cRasterizerStateDefinition,renderengine::RasterizerState>
{
public:
    cRasterizerStateHandle(const cRasterizerStateDefinition *def, const char *stateName);

    static unsigned __int64 GetAttribulatorBaseKey();

    static const char *GetAssmanPath();
};
#line 110

/// Handle of a sampler state built from a cSamplerStateDefinition; dispatched to a sampler slot.
class cSamplerStateHandle : public cStateHandle<cSamplerStateDefinition,renderengine::SamplerState>
{
public:
    cSamplerStateHandle(const cSamplerStateDefinition *def, const char *stateName);

    static unsigned __int64 GetAttribulatorBaseKey();

    static const char *GetAssmanPath();

    /**
      \brief Sets the sampler state on a sampler slot and makes this handle the current one.
      \param slot  The sampler slot.
    */
    // 0x82EF2640
    void Dispatch(int slot)
    {
        StateShadow::SetState(mRecState, slot);
        mCurrent = this;
    }
};

/// Creates the handles of one state type (HandleType, built from DefinitionType): from a definition, a
/// named state of the attribute database or an assman asset, sharing the handles of equal states, and
/// keeps up to kMaxPreDefinedStates predefined handles.
template <typename DefinitionType, typename HandleType>
class StateFactory
{
public:
    enum
    {
        kMaxPreDefinedStates = 30,
    };

private:
    assman::cAssetRegistry *mAssetRegistry;
    int mPreDefinedStateCount;
    HandleType *mPreDefinedStates[30];

public:
    // 0x82EECE98: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
    // 0x82EECF48: StateFactory<cBlendStateDefinition,cBlendStateHandle>
    // 0x82EECFF8: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
    // 0x82EED0A8: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
    StateFactory(assman::cAssetRegistry *assetRegistry)
        : mAssetRegistry(assetRegistry)
    {
    }

    // 0x82EECEA8: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
    // 0x82EECF58: StateFactory<cBlendStateDefinition,cBlendStateHandle>
    // 0x82EED008: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
    // 0x82EED0B8: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
    ~StateFactory()
    {
    }

    /// Forgets the predefined states and the current handle of the state type.
    // 0x82BF4B80: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
    // 0x82BF4BA0: StateFactory<cBlendStateDefinition,cBlendStateHandle>
    // 0x82BF4BC0: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
    // 0x82BF4BE0: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
    void Init()
    {
        mPreDefinedStateCount = 0;
        HandleType::Init();
    }

    void Purge();

    // The overloads are declared in the reverse of the PDB's order (its method lists name overloads last
    // declared first): the unity build emits the instances' literals in declaration order (bulk6).
    HandleType *UseState(const char *stateName);

    HandleType *UseState(const DefinitionType *def, const char *stateName);

    HandleType *UseState(const DefinitionType *def);

    unsigned int StopUsingState(HandleType *handle);

    unsigned int StopUsingState(const char *stateName);

    void Reload(HandleType *handle, char *stateName);

    void RemovePreCompiledStates();

    /**
      \brief Adds a handle to the predefined states.
      \param handle  The handle.
    */
    // 0x82EECEB0: StateFactory<cDepthStateDefinition,cDepthStencilStateHandle>
    // 0x82EECF60: StateFactory<cBlendStateDefinition,cBlendStateHandle>
    // 0x82EED010: StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle>
    // 0x82EED0C0: StateFactory<cSamplerStateDefinition,cSamplerStateHandle>
    void AddPreDefinedState(HandleType *handle)
    {
#line 205
        XCORE_ASSERT(mPreDefinedStateCount < kMaxPreDefinedStates);
        mPreDefinedStates[mPreDefinedStateCount] = handle;
        ++mPreDefinedStateCount;
    }

    DefinitionType *FindStateInAttribulator(const char *stateName);

    HandleType *GetStateFromAssman(const char *stateName);

    void AddStateToAssman(HandleType *handle, const char *name);

    void RemoveStateFromAssman(const char *name);
};

/// The state factories of receffects, one per state type, all reading assets from one registry.
class StateMan
{
public:
    StateFactory<cDepthStateDefinition,cDepthStencilStateHandle> mDepthStencilFactory;
    StateFactory<cBlendStateDefinition,cBlendStateHandle> mBlendFactory;
    StateFactory<cRasterizerStateDefinition,cRasterizerStateHandle> mRasterizerFactory;
    StateFactory<cSamplerStateDefinition,cSamplerStateHandle> mSamplerFactory;

    // 0x82EF2688
    StateMan(assman::cAssetRegistry *assetRegistry)
        : mDepthStencilFactory(assetRegistry),
          mBlendFactory(assetRegistry),
          mRasterizerFactory(assetRegistry),
          mSamplerFactory(assetRegistry)
    {
    }

    // 0x82BF82F0
    void Init()
    {
        mDepthStencilFactory.Init();
        mBlendFactory.Init();
        mRasterizerFactory.Init();
        mSamplerFactory.Init();
    }

    void Purge();
};

#endif // RECEFFECTS_STATEMAN_H
