// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attrib::Gen::aud_materials: generated accessors for the "aud_materials" attribute class.

#ifndef GENERATED_ATTRIBSYS_CLASSES_AUD_MATERIALS_H
#define GENERATED_ATTRIBSYS_CLASSES_AUD_MATERIALS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "attribsys/runtime/attribsys.h"
#include "audio/materialinfo.h"

namespace Attrib {
namespace Gen {

/// Audio material table: for each audio material (arm, board, head, leg, torso, skin, foot, face
/// and groin hits, bone crack and snap, bush, cardboard, concrete, cotton, curb, denim, dirt,
/// garbage, grass, glass, leaves, paper, plastics, pottery, truck, the wd*, mh*, ms* and cm*
/// materials, ...) its Sk8::Audio::tMaterialInfo, plus a debug material; read by
/// Sk8::Audio::AudioSystem (GetSplicerInfo, GetVolumeMappingKey and HasL4Data, which pick the
/// attribute of an eAudioMaterialTypes) and Sk8::Audio::SFXObj_Contacts::LoadData.
class aud_materials : private Attrib::Instance
{
    typedef Sk8::Audio::tMaterialInfo TypeOf_arm;
    typedef Sk8::Audio::tMaterialInfo TypeOf_board;
    typedef Sk8::Audio::tMaterialInfo TypeOf_bonecrack;
    typedef Sk8::Audio::tMaterialInfo TypeOf_bonesnap;
    typedef Sk8::Audio::tMaterialInfo TypeOf_bush;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cardboard;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cm1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cm2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cm3;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cm6;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cm7;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cm8;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cmd;
    typedef Sk8::Audio::tMaterialInfo TypeOf_complexplastic1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_concrete;
    typedef Sk8::Audio::tMaterialInfo TypeOf_cotton;
    typedef Sk8::Audio::tMaterialInfo TypeOf_curb;
    typedef int TypeOf_Debug_Material;
    typedef Sk8::Audio::tMaterialInfo TypeOf_denim;
    typedef Sk8::Audio::tMaterialInfo TypeOf_dirt;
    typedef Sk8::Audio::tMaterialInfo TypeOf_facehit;
    typedef Sk8::Audio::tMaterialInfo TypeOf_foot;
    typedef Sk8::Audio::tMaterialInfo TypeOf_garbage;
    typedef Sk8::Audio::tMaterialInfo TypeOf_garbageloose;
    typedef Sk8::Audio::tMaterialInfo TypeOf_grass;
    typedef Sk8::Audio::tMaterialInfo TypeOf_groinhit;
    typedef Sk8::Audio::tMaterialInfo TypeOf_head;
    typedef Sk8::Audio::tMaterialInfo TypeOf_largeglass;
    typedef Sk8::Audio::tMaterialInfo TypeOf_leaves;
    typedef Sk8::Audio::tMaterialInfo TypeOf_leg;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mh1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mh2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhr1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhr1_dead;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhr2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhr2_dead;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhr3;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhr4;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhs1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhs2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhs3;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhs3_dead;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mhs4;
    typedef Sk8::Audio::tMaterialInfo TypeOf_msr1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_msr2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mss1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_mss2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_paper;
    typedef Sk8::Audio::tMaterialInfo TypeOf_plastic1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_plastic2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_plastic3;
    typedef Sk8::Audio::tMaterialInfo TypeOf_plastic4;
    typedef Sk8::Audio::tMaterialInfo TypeOf_pottery;
    typedef Sk8::Audio::tMaterialInfo TypeOf_shm;
    typedef Sk8::Audio::tMaterialInfo TypeOf_skin;
    typedef Sk8::Audio::tMaterialInfo TypeOf_smallglass;
    typedef Sk8::Audio::tMaterialInfo TypeOf_torso;
    typedef Sk8::Audio::tMaterialInfo TypeOf_truck;
    typedef Sk8::Audio::tMaterialInfo TypeOf_wd1;
    typedef Sk8::Audio::tMaterialInfo TypeOf_wd2;
    typedef Sk8::Audio::tMaterialInfo TypeOf_wd3;
    typedef Sk8::Audio::tMaterialInfo TypeOf_wd4;

public:
    // 0x828B9918
    static unsigned __int64 ClassKey()
    {
        return 0x8F8328E6F8C55F8Cull;
    }

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    aud_materials(unsigned __int64, unsigned int);

