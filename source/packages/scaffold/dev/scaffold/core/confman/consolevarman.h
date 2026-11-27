// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The console variable manager (cVarMan) and its tree of variable sections (cVarSection).

#ifndef SCAFFOLD_CORE_CONFMAN_CONSOLEVARMAN_H
#define SCAFFOLD_CORE_CONFMAN_CONSOLEVARMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "consolevar.h"
#include "xcore/impl/memory.h"

class cVarSection;
struct tVarBool;
struct tVarByte;
struct tVarByte4;
struct tVarCallback;
struct tVarEnum;
struct tVarFloat;
struct tVarInt;
struct tVarLabel;
struct tVarRgba;
struct tVarVector2;
struct tVarVector3;
struct tVarVector4;

/// The console variable manager: owns the root section ("/") of the tree of console variable
/// sections, links the static console variable references (cVarRef) to their variables, and
/// gets or sets a variable by section path and name, creating what does not exist yet.
class cVarMan
{
    static cVarMan *mInstance;
    cVarSection *mRootSection;

public:
    cVarMan();

    virtual ~cVarMan();

    void Init();

    void Purge();

    // 0x830A1F28
    cVarSection *GetRootSection()
    {
        return mRootSection;
    }

    tVarByte *GetByteRef(const char *section, const char *label, const char *title, unsigned char def, void (*update)());

    void SetByte(const char *section, const char *label, unsigned char value);

    tVarBool *GetBoolRef(const char *section, const char *label, const char *title, bool def, void (*update)());

    void SetBool(const char *section, const char *label, bool value);

    tVarInt *GetIntRef(const char *section, const char *label, const char *title, int def, int minv, int maxv, void (*update)());

    void SetInt(const char *section, const char *label, int value);

    tVarByte4 *GetByte4Ref(const char *section, const char *label, const char *title, unsigned int def, void (*update)());

    void SetByte4(const char *section, const char *label, unsigned int value);

    tVarFloat *GetFloatRef(const char *section, const char *label, const char *title, float def, float minv, float maxv, void (*update)());

    void SetFloat(const char *section, const char *label, float value);

    tVarRgba *GetRgbaRef(const char *section, const char *label, const char *title, const rw::RGBA &def, void (*update)());

    void SetRgba(const char *section, const char *label, const rw::RGBA &value);

    tVarEnum *GetEnumRef(const char *section, const char *label, const char *title, int def, const char *values, void (*update)());

    void SetEnum(const char *section, const char *label, int value);

    tVarVector2 *GetVector2Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector2 &def, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)());

    void SetVector2(const char *section, const char *label, const rw::math::vpu::Vector2 &value);

    tVarVector3 *GetVector3Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector3 &def, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)());

    void SetVector3(const char *section, const char *label, const rw::math::vpu::Vector3 &value);

    tVarVector4 *GetVector4Ref(const char *section, const char *label, const char *title, const rw::math::vpu::Vector4 &def, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)());

    void SetVector4(const char *section, const char *label, const rw::math::vpu::Vector4 &value);

    tVarCallback *GetCallbackRef(const char *section, const char *label, const char *title, void (*fn)(void *), void (*update)());

    void SetCallback(const char *section, const char *label, void (*value)(void *));

private:
    cVarSection *FindSection(const char *section);
};

/// A named section of console variables: holds its variables (sorted by title) and its child
/// sections (sorted by name), both as singly linked lists. Sections are found or created by
/// underscore-separated paths and are never freed.
class cVarSection
{
    friend class cVarMan;   // cVarMan::FindSection looks paths up with FindSection

    cVarSection *mParent;
    cVarSection *mNext;
    tVarLabel *mLabels;
    cVarSection *mSections;
    char mName[128];

public:
    cVarSection(const char *name, cVarSection *parent);

    cVarSection(cVarSection *parent);

    virtual ~cVarSection();

    // 0x830A1F38
    tVarLabel *GetFirstLabel()
    {
        return mLabels;
    }

    // 0x830A1F48
    tVarLabel *GetNextLabel(tVarLabel *l)
    {
        return l->mNext;
    }

    // 0x830A1F58
    bool HasLabels() const
    {
        return mLabels != 0;
    }

    // 0x830A1F78
    bool HasSections() const
    {
        return mSections != 0;
    }

    // 0x830A1F98
    cVarSection *GetFirstSection()
    {
        return mSections;
    }

    // 0x830A1FA8
    cVarSection *GetNextSection(cVarSection *p)
    {
        return p->mNext;
    }

    tVarByte *GetByteRef(const char *label, const char *title, unsigned char def, void (*update)());

    void SetByte(const char *label, unsigned char value);

    tVarBool *GetBoolRef(const char *label, const char *title, bool def, void (*update)());

    void SetBool(const char *label, bool value);

    tVarInt *GetIntRef(const char *label, const char *title, int def, int minv, int maxv, void (*update)());

    void SetInt(const char *label, int value);

    tVarByte4 *GetByte4Ref(const char *label, const char *title, unsigned int def, void (*update)());

    void SetByte4(const char *label, unsigned int value);

    tVarFloat *GetFloatRef(const char *label, const char *title, float def, float minv, float maxv, void (*update)());

    void SetFloat(const char *label, float value);

    tVarRgba *GetRgbaRef(const char *label, const char *title, const rw::RGBA &def, void (*update)());

    void SetRgba(const char *label, const rw::RGBA &value);

    tVarEnum *GetEnumRef(const char *label, const char *title, int def, const char *values, void (*update)());

    void SetEnum(const char *label, int value);

