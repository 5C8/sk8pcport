// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::physicsdeck: generated accessors for the "physicsdeck" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_PHYSICSDECK_H
#define GENERATED_ATTRIBSYS_CLASSES_PHYSICSDECK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "physics/physdata.h"

namespace Attrib {

namespace Debug {

/// Empty companion of the attribute class in Attrib::Debug: the PDB records it (size 1, a
/// constructor only), but no function or data symbol of the binary refers to it.
class physicsdeck
{
};

} // namespace Debug

namespace Gen {

/// Skateboard deck physics tuning: deck mass, size, thickness and end angles, friction, restitution
/// and angular drag, the deck and end volume collisions, end capsules and triangles, filler and
/// lapper geometry, hard drives, and the deck force debug display.
class physicsdeck : private Attrib::Instance
{
    typedef float TypeOf_DeckAngularDrag;
    typedef float TypeOf_DeckBackEndAngle;
    typedef float TypeOf_DeckBackEndSize;
    typedef float TypeOf_deckdebugdrawforcemult;
    typedef float TypeOf_DeckDynamicFriction;
    typedef bool TypeOf_DeckEnableDeckVolumeCollisions;
    typedef bool TypeOf_DeckEnableEndVolumeCollisions;
    typedef int TypeOf_DeckEndCapsules;
    typedef unsigned char TypeOf_DeckEndTriangles;
    typedef Sk8::Physics::DeckForceTuning TypeOf_DeckForcesDebug;
    typedef float TypeOf_DeckForceYOffset;
    typedef float TypeOf_DeckFrontEndAngle;
    typedef float TypeOf_DeckFrontEndSize;
    typedef float TypeOf_DeckMass;
    typedef float TypeOf_DeckMidLength;
    typedef float TypeOf_DeckRestitution;
    typedef bool TypeOf_deckshowforces;
    typedef float TypeOf_DeckStaticFriction;
    typedef float TypeOf_DeckThickness;
    typedef float TypeOf_DeckWidth;
    typedef float TypeOf_FillerLength;
    typedef float TypeOf_FillerWidth;
    typedef float TypeOf_GlobalForceDisplayMult;
    typedef float TypeOf_LapperDeckYOffset;
    typedef float TypeOf_LapperDistEnd;
    typedef float TypeOf_LapperDistMiddle;
    typedef float TypeOf_LapperRadius;
    typedef float TypeOf_LapperThickness;
    typedef float TypeOf_LapperWidth;
    typedef bool TypeOf_UseHardDrives;
    typedef bool TypeOf_UseLapper;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        float DeckBackEndSize;
        float deckdebugdrawforcemult;
        float LapperDistEnd;
        int DeckEndCapsules;
        bool UseLapper;
        float DeckRestitution;
        bool DeckEnableDeckVolumeCollisions;
        float LapperThickness;
        float FillerWidth;
        float FillerLength;
        float DeckDynamicFriction;
        float GlobalForceDisplayMult;
        bool UseHardDrives;
        float DeckBackEndAngle;
        float DeckMidLength;
        float DeckFrontEndSize;
        float DeckStaticFriction;
        float DeckThickness;
        float LapperDeckYOffset;
        float DeckMass;
        float LapperRadius;
        float DeckWidth;
        float DeckAngularDrag;
        bool DeckEnableEndVolumeCollisions;
        bool deckshowforces;
        float DeckFrontEndAngle;
        float DeckForceYOffset;
        float LapperDistMiddle;
        float LapperWidth;
        unsigned char DeckEndTriangles;
    };

    // 0x82D6E8F8
    static unsigned __int64 ClassKey()
    {
        return 0x9ED291A274453FC0ull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830A9808
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::physicsdeck");
    }

    static void operator delete(void *, void *);

    // 0x830A9880
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::physicsdeck");
    }

    // 0x82D70A80
    physicsdeck(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    physicsdeck(const Attrib::RefSpec &, unsigned int);

    physicsdeck(const Attrib::Instance &);

    physicsdeck(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82D6E8F0
    ~physicsdeck()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    void Change(unsigned __int64);

    void Change(const Attrib::RefSpec &);

    void Change(const Attrib::Collection *);

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const physicsdeck &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const physicsdeck &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const physicsdeck &) const;

    using Attrib::Instance::GetCollection;
    using Attrib::Instance::GetParent;
    using Attrib::Instance::SetParent;
    using Attrib::Instance::IsValid;
    using Attrib::Instance::IsDynamic;
    using Attrib::Instance::GetDynamicCollection;
    using Attrib::Instance::GetConstCollection;
    using Attrib::Instance::GetParentCollection;
    using Attrib::Instance::Get;
    using Attrib::Instance::Lookup;
    using Attrib::Instance::Contains;
    using Attrib::Instance::Iterator;
    using Attrib::Instance::LocalAttribCount;
    using Attrib::Instance::Add;
    using Attrib::Instance::Remove;
    using Attrib::Instance::Unmodify;
    using Attrib::Instance::Reserve;
    using Attrib::Instance::Flatten;
    using Attrib::Instance::Clone;
    using Attrib::Instance::Merge;
    using Attrib::Instance::GetMsgPort;
    using Attrib::Instance::SetMsgPort;

    // 0x82D70B20
    const float &DeckAngularDrag() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckAngularDrag;
    }

