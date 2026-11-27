// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProPlugin: interface of the Lion post-processing plugins, and the shipped plugins.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the class
/// and member function names come from the mangled names, the vtable from ??_7cLionPostProPlugin@@6B@
/// (0x824D0EC4: nine pure virtuals and IsMixable), the layout from the code (36-byte instances in the map);
/// the header name and the data member names are reconstructions (UNPROVEN).

#ifndef LIONPOSTPROPLUGIN_H
#define LIONPOSTPROPLUGIN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/common/colour.h"

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionPostProBehaviour;
class cLionPostProDescriptor;
class cLionTokenTable;

/// One post-processing effect (bloom, blur, depth of field ...): registered with
/// cLionPostProPluginManager, found by its name (GetpName); makes the effect's cLionPostProBehaviour
/// objects and hands their settings to the renderer through the callback the game sets
/// (SetDataCallbak). Its constructor (0x83A45358) only stores the vtable.
class cLionPostProPlugin
{
public:
    /// The behaviours PluginRegister makes: the default settings (Init) and three for blending the
    /// descriptors of a render stack (cLionPostProRenderStack::Mix).
    cLionPostProBehaviour *mpBehaviourDefault;
    cLionPostProBehaviour *mpBehaviourBlend[3];
    unsigned int mID;                               ///< Index in the manager's list (IDsAssign).
    cLionPostProPlugin *mpNext;                     ///< Next plugin of cLionPostProPluginManager's list.
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Set by AppInit; allocates the behaviours.

    virtual void AppInit(EA::Allocator::ITaggedAllocator *) = 0;

    virtual void AppDeInit() = 0;

    virtual const cLionTokenTable *GetpTokenTable() const = 0;

    virtual const char *GetpName() const = 0;

    virtual unsigned int GetBehaviourSize() const = 0;

    virtual void CustomDataInit(cLionPostProDescriptor *) = 0;

    virtual void CustomDataDeInit(cLionPostProDescriptor *) = 0;

    virtual cLionPostProBehaviour *BehaviourCreate() = 0;

    virtual void BehaviourDestroy(cLionPostProBehaviour *) = 0;

    // 0x83A45368: every shipped plugin can be blended with others of its kind.
    virtual bool IsMixable() const
    {
        return true;
    }
};

/// The shipped plugins (vtables ??_7cLionPostProPlugin<Name>@@6B@ at 0x824D0EEC..0x824D1004, the instances
/// gLionPostProPlugin<Name> in LionPostProSystem.cpp). Each adds the renderer callback its behaviours call
/// (mpDataCallback, a pointer to the game's function pointer; SetDataCallbak also hands it to the four
/// behaviours of the plugin). Their constructors only store the vtable (0x83A45370..0x83A455B0). Each one's
/// members are in PostPro/Plugins/LionPostProPlugin_<Name>.cpp.

/// Renderer callback of the BLOOM plugin.
typedef void (*tLionPostProBloomCallback)(float, float, float, float, float, unsigned int);
/// Renderer callback of the BLUR plugin.
typedef void (*tLionPostProBlurCallback)(unsigned int, unsigned int, float *const, float, float *const, float, float,
                                         float, float *const, float, float, float);
/// Renderer callback of the DOF plugin.
typedef void (*tLionPostProDoFCallback)(float, float, float, float, float, float);
/// Renderer callback of the FOG plugin.
typedef void (*tLionPostProFogCallback)(unsigned int, float *const, float *const, float, float, float, float, bool, bool,
                                        cColour8);
/// Renderer callback of the GLOOM plugin.
typedef void (*tLionPostProGloomCallback)(float, float, float, float, unsigned int);
/// Renderer callback of the MOTION_BLUR plugin.
typedef void (*tLionPostProMotionBlurCallback)(float, float, float, float, float);
/// Renderer callback of the PALETTE plugin.
typedef void (*tLionPostProPaletteCallback)(unsigned int, float, float, float, float, float);
/// Renderer callback of the WARP plugin.
typedef void (*tLionPostProWarpCallback)(float, float *const, float *const, float);