    tVarVector2 *GetVector2Ref(const char *label, const char *title, const rw::math::vpu::Vector2 &def, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)());

    void SetVector2(const char *label, const rw::math::vpu::Vector2 &value);

    tVarVector3 *GetVector3Ref(const char *label, const char *title, const rw::math::vpu::Vector3 &def, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)());

    void SetVector3(const char *label, const rw::math::vpu::Vector3 &value);

    tVarVector4 *GetVector4Ref(const char *label, const char *title, const rw::math::vpu::Vector4 &def, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)());

    void SetVector4(const char *label, const rw::math::vpu::Vector4 &value);

    tVarCallback *GetCallbackRef(const char *label, const char *title, void (*fn)(void *), void (*update)());

    void SetCallback(const char *label, void (*value)(void *));

    cVarSection *GetParent();

    // 0x830A1FB8
    const char *GetName()
    {
        return mName;
    }

private:
    cVarSection *FindSection(const char *section);

    cVarSection *_FindSection(const char *section);

    cVarSection *CreateSection(const char *section);

    void AddSortedSection(cVarSection *p);

    void AddSortedLabel(tVarLabel *p);

    tVarLabel *FindLabel(const char *label);

    tVarByte *CreateByteRef(const char *label, const char *title, unsigned char def, void (*update)());

    tVarBool *CreateBoolRef(const char *label, const char *title, bool def, void (*update)());

    tVarInt *CreateIntRef(const char *label, const char *title, int def, int minv, int maxv, void (*update)());

    tVarByte4 *CreateByte4Ref(const char *label, const char *title, unsigned int def, void (*update)());

    tVarFloat *CreateFloatRef(const char *label, const char *title, float def, float minv, float maxv, void (*update)());

    tVarRgba *CreateRgbaRef(const char *label, const char *title, const rw::RGBA &def, void (*update)());

    tVarEnum *CreateEnumRef(const char *label, const char *title, int def, const char *values, void (*update)());

    tVarVector2 *CreateVector2Ref(const char *label, const char *title, const rw::math::vpu::Vector2 &def, const rw::math::vpu::Vector2 &minv, const rw::math::vpu::Vector2 &maxv, void (*update)());

    tVarVector3 *CreateVector3Ref(const char *label, const char *title, const rw::math::vpu::Vector3 &def, const rw::math::vpu::Vector3 &minv, const rw::math::vpu::Vector3 &maxv, void (*update)());

    tVarVector4 *CreateVector4Ref(const char *label, const char *title, const rw::math::vpu::Vector4 &def, const rw::math::vpu::Vector4 &minv, const rw::math::vpu::Vector4 &maxv, void (*update)());

    tVarCallback *CreateCallbackRef(const char *label, const char *title, void (*fn)(void *), void (*update)());
};

// The game memory categories defined in consolevarman.cpp (memcategories.h declares all 48).
extern const xcore::MemCategoryID kMemCategory_CharMarquee;
extern const xcore::MemCategoryID kMemCategory_CharLW;
extern const xcore::MemCategoryID kMemCategory_CharVehicle;
extern const xcore::MemCategoryID kMemCategory_CharCAC;
extern const xcore::MemCategoryID kMemCategory_FE;
extern const xcore::MemCategoryID kMemCategory_LivingWorld;
extern const xcore::MemCategoryID kMemCategory_Online;
extern const xcore::MemCategoryID kMemCategory_WorldStream;
extern const xcore::MemCategoryID kMemCategory_Singleton;
extern const xcore::MemCategoryID kMemCategory_Challenge;
extern const xcore::MemCategoryID kMemCategory_StateGraph;
extern const xcore::MemCategoryID kMemCategory_Anim;
extern const xcore::MemCategoryID kMemCategory_Sim;
extern const xcore::MemCategoryID kMemCategory_AI;
extern const xcore::MemCategoryID kMemCategory_Physics;
extern const xcore::MemCategoryID kMemCategory_ICE;
extern const xcore::MemCategoryID kMemCategory_Scene;
extern const xcore::MemCategoryID kMemCategory_Default;
extern const xcore::MemCategoryID kMemCategory_Asset;
extern const xcore::MemCategoryID kMemCategory_GTexPack;
extern const xcore::MemCategoryID kMemCategory_Particles;
extern const xcore::MemCategoryID kMemCategory_PostFX;
extern const xcore::MemCategoryID kMemCategory_RecEffects;
extern const xcore::MemCategoryID kMemCategory_Render;
extern const xcore::MemCategoryID kMemCategory_Shadow;
extern const xcore::MemCategoryID kMemCategory_CharUnknown;
extern const xcore::MemCategoryID kMemCategory_Recipe;
extern const xcore::MemCategoryID kMemCategory_Camera;
extern const xcore::MemCategoryID kMemCategory_CAC;
extern const xcore::MemCategoryID kMemCategory_DataMan;
extern const xcore::MemCategoryID kMemCategory_BE;
extern const xcore::MemCategoryID kMemCategory_Attrib;
extern const xcore::MemCategoryID kMemCategory_BigFile;
extern const xcore::MemCategoryID kMemCategory_GameTalk;
extern const xcore::MemCategoryID kMemCategory_JobManager;
extern const xcore::MemCategoryID kMemCategory_Juice;
extern const xcore::MemCategoryID kMemCategory_Audio;
extern const xcore::MemCategoryID kMemCategory_AssMan;
extern const xcore::MemCategoryID kMemCategory_Localizer;
extern const xcore::MemCategoryID kMemCategory_Memcard;
extern const xcore::MemCategoryID kMemCategory_MoviePlayer;
extern const xcore::MemCategoryID kMemCategory_NonLocal;
extern const xcore::MemCategoryID kMemCategory_Scope;
extern const xcore::MemCategoryID kMemCategory_SmallBlock;

#endif // SCAFFOLD_CORE_CONFMAN_CONSOLEVARMAN_H