    bool DeckAngularDrag(float &) const;

    bool DeckAngularDrag(Attrib::TAttrib<float> &) const;

    bool Set_DeckAngularDrag(const float &);

    // 0x82D70B30
    const float &DeckBackEndAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckBackEndAngle;
    }

    bool DeckBackEndAngle(float &) const;

    bool DeckBackEndAngle(Attrib::TAttrib<float> &) const;

    bool Set_DeckBackEndAngle(const float &);

    // 0x82D70B40
    const float &DeckBackEndSize() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckBackEndSize;
    }

    bool DeckBackEndSize(float &) const;

    bool DeckBackEndSize(Attrib::TAttrib<float> &) const;

    bool Set_DeckBackEndSize(const float &);

    const float &deckdebugdrawforcemult() const;

    bool deckdebugdrawforcemult(float &) const;

    bool deckdebugdrawforcemult(Attrib::TAttrib<float> &) const;

    bool Set_deckdebugdrawforcemult(const float &);

    // 0x82D70B50
    const float &DeckDynamicFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckDynamicFriction;
    }

    bool DeckDynamicFriction(float &) const;

    bool DeckDynamicFriction(Attrib::TAttrib<float> &) const;

    bool Set_DeckDynamicFriction(const float &);

    // 0x82D70B60
    const bool &DeckEnableDeckVolumeCollisions() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckEnableDeckVolumeCollisions;
    }

    bool DeckEnableDeckVolumeCollisions(bool &) const;

    bool DeckEnableDeckVolumeCollisions(Attrib::TAttrib<bool> &) const;

    bool Set_DeckEnableDeckVolumeCollisions(const bool &);

    // 0x82D70B70
    const bool &DeckEnableEndVolumeCollisions() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckEnableEndVolumeCollisions;
    }

    bool DeckEnableEndVolumeCollisions(bool &) const;

    bool DeckEnableEndVolumeCollisions(Attrib::TAttrib<bool> &) const;

    bool Set_DeckEnableEndVolumeCollisions(const bool &);

    // 0x82D70B80
    const int &DeckEndCapsules() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckEndCapsules;
    }

    bool DeckEndCapsules(int &) const;

    bool DeckEndCapsules(Attrib::TAttrib<int> &) const;

    bool Set_DeckEndCapsules(const int &);

    const unsigned char &DeckEndTriangles() const;

    bool DeckEndTriangles(unsigned char &) const;

    bool DeckEndTriangles(Attrib::TAttrib<unsigned char> &) const;

    bool Set_DeckEndTriangles(const unsigned char &);

    // 0x82D6E918
    const Sk8::Physics::DeckForceTuning &DeckForcesDebug(unsigned int index) const
    {
        const TypeOf_DeckForcesDebug *value = static_cast<const TypeOf_DeckForcesDebug *>(GetAttributePointer(0x59D5044A7283FEB7ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_DeckForcesDebug *>(Attrib::DefaultDataArea(sizeof(TypeOf_DeckForcesDebug)));
    }

    bool DeckForcesDebug(Sk8::Physics::DeckForceTuning &, unsigned int) const;

    bool DeckForcesDebug(Attrib::TAttrib<Sk8::Physics::DeckForceTuning> &) const;

    unsigned int Num_DeckForcesDebug() const;

    bool Set_DeckForcesDebug(const Sk8::Physics::DeckForceTuning &, unsigned int);

    // 0x82D70B90
    const float &DeckForceYOffset() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckForceYOffset;
    }

    bool DeckForceYOffset(float &) const;

    bool DeckForceYOffset(Attrib::TAttrib<float> &) const;

    bool Set_DeckForceYOffset(const float &);

    // 0x82D70BA0
    const float &DeckFrontEndAngle() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckFrontEndAngle;
    }

    bool DeckFrontEndAngle(float &) const;

    bool DeckFrontEndAngle(Attrib::TAttrib<float> &) const;

    bool Set_DeckFrontEndAngle(const float &);

    // 0x82D8DC58
    const float &DeckFrontEndSize() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckFrontEndSize;
    }

    bool DeckFrontEndSize(float &) const;

    bool DeckFrontEndSize(Attrib::TAttrib<float> &) const;

    bool Set_DeckFrontEndSize(const float &);

    // 0x82D70BB0
    const float &DeckMass() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckMass;
    }

    bool DeckMass(float &) const;

    bool DeckMass(Attrib::TAttrib<float> &) const;

    bool Set_DeckMass(const float &);

    // 0x82D10F70
    const float &DeckMidLength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckMidLength;
    }

    bool DeckMidLength(float &) const;

    bool DeckMidLength(Attrib::TAttrib<float> &) const;

    bool Set_DeckMidLength(const float &);

    // 0x82D70BC0
    const float &DeckRestitution() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckRestitution;
    }

    bool DeckRestitution(float &) const;

    bool DeckRestitution(Attrib::TAttrib<float> &) const;

    bool Set_DeckRestitution(const float &);

    // 0x82D70BD0
    const bool &deckshowforces() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->deckshowforces;
    }

    bool deckshowforces(bool &) const;

    bool deckshowforces(Attrib::TAttrib<bool> &) const;

    bool Set_deckshowforces(const bool &);

    // 0x82D70BE0
    const float &DeckStaticFriction() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckStaticFriction;
    }

    bool DeckStaticFriction(float &) const;

    bool DeckStaticFriction(Attrib::TAttrib<float> &) const;

    bool Set_DeckStaticFriction(const float &);

    // 0x82D70BF0
    const float &DeckThickness() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckThickness;
    }

    bool DeckThickness(float &) const;

    bool DeckThickness(Attrib::TAttrib<float> &) const;

    bool Set_DeckThickness(const float &);

    // 0x82D10F80
    const float &DeckWidth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->DeckWidth;
    }

    bool DeckWidth(float &) const;

    bool DeckWidth(Attrib::TAttrib<float> &) const;

    bool Set_DeckWidth(const float &);

    const float &FillerLength() const;

    bool FillerLength(float &) const;

    bool FillerLength(Attrib::TAttrib<float> &) const;

    bool Set_FillerLength(const float &);

    const float &FillerWidth() const;

    bool FillerWidth(float &) const;

    bool FillerWidth(Attrib::TAttrib<float> &) const;

    bool Set_FillerWidth(const float &);

    // 0x82D70C00
    const float &GlobalForceDisplayMult() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->GlobalForceDisplayMult;
    }

    bool GlobalForceDisplayMult(float &) const;

    bool GlobalForceDisplayMult(Attrib::TAttrib<float> &) const;

    bool Set_GlobalForceDisplayMult(const float &);

    const float &LapperDeckYOffset() const;

    bool LapperDeckYOffset(float &) const;

    bool LapperDeckYOffset(Attrib::TAttrib<float> &) const;

    bool Set_LapperDeckYOffset(const float &);

    const float &LapperDistEnd() const;

    bool LapperDistEnd(float &) const;

    bool LapperDistEnd(Attrib::TAttrib<float> &) const;

    bool Set_LapperDistEnd(const float &);

    const float &LapperDistMiddle() const;

    bool LapperDistMiddle(float &) const;

    bool LapperDistMiddle(Attrib::TAttrib<float> &) const;

    bool Set_LapperDistMiddle(const float &);

    const float &LapperRadius() const;

    bool LapperRadius(float &) const;

    bool LapperRadius(Attrib::TAttrib<float> &) const;

    bool Set_LapperRadius(const float &);

    const float &LapperThickness() const;

    bool LapperThickness(float &) const;

    bool LapperThickness(Attrib::TAttrib<float> &) const;

    bool Set_LapperThickness(const float &);

    const float &LapperWidth() const;

    bool LapperWidth(float &) const;

    bool LapperWidth(Attrib::TAttrib<float> &) const;

    bool Set_LapperWidth(const float &);

    // 0x82D70C10
    const bool &UseHardDrives() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->UseHardDrives;
    }

    bool UseHardDrives(bool &) const;

    bool UseHardDrives(Attrib::TAttrib<bool> &) const;

    bool Set_UseHardDrives(const bool &);

    const bool &UseLapper() const;

    bool UseLapper(bool &) const;

    bool UseLapper(Attrib::TAttrib<bool> &) const;

    bool Set_UseLapper(const bool &);

private:
    static unsigned int GetLayoutSize();

    static const physicsdeck &ConvertFromInstance(const Attrib::Instance &);

    static physicsdeck &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_PHYSICSDECK_H
