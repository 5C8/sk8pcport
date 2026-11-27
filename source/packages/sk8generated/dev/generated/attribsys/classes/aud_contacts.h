// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_contacts: generated accessors for the "aud_contacts" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_CONTACTS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_CONTACTS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/music/musictasks.h"
#include "main/skater_attribsys.h"
#include "input/inputstates.h"
namespace Attrib {
namespace Gen {

/// Audio tuning of skater contacts with the ground: foot catch, push and scrape speeds, volumes and
/// random variations, hand grabs, landing and ollie sound levels by impact, time in air and surface
/// (concrete, wood), read by Sk8::Audio::SFXObj_Contacts.
class aud_contacts : private Attrib::Instance
{
    typedef int TypeOf_Debug_Push_Surface;
    typedef int TypeOf_Debug_Stop_Surface;
    typedef int TypeOf_Debug_Surface;
    typedef float TypeOf_Foot_Catch_Min_Speed_L1;
    typedef float TypeOf_Foot_Catch_Min_Speed_L2;
    typedef float TypeOf_Foot_Catch_Min_Speed_L3;
    typedef float TypeOf_Foot_Catch_Min_Time;
    typedef int TypeOf_Foot_Catch_Random;
    typedef int TypeOf_Foot_Push_Off_NumRandoms;
    typedef int TypeOf_Foot_Push_On_NumRandoms;
    typedef float TypeOf_Foot_Push_Volumes;
    typedef bool TypeOf_Foot_Scrape_Enabled;
    typedef float TypeOf_Foot_Scrape_Min_Speed;
    typedef int TypeOf_Foot_Scrape_Random;
    typedef int TypeOf_Foot_Scrape_Vol;
    typedef float TypeOf_Full_Impact_Speed;
    typedef int TypeOf_Hand_Grab_Index;
    typedef int TypeOf_Hand_Grab_NumRands;
    typedef float TypeOf_Hand_Grab_Volumes;
    typedef int TypeOf_L4_Land_Index;
    typedef int TypeOf_L4_Land_Num_Rand;
    typedef int TypeOf_L4_Ollie_Index;
    typedef int TypeOf_L4_Ollie_Num_Rand;
    typedef int TypeOf_Land_Concrete_Hard_Index;
    typedef int TypeOf_Land_Concrete_Hard_Random;
    typedef float TypeOf_Land_Concrete_Hard_Volume;
    typedef int TypeOf_Land_Concrete_Soft_Index;
    typedef int TypeOf_Land_Concrete_Soft_Random;
    typedef float TypeOf_Land_Concrete_Soft_Volume;
    typedef Sk8::Audio::eAudioMaterialTypes TypeOf_Land_Extra_Impact_Material;
    typedef float TypeOf_Land_Extra_ImpactedVolume;
    typedef float TypeOf_Land_Extra_ImpactorVolume;
    typedef float TypeOf_Land_Extra_Max_Level_L3;
    typedef float TypeOf_Land_Extra_Max_TimeInAir;
    typedef float TypeOf_Land_Extra_Min_Level_L3;
    typedef float TypeOf_Land_MinValueForL2_Impact;
    typedef float TypeOf_Land_MinValueForL2_Time;
    typedef float TypeOf_Land_MinValueForL3_Impact;
    typedef float TypeOf_Land_MinValueForL3_Time;
    typedef bool TypeOf_Land_Use_TimeInAir;
    typedef int TypeOf_Land_Wood_Hard_Index;
    typedef int TypeOf_Land_Wood_Hard_Random;
    typedef float TypeOf_Land_Wood_Hard_Volume;
    typedef int TypeOf_Land_Wood_Soft_Index;
    typedef int TypeOf_Land_Wood_Soft_Random;
    typedef float TypeOf_Land_Wood_Soft_Volume;
    typedef int TypeOf_Ollie_Concrete_Index;
    typedef int TypeOf_Ollie_Concrete_Random;
    typedef float TypeOf_Ollie_Concrete_Volume;
    typedef float TypeOf_Ollie_Min_Speed_For_L1_Scrape;
    typedef float TypeOf_Ollie_Min_Speed_For_L2_Scrape;
    typedef float TypeOf_Ollie_Min_Speed_For_L3_Scrape;
    typedef float TypeOf_Ollie_Min_Value_For_L2;
    typedef float TypeOf_Ollie_Min_Value_For_L3;
    typedef int TypeOf_Ollie_Wood_Index;
    typedef int TypeOf_Ollie_Wood_Random;
    typedef float TypeOf_Ollie_Wood_Volume;
    typedef int TypeOf_Stop_Enter_Volume;
    typedef int TypeOf_Stop_Exit_Fast_Volume;
    typedef int TypeOf_Stop_Exit_Slow_Volume;
    typedef int TypeOf_Stop_Loop_Volume;
    typedef float TypeOf_Stop_Max_FootDrag_Speed;
    typedef float TypeOf_Stop_Speed_Trim_Value;

public:
    // 0x82905958
    static unsigned __int64 ClassKey()
    {
        return 0xC26949FCB638A2CAull;
    }

    static void *operator new(unsigned int, void *);

    // 0x830ABE30
    static void *operator new(unsigned int bytes)
    {
        return Attrib::Alloc(bytes, "Attrib::Gen::aud_contacts");
    }

    static void operator delete(void *, void *);

    // 0x830ABEA8
    static void operator delete(void *ptr, unsigned int bytes)
    {
        Attrib::Free(ptr, bytes, "Attrib::Gen::aud_contacts");
    }

