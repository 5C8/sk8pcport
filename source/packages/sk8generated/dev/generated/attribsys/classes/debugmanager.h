// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::debugmanager: generated accessors for the "debugmanager" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_DEBUGMANAGER_H
#define GENERATED_ATTRIBSYS_CLASSES_DEBUGMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "generated/attribsys/codegen.h"

namespace Attrib {
namespace Gen {

/// Debug manager tuning: debug camera sensitivity and tilt, input lag, frame timebars, 2D debug
/// text, view frustum visibility tests, the jump trajectory and landing area preview, the skater
/// path trail and the Living World debug displays.
class debugmanager : private Attrib::Instance
{
    typedef float TypeOf_camerasensitivity;
    typedef bool TypeOf_doviewfrustumvisiblitytests;
    typedef bool TypeOf_Enable2DText;
    typedef bool TypeOf_EnableLivingWorld;
    typedef bool TypeOf_EnableTimebars;
    typedef float TypeOf_inputlag;
    typedef bool TypeOf_jumptrajectoriesenabled;
    typedef float TypeOf_landingarearadii;
    typedef unsigned short TypeOf_landingarearesolution;
    typedef bool TypeOf_LivingWorldDebugDraw;
    typedef bool TypeOf_LivingWorldDebugText;
    typedef bool TypeOf_LivingWorldShowSpawnZones;
    typedef float TypeOf_LivingWorldTrafficLightsHeight;
    typedef float TypeOf_maxtilt;
    typedef float TypeOf_minimumsensitivity;
    typedef float TypeOf_pathcolorclampingvelocity;
    typedef bool TypeOf_pathenabled;
    typedef unsigned int TypeOf_pathlength;
    typedef int TypeOf_pathlinewidth;
    typedef float TypeOf_pathminshotdistance;
    typedef float TypeOf_speedmultiplier;
    typedef float TypeOf_trajectoryheights;
    typedef int TypeOf_trajectorylinewidth;
    typedef unsigned char TypeOf_trajectoryresolution;

public:
    /// The class's layout attributes: their values sit at these offsets in each collection's
    /// layout data, where the layout accessors read them directly.
    struct _LayoutStruct
    {
        Attrib::Private _Array_trajectoryheights;
        float trajectoryheights[5];
        Attrib::Private _Array_landingarearadii;
        float landingarearadii[5];
        Attrib::Private _Array_jumptrajectoriesenabled;
        bool jumptrajectoriesenabled[5];
        bool LivingWorldShowSpawnZones;
        bool EnableTimebars;
        float camerasensitivity;
        bool EnableLivingWorld;
        float inputlag;
        float pathminshotdistance;
        float minimumsensitivity;
        bool Enable2DText;
        bool doviewfrustumvisiblitytests;
        float speedmultiplier;
        float maxtilt;
        bool LivingWorldDebugDraw;
        bool LivingWorldDebugText;
        unsigned int pathlength;
        float pathcolorclampingvelocity;
        int pathlinewidth;
        float LivingWorldTrafficLightsHeight;
        int trajectorylinewidth;
        bool pathenabled;
        unsigned short landingarearesolution;
        unsigned char trajectoryresolution;
    };

    // 0x82A192B8
    static unsigned __int64 ClassKey()
    {
        return 0xFF1968A5C467BCF9ull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    // 0x82A1DAB8
    debugmanager(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
        SetDefaultLayout(sizeof(_LayoutStruct));
    }

    debugmanager(const Attrib::RefSpec &, unsigned int);

    debugmanager(const Attrib::Instance &);

    debugmanager(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0);

    // 0x82A192B0
    ~debugmanager()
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

    const debugmanager &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const debugmanager &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const debugmanager &) const;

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

    // 0x82E4B678
    const float &camerasensitivity() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->camerasensitivity;
    }

    bool camerasensitivity(float &) const;

    bool camerasensitivity(Attrib::TAttrib<float> &) const;

    bool Set_camerasensitivity(const float &);

    const bool &doviewfrustumvisiblitytests() const;

    bool doviewfrustumvisiblitytests(bool &) const;

    bool doviewfrustumvisiblitytests(Attrib::TAttrib<bool> &) const;

    bool Set_doviewfrustumvisiblitytests(const bool &);

    const bool &Enable2DText() const;

    bool Enable2DText(bool &) const;

    bool Enable2DText(Attrib::TAttrib<bool> &) const;

    bool Set_Enable2DText(const bool &);

    // 0x82AD47E8
    const bool &EnableLivingWorld() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->EnableLivingWorld;
    }

    bool EnableLivingWorld(bool &) const;

    bool EnableLivingWorld(Attrib::TAttrib<bool> &) const;

    bool Set_EnableLivingWorld(const bool &);

    const bool &EnableTimebars() const;

    bool EnableTimebars(bool &) const;

    bool EnableTimebars(Attrib::TAttrib<bool> &) const;

    bool Set_EnableTimebars(const bool &);

    const float &inputlag() const;

    bool inputlag(float &) const;

    bool inputlag(Attrib::TAttrib<float> &) const;

    bool Set_inputlag(const float &);

