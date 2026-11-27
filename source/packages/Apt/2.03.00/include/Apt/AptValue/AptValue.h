// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValue: the base of every ActionScript value and object in Apt (reference counted or
/// garbage collected, typed by its virtual function table index).

// AptVirtualFunctionTable_Indices is defined below and AptUserFunctions in apt.h (both came from the
// former global PDB type header, whose include these lines replace; they stay outside the include
// guard as it did). This header does not include fe/apt/aptintegration.h, which leads back here
// through fe/fe_thumbnail.h.
#include <xtl.h>  // PSTR
#include "apt.h"  // AptAnalogStickInfo, AptInputState
#include "aptinputkeycode.h"  // AptInputType, AptInputType_LeftAnalogStick, AptInputType_RightAnalogStick
struct AptInitParmsT;

#ifndef APTVALUE_APTVALUE_H
#define APTVALUE_APTVALUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "aptdefine.h"
#include "aptstring/eastring.h"

class AptArray;
class AptBoolean;
class AptCIH;
class AptDate;
class AptFloat;
class AptGlobal;
class AptInteger;
class AptKey;
class AptLoadVars;
class AptLookup;
class AptMathObj;
class AptMouse;
class AptMovieClip;
class AptNativeFunction;
class AptNativeHash;
class AptObject;
class AptPrototype;
class AptRegister;
class AptScriptColour;
class AptScriptFunctionBase;
class AptSound;
class AptStage;
class AptString;
class AptTextFormat;
class AptXml;
class AptXmlAttributes;
class AptXmlNode;

/// The game's Apt callbacks (memory, asserts, rendering, loading); defined by the game in
/// fe/apt/aptintegration.cpp.
extern AptUserFunctions gAptFuncs;