    aud_materials(const Attrib::RefSpec &, unsigned int);

    aud_materials(const Attrib::Instance &);

    // 0x828B98C8
    aud_materials(const Attrib::Collection *collection = NULL, unsigned int msgPort = 0)
        : Attrib::Instance(collection, msgPort)
    {
    }

    // 0x828B9908
    ~aud_materials()
    {
    }

    unsigned __int64 GetClass() const;

    const Attrib::Instance &GetBase() const { return *this; }

    Attrib::Instance &GetBase() { return *this; }

    void Modify(unsigned __int64, unsigned int);

    unsigned __int64 GenerateUniqueKey(const char *) const;

    // 0x828CCCD0
    void Change(unsigned __int64 collectionKey)
    {
        Attrib::Instance::Change(Attrib::FindCollection(ClassKey(), collectionKey));
    }

    void Change(const Attrib::RefSpec &);

    // 0x828B9910
    void Change(const Attrib::Collection *collection)
    {
        Attrib::Instance::Change(collection);
    }

    void ChangeWithDefault(unsigned __int64);

    void ChangeWithDefault(const Attrib::RefSpec &);

    const aud_materials &operator=(const Attrib::Instance &);

    bool operator==(const Attrib::Instance &) const;

    bool operator==(const aud_materials &) const;

    bool operator!=(const Attrib::Instance &) const;

    bool operator!=(const aud_materials &) const;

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