    // 0x82A1DB58
    const bool &jumptrajectoriesenabled(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_jumptrajectoriesenabled.GetLength())
            return layout->jumptrajectoriesenabled[index];
        return *static_cast<const TypeOf_jumptrajectoriesenabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_jumptrajectoriesenabled)));
    }

    bool jumptrajectoriesenabled(bool &, unsigned int) const;

    bool jumptrajectoriesenabled(Attrib::TAttrib<bool> &) const;

    // 0x82A1DBC8
    unsigned int Num_jumptrajectoriesenabled() const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        return layout->_Array_jumptrajectoriesenabled.GetLength();
    }

    bool Set_jumptrajectoriesenabled(const bool &, unsigned int);

    // 0x82A1DBD8
    const float &landingarearadii(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_landingarearadii.GetLength())
            return layout->landingarearadii[index];
        return *static_cast<const TypeOf_landingarearadii *>(Attrib::DefaultDataArea(sizeof(TypeOf_landingarearadii)));
    }

    bool landingarearadii(float &, unsigned int) const;

    bool landingarearadii(Attrib::TAttrib<float> &) const;

    unsigned int Num_landingarearadii() const;

    bool Set_landingarearadii(const float &, unsigned int);

    // 0x82A1DC50
    const unsigned short &landingarearesolution() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->landingarearesolution;
    }

    bool landingarearesolution(unsigned short &) const;

    bool landingarearesolution(Attrib::TAttrib<unsigned short> &) const;

    bool Set_landingarearesolution(const unsigned short &);

    const bool &LivingWorldDebugDraw() const;

    bool LivingWorldDebugDraw(bool &) const;

    bool LivingWorldDebugDraw(Attrib::TAttrib<bool> &) const;

    bool Set_LivingWorldDebugDraw(const bool &);

    const bool &LivingWorldDebugText() const;

    bool LivingWorldDebugText(bool &) const;

    bool LivingWorldDebugText(Attrib::TAttrib<bool> &) const;

    bool Set_LivingWorldDebugText(const bool &);

    const bool &LivingWorldShowSpawnZones() const;

    bool LivingWorldShowSpawnZones(bool &) const;

    bool LivingWorldShowSpawnZones(Attrib::TAttrib<bool> &) const;

    bool Set_LivingWorldShowSpawnZones(const bool &);

    const float &LivingWorldTrafficLightsHeight() const;

    bool LivingWorldTrafficLightsHeight(float &) const;

    bool LivingWorldTrafficLightsHeight(Attrib::TAttrib<float> &) const;

    bool Set_LivingWorldTrafficLightsHeight(const float &);

    // 0x82E4B688
    const float &maxtilt() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->maxtilt;
    }

    bool maxtilt(float &) const;

    bool maxtilt(Attrib::TAttrib<float> &) const;

    bool Set_maxtilt(const float &);

    // 0x82E4B698
    const float &minimumsensitivity() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->minimumsensitivity;
    }

    bool minimumsensitivity(float &) const;

    bool minimumsensitivity(Attrib::TAttrib<float> &) const;

    bool Set_minimumsensitivity(const float &);

    // 0x82A1DC60
    const float &pathcolorclampingvelocity() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pathcolorclampingvelocity;
    }

    bool pathcolorclampingvelocity(float &) const;

    bool pathcolorclampingvelocity(Attrib::TAttrib<float> &) const;

    bool Set_pathcolorclampingvelocity(const float &);

    // 0x82A1DC70
    const bool &pathenabled() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pathenabled;
    }

    bool pathenabled(bool &) const;

    bool pathenabled(Attrib::TAttrib<bool> &) const;

    bool Set_pathenabled(const bool &);

    // 0x82A1DC80
    const unsigned int &pathlength() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pathlength;
    }

    bool pathlength(unsigned int &) const;

    bool pathlength(Attrib::TAttrib<unsigned int> &) const;

    bool Set_pathlength(const unsigned int &);

    // 0x82A1DC90
    const int &pathlinewidth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pathlinewidth;
    }

    bool pathlinewidth(int &) const;

    bool pathlinewidth(Attrib::TAttrib<int> &) const;

    bool Set_pathlinewidth(const int &);

    // 0x82A1DCA0
    const float &pathminshotdistance() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->pathminshotdistance;
    }

    bool pathminshotdistance(float &) const;

    bool pathminshotdistance(Attrib::TAttrib<float> &) const;

    bool Set_pathminshotdistance(const float &);

    // 0x82E4B6A8
    const float &speedmultiplier() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->speedmultiplier;
    }

    bool speedmultiplier(float &) const;

    bool speedmultiplier(Attrib::TAttrib<float> &) const;

    bool Set_speedmultiplier(const float &);

    // 0x82A1DCB0
    const float &trajectoryheights(unsigned int index) const
    {
        const _LayoutStruct *layout = static_cast<const _LayoutStruct *>(GetLayoutPointer());
        if (index < layout->_Array_trajectoryheights.GetLength())
            return layout->trajectoryheights[index];
        return *static_cast<const TypeOf_trajectoryheights *>(Attrib::DefaultDataArea(sizeof(TypeOf_trajectoryheights)));
    }

    bool trajectoryheights(float &, unsigned int) const;

    bool trajectoryheights(Attrib::TAttrib<float> &) const;

    unsigned int Num_trajectoryheights() const;

    bool Set_trajectoryheights(const float &, unsigned int);

    // 0x82A1DD28
    const int &trajectorylinewidth() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->trajectorylinewidth;
    }

    bool trajectorylinewidth(int &) const;

    bool trajectorylinewidth(Attrib::TAttrib<int> &) const;

    bool Set_trajectorylinewidth(const int &);

    // 0x82A1DD38
    const unsigned char &trajectoryresolution() const
    {
        return static_cast<const _LayoutStruct *>(GetLayoutPointer())->trajectoryresolution;
    }

    bool trajectoryresolution(unsigned char &) const;

    bool trajectoryresolution(Attrib::TAttrib<unsigned char> &) const;

    bool Set_trajectoryresolution(const unsigned char &);

private:
    static unsigned int GetLayoutSize();

    static const debugmanager &ConvertFromInstance(const Attrib::Instance &);

    static debugmanager &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_DEBUGMANAGER_H