    // 0x82E4B6B8
    aud_contacts(unsigned __int64 collectionKey, unsigned int msgPort)
        : Attrib::Instance(Attrib::FindCollection(ClassKey(), collectionKey), msgPort)
    {
    }

    aud_contacts(const Attrib::RefSpec &, unsigned int);

    aud_contacts(const Attrib::Instance &);

    // 0x82905908
    aud_contacts(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x82905948
    ~aud_contacts()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x82922668
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x82905950
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_contacts &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_contacts &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_contacts &) const;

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

    // 0x82905978
    const int &Debug_Push_Surface() const
    {
        const TypeOf_Debug_Push_Surface *value = static_cast<const TypeOf_Debug_Push_Surface *>(GetAttributePointer(0xB280CB109E9C4BFEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Debug_Push_Surface *>(Attrib::DefaultDataArea(sizeof(TypeOf_Debug_Push_Surface)));
    }

    bool Debug_Push_Surface(int &) const;

    bool Debug_Push_Surface(Attrib::TAttrib<int> &) const;

    bool Set_Debug_Push_Surface(const int &);

    // 0x829059D8
    const int &Debug_Stop_Surface() const
    {
        const TypeOf_Debug_Stop_Surface *value = static_cast<const TypeOf_Debug_Stop_Surface *>(GetAttributePointer(0xA4E7265301C08731ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Debug_Stop_Surface *>(Attrib::DefaultDataArea(sizeof(TypeOf_Debug_Stop_Surface)));
    }

    bool Debug_Stop_Surface(int &) const;

    bool Debug_Stop_Surface(Attrib::TAttrib<int> &) const;

    bool Set_Debug_Stop_Surface(const int &);

    // 0x82905A38
    const int &Debug_Surface() const
    {
        const TypeOf_Debug_Surface *value = static_cast<const TypeOf_Debug_Surface *>(GetAttributePointer(0xB5F91FF91AC9E67Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Debug_Surface *>(Attrib::DefaultDataArea(sizeof(TypeOf_Debug_Surface)));
    }

    bool Debug_Surface(int &) const;

    bool Debug_Surface(Attrib::TAttrib<int> &) const;

    bool Set_Debug_Surface(const int &);

    // 0x82905A98
    const float &Foot_Catch_Min_Speed_L1() const
    {
        const TypeOf_Foot_Catch_Min_Speed_L1 *value = static_cast<const TypeOf_Foot_Catch_Min_Speed_L1 *>(GetAttributePointer(0xB63CC740D29AD118ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Speed_L1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Speed_L1)));
    }

    bool Foot_Catch_Min_Speed_L1(float &) const;

    bool Foot_Catch_Min_Speed_L1(Attrib::TAttrib<float> &) const;

    bool Set_Foot_Catch_Min_Speed_L1(const float &);

    // 0x82905AF8
    const float &Foot_Catch_Min_Speed_L2() const
    {
        const TypeOf_Foot_Catch_Min_Speed_L2 *value = static_cast<const TypeOf_Foot_Catch_Min_Speed_L2 *>(GetAttributePointer(0x7D1CA200987AA109ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Speed_L2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Speed_L2)));
    }

    bool Foot_Catch_Min_Speed_L2(float &) const;

    bool Foot_Catch_Min_Speed_L2(Attrib::TAttrib<float> &) const;

    bool Set_Foot_Catch_Min_Speed_L2(const float &);

    // 0x82905B58
    const float &Foot_Catch_Min_Speed_L3() const
    {
        const TypeOf_Foot_Catch_Min_Speed_L3 *value = static_cast<const TypeOf_Foot_Catch_Min_Speed_L3 *>(GetAttributePointer(0xE1F87C4937E3CCA2ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Speed_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Speed_L3)));
    }

    bool Foot_Catch_Min_Speed_L3(float &) const;

    bool Foot_Catch_Min_Speed_L3(Attrib::TAttrib<float> &) const;

    bool Set_Foot_Catch_Min_Speed_L3(const float &);

    // 0x82905BB8
    const float &Foot_Catch_Min_Time() const
    {
        const TypeOf_Foot_Catch_Min_Time *value = static_cast<const TypeOf_Foot_Catch_Min_Time *>(GetAttributePointer(0x6BFB6A3F22AAF797ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Min_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Min_Time)));
    }

    bool Foot_Catch_Min_Time(float &) const;

    bool Foot_Catch_Min_Time(Attrib::TAttrib<float> &) const;

    bool Set_Foot_Catch_Min_Time(const float &);

    // 0x82905C18
    const int &Foot_Catch_Random(unsigned int index) const
    {
        const TypeOf_Foot_Catch_Random *value = static_cast<const TypeOf_Foot_Catch_Random *>(GetAttributePointer(0x0DA8504E15477456ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Catch_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Catch_Random)));
    }

    bool Foot_Catch_Random(int &, unsigned int) const;

    bool Foot_Catch_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Foot_Catch_Random() const;

    bool Set_Foot_Catch_Random(const int &, unsigned int);

    // 0x82905C78
    const int &Foot_Push_Off_NumRandoms(unsigned int index) const
    {
        const TypeOf_Foot_Push_Off_NumRandoms *value = static_cast<const TypeOf_Foot_Push_Off_NumRandoms *>(GetAttributePointer(0x10028FB689314248ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Push_Off_NumRandoms *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Push_Off_NumRandoms)));
    }

    bool Foot_Push_Off_NumRandoms(int &, unsigned int) const;