    // 0x828B9938
    const Sk8::Audio::tMaterialInfo &arm() const
    {
        const TypeOf_arm *value = static_cast<const TypeOf_arm *>(GetAttributePointer(0x65AF5100E77A2982ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_arm *>(Attrib::DefaultDataArea(sizeof(TypeOf_arm)));
    }

    bool arm(Sk8::Audio::tMaterialInfo &) const;

    bool arm(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_arm(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9998
    const Sk8::Audio::tMaterialInfo &board() const
    {
        const TypeOf_board *value = static_cast<const TypeOf_board *>(GetAttributePointer(0xF512E3A5DFD6C51Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_board *>(Attrib::DefaultDataArea(sizeof(TypeOf_board)));
    }

    bool board(Sk8::Audio::tMaterialInfo &) const;

    bool board(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_board(const Sk8::Audio::tMaterialInfo &);

    // 0x828B99F8
    const Sk8::Audio::tMaterialInfo &bonecrack() const
    {
        const TypeOf_bonecrack *value = static_cast<const TypeOf_bonecrack *>(GetAttributePointer(0xC54DB3B091215CA0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bonecrack *>(Attrib::DefaultDataArea(sizeof(TypeOf_bonecrack)));
    }

    bool bonecrack(Sk8::Audio::tMaterialInfo &) const;

    bool bonecrack(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_bonecrack(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9A58
    const Sk8::Audio::tMaterialInfo &bonesnap() const
    {
        const TypeOf_bonesnap *value = static_cast<const TypeOf_bonesnap *>(GetAttributePointer(0xF2E9CB8F28FAED2Dull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bonesnap *>(Attrib::DefaultDataArea(sizeof(TypeOf_bonesnap)));
    }

    bool bonesnap(Sk8::Audio::tMaterialInfo &) const;

    bool bonesnap(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_bonesnap(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9AB8
    const Sk8::Audio::tMaterialInfo &bush() const
    {
        const TypeOf_bush *value = static_cast<const TypeOf_bush *>(GetAttributePointer(0x947A2EEC879CF0C4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_bush *>(Attrib::DefaultDataArea(sizeof(TypeOf_bush)));
    }

    bool bush(Sk8::Audio::tMaterialInfo &) const;

    bool bush(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_bush(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9B18
    const Sk8::Audio::tMaterialInfo &cardboard() const
    {
        const TypeOf_cardboard *value = static_cast<const TypeOf_cardboard *>(GetAttributePointer(0x03745EEB6C08A0B7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cardboard *>(Attrib::DefaultDataArea(sizeof(TypeOf_cardboard)));
    }

    bool cardboard(Sk8::Audio::tMaterialInfo &) const;

    bool cardboard(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cardboard(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9B78
    const Sk8::Audio::tMaterialInfo &cm1() const
    {
        const TypeOf_cm1 *value = static_cast<const TypeOf_cm1 *>(GetAttributePointer(0x40013079CC699413ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cm1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_cm1)));
    }

    bool cm1(Sk8::Audio::tMaterialInfo &) const;

    bool cm1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cm1(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9BD8
    const Sk8::Audio::tMaterialInfo &cm2() const
    {
        const TypeOf_cm2 *value = static_cast<const TypeOf_cm2 *>(GetAttributePointer(0x65EC1A7393594FB5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cm2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_cm2)));
    }

    bool cm2(Sk8::Audio::tMaterialInfo &) const;

    bool cm2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cm2(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9C38
    const Sk8::Audio::tMaterialInfo &cm3() const
    {
        const TypeOf_cm3 *value = static_cast<const TypeOf_cm3 *>(GetAttributePointer(0x28D982F053C4F664ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cm3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_cm3)));
    }

    bool cm3(Sk8::Audio::tMaterialInfo &) const;

    bool cm3(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cm3(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9C98
    const Sk8::Audio::tMaterialInfo &cm6() const
    {
        const TypeOf_cm6 *value = static_cast<const TypeOf_cm6 *>(GetAttributePointer(0x2AB975A3AF89A0D3ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cm6 *>(Attrib::DefaultDataArea(sizeof(TypeOf_cm6)));
    }

    bool cm6(Sk8::Audio::tMaterialInfo &) const;

    bool cm6(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cm6(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9CF8
    const Sk8::Audio::tMaterialInfo &cm7() const
    {
        const TypeOf_cm7 *value = static_cast<const TypeOf_cm7 *>(GetAttributePointer(0xB8BFE64262717C53ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cm7 *>(Attrib::DefaultDataArea(sizeof(TypeOf_cm7)));
    }

    bool cm7(Sk8::Audio::tMaterialInfo &) const;

    bool cm7(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cm7(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9D58
    const Sk8::Audio::tMaterialInfo &cm8() const
    {
        const TypeOf_cm8 *value = static_cast<const TypeOf_cm8 *>(GetAttributePointer(0xC5E5BA5ED5028C2Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cm8 *>(Attrib::DefaultDataArea(sizeof(TypeOf_cm8)));
    }

    bool cm8(Sk8::Audio::tMaterialInfo &) const;

    bool cm8(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cm8(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9DB8
    const Sk8::Audio::tMaterialInfo &cmd() const
    {
        const TypeOf_cmd *value = static_cast<const TypeOf_cmd *>(GetAttributePointer(0xCFE8EA396B8A69F6ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cmd *>(Attrib::DefaultDataArea(sizeof(TypeOf_cmd)));
    }

    bool cmd(Sk8::Audio::tMaterialInfo &) const;

    bool cmd(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cmd(const Sk8::Audio::tMaterialInfo &);

    const Sk8::Audio::tMaterialInfo &complexplastic1() const;

    bool complexplastic1(Sk8::Audio::tMaterialInfo &) const;

    bool complexplastic1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_complexplastic1(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9E18
    const Sk8::Audio::tMaterialInfo &concrete() const
    {
        const TypeOf_concrete *value = static_cast<const TypeOf_concrete *>(GetAttributePointer(0x5D01E0FF4F3A217Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_concrete *>(Attrib::DefaultDataArea(sizeof(TypeOf_concrete)));
    }

    bool concrete(Sk8::Audio::tMaterialInfo &) const;

    bool concrete(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_concrete(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9E78
    const Sk8::Audio::tMaterialInfo &cotton() const
    {
        const TypeOf_cotton *value = static_cast<const TypeOf_cotton *>(GetAttributePointer(0xB025A0D5D09BAD53ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_cotton *>(Attrib::DefaultDataArea(sizeof(TypeOf_cotton)));
    }

    bool cotton(Sk8::Audio::tMaterialInfo &) const;

    bool cotton(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_cotton(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9ED8
    const Sk8::Audio::tMaterialInfo &curb() const
    {
        const TypeOf_curb *value = static_cast<const TypeOf_curb *>(GetAttributePointer(0xE72FCF176F40B3D7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_curb *>(Attrib::DefaultDataArea(sizeof(TypeOf_curb)));
    }

    bool curb(Sk8::Audio::tMaterialInfo &) const;

    bool curb(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_curb(const Sk8::Audio::tMaterialInfo &);

    const int &Debug_Material() const;

    bool Debug_Material(int &) const;

    bool Debug_Material(Attrib::TAttrib<int> &) const;

    bool Set_Debug_Material(const int &);

    // 0x828B9F38
    const Sk8::Audio::tMaterialInfo &denim() const
    {
        const TypeOf_denim *value = static_cast<const TypeOf_denim *>(GetAttributePointer(0x66153E29A9E4F5F0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_denim *>(Attrib::DefaultDataArea(sizeof(TypeOf_denim)));
    }

    bool denim(Sk8::Audio::tMaterialInfo &) const;

    bool denim(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_denim(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9F98
    const Sk8::Audio::tMaterialInfo &dirt() const
    {
        const TypeOf_dirt *value = static_cast<const TypeOf_dirt *>(GetAttributePointer(0x54D22F1336F8B796ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_dirt *>(Attrib::DefaultDataArea(sizeof(TypeOf_dirt)));
    }

    bool dirt(Sk8::Audio::tMaterialInfo &) const;

    bool dirt(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_dirt(const Sk8::Audio::tMaterialInfo &);

    // 0x828B9FF8
    const Sk8::Audio::tMaterialInfo &facehit() const
    {
        const TypeOf_facehit *value = static_cast<const TypeOf_facehit *>(GetAttributePointer(0x7410CAC4852F5168ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_facehit *>(Attrib::DefaultDataArea(sizeof(TypeOf_facehit)));
    }

    bool facehit(Sk8::Audio::tMaterialInfo &) const;

    bool facehit(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_facehit(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA058
    const Sk8::Audio::tMaterialInfo &foot() const
    {
        const TypeOf_foot *value = static_cast<const TypeOf_foot *>(GetAttributePointer(0x0DB9BC878EC6B280ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_foot *>(Attrib::DefaultDataArea(sizeof(TypeOf_foot)));
    }

    bool foot(Sk8::Audio::tMaterialInfo &) const;

    bool foot(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_foot(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA0B8
    const Sk8::Audio::tMaterialInfo &garbage() const
    {
        const TypeOf_garbage *value = static_cast<const TypeOf_garbage *>(GetAttributePointer(0xA040D648507ABBDAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_garbage *>(Attrib::DefaultDataArea(sizeof(TypeOf_garbage)));
    }

    bool garbage(Sk8::Audio::tMaterialInfo &) const;

    bool garbage(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_garbage(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA118
    const Sk8::Audio::tMaterialInfo &garbageloose() const
    {
        const TypeOf_garbageloose *value = static_cast<const TypeOf_garbageloose *>(GetAttributePointer(0xEE63147016BB6F27ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_garbageloose *>(Attrib::DefaultDataArea(sizeof(TypeOf_garbageloose)));
    }

    bool garbageloose(Sk8::Audio::tMaterialInfo &) const;

    bool garbageloose(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_garbageloose(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA178
    const Sk8::Audio::tMaterialInfo &grass() const
    {
        const TypeOf_grass *value = static_cast<const TypeOf_grass *>(GetAttributePointer(0x0613243A490D11EAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_grass *>(Attrib::DefaultDataArea(sizeof(TypeOf_grass)));
    }

    bool grass(Sk8::Audio::tMaterialInfo &) const;

    bool grass(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_grass(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA1D8
    const Sk8::Audio::tMaterialInfo &groinhit() const
    {
        const TypeOf_groinhit *value = static_cast<const TypeOf_groinhit *>(GetAttributePointer(0xB0EAA72615F7A092ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_groinhit *>(Attrib::DefaultDataArea(sizeof(TypeOf_groinhit)));
    }

    bool groinhit(Sk8::Audio::tMaterialInfo &) const;

    bool groinhit(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_groinhit(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA238
    const Sk8::Audio::tMaterialInfo &head() const
    {
        const TypeOf_head *value = static_cast<const TypeOf_head *>(GetAttributePointer(0x379CADECE541E342ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_head *>(Attrib::DefaultDataArea(sizeof(TypeOf_head)));
    }

    bool head(Sk8::Audio::tMaterialInfo &) const;

    bool head(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_head(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA298
    const Sk8::Audio::tMaterialInfo &largeglass() const
    {
        const TypeOf_largeglass *value = static_cast<const TypeOf_largeglass *>(GetAttributePointer(0x4CC498927145FA98ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_largeglass *>(Attrib::DefaultDataArea(sizeof(TypeOf_largeglass)));
    }

    bool largeglass(Sk8::Audio::tMaterialInfo &) const;

    bool largeglass(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_largeglass(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA2F8
    const Sk8::Audio::tMaterialInfo &leaves() const
    {
        const TypeOf_leaves *value = static_cast<const TypeOf_leaves *>(GetAttributePointer(0xF002CCA1F7FD6978ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_leaves *>(Attrib::DefaultDataArea(sizeof(TypeOf_leaves)));
    }

    bool leaves(Sk8::Audio::tMaterialInfo &) const;

    bool leaves(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_leaves(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA358
    const Sk8::Audio::tMaterialInfo &leg() const
    {
        const TypeOf_leg *value = static_cast<const TypeOf_leg *>(GetAttributePointer(0xAB73644DAB95C51Aull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_leg *>(Attrib::DefaultDataArea(sizeof(TypeOf_leg)));
    }

    bool leg(Sk8::Audio::tMaterialInfo &) const;

    bool leg(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_leg(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA3B8
    const Sk8::Audio::tMaterialInfo &mh1() const
    {
        const TypeOf_mh1 *value = static_cast<const TypeOf_mh1 *>(GetAttributePointer(0x1FE7FE650E9A17EBull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mh1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mh1)));
    }

    bool mh1(Sk8::Audio::tMaterialInfo &) const;

    bool mh1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mh1(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA418
    const Sk8::Audio::tMaterialInfo &mh2() const
    {
        const TypeOf_mh2 *value = static_cast<const TypeOf_mh2 *>(GetAttributePointer(0xAF0C18B208EE0428ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mh2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mh2)));
    }

    bool mh2(Sk8::Audio::tMaterialInfo &) const;

    bool mh2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mh2(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA478
    const Sk8::Audio::tMaterialInfo &mhr1() const
    {
        const TypeOf_mhr1 *value = static_cast<const TypeOf_mhr1 *>(GetAttributePointer(0xD4EE24B8805776E5ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhr1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhr1)));
    }

    bool mhr1(Sk8::Audio::tMaterialInfo &) const;

    bool mhr1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhr1(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA4D8
    const Sk8::Audio::tMaterialInfo &mhr1_dead() const
    {
        const TypeOf_mhr1_dead *value = static_cast<const TypeOf_mhr1_dead *>(GetAttributePointer(0xCBBE1BF52F483C56ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhr1_dead *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhr1_dead)));
    }

    bool mhr1_dead(Sk8::Audio::tMaterialInfo &) const;

    bool mhr1_dead(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhr1_dead(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA538
    const Sk8::Audio::tMaterialInfo &mhr2() const
    {
        const TypeOf_mhr2 *value = static_cast<const TypeOf_mhr2 *>(GetAttributePointer(0x8AD04921666501BEull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhr2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhr2)));
    }

    bool mhr2(Sk8::Audio::tMaterialInfo &) const;

    bool mhr2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhr2(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA598
    const Sk8::Audio::tMaterialInfo &mhr2_dead() const
    {
        const TypeOf_mhr2_dead *value = static_cast<const TypeOf_mhr2_dead *>(GetAttributePointer(0xA4A9CD59D1A2D524ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhr2_dead *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhr2_dead)));
    }

    bool mhr2_dead(Sk8::Audio::tMaterialInfo &) const;

    bool mhr2_dead(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhr2_dead(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA5F8
    const Sk8::Audio::tMaterialInfo &mhr3() const
    {
        const TypeOf_mhr3 *value = static_cast<const TypeOf_mhr3 *>(GetAttributePointer(0x094AF3355F3A8C81ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhr3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhr3)));
    }

    bool mhr3(Sk8::Audio::tMaterialInfo &) const;

    bool mhr3(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhr3(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA658
    const Sk8::Audio::tMaterialInfo &mhr4() const
    {
        const TypeOf_mhr4 *value = static_cast<const TypeOf_mhr4 *>(GetAttributePointer(0x9F54D7161F677F11ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhr4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhr4)));
    }

    bool mhr4(Sk8::Audio::tMaterialInfo &) const;

    bool mhr4(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhr4(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA6B8
    const Sk8::Audio::tMaterialInfo &mhs1() const
    {
        const TypeOf_mhs1 *value = static_cast<const TypeOf_mhs1 *>(GetAttributePointer(0xC39543FA86FCBA90ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhs1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhs1)));
    }

    bool mhs1(Sk8::Audio::tMaterialInfo &) const;

    bool mhs1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhs1(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA718
    const Sk8::Audio::tMaterialInfo &mhs2() const
    {
        const TypeOf_mhs2 *value = static_cast<const TypeOf_mhs2 *>(GetAttributePointer(0x2FF9496A64781768ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhs2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhs2)));
    }

    bool mhs2(Sk8::Audio::tMaterialInfo &) const;

    bool mhs2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhs2(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA778
    const Sk8::Audio::tMaterialInfo &mhs3() const
    {
        const TypeOf_mhs3 *value = static_cast<const TypeOf_mhs3 *>(GetAttributePointer(0x0AEAEE90BBD305CAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhs3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhs3)));
    }

    bool mhs3(Sk8::Audio::tMaterialInfo &) const;

    bool mhs3(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhs3(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA7D8
    const Sk8::Audio::tMaterialInfo &mhs3_dead() const
    {
        const TypeOf_mhs3_dead *value = static_cast<const TypeOf_mhs3_dead *>(GetAttributePointer(0x7272BB1150D06316ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhs3_dead *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhs3_dead)));
    }

    bool mhs3_dead(Sk8::Audio::tMaterialInfo &) const;

    bool mhs3_dead(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhs3_dead(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA838
    const Sk8::Audio::tMaterialInfo &mhs4() const
    {
        const TypeOf_mhs4 *value = static_cast<const TypeOf_mhs4 *>(GetAttributePointer(0x6F33DBEB4437B2FAull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mhs4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mhs4)));
    }

    bool mhs4(Sk8::Audio::tMaterialInfo &) const;

    bool mhs4(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mhs4(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA898
    const Sk8::Audio::tMaterialInfo &msr1() const
    {
        const TypeOf_msr1 *value = static_cast<const TypeOf_msr1 *>(GetAttributePointer(0xE1F22E6476477C4Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_msr1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_msr1)));
    }

    bool msr1(Sk8::Audio::tMaterialInfo &) const;

    bool msr1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_msr1(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA8F8
    const Sk8::Audio::tMaterialInfo &msr2() const
    {
        const TypeOf_msr2 *value = static_cast<const TypeOf_msr2 *>(GetAttributePointer(0x5166FA014AEB8B02ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_msr2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_msr2)));
    }

    bool msr2(Sk8::Audio::tMaterialInfo &) const;

    bool msr2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_msr2(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA958
    const Sk8::Audio::tMaterialInfo &mss1() const
    {
        const TypeOf_mss1 *value = static_cast<const TypeOf_mss1 *>(GetAttributePointer(0x6F26D58CE706C7A4ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mss1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mss1)));
    }

    bool mss1(Sk8::Audio::tMaterialInfo &) const;

    bool mss1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mss1(const Sk8::Audio::tMaterialInfo &);

    // 0x828BA9B8
    const Sk8::Audio::tMaterialInfo &mss2() const
    {
        const TypeOf_mss2 *value = static_cast<const TypeOf_mss2 *>(GetAttributePointer(0x1219F700E6A97A23ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_mss2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_mss2)));
    }

    bool mss2(Sk8::Audio::tMaterialInfo &) const;

    bool mss2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_mss2(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAA18
    const Sk8::Audio::tMaterialInfo &paper() const
    {
        const TypeOf_paper *value = static_cast<const TypeOf_paper *>(GetAttributePointer(0x45EF058BC984C7E8ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_paper *>(Attrib::DefaultDataArea(sizeof(TypeOf_paper)));
    }

    bool paper(Sk8::Audio::tMaterialInfo &) const;

    bool paper(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_paper(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAA78
    const Sk8::Audio::tMaterialInfo &plastic1() const
    {
        const TypeOf_plastic1 *value = static_cast<const TypeOf_plastic1 *>(GetAttributePointer(0xE5615EDEC4FDFC60ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_plastic1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_plastic1)));
    }

    bool plastic1(Sk8::Audio::tMaterialInfo &) const;

    bool plastic1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_plastic1(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAAD8
    const Sk8::Audio::tMaterialInfo &plastic2() const
    {
        const TypeOf_plastic2 *value = static_cast<const TypeOf_plastic2 *>(GetAttributePointer(0xDC0812B3C5C1DF89ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_plastic2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_plastic2)));
    }

    bool plastic2(Sk8::Audio::tMaterialInfo &) const;

    bool plastic2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_plastic2(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAB38
    const Sk8::Audio::tMaterialInfo &plastic3() const
    {
        const TypeOf_plastic3 *value = static_cast<const TypeOf_plastic3 *>(GetAttributePointer(0xD770DCEC5AEDD1DDull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_plastic3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_plastic3)));
    }

    bool plastic3(Sk8::Audio::tMaterialInfo &) const;

    bool plastic3(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_plastic3(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAB98
    const Sk8::Audio::tMaterialInfo &plastic4() const
    {
        const TypeOf_plastic4 *value = static_cast<const TypeOf_plastic4 *>(GetAttributePointer(0x962F9E4CE777EE90ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_plastic4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_plastic4)));
    }

    bool plastic4(Sk8::Audio::tMaterialInfo &) const;

    bool plastic4(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_plastic4(const Sk8::Audio::tMaterialInfo &);

    // 0x828BABF8
    const Sk8::Audio::tMaterialInfo &pottery() const
    {
        const TypeOf_pottery *value = static_cast<const TypeOf_pottery *>(GetAttributePointer(0xC5C3FCD994414A11ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_pottery *>(Attrib::DefaultDataArea(sizeof(TypeOf_pottery)));
    }

    bool pottery(Sk8::Audio::tMaterialInfo &) const;

    bool pottery(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_pottery(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAC58
    const Sk8::Audio::tMaterialInfo &shm() const
    {
        const TypeOf_shm *value = static_cast<const TypeOf_shm *>(GetAttributePointer(0x421497CC9E325462ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_shm *>(Attrib::DefaultDataArea(sizeof(TypeOf_shm)));
    }

    bool shm(Sk8::Audio::tMaterialInfo &) const;

    bool shm(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_shm(const Sk8::Audio::tMaterialInfo &);

    // 0x828BACB8
    const Sk8::Audio::tMaterialInfo &skin() const
    {
        const TypeOf_skin *value = static_cast<const TypeOf_skin *>(GetAttributePointer(0xD2E3F99A952DC96Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_skin *>(Attrib::DefaultDataArea(sizeof(TypeOf_skin)));
    }

    bool skin(Sk8::Audio::tMaterialInfo &) const;

    bool skin(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_skin(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAD18
    const Sk8::Audio::tMaterialInfo &smallglass() const
    {
        const TypeOf_smallglass *value = static_cast<const TypeOf_smallglass *>(GetAttributePointer(0xDF29F0618431AB7Cull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_smallglass *>(Attrib::DefaultDataArea(sizeof(TypeOf_smallglass)));
    }

    bool smallglass(Sk8::Audio::tMaterialInfo &) const;

    bool smallglass(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_smallglass(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAD78
    const Sk8::Audio::tMaterialInfo &torso() const
    {
        const TypeOf_torso *value = static_cast<const TypeOf_torso *>(GetAttributePointer(0xFC139EC967F75F74ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_torso *>(Attrib::DefaultDataArea(sizeof(TypeOf_torso)));
    }

    bool torso(Sk8::Audio::tMaterialInfo &) const;

    bool torso(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_torso(const Sk8::Audio::tMaterialInfo &);

    // 0x828BADD8
    const Sk8::Audio::tMaterialInfo &truck() const
    {
        const TypeOf_truck *value = static_cast<const TypeOf_truck *>(GetAttributePointer(0x27CDE290C32867A9ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_truck *>(Attrib::DefaultDataArea(sizeof(TypeOf_truck)));
    }

    bool truck(Sk8::Audio::tMaterialInfo &) const;

    bool truck(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_truck(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAE38
    const Sk8::Audio::tMaterialInfo &wd1() const
    {
        const TypeOf_wd1 *value = static_cast<const TypeOf_wd1 *>(GetAttributePointer(0x487CB57EE553D1A0ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_wd1 *>(Attrib::DefaultDataArea(sizeof(TypeOf_wd1)));
    }

    bool wd1(Sk8::Audio::tMaterialInfo &) const;

    bool wd1(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_wd1(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAE98
    const Sk8::Audio::tMaterialInfo &wd2() const
    {
        const TypeOf_wd2 *value = static_cast<const TypeOf_wd2 *>(GetAttributePointer(0x1E5DD15CD3A26F70ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_wd2 *>(Attrib::DefaultDataArea(sizeof(TypeOf_wd2)));
    }

    bool wd2(Sk8::Audio::tMaterialInfo &) const;

    bool wd2(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_wd2(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAEF8
    const Sk8::Audio::tMaterialInfo &wd3() const
    {
        const TypeOf_wd3 *value = static_cast<const TypeOf_wd3 *>(GetAttributePointer(0xA291AEFC72CDA50Bull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_wd3 *>(Attrib::DefaultDataArea(sizeof(TypeOf_wd3)));
    }

    bool wd3(Sk8::Audio::tMaterialInfo &) const;

    bool wd3(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_wd3(const Sk8::Audio::tMaterialInfo &);

    // 0x828BAF58
    const Sk8::Audio::tMaterialInfo &wd4() const
    {
        const TypeOf_wd4 *value = static_cast<const TypeOf_wd4 *>(GetAttributePointer(0x002D442ED88B18F7ull, 0));
        if (value != NULL)
            return *value;
        return *static_cast<const TypeOf_wd4 *>(Attrib::DefaultDataArea(sizeof(TypeOf_wd4)));
    }

    bool wd4(Sk8::Audio::tMaterialInfo &) const;

    bool wd4(Attrib::TAttrib<Sk8::Audio::tMaterialInfo> &) const;

    bool Set_wd4(const Sk8::Audio::tMaterialInfo &);

private:
    static unsigned int GetLayoutSize();

    static const aud_materials &ConvertFromInstance(const Attrib::Instance &);

    static aud_materials &ConvertFromInstance(Attrib::Instance &);
};

} // namespace Gen
} // namespace Attrib

#endif // GENERATED_ATTRIBSYS_CLASSES_AUD_MATERIALS_H