/// The "WARP" plugin: makes cLionPostProBehaviourWarp objects.
class cLionPostProPluginWarp : public cLionPostProPlugin
{
public:
    tLionPostProWarpCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual unsigned int GetBehaviourSize() const;
    virtual const char *GetpName() const;
    virtual const cLionTokenTable *GetpTokenTable() const;
    void SetDataCallbak(tLionPostProWarpCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

/// The "PALETTE" plugin: makes cLionPostProBehaviourPalette objects.
class cLionPostProPluginPalette : public cLionPostProPlugin
{
public:
    tLionPostProPaletteCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual unsigned int GetBehaviourSize() const;
    virtual const char *GetpName() const;
    virtual const cLionTokenTable *GetpTokenTable() const;
    void SetDataCallbak(tLionPostProPaletteCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

/// The "DOF" (depth of field) plugin: makes cLionPostProBehaviourDoF objects.
class cLionPostProPluginDoF : public cLionPostProPlugin
{
public:
    tLionPostProDoFCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual unsigned int GetBehaviourSize() const;
    virtual const char *GetpName() const;
    virtual const cLionTokenTable *GetpTokenTable() const;
    void SetDataCallbak(tLionPostProDoFCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

/// The "GLOOM" plugin: makes cLionPostProBehaviourGloom objects.
class cLionPostProPluginGloom : public cLionPostProPlugin
{
public:
    tLionPostProGloomCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual unsigned int GetBehaviourSize() const;
    virtual const char *GetpName() const;
    virtual const cLionTokenTable *GetpTokenTable() const;
    void SetDataCallbak(tLionPostProGloomCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

/// The "MOTION_BLUR" plugin: makes cLionPostProBehaviourMotionBlur objects.
class cLionPostProPluginMotionBlur : public cLionPostProPlugin
{
public:
    tLionPostProMotionBlurCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual unsigned int GetBehaviourSize() const;
    virtual const char *GetpName() const;
    void SetDataCallbak(tLionPostProMotionBlurCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

/// The "FOG" plugin: makes cLionPostProBehaviourFog objects.
class cLionPostProPluginFog : public cLionPostProPlugin
{
public:
    tLionPostProFogCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual unsigned int GetBehaviourSize() const;
    virtual const char *GetpName() const;
    void SetDataCallbak(tLionPostProFogCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

/// The "BLUR" plugin: makes cLionPostProBehaviourBlur objects.
class cLionPostProPluginBlur : public cLionPostProPlugin
{
public:
    tLionPostProBlurCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual const cLionTokenTable *GetpTokenTable() const;
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual const char *GetpName() const;
    virtual unsigned int GetBehaviourSize() const;
    void SetDataCallbak(tLionPostProBlurCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

/// The "BLOOM" plugin: makes cLionPostProBehaviourBloom objects.
class cLionPostProPluginBloom : public cLionPostProPlugin
{
public:
    tLionPostProBloomCallback *mpDataCallback;

    virtual void AppInit(EA::Allocator::ITaggedAllocator *);
    virtual void AppDeInit();
    virtual cLionPostProBehaviour *BehaviourCreate();
    virtual void BehaviourDestroy(cLionPostProBehaviour *);
    virtual unsigned int GetBehaviourSize() const;
    virtual const char *GetpName() const;
    virtual const cLionTokenTable *GetpTokenTable() const;
    void SetDataCallbak(tLionPostProBloomCallback *);
    virtual void CustomDataInit(cLionPostProDescriptor *);
    virtual void CustomDataDeInit(cLionPostProDescriptor *);
};

extern cLionPostProPluginBloom gLionPostProPluginBloom;
extern cLionPostProPluginWarp gLionPostProPluginWarp;
extern cLionPostProPluginPalette gLionPostProPluginPalette;
extern cLionPostProPluginDoF gLionPostProPluginDoF;
extern cLionPostProPluginGloom gLionPostProPluginGloom;
extern cLionPostProPluginMotionBlur gLionPostProPluginMotionBlur;
extern cLionPostProPluginFog gLionPostProPluginFog;
extern cLionPostProPluginBlur gLionPostProPluginBlur;

#endif // LIONPOSTPROPLUGIN_H