    bool Foot_Push_Off_NumRandoms(Attrib::TAttrib<int> &) const;

    unsigned int Num_Foot_Push_Off_NumRandoms() const;

    bool Set_Foot_Push_Off_NumRandoms(const int &, unsigned int);

    // 0x82905CD8
    const int &Foot_Push_On_NumRandoms(unsigned int index) const
    {
        const TypeOf_Foot_Push_On_NumRandoms *value = static_cast<const TypeOf_Foot_Push_On_NumRandoms *>(GetAttributePointer(0x651A76D66C0D2D5Eull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Push_On_NumRandoms *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Push_On_NumRandoms)));
    }

    bool Foot_Push_On_NumRandoms(int &, unsigned int) const;

    bool Foot_Push_On_NumRandoms(Attrib::TAttrib<int> &) const;

    unsigned int Num_Foot_Push_On_NumRandoms() const;

    bool Set_Foot_Push_On_NumRandoms(const int &, unsigned int);

    // 0x82905D38
    const float &Foot_Push_Volumes(unsigned int index) const
    {
        const TypeOf_Foot_Push_Volumes *value = static_cast<const TypeOf_Foot_Push_Volumes *>(GetAttributePointer(0x4A3C21468E49D38Full, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Push_Volumes *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Push_Volumes)));
    }

    bool Foot_Push_Volumes(float &, unsigned int) const;

    bool Foot_Push_Volumes(Attrib::TAttrib<float> &) const;

    unsigned int Num_Foot_Push_Volumes() const;

    bool Set_Foot_Push_Volumes(const float &, unsigned int);