#ifndef APT_ASSERT
/// Apt's assert: reports a false expression, spelled as written, through the game's assert
/// callback with this file and line.
#define APT_ASSERT(expr) \
    { \
        if (!(expr)) \
            gAptFuncs.pfnAssertFail(#expr, __FILE__, __LINE__); \
    }
#endif

/// Apt (EA Flash UI library) types.
enum AptVirtualFunctionTable_Indices
{
    AptVFT_xxx = 0,
    AptVFT_StringValue = 1,
    AptVFT_Property = 2,
    AptVFT_None = 3,
    AptVFT_Register = 4,
    AptVFT_Boolean = 5,
    AptVFT_Float = 6,
    AptVFT_Integer = 7,
    AptVFT_Lookup = 8,
    AptVFT_NativeFunction = 9,
    AptVFT_FrameStack = 10,
    AptVFT_Extern = 11,
    AptVFT_CharacterInstHandle = 12,
    AptVFT_Sound = 13,
    AptVFT_Array = 14,
    AptVFT_Math = 15,
    AptVFT_Key = 16,
    AptVFT_Global = 17,
    AptVFT_ScriptColour = 18,
    AptVFT_Object = 19,
    AptVFT_Prototype = 20,
    AptVFT_Date = 21,
    AptVFT_MovieClip = 22,
    AptVFT_Mouse = 23,
    AptVFT_XmlNode = 24,
    AptVFT_Xml = 25,
    AptVFT_XmlAttributes = 26,
    AptVFT_LoadVars = 27,
    AptVFT_TextFormat = 28,
    AptVFT_Extension = 29,
    AptVFT_GlobalExtension = 30,
    AptVFT_Stage = 31,
    AptVFT_Error = 32,
    AptVFT_StringObject = 33,
    AptVFT_ScriptFunction1 = 34,
    AptVFT_ScriptFunction2 = 35,
    AptVFT_ScriptFunctionByteCodeBlock = 36,
    AptVFT_CIHNone = 37,
    AptVFT_NumVFTs = 38,
};

/**
  \brief The base of every ActionScript value: a reference count or garbage collection root
  count, the value's type (its virtual function table index) and, for the simple types, the
  value itself (mnValueData).
*/
class AptValue
{
public:
    enum CIH_ONLY
    {
        CO_CIH = 0,
    };

APT_ACCESS_INTERNAL:
    static void (*sReferenceRegistrationCb)(const AptValue *, AptValue *&, const char *, int);
    static const unsigned int MAX_REFCOUNT = 0xfff;
    static const unsigned int MAX_GCROOT = 0x3f;
    // The flags and counts share their word with mnValueData (AptValue is 8 bytes: the vtable
    // pointer and this word).
    union
    {
        struct
        {
            unsigned int mbIsAllocated : 1;
            unsigned int mbHasRegisterReferenceMark : 1;
            unsigned int mbIsInDeferredVector : 1;
            unsigned int mbDestroyedGC : 1;
            unsigned int mbIsDefined : 1;
            unsigned int mbAllowsDelayedDeletion : 1;
            unsigned int mnReferenceCount : 12;
            unsigned int mnGCRootCount : 6;
            unsigned int mnMaxRefCountHit : 1;
            AptVirtualFunctionTable_Indices meValueType : 7;
        } mValueBitfield;
        unsigned int mnValueData;
    };
private:
    static bool sbSuspendRefcountDeletions;
    friend class AptGC;     // the collector suspends reference count deletions (Apt 3.02.02)
public:
    void toString(EAStringC &) const;

    void toString(char *) const;

    int toInteger() const;

    float toFloat() const;

    bool toBool() const;

    const EAStringC *Get_ToString(EAStringC &);

    void Append_ToString(EAStringC &) const;

    virtual void AddRef();

    virtual void Release();

    // 0x839E2268
    unsigned int getRefCount() const
    {
        return mValueBitfield.mnReferenceCount;
    }

    /// \return  The value's type.
    // 0x83831170
    AptVirtualFunctionTable_Indices getVtblIndex() const
    {
        return mValueBitfield.meValueType;
    }

    /// \return  Whether the value is defined (false: undefined).
    // 0x838311F8
    bool getIsDefined() const
    {
        return mValueBitfield.mbIsDefined != 0;
    }

    /// \return  Whether the garbage collector has marked the value as referenced.
    // 0x839E2278
    bool getGCMark() const
    {
        return mValueBitfield.mbHasRegisterReferenceMark != 0;
    }

    /// \return  The garbage collection root count.
    // 0x839E2288
    unsigned int getGCRoot() const
    {
        return mValueBitfield.mnGCRootCount;
    }

    /// \return  Whether the reference count once reached MAX_REFCOUNT.
    // 0x839E2298
    bool GetMaxRefCountHit() const
    {
        return mValueBitfield.mnMaxRefCountHit != 0;
    }

    // 0x839E22A8
    void SetMaxRefCountHit(bool bFlag)
    {
        mValueBitfield.mnMaxRefCountHit = bFlag ? 1 : 0;
    }

    /// \return  Whether the value is on the deferred release vector.
    // 0x839E22C8
    bool IsReleaseAtEnd() const
    {
        return mValueBitfield.mbIsInDeferredVector != 0;
    }

    void setRefCount(unsigned int);

    void setVtblIndex(AptVirtualFunctionTable_Indices);

    void setIsDefined(bool);

    void setGCMark(bool);

    void setGCRoot(unsigned int);

    void SetReleaseAtEnd();

    void ClearReleaseAtEnd();

    void incGCRoot();

    void decGCRoot();

    AptLookup *c_lookup() const;

    AptInteger *c_integer() const;

    AptRegister *c_register() const;

    AptFloat *c_float() const;

    AptString *c_string() const;

    AptBoolean *c_boolean() const;

    AptScriptFunctionBase *c_scriptfunction() const;

    AptNativeFunction *c_nativefunction() const;

    AptCIH *c_cih(bool bUndefOK = false) const;     // default as Apt 3.02.02 (the callers pass false)

    AptArray *c_array() const;

    AptSound *c_sound() const;

    AptKey *c_key() const;

    AptMouse *c_mouse() const;

    AptGlobal *c_global() const;

    AptMathObj *c_math() const;

    AptScriptColour *c_scriptcolour() const;

    AptObject *c_object() const;

    AptPrototype *c_prototype() const;

    AptDate *c_date() const;

    AptTextFormat *c_textformat() const;

    AptMovieClip *c_movieClip() const;

    AptXmlNode *c_xmlnode() const;

    AptXml *c_xml() const;

    AptXmlAttributes *c_xmlattributes() const;

    AptLoadVars *c_loadvars() const;

    AptStage *c_stage() const;

    // The type tests below assert on a NULL value; the #line directives put each assert on the
    // line the shipped header has it on.

    // 0x839E22D8
    bool isXmlNode() const
    {
#line 281
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_XmlNode;
    }

    // 0x839E2348
    bool isXml() const
    {
#line 286
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Xml;
    }

    // 0x839E23B8
    bool isXmlAttributes() const
    {
#line 291
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_XmlAttributes;
    }

    bool isLoadVars() const;

    // 0x839E2428
    bool isNone() const
    {
#line 301
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_None;
    }

    // 0x83831188
    bool isUndefined() const
    {
#line 306
        APT_ASSERT(this);
        return !getIsDefined();
    }

    // 0x839E2498
    bool isLookup() const
    {
#line 311
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Lookup && !isUndefined();
    }

    /// \return  Whether the value is a defined string (a string value or a String object).
    // 0x83831270
    bool isString() const
    {
#line 316
        APT_ASSERT(this);
        const AptVirtualFunctionTable_Indices t = getVtblIndex();
        return (t == AptVFT_StringValue || t == AptVFT_StringObject) && !isUndefined();
    }

    // 0x838313B0
    bool isBoolean() const
    {
#line 322
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Boolean && !isUndefined();
    }

    // 0x838310D8
    bool isInteger() const
    {
#line 327
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Integer && !isUndefined();
    }

    // 0x839E2520
    bool isRegister() const
    {
#line 332
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Register && !isUndefined();
    }

    // 0x83831318
    bool isFloat() const
    {
#line 337
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Float && !isUndefined();
    }

    // 0x839E25A8
    bool isNativeFunction() const
    {
#line 342
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_NativeFunction && !isUndefined();
    }

    /// \return  Whether the value is a defined script function (any of the three kinds).
    // 0x839E2630
    bool isScriptFunction() const
    {
#line 347
        APT_ASSERT(this);
        const AptVirtualFunctionTable_Indices eType = getVtblIndex();
        return eType >= AptVFT_ScriptFunction1 && eType <= AptVFT_ScriptFunctionByteCodeBlock && !isUndefined();
    }

    // 0x839E26C0
    bool isExtern() const
    {
#line 353
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Extern && !isUndefined();
    }

    bool isFrameStack() const;

    // 0x839E2748
    bool isArray() const
    {
#line 363
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Array && !isUndefined();
    }

    bool isSound() const;

    // 0x839E27D0
    bool isKey() const
    {
#line 373
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Key && !isUndefined();
    }

    bool isMouse() const;

    // 0x839E2858
    bool isMath() const
    {
#line 383
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Math && !isUndefined();
    }

    bool isScriptColour() const;

    /**
      \brief Whether the value is a character instance handle.
      \param bUndefOK  Whether an undefined handle counts too.
      \return         True for a (defined, or bUndefOK) handle and for the CIH none value.
    */
    // 0x839E28E0
    // the binary's assert text "pTarget->isCIH()" shows the default (Apt 3.02.02 too)
    bool isCIH(bool bUndefOK = false) const
    {
#line 393
        APT_ASSERT(this);
        const AptVirtualFunctionTable_Indices eType = getVtblIndex();
        return (eType == AptVFT_CharacterInstHandle && (bUndefOK || !isUndefined())) || eType == AptVFT_CIHNone;
    }

    // 0x839E2990
    bool isObject() const
    {
#line 399
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Object && !isUndefined();
    }

    // 0x839E2A18
    bool isPrototype() const
    {
#line 404
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Prototype && !isUndefined();
    }

    // 0x839E2AA0
    bool isDate() const
    {
#line 409
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Date && !isUndefined();
    }

    // 0x839E2B28
    bool isTextFormat() const
    {
#line 414
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_TextFormat && !isUndefined();
    }

    // 0x839E2BB0
    bool isMovieClip() const
    {
#line 419
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_MovieClip && !isUndefined();
    }

    // 0x839E2C38
    bool isStage() const
    {
#line 424
        APT_ASSERT(this);
        return getVtblIndex() == AptVFT_Stage && !isUndefined();
    }

    void dumpToString(EAStringC &);

    // Members below are for Apt itself: public in the library, protected for the game.
APT_ACCESS_INTERNAL:
    /// \return  The value's native hash (none here; hashed types override this).
    // 0x839E2D48
    virtual AptNativeHash *GetNativeHashVirtual()
    {
        return NULL;
    }

    // 0x839E2D50
    virtual bool ContainsNativeHashVirtual() const
    {
        return false;
    }

    // 0x83830EF0 (game copy), 0x839E2D58
    virtual bool GetHasClass() const
    {
        return false;
    }

    // 0x83830F00 (game copy), 0x839E2D60
    virtual void SetHasClass(int)
    {
    }

    void SetDestroyedGC();

    void ClearDestroyedGC();

    /// \return  Whether DestroyGCPointers has run (the destructor asserts it).
    // 0x839E2CC0
    bool IsDestroyedGC() const
    {
        return mValueBitfield.mbDestroyedGC != 0;
    }

    bool CanCreateScriptObject() const;

    AptValue *findChild(const EAStringC *, AptValue *);

    // 0x839E2CD0
    virtual AptValue *objectMemberLookup(AptValue *const, const EAStringC *const) const
    {
        return NULL;
    }

    // 0x839E2CD8
    virtual bool objectMemberSet(AptValue *const, const EAStringC *const, AptValue *const)
    {
        return false;
    }

    int isMCInParentChain() const;

    EAStringC urlEncode();

    EAStringC urlEncodeCustomRender();

    void SetAllowDelayedDeletion(bool);

    /// \return  Whether a release may put the value on the deferred vector instead of deleting it.
    // 0x839E2CE0
    bool GetAllowDelayedDeletion()
    {
        return mValueBitfield.mbAllowsDelayedDeletion != 0;
    }

    /// Deletes the value; pooled types override it to recycle themselves.
    // 0x83830F10 (game copy), 0x839E2D68
    virtual void DeleteThis()
    {
        delete this;
    }

    /// Called before DestroyGCPointers when the value is force-deleted.
    // 0x83830F78 (game copy), 0x839E2CF0
    virtual void PreDestroy()
    {
    }

    /// Releases what the value points at before it is deleted; here it only records that this ran.
    // 0x839F2BF0
    virtual void DestroyGCPointers()
    {
        SetDestroyedGC();
    }

    /// Deletes the value, releasing what it points at first.
    // 0x83830F80 (game copy), 0x839E2D88
    virtual void ForceDelete()
    {
        PreDestroy();
        DestroyGCPointers();
        delete this;
    }

    int IncrementAptValue();

    int DecrementAptValue();

    virtual bool IsGarbageCollected() const = 0;

    virtual void RegisterReferences() = 0;

    /// \return  An id unique within a memory dump: the value's address.
    // 0x839E2CF8
    unsigned int GetUniqueID() const
    {
        return (unsigned int)this;
    }

protected:
    AptValue(AptVirtualFunctionTable_Indices, const AptValue::CIH_ONLY);

    AptValue(AptVirtualFunctionTable_Indices);

    // 0x839E2D00
    virtual ~AptValue()
    {
#line 607
        APT_ASSERT(IsDestroyedGC() == true);
    }
};

/// The base of the garbage-collected values (objects, arrays, functions, movie clips).
class AptValueGC : public AptValue
{
APT_ACCESS_INTERNAL:
    // 0x839FC658
    AptValueGC(AptVirtualFunctionTable_Indices eType, const AptValue::CIH_ONLY eCIH) : AptValue(eType, eCIH)
    {
    }

    // 0x83A01460
    AptValueGC(AptVirtualFunctionTable_Indices eType) : AptValue(eType)
    {
    }

    // 0x839FC6B0
    virtual bool IsGarbageCollected() const
    {
        return true;
    }

protected:
    /// Called by derived classes to check they are based on AptValueGC (empty).
    // not in the binary
    static void VerifyAptValueGC()
    {
    }

public:
    // 0x839E3058
    virtual ~AptValueGC()
    {
    }
};

/// The base of the values that are not garbage collected (pooled integers, floats, strings...).
class AptValueNoGC : public AptValue
{
APT_ACCESS_INTERNAL:
    // 0x83A014A0
    AptValueNoGC(AptVirtualFunctionTable_Indices eType) : AptValue(eType)
    {
    }

    // 0x83A014E0
    virtual bool IsGarbageCollected() const
    {
        return false;
    }

    // 0x83A014E8
    virtual void RegisterReferences()
    {
    }

protected:
    /// Called by derived classes to check they are based on AptValueNoGC (empty).
    // 0x839E30A0
    static void VerifyAptValueNoGC()
    {
    }

public:
    // 0x839E30A8
    virtual ~AptValueNoGC()
    {
    }
};

// Converts VALUE to a string: PSTR points at the value's own string or at the local buffer
// PSTR_buf_ holding the conversion (Apt 3.02.02 AptValue.h).
#define TO_STRING(VALUE, PSTR) EAStringC PSTR##_buf_; const EAStringC *PSTR = VALUE->Get_ToString(PSTR##_buf_);

#endif // APTVALUE_APTVALUE_H