    // 0x82905D98
    const bool &Foot_Scrape_Enabled() const
    {
        const TypeOf_Foot_Scrape_Enabled *value = static_cast<const TypeOf_Foot_Scrape_Enabled *>(GetAttributePointer(0xC78B480AEEA647BAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Scrape_Enabled *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Scrape_Enabled)));
    }

    bool Foot_Scrape_Enabled(bool &) const;

    bool Foot_Scrape_Enabled(Attrib::TAttrib<bool> &) const;

    bool Set_Foot_Scrape_Enabled(const bool &);

    // 0x82905DF8
    const float &Foot_Scrape_Min_Speed() const
    {
        const TypeOf_Foot_Scrape_Min_Speed *value = static_cast<const TypeOf_Foot_Scrape_Min_Speed *>(GetAttributePointer(0x823D59FB46324175ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Scrape_Min_Speed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Scrape_Min_Speed)));
    }

    bool Foot_Scrape_Min_Speed(float &) const;

    bool Foot_Scrape_Min_Speed(Attrib::TAttrib<float> &) const;

    bool Set_Foot_Scrape_Min_Speed(const float &);

    // 0x82905E58
    const int &Foot_Scrape_Random(unsigned int index) const
    {
        const TypeOf_Foot_Scrape_Random *value = static_cast<const TypeOf_Foot_Scrape_Random *>(GetAttributePointer(0x384BCDC232D3EE23ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Foot_Scrape_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Foot_Scrape_Random)));
    }

    bool Foot_Scrape_Random(int &, unsigned int) const;

    bool Foot_Scrape_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Foot_Scrape_Random() const;

    bool Set_Foot_Scrape_Random(const int &, unsigned int);

    const int &Foot_Scrape_Vol() const;

    bool Foot_Scrape_Vol(int &) const;

    bool Foot_Scrape_Vol(Attrib::TAttrib<int> &) const;

    bool Set_Foot_Scrape_Vol(const int &);

    // 0x82D55028
    const float &Full_Impact_Speed() const
    {
        const TypeOf_Full_Impact_Speed *value = static_cast<const TypeOf_Full_Impact_Speed *>(GetAttributePointer(0x3D399FE04952B425ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Full_Impact_Speed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Full_Impact_Speed)));
    }

    bool Full_Impact_Speed(float &) const;

    bool Full_Impact_Speed(Attrib::TAttrib<float> &) const;

    bool Set_Full_Impact_Speed(const float &);

    // 0x82905EB8
    const int &Hand_Grab_Index(unsigned int index) const
    {
        const TypeOf_Hand_Grab_Index *value = static_cast<const TypeOf_Hand_Grab_Index *>(GetAttributePointer(0xB90E1C4F138DE882ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Hand_Grab_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Hand_Grab_Index)));
    }

    bool Hand_Grab_Index(int &, unsigned int) const;

    bool Hand_Grab_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Hand_Grab_Index() const;

    bool Set_Hand_Grab_Index(const int &, unsigned int);

    // 0x82905F18
    const int &Hand_Grab_NumRands(unsigned int index) const
    {
        const TypeOf_Hand_Grab_NumRands *value = static_cast<const TypeOf_Hand_Grab_NumRands *>(GetAttributePointer(0x7D5CFC7A4CD3A9B1ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Hand_Grab_NumRands *>(Attrib::DefaultDataArea(sizeof(TypeOf_Hand_Grab_NumRands)));
    }

    bool Hand_Grab_NumRands(int &, unsigned int) const;

    bool Hand_Grab_NumRands(Attrib::TAttrib<int> &) const;

    unsigned int Num_Hand_Grab_NumRands() const;

    bool Set_Hand_Grab_NumRands(const int &, unsigned int);

    // 0x82905F78
    const float &Hand_Grab_Volumes(unsigned int index) const
    {
        const TypeOf_Hand_Grab_Volumes *value = static_cast<const TypeOf_Hand_Grab_Volumes *>(GetAttributePointer(0x25DCB888413D570Dull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Hand_Grab_Volumes *>(Attrib::DefaultDataArea(sizeof(TypeOf_Hand_Grab_Volumes)));
    }

    bool Hand_Grab_Volumes(float &, unsigned int) const;

    bool Hand_Grab_Volumes(Attrib::TAttrib<float> &) const;

    unsigned int Num_Hand_Grab_Volumes() const;

    bool Set_Hand_Grab_Volumes(const float &, unsigned int);

    // 0x82905FD8
    const int &L4_Land_Index() const
    {
        const TypeOf_L4_Land_Index *value = static_cast<const TypeOf_L4_Land_Index *>(GetAttributePointer(0x7F43C121E5004704ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_L4_Land_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_L4_Land_Index)));
    }

    bool L4_Land_Index(int &) const;

    bool L4_Land_Index(Attrib::TAttrib<int> &) const;

    bool Set_L4_Land_Index(const int &);

    // 0x82906038
    const int &L4_Land_Num_Rand() const
    {
        const TypeOf_L4_Land_Num_Rand *value = static_cast<const TypeOf_L4_Land_Num_Rand *>(GetAttributePointer(0x0EF1B78D73B460F3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_L4_Land_Num_Rand *>(Attrib::DefaultDataArea(sizeof(TypeOf_L4_Land_Num_Rand)));
    }

    bool L4_Land_Num_Rand(int &) const;

    bool L4_Land_Num_Rand(Attrib::TAttrib<int> &) const;

    bool Set_L4_Land_Num_Rand(const int &);

    // 0x82906098
    const int &L4_Ollie_Index() const
    {
        const TypeOf_L4_Ollie_Index *value = static_cast<const TypeOf_L4_Ollie_Index *>(GetAttributePointer(0x8218702E69B4DD1Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_L4_Ollie_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_L4_Ollie_Index)));
    }

    bool L4_Ollie_Index(int &) const;

    bool L4_Ollie_Index(Attrib::TAttrib<int> &) const;

    bool Set_L4_Ollie_Index(const int &);

    // 0x829060F8
    const int &L4_Ollie_Num_Rand() const
    {
        const TypeOf_L4_Ollie_Num_Rand *value = static_cast<const TypeOf_L4_Ollie_Num_Rand *>(GetAttributePointer(0x5092E87CBCF48E4Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_L4_Ollie_Num_Rand *>(Attrib::DefaultDataArea(sizeof(TypeOf_L4_Ollie_Num_Rand)));
    }

    bool L4_Ollie_Num_Rand(int &) const;

    bool L4_Ollie_Num_Rand(Attrib::TAttrib<int> &) const;

    bool Set_L4_Ollie_Num_Rand(const int &);

    // 0x82906158
    const int &Land_Concrete_Hard_Index(unsigned int index) const
    {
        const TypeOf_Land_Concrete_Hard_Index *value = static_cast<const TypeOf_Land_Concrete_Hard_Index *>(GetAttributePointer(0xACA9CBE6329E9F18ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Concrete_Hard_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Concrete_Hard_Index)));
    }

    bool Land_Concrete_Hard_Index(int &, unsigned int) const;

    bool Land_Concrete_Hard_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Concrete_Hard_Index() const;

    bool Set_Land_Concrete_Hard_Index(const int &, unsigned int);

    // 0x829061B8
    const int &Land_Concrete_Hard_Random(unsigned int index) const
    {
        const TypeOf_Land_Concrete_Hard_Random *value = static_cast<const TypeOf_Land_Concrete_Hard_Random *>(GetAttributePointer(0x542AED428D1E8B2Cull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Concrete_Hard_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Concrete_Hard_Random)));
    }

    bool Land_Concrete_Hard_Random(int &, unsigned int) const;

    bool Land_Concrete_Hard_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Concrete_Hard_Random() const;

    bool Set_Land_Concrete_Hard_Random(const int &, unsigned int);

    // 0x82906218
    const float &Land_Concrete_Hard_Volume(unsigned int index) const
    {
        const TypeOf_Land_Concrete_Hard_Volume *value = static_cast<const TypeOf_Land_Concrete_Hard_Volume *>(GetAttributePointer(0xCEA5AFA8BA170B07ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Concrete_Hard_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Concrete_Hard_Volume)));
    }

    bool Land_Concrete_Hard_Volume(float &, unsigned int) const;

    bool Land_Concrete_Hard_Volume(Attrib::TAttrib<float> &) const;

    unsigned int Num_Land_Concrete_Hard_Volume() const;

    bool Set_Land_Concrete_Hard_Volume(const float &, unsigned int);

    // 0x82906278
    const int &Land_Concrete_Soft_Index(unsigned int index) const
    {
        const TypeOf_Land_Concrete_Soft_Index *value = static_cast<const TypeOf_Land_Concrete_Soft_Index *>(GetAttributePointer(0x40A6D5D99F670CA6ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Concrete_Soft_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Concrete_Soft_Index)));
    }

    bool Land_Concrete_Soft_Index(int &, unsigned int) const;

    bool Land_Concrete_Soft_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Concrete_Soft_Index() const;

    bool Set_Land_Concrete_Soft_Index(const int &, unsigned int);

    // 0x829062D8
    const int &Land_Concrete_Soft_Random(unsigned int index) const
    {
        const TypeOf_Land_Concrete_Soft_Random *value = static_cast<const TypeOf_Land_Concrete_Soft_Random *>(GetAttributePointer(0x5BE5F4E4D3438174ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Concrete_Soft_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Concrete_Soft_Random)));
    }

    bool Land_Concrete_Soft_Random(int &, unsigned int) const;

    bool Land_Concrete_Soft_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Concrete_Soft_Random() const;

    bool Set_Land_Concrete_Soft_Random(const int &, unsigned int);

    // 0x82906338
    const float &Land_Concrete_Soft_Volume(unsigned int index) const
    {
        const TypeOf_Land_Concrete_Soft_Volume *value = static_cast<const TypeOf_Land_Concrete_Soft_Volume *>(GetAttributePointer(0x951AD53718030327ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Concrete_Soft_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Concrete_Soft_Volume)));
    }

    bool Land_Concrete_Soft_Volume(float &, unsigned int) const;

    bool Land_Concrete_Soft_Volume(Attrib::TAttrib<float> &) const;

    unsigned int Num_Land_Concrete_Soft_Volume() const;

    bool Set_Land_Concrete_Soft_Volume(const float &, unsigned int);

    // 0x82906398
    const Sk8::Audio::eAudioMaterialTypes &Land_Extra_Impact_Material() const
    {
        const TypeOf_Land_Extra_Impact_Material *value = static_cast<const TypeOf_Land_Extra_Impact_Material *>(GetAttributePointer(0x85FDC8BF696BCA5Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Extra_Impact_Material *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Extra_Impact_Material)));
    }

    bool Land_Extra_Impact_Material(Sk8::Audio::eAudioMaterialTypes &) const;

    bool Land_Extra_Impact_Material(Attrib::TAttrib<enum Sk8::Audio::eAudioMaterialTypes> &) const;

    bool Set_Land_Extra_Impact_Material(const Sk8::Audio::eAudioMaterialTypes &);

    // 0x829063F8
    const float &Land_Extra_ImpactedVolume() const
    {
        const TypeOf_Land_Extra_ImpactedVolume *value = static_cast<const TypeOf_Land_Extra_ImpactedVolume *>(GetAttributePointer(0x0EC6EEF5366FEA85ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Extra_ImpactedVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Extra_ImpactedVolume)));
    }

    bool Land_Extra_ImpactedVolume(float &) const;

    bool Land_Extra_ImpactedVolume(Attrib::TAttrib<float> &) const;

    bool Set_Land_Extra_ImpactedVolume(const float &);

    // 0x82906458
    const float &Land_Extra_ImpactorVolume() const
    {
        const TypeOf_Land_Extra_ImpactorVolume *value = static_cast<const TypeOf_Land_Extra_ImpactorVolume *>(GetAttributePointer(0x31DEEF8FA219950Full, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Extra_ImpactorVolume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Extra_ImpactorVolume)));
    }

    bool Land_Extra_ImpactorVolume(float &) const;

    bool Land_Extra_ImpactorVolume(Attrib::TAttrib<float> &) const;

    bool Set_Land_Extra_ImpactorVolume(const float &);

    // 0x829064B8
    const float &Land_Extra_Max_Level_L3() const
    {
        const TypeOf_Land_Extra_Max_Level_L3 *value = static_cast<const TypeOf_Land_Extra_Max_Level_L3 *>(GetAttributePointer(0x590495E420B399E5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Extra_Max_Level_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Extra_Max_Level_L3)));
    }

    bool Land_Extra_Max_Level_L3(float &) const;

    bool Land_Extra_Max_Level_L3(Attrib::TAttrib<float> &) const;

    bool Set_Land_Extra_Max_Level_L3(const float &);

    // 0x82906518
    const float &Land_Extra_Max_TimeInAir() const
    {
        const TypeOf_Land_Extra_Max_TimeInAir *value = static_cast<const TypeOf_Land_Extra_Max_TimeInAir *>(GetAttributePointer(0x6D68BC2D1A23C29Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Extra_Max_TimeInAir *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Extra_Max_TimeInAir)));
    }

    bool Land_Extra_Max_TimeInAir(float &) const;

    bool Land_Extra_Max_TimeInAir(Attrib::TAttrib<float> &) const;

    bool Set_Land_Extra_Max_TimeInAir(const float &);

    // 0x82906578
    const float &Land_Extra_Min_Level_L3() const
    {
        const TypeOf_Land_Extra_Min_Level_L3 *value = static_cast<const TypeOf_Land_Extra_Min_Level_L3 *>(GetAttributePointer(0x3462CBB16DCA696Eull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Extra_Min_Level_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Extra_Min_Level_L3)));
    }

    bool Land_Extra_Min_Level_L3(float &) const;

    bool Land_Extra_Min_Level_L3(Attrib::TAttrib<float> &) const;

    bool Set_Land_Extra_Min_Level_L3(const float &);

    // 0x82E475E0
    const float &Land_MinValueForL2_Impact() const
    {
        const TypeOf_Land_MinValueForL2_Impact *value = static_cast<const TypeOf_Land_MinValueForL2_Impact *>(GetAttributePointer(0x63B9250BE57DA556ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_MinValueForL2_Impact *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_MinValueForL2_Impact)));
    }

    bool Land_MinValueForL2_Impact(float &) const;

    bool Land_MinValueForL2_Impact(Attrib::TAttrib<float> &) const;

    bool Set_Land_MinValueForL2_Impact(const float &);

    // 0x829065D8
    const float &Land_MinValueForL2_Time() const
    {
        const TypeOf_Land_MinValueForL2_Time *value = static_cast<const TypeOf_Land_MinValueForL2_Time *>(GetAttributePointer(0x2A70BB8A382574E4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_MinValueForL2_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_MinValueForL2_Time)));
    }

    bool Land_MinValueForL2_Time(float &) const;

    bool Land_MinValueForL2_Time(Attrib::TAttrib<float> &) const;

    bool Set_Land_MinValueForL2_Time(const float &);

    // 0x82E47640
    const float &Land_MinValueForL3_Impact() const
    {
        const TypeOf_Land_MinValueForL3_Impact *value = static_cast<const TypeOf_Land_MinValueForL3_Impact *>(GetAttributePointer(0x1578F5AD78C9A844ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_MinValueForL3_Impact *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_MinValueForL3_Impact)));
    }

    bool Land_MinValueForL3_Impact(float &) const;

    bool Land_MinValueForL3_Impact(Attrib::TAttrib<float> &) const;

    bool Set_Land_MinValueForL3_Impact(const float &);

    // 0x82906638
    const float &Land_MinValueForL3_Time() const
    {
        const TypeOf_Land_MinValueForL3_Time *value = static_cast<const TypeOf_Land_MinValueForL3_Time *>(GetAttributePointer(0x6D3D91A9BA7ADCDCull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_MinValueForL3_Time *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_MinValueForL3_Time)));
    }

    bool Land_MinValueForL3_Time(float &) const;

    bool Land_MinValueForL3_Time(Attrib::TAttrib<float> &) const;

    bool Set_Land_MinValueForL3_Time(const float &);

    // 0x82906698
    const bool &Land_Use_TimeInAir() const
    {
        const TypeOf_Land_Use_TimeInAir *value = static_cast<const TypeOf_Land_Use_TimeInAir *>(GetAttributePointer(0x642CF9BFEC6BE988ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Use_TimeInAir *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Use_TimeInAir)));
    }

    bool Land_Use_TimeInAir(bool &) const;

    bool Land_Use_TimeInAir(Attrib::TAttrib<bool> &) const;

    bool Set_Land_Use_TimeInAir(const bool &);

    // 0x829066F8
    const int &Land_Wood_Hard_Index(unsigned int index) const
    {
        const TypeOf_Land_Wood_Hard_Index *value = static_cast<const TypeOf_Land_Wood_Hard_Index *>(GetAttributePointer(0x0B0C35D6E2D3E23Aull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Wood_Hard_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Wood_Hard_Index)));
    }

    bool Land_Wood_Hard_Index(int &, unsigned int) const;

    bool Land_Wood_Hard_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Wood_Hard_Index() const;

    bool Set_Land_Wood_Hard_Index(const int &, unsigned int);

    // 0x82906758
    const int &Land_Wood_Hard_Random(unsigned int index) const
    {
        const TypeOf_Land_Wood_Hard_Random *value = static_cast<const TypeOf_Land_Wood_Hard_Random *>(GetAttributePointer(0xE23506E80C1BD14Eull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Wood_Hard_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Wood_Hard_Random)));
    }

    bool Land_Wood_Hard_Random(int &, unsigned int) const;

    bool Land_Wood_Hard_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Wood_Hard_Random() const;

    bool Set_Land_Wood_Hard_Random(const int &, unsigned int);

    // 0x829067B8
    const float &Land_Wood_Hard_Volume(unsigned int index) const
    {
        const TypeOf_Land_Wood_Hard_Volume *value = static_cast<const TypeOf_Land_Wood_Hard_Volume *>(GetAttributePointer(0x068C8C5EBEC1B45Full, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Wood_Hard_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Wood_Hard_Volume)));
    }

    bool Land_Wood_Hard_Volume(float &, unsigned int) const;

    bool Land_Wood_Hard_Volume(Attrib::TAttrib<float> &) const;

    unsigned int Num_Land_Wood_Hard_Volume() const;

    bool Set_Land_Wood_Hard_Volume(const float &, unsigned int);

    // 0x82906818
    const int &Land_Wood_Soft_Index(unsigned int index) const
    {
        const TypeOf_Land_Wood_Soft_Index *value = static_cast<const TypeOf_Land_Wood_Soft_Index *>(GetAttributePointer(0x31FB10F58114CAEEull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Wood_Soft_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Wood_Soft_Index)));
    }

    bool Land_Wood_Soft_Index(int &, unsigned int) const;

    bool Land_Wood_Soft_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Wood_Soft_Index() const;

    bool Set_Land_Wood_Soft_Index(const int &, unsigned int);

    // 0x82906878
    const int &Land_Wood_Soft_Random(unsigned int index) const
    {
        const TypeOf_Land_Wood_Soft_Random *value = static_cast<const TypeOf_Land_Wood_Soft_Random *>(GetAttributePointer(0x35F1F322D970272Cull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Wood_Soft_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Wood_Soft_Random)));
    }

    bool Land_Wood_Soft_Random(int &, unsigned int) const;

    bool Land_Wood_Soft_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Land_Wood_Soft_Random() const;

    bool Set_Land_Wood_Soft_Random(const int &, unsigned int);

    // 0x829068D8
    const float &Land_Wood_Soft_Volume(unsigned int index) const
    {
        const TypeOf_Land_Wood_Soft_Volume *value = static_cast<const TypeOf_Land_Wood_Soft_Volume *>(GetAttributePointer(0x6823F4910A1882ADull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Land_Wood_Soft_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Land_Wood_Soft_Volume)));
    }

    bool Land_Wood_Soft_Volume(float &, unsigned int) const;

    bool Land_Wood_Soft_Volume(Attrib::TAttrib<float> &) const;

    unsigned int Num_Land_Wood_Soft_Volume() const;

    bool Set_Land_Wood_Soft_Volume(const float &, unsigned int);

    // 0x82906938
    const int &Ollie_Concrete_Index(unsigned int index) const
    {
        const TypeOf_Ollie_Concrete_Index *value = static_cast<const TypeOf_Ollie_Concrete_Index *>(GetAttributePointer(0xED545C04F769119Aull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Concrete_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Concrete_Index)));
    }

    bool Ollie_Concrete_Index(int &, unsigned int) const;

    bool Ollie_Concrete_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Ollie_Concrete_Index() const;

    bool Set_Ollie_Concrete_Index(const int &, unsigned int);

    // 0x82906998
    const int &Ollie_Concrete_Random(unsigned int index) const
    {
        const TypeOf_Ollie_Concrete_Random *value = static_cast<const TypeOf_Ollie_Concrete_Random *>(GetAttributePointer(0x7090B84BA88DF603ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Concrete_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Concrete_Random)));
    }

    bool Ollie_Concrete_Random(int &, unsigned int) const;

    bool Ollie_Concrete_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Ollie_Concrete_Random() const;

    bool Set_Ollie_Concrete_Random(const int &, unsigned int);

    // 0x829069F8
    const float &Ollie_Concrete_Volume(unsigned int index) const
    {
        const TypeOf_Ollie_Concrete_Volume *value = static_cast<const TypeOf_Ollie_Concrete_Volume *>(GetAttributePointer(0x8BF3668CF7994CD4ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Concrete_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Concrete_Volume)));
    }

    bool Ollie_Concrete_Volume(float &, unsigned int) const;

    bool Ollie_Concrete_Volume(Attrib::TAttrib<float> &) const;

    unsigned int Num_Ollie_Concrete_Volume() const;

    bool Set_Ollie_Concrete_Volume(const float &, unsigned int);

    // 0x82906A58
    const float &Ollie_Min_Speed_For_L1_Scrape() const
    {
        const TypeOf_Ollie_Min_Speed_For_L1_Scrape *value = static_cast<const TypeOf_Ollie_Min_Speed_For_L1_Scrape *>(GetAttributePointer(0xFB71DF2C85928859ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Min_Speed_For_L1_Scrape *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Min_Speed_For_L1_Scrape)));
    }

    bool Ollie_Min_Speed_For_L1_Scrape(float &) const;

    bool Ollie_Min_Speed_For_L1_Scrape(Attrib::TAttrib<float> &) const;

    bool Set_Ollie_Min_Speed_For_L1_Scrape(const float &);

    // 0x82906AB8
    const float &Ollie_Min_Speed_For_L2_Scrape() const
    {
        const TypeOf_Ollie_Min_Speed_For_L2_Scrape *value = static_cast<const TypeOf_Ollie_Min_Speed_For_L2_Scrape *>(GetAttributePointer(0xA73073D3A33E35AEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Min_Speed_For_L2_Scrape *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Min_Speed_For_L2_Scrape)));
    }

    bool Ollie_Min_Speed_For_L2_Scrape(float &) const;

    bool Ollie_Min_Speed_For_L2_Scrape(Attrib::TAttrib<float> &) const;

    bool Set_Ollie_Min_Speed_For_L2_Scrape(const float &);

    // 0x82906B18
    const float &Ollie_Min_Speed_For_L3_Scrape() const
    {
        const TypeOf_Ollie_Min_Speed_For_L3_Scrape *value = static_cast<const TypeOf_Ollie_Min_Speed_For_L3_Scrape *>(GetAttributePointer(0x58523180E1AD61B4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Min_Speed_For_L3_Scrape *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Min_Speed_For_L3_Scrape)));
    }

    bool Ollie_Min_Speed_For_L3_Scrape(float &) const;

    bool Ollie_Min_Speed_For_L3_Scrape(Attrib::TAttrib<float> &) const;

    bool Set_Ollie_Min_Speed_For_L3_Scrape(const float &);

    // 0x82906B78
    const float &Ollie_Min_Value_For_L2() const
    {
        const TypeOf_Ollie_Min_Value_For_L2 *value = static_cast<const TypeOf_Ollie_Min_Value_For_L2 *>(GetAttributePointer(0xD7758385CDB8DC26ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Min_Value_For_L2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Min_Value_For_L2)));
    }

    bool Ollie_Min_Value_For_L2(float &) const;

    bool Ollie_Min_Value_For_L2(Attrib::TAttrib<float> &) const;

    bool Set_Ollie_Min_Value_For_L2(const float &);

    // 0x82906BD8
    const float &Ollie_Min_Value_For_L3() const
    {
        const TypeOf_Ollie_Min_Value_For_L3 *value = static_cast<const TypeOf_Ollie_Min_Value_For_L3 *>(GetAttributePointer(0xF2A1E273ABB8E9ABull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Min_Value_For_L3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Min_Value_For_L3)));
    }

    bool Ollie_Min_Value_For_L3(float &) const;

    bool Ollie_Min_Value_For_L3(Attrib::TAttrib<float> &) const;

    bool Set_Ollie_Min_Value_For_L3(const float &);

    // 0x82906C38
    const int &Ollie_Wood_Index(unsigned int index) const
    {
        const TypeOf_Ollie_Wood_Index *value = static_cast<const TypeOf_Ollie_Wood_Index *>(GetAttributePointer(0x69BB3D4F601B3351ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Wood_Index *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Wood_Index)));
    }

    bool Ollie_Wood_Index(int &, unsigned int) const;

    bool Ollie_Wood_Index(Attrib::TAttrib<int> &) const;

    unsigned int Num_Ollie_Wood_Index() const;

    bool Set_Ollie_Wood_Index(const int &, unsigned int);

    // 0x82906C98
    const int &Ollie_Wood_Random(unsigned int index) const
    {
        const TypeOf_Ollie_Wood_Random *value = static_cast<const TypeOf_Ollie_Wood_Random *>(GetAttributePointer(0xB26E6C62342FABF1ull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Wood_Random *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Wood_Random)));
    }

    bool Ollie_Wood_Random(int &, unsigned int) const;

    bool Ollie_Wood_Random(Attrib::TAttrib<int> &) const;

    unsigned int Num_Ollie_Wood_Random() const;

    bool Set_Ollie_Wood_Random(const int &, unsigned int);

    // 0x82906CF8
    const float &Ollie_Wood_Volume(unsigned int index) const
    {
        const TypeOf_Ollie_Wood_Volume *value = static_cast<const TypeOf_Ollie_Wood_Volume *>(GetAttributePointer(0x212B6F75D11AA39Bull, index));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Ollie_Wood_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Ollie_Wood_Volume)));
    }

    bool Ollie_Wood_Volume(float &, unsigned int) const;

    bool Ollie_Wood_Volume(Attrib::TAttrib<float> &) const;

    unsigned int Num_Ollie_Wood_Volume() const;

    bool Set_Ollie_Wood_Volume(const float &, unsigned int);

    // 0x82906D58
    const int &Stop_Enter_Volume() const
    {
        const TypeOf_Stop_Enter_Volume *value = static_cast<const TypeOf_Stop_Enter_Volume *>(GetAttributePointer(0x97171DE6035D6069ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Stop_Enter_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Stop_Enter_Volume)));
    }

    bool Stop_Enter_Volume(int &) const;

    bool Stop_Enter_Volume(Attrib::TAttrib<int> &) const;

    bool Set_Stop_Enter_Volume(const int &);

    // 0x82906DB8
    const int &Stop_Exit_Fast_Volume() const
    {
        const TypeOf_Stop_Exit_Fast_Volume *value = static_cast<const TypeOf_Stop_Exit_Fast_Volume *>(GetAttributePointer(0x194EF41DA2254153ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Stop_Exit_Fast_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Stop_Exit_Fast_Volume)));
    }

    bool Stop_Exit_Fast_Volume(int &) const;

    bool Stop_Exit_Fast_Volume(Attrib::TAttrib<int> &) const;

    bool Set_Stop_Exit_Fast_Volume(const int &);

    // 0x82906E18
    const int &Stop_Exit_Slow_Volume() const
    {
        const TypeOf_Stop_Exit_Slow_Volume *value = static_cast<const TypeOf_Stop_Exit_Slow_Volume *>(GetAttributePointer(0x6242BC0480B09A33ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Stop_Exit_Slow_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Stop_Exit_Slow_Volume)));
    }

    bool Stop_Exit_Slow_Volume(int &) const;

    bool Stop_Exit_Slow_Volume(Attrib::TAttrib<int> &) const;

    bool Set_Stop_Exit_Slow_Volume(const int &);

    // 0x82906E78
    const int &Stop_Loop_Volume() const
    {
        const TypeOf_Stop_Loop_Volume *value = static_cast<const TypeOf_Stop_Loop_Volume *>(GetAttributePointer(0x9FF88541CAB461C7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Stop_Loop_Volume *>(Attrib::DefaultDataArea(sizeof(TypeOf_Stop_Loop_Volume)));
    }

    bool Stop_Loop_Volume(int &) const;

    bool Stop_Loop_Volume(Attrib::TAttrib<int> &) const;

    bool Set_Stop_Loop_Volume(const int &);

    // 0x82906ED8
    const float &Stop_Max_FootDrag_Speed() const
    {
        const TypeOf_Stop_Max_FootDrag_Speed *value = static_cast<const TypeOf_Stop_Max_FootDrag_Speed *>(GetAttributePointer(0xB2C81577820408BEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Stop_Max_FootDrag_Speed *>(Attrib::DefaultDataArea(sizeof(TypeOf_Stop_Max_FootDrag_Speed)));
    }

    bool Stop_Max_FootDrag_Speed(float &) const;

    bool Stop_Max_FootDrag_Speed(Attrib::TAttrib<float> &) const;

    bool Set_Stop_Max_FootDrag_Speed(const float &);

    // 0x82906F38
    const float &Stop_Speed_Trim_Value() const
    {
        const TypeOf_Stop_Speed_Trim_Value *value = static_cast<const TypeOf_Stop_Speed_Trim_Value *>(GetAttributePointer(0xE5A6D8AC6EB9B5ABull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_Stop_Speed_Trim_Value *>(Attrib::DefaultDataArea(sizeof(TypeOf_Stop_Speed_Trim_Value)));
    }

    bool Stop_Speed_Trim_Value(float &) const;

    bool Stop_Speed_Trim_Value(Attrib::TAttrib<float> &) const;

    bool Set_Stop_Speed_Trim_Value(const float &);

private:
    static unsigned int GetLayoutSize();

    static const aud_contacts &ConvertFromInstance(const Attrib::Instance &);

    static aud_contacts &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_CONTACTS_H
