// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Attribute live link: decodes the edit messages the attribute editor sends while the game runs,
/// applies them to the database (adding/removing collections and attributes, reparenting,
/// resizing arrays, replacing values with their pointer fixups), records what each edit changed
/// so it can be undone, and formats the tweak messages the game sends back.
/// AttribSys.lib shipped without debug info: this file was rebuilt from the binary (its layout and
/// the names of statics, locals and EditRecord's members are reconstructions; names follow the
/// Skate 2 PDB's AttribSys 2.1.1.4 where it has them). The classes local to this file have their
/// members in the class bodies (the linker map flags all of them inline).
///
/// Message format: "<class>.<collection>.<attribute>.<index><op><value>", the three names hashed
/// with StringToKey, the index in decimal; op '+' adds, '-' removes, '#' sets a collection's
/// parent or an array's length, ':' replaces a value (hexadecimal bytes, optionally preceded by
/// "[<id>:<extra bytes>:<fixups>]", the fixups "<offset>@<target>" or "<offset>&" separated by
/// ','; offsets past the value address the extra bytes).

#include "attribsys/runtime/attriblivelink.h"
#include "attribsys/runtime/attribsys.h"
#include "attribprivate.h"

#include <stdlib.h>
#include <string.h>

#include <map>

// Attrib::ClassStaticDesc (the game's table of class static data) is declared in the generated
// code for now; its AttribSys header is not known.
#include "generated/attribsys/codegen.h"

namespace Attrib {

class EditTable;

// 0x845971C8
static EditTable *gLiveLinkEditTable;
// 0x845971CC
static void (*gEditNotifier)(const Collection *, unsigned __int64);
// 0x845971D0
static void (*gMessageSender)(const char *);

/// Names an edited value: class, collection and attribute keys and the element index.
class EditSpecifier
{
    unsigned __int64 mClassKey;
    unsigned __int64 mCollectionKey;
    unsigned __int64 mAttribKey;
    unsigned int mIndex;

public:
    /// Fields EqualUnderFieldMask compares.
    enum
    {
        kMatchClass = 1,
        kMatchCollection = 2,
        kMatchAttrib = 4,
        kMatchIndex = 8,
    };

    // 0x830EBD50
    EditSpecifier(const EditSpecifier &src)
        : mClassKey(src.mClassKey), mCollectionKey(src.mCollectionKey), mAttribKey(src.mAttribKey),
          mIndex(src.mIndex)
    {
    }

    // 0x830EBD38
    EditSpecifier(unsigned __int64 classKey, unsigned __int64 collectionKey, unsigned __int64 attribKey,
                  unsigned int index)
        : mClassKey(classKey), mCollectionKey(collectionKey), mAttribKey(attribKey), mIndex(index)
    {
    }

    // 0x830EBD78
    Class *GetClass() const
    {
        return Database::Get().GetClass(mClassKey);
    }

    // 0x830EBD90
    Collection *GetCollection() const
    {
        return const_cast<Collection *>(FindCollection(mClassKey, mCollectionKey));
    }

    // 0x830EBDA0
    unsigned __int64 GetCollectionKey() const
    {
        return mCollectionKey;
    }

    // 0x830EBDA8
    unsigned __int64 GetAttribKey() const
    {
        return mAttribKey;
    }

    // 0x830EBDB0
    unsigned int GetIndex() const
    {
        return mIndex;
    }

    /**
      \brief Whether an edit matches this one in the fields of fieldMask (kMatch*).
      As shipped, a class match alone counts, and so does any compared field that differs: only
      kMatchClass alone (or no field) selects exactly.
    */
    // 0x830EBDB8
    bool EqualUnderFieldMask(const EditSpecifier &rhs, unsigned int fieldMask) const
    {
        return (fieldMask & kMatchClass) == 0 || mClassKey == rhs.mClassKey ||
               ((fieldMask & kMatchCollection) != 0 && mCollectionKey != rhs.mCollectionKey) ||
               ((fieldMask & kMatchAttrib) != 0 && mAttribKey != rhs.mAttribKey) ||
               ((fieldMask & kMatchIndex) != 0 && mIndex != rhs.mIndex);
    }

    /// Orders by class, collection, attribute key, then index.
    // 0x830EBE40
    bool operator<(const EditSpecifier &rhs) const
    {
        if (mClassKey == rhs.mClassKey)
        {
            if (mCollectionKey == rhs.mCollectionKey)
            {
                if (mAttribKey == rhs.mAttribKey)
                    return mIndex < rhs.mIndex;
                return mAttribKey < rhs.mAttribKey;
            }
            return mCollectionKey < rhs.mCollectionKey;
        }
        return mClassKey < rhs.mClassKey;
    }

    /**
      \brief Reads "<class>.<collection>.<attribute>.<index>" from the start of a message.
      \param data  The message.
      \return      Where the operation follows the index, or NULL for a malformed name.
    */
    // 0x830EBEA0
    const char *Decode(const char *data)
    {
        const char *dot = strstr(data, ".");
        const char *collectionName = dot + 1;
        if (dot == NULL)
            return NULL;
        mClassKey = StringToKey(data, (unsigned int)(collectionName - data - 1));

        dot = strstr(collectionName, ".");
        const char *attribName = dot + 1;
        if (dot == NULL)
            return NULL;
        mCollectionKey = StringToKey(collectionName, (unsigned int)(attribName - collectionName - 1));

        dot = strstr(attribName, ".");
        const char *index = dot + 1;
        if (dot == NULL)
            return NULL;
        mAttribKey = StringToKey(attribName, (unsigned int)(index - attribName - 1));

        // The index runs up to the operation character (or the end).
        const char *end = index;
        while (*end != '\0' && *end != ':' && *end != ',' && *end != '+' && *end != '-' && *end != '#')
            ++end;
        if ((unsigned int)(end - index + 1) > 16)
            return NULL;
        char indexTemp[16];
        strncpy(indexTemp, index, end - index);
        indexTemp[end - index] = '\0';
        mIndex = atoi(indexTemp);
        return end;
    }
};

/// The value of a hexadecimal digit (0 for anything else).
static inline unsigned char HexDigitValue(char c)
{
    if (c >= '0' && c <= '9')
        return (unsigned char)(c - '0');
    if (c >= 'a' && c <= 'f')
        return (unsigned char)(c - 'a' + 10);
    if (c >= 'A' && c <= 'F')
        return (unsigned char)(c - 'A' + 10);
    return 0;
}

/// Decodes bytes bytes from hexadecimal text (two digits a byte; a bad digit reads as 0).
// 0x830EC188
static void TextToValue(void *value, unsigned int bytes, const char *text)
{
    unsigned char *dest = static_cast<unsigned char *>(value);
    for (; bytes != 0; --bytes)
    {
        unsigned char high = HexDigitValue(text[0]);
        unsigned char low = HexDigitValue(text[1]);
        text += 2;
        *dest++ = (unsigned char)((high << 4) | low);
    }
}

/// Copies the characters at src into token up to the end, a character c for which STOP holds,
/// or 16 characters (token is terminated; src is left at the stop).
#define LIVELINK_READ_TOKEN(src, token, STOP)               \
    {                                                       \
        char *dest_ = (token);                              \
        for (int count_ = 0; *(src) != '\0'; ++count_)      \
        {                                                   \
            char c = *(src);                                \
            if (STOP)                                       \
                break;                                      \
            if (count_ >= 16)                               \
                break;                                      \
            ++(src);                                        \
            *dest_++ = c;                                   \
        }                                                   \
        *dest_ = '\0';                                      \
    }

static unsigned char *RetrieveAttribDbDataPointer(const EditSpecifier &editSpec, unsigned __int64 &t,
                                                  const Definition *&d);
static Array *RetrieveAttribArrayPointer(const EditSpecifier &editSpec, const Definition *&d);

/// What one edited value has been through: the first operation applied to it and what that
/// operation changed, kept so the edit can be undone.
class EditRecord
{
public:
    /// Operations (mOpInfo); the first one applied to a value is the one undone.
    enum
    {
        kOpNone = 0,
        kOpAddCollect = 1,
        kOpRmvCollect = 2,
        kOpSetParent = 3,
        kOpAddAttrib = 4,
        kOpRmvAttrib = 5,
        kOpSetLength = 6,
        kOpReplace = 7,
    };

private:
    unsigned int mOpInfo;
    const EditSpecifier *mEditSpec;
    unsigned __int64 mOriginalKey;      ///< Parent key before kOpAddCollect/kOpSetParent.
    unsigned int mOriginalLength;       ///< Array length before kOpSetLength.
    unsigned int mOriginalSize;         ///< Size of the value (of mOriginalImage for kOpReplace).
    unsigned int mExtraSize;
    unsigned char *mExtraImage;         ///< The extra bytes of a replaced value (its fixups point into them).
    union
    {
        unsigned char *mOriginalImage;  ///< kOpReplace: copy of the value; kOpRmvAttrib: the value.
        Array *mOriginalArray;          ///< kOpSetLength, kOpRmvAttrib of an array.
        Collection *mCollection;        ///< kOpAddCollect, kOpRmvCollect, kOpSetParent.
    };

public:
    // 0x830EC018
    EditRecord(const EditRecord &src)
        : mOpInfo(src.mOpInfo), mEditSpec(src.mEditSpec), mOriginalKey(src.mOriginalKey),
          mOriginalLength(src.mOriginalLength), mOriginalSize(src.mOriginalSize), mExtraSize(src.mExtraSize),
          mExtraImage(src.mExtraImage), mOriginalImage(src.mOriginalImage)
    {
    }

    // 0x830EBFF0
    EditRecord()
        : mOpInfo(kOpNone), mEditSpec(NULL), mOriginalKey(0), mOriginalLength(0), mOriginalSize(0),
          mExtraSize(0), mExtraImage(NULL), mOriginalImage(NULL)
    {
    }

    /// Undoes a value replacement and frees the extra bytes (the copy of the original stays).
    // 0x830EE048
    ~EditRecord()
    {
        if (mOriginalImage != NULL && mOpInfo == kOpReplace)
            RevertReplace();
        if (mExtraImage != NULL)
            Sk8::UserAttribFree(mExtraImage, mExtraSize, "Attrib::EditRecord::ExtraImage");
    }

    /// Ties the record to its key in the edit table.
    // 0x830EC060
    void SetEditSpecifier(const EditSpecifier &editSpec)
    {
        mEditSpec = &editSpec;
    }

    /**
      \brief Applies an operation to the value.
      \param value  The operation character and what follows it.
    */
    // 0x830EE6D0
    EDecodeResult Process(const char *value)
    {
        switch (*value++)
        {
        case '+':
            if (mEditSpec->GetAttribKey() != 0)
                return ProcessAddAttrib(value);
            return ProcessAddCollect(value);
        case '-':
            if (mEditSpec->GetAttribKey() != 0)
                return ProcessRmvAttrib(value);
            return ProcessRmvCollect(value);
        case '#':
            if (mEditSpec->GetAttribKey() != 0)
                return ProcessSetLength(value);
            return ProcessSetParent(value);
        case ':':
            return ProcessReplace(value);
        }
        return kDecodeInvalidOperation;
    }

    /// Undoes the record's operation, when it is op (only value replacements can be undone).
    // 0x830EDB20
    void Revert(unsigned char op)
    {
        if (op != mOpInfo)
            return;
        switch (mOpInfo)
        {
        case kOpAddCollect:
            RevertAddCollect();
            break;
        case kOpRmvCollect:
            RevertRmvCollect();
            break;
        case kOpSetParent:
            RevertSetParent();
            break;
        case kOpAddAttrib:
            RevertAddAttrib();
            break;
        case kOpRmvAttrib:
            RevertRmvAttrib();
            break;
        case kOpSetLength:
            RevertSetLength();
            break;
        case kOpReplace:
            RevertReplace();
            break;
        }
    }

private:
    /**
      \brief Replaces the value with the message's bytes (keeping a copy of the original the first
      time), then applies the pointer fixups.
      \param msgBody  "[<id>:<extra bytes>:<fixups>]<hex value><hex extra bytes>" (the bracket
                      part optional).
    */
    // 0x830ED6A0
    EDecodeResult ProcessReplace(const char *msgBody)
    {
        unsigned __int64 t = 0;
        const Definition *d;
        unsigned char *dataptr = RetrieveAttribDbDataPointer(*mEditSpec, t, d);
        if (dataptr == NULL)
            return kDecodeCannotFindObject;

        unsigned int size = Database::Get().GetTypeDesc(t).GetSize();
        if (mOpInfo == kOpNone)
        {
            mOpInfo = kOpReplace;
            if (mOriginalImage == NULL)
            {
                mOriginalSize = size;
                mOriginalImage = static_cast<unsigned char *>(Sk8::UserAttribAlloc(size, "Attrib::EditRecord::OriginalImage"));
                memcpy(mOriginalImage, dataptr, size);
            }
        }

        char tempBuffer[16];
        const char *fixups = "]";
        unsigned int extraSize = 0;
        if (*msgBody == '[')
        {
            ++msgBody;
            LIVELINK_READ_TOKEN(msgBody, tempBuffer, c == ']' || c == ':');
            if (*msgBody++ != ':')
                return kDecodeMalformedFixupList;
            LIVELINK_READ_TOKEN(msgBody, tempBuffer, c == ']' || c == ':');
            extraSize = atoi(tempBuffer);
            if (*msgBody++ != ':')
                return kDecodeMalformedFixupList;
            fixups = msgBody;
            while (*msgBody != '\0' && *msgBody != ']')
                ++msgBody;
            if (*msgBody != ']')
                return kDecodeMalformedFixupList;
            ++msgBody;
        }

        TextToValue(dataptr, size, msgBody);
        msgBody += size * 2;
        if (extraSize != 0)
        {
            if (extraSize > mExtraSize)
            {
                if (mExtraImage != NULL)
                    Sk8::UserAttribFree(mExtraImage, mExtraSize, "Attrib::EditRecord::ExtraImage");
                mExtraSize = extraSize;
                mExtraImage = static_cast<unsigned char *>(Sk8::UserAttribAlloc(extraSize, "Attrib::EditRecord::ExtraImage"));
            }
            TextToValue(mExtraImage, extraSize, msgBody);
        }

        // Each fixup stores a pointer at an offset of the value (or of the extra bytes, for
        // offsets past the value): to another offset ("@target") or NULL.
        while (*fixups != ']')
        {
            LIVELINK_READ_TOKEN(fixups, tempBuffer, c == '@' || c == '&' || c == ']');
            unsigned int offset = atoi(tempBuffer);
            unsigned char *base = offset < mOriginalSize ? dataptr : mExtraImage - mOriginalSize;
            if (*fixups == '@')
            {
                ++fixups;
                LIVELINK_READ_TOKEN(fixups, tempBuffer, c == ',' || c == ']');
                unsigned int target = atoi(tempBuffer);
                *reinterpret_cast<unsigned char **>(base + offset) =
                    target < mOriginalSize ? dataptr + target : mExtraImage - mOriginalSize + target;
            }
            else
            {
                // "<offset>&" (or no target): NULL.
                if (*fixups == '&')
                {
                    ++fixups;
                    while (*fixups != '\0' && *fixups != ',' && *fixups != ']')
                        ++fixups;
                }
                else
                {
                    while (*fixups != '\0' && *fixups != ',' && *fixups != ']')
                        ++fixups;
                }
                *reinterpret_cast<unsigned char **>(base + offset) = NULL;
            }
            if (*fixups == ',')
                ++fixups;
        }
        return kDecodeSuccessful;
    }

    /// Copies the original value back and frees the extra bytes.
    // 0x830EDAA8
    void RevertReplace()
    {
        unsigned __int64 t;
        const Definition *d;
        unsigned char *dataptr = RetrieveAttribDbDataPointer(*mEditSpec, t, d);
        if (dataptr != NULL)
        {
            memcpy(dataptr, mOriginalImage, mOriginalSize);
            if (mExtraImage != NULL)
            {
                Sk8::UserAttribFree(mExtraImage, mExtraSize, "Attrib::EditRecord::ExtraImage");
                mExtraImage = NULL;
                mExtraSize = 0;
            }
        }
    }

    /**
      \brief Adds the collection (value: its parent's key as hexadecimal bytes); a collection this
      record removed is added back.
    */
    // 0x830ECA80
    EDecodeResult ProcessAddCollect(const char *value)
    {
        if (mOpInfo == kOpNone)
            mOpInfo = kOpAddCollect;
        unsigned __int64 parentKey;
        TextToValue(&parentKey, sizeof(parentKey), value);

        Class *aclass = mEditSpec->GetClass();
        if (aclass == NULL)
            return kDecodeCannotFindObject;
        const Collection *collection = mEditSpec->GetCollection();
        if (mOpInfo == kOpRmvCollect && mCollection != NULL)
            return aclass->AddCollection(mCollection) ? kDecodeSuccessful : kDecodeFailedToAddCollection;
        if (collection != NULL)
            return kDecodeObjectAlreadyExists;
        if (mCollection == NULL)
        {
            mCollection = new Collection(aclass, aclass->GetCollection(parentKey), mEditSpec->GetCollectionKey(), 8);
            mOriginalKey = parentKey;
        }
        return kDecodeSuccessful;
    }

    /// Takes the collection out of its class (a collection this record added is released).
    // 0x830ECBD8
    EDecodeResult ProcessRmvCollect(const char *value)
    {
        if (mOpInfo == kOpNone)
            mOpInfo = kOpRmvCollect;
        if (mCollection == NULL)
            mCollection = mEditSpec->GetCollection();
        if (mCollection == NULL)
            return kDecodeFailedToRemoveCollection;
        Class *aclass = mEditSpec->GetClass();
        if (aclass == NULL)
            return kDecodeCannotFindObject;
        if (!aclass->RemoveCollection(mCollection))
            return kDecodeFailedToRemoveCollection;
        if (mOpInfo == kOpAddCollect)
        {
            mCollection->Release(0);
            mCollection = NULL;
        }
        return kDecodeSuccessful;
    }

    // 0x830ECCE0
    void RevertAddCollect()
    {
    }

    // 0x830ECCE8
    void RevertRmvCollect()
    {
    }

    // 0x830ECCF0
    void RevertSetParent()
    {
    }

    // 0x830ECCF8
    void RevertAddAttrib()
    {
    }

    // 0x830ECD00
    void RevertRmvAttrib()
    {
    }

    // 0x830ECD08
    void RevertSetLength()
    {
    }

    /// Sets the collection's parent (value: the parent's key as hexadecimal bytes).
    // 0x830ED390
    EDecodeResult ProcessSetParent(const char *value)
    {
        if (mOpInfo == kOpNone)
            mOpInfo = kOpSetParent;
        unsigned __int64 parentKey;
        TextToValue(&parentKey, sizeof(parentKey), value);

        if (mEditSpec->GetClass() == NULL)
            return kDecodeCannotFindObject;
        Collection *collection = mEditSpec->GetCollection();
        if (collection == NULL || mOpInfo == kOpRmvCollect)
            return kDecodeCannotFindObject;
        if (collection != mCollection)
        {
            if (mCollection != NULL)
                return kDecodeFailedOnInternalInconsistency;
            mCollection = collection;
            mOriginalKey = collection->GetParent();
        }
        mCollection->SetParent(parentKey);
        return kDecodeSuccessful;
    }

    /// Adds the attribute to the collection (value: its length in decimal).
    // 0x830ED490
    EDecodeResult ProcessAddAttrib(const char *value)
    {
        if (mOpInfo == kOpNone)
            mOpInfo = kOpAddAttrib;
        Class *aclass = mEditSpec->GetClass();
        if (aclass == NULL)
            return kDecodeCannotFindObject;
        const Definition *d = aclass->GetDefinition(mEditSpec->GetAttribKey());
        if (d == NULL)
            return kDecodeCannotFindObject;
        mOriginalSize = Database::Get().GetTypeDesc(d->GetType()).GetSize();
        const Definition *existing;
        unsigned int count = atoi(value);
        if (count > d->GetMaxCount())
            return kDecodeFailedToSetAttributeLength;
        Collection *collection = mEditSpec->GetCollection();
        if (collection == NULL)
            return kDecodeCannotFindObject;
        unsigned __int64 t;
        if (RetrieveAttribDbDataPointer(*mEditSpec, t, existing) != NULL)
            return kDecodeObjectAlreadyExists;
        return collection->AddAttribute(mEditSpec->GetAttribKey(), count) ? kDecodeSuccessful
                                                                          : kDecodeFailedToAddAttribute;
    }

    /// Removes the attribute from the collection (remembering where its value was).
    // 0x830ED5A8
    EDecodeResult ProcessRmvAttrib(const char *value)
    {
        if (mOpInfo == kOpNone)
            mOpInfo = kOpRmvAttrib;
        Class *aclass = mEditSpec->GetClass();
        if (aclass == NULL)
            return kDecodeCannotFindObject;
        const Definition *d = aclass->GetDefinition(mEditSpec->GetAttribKey());
        if (d == NULL)
            return kDecodeCannotFindObject;
        mOriginalSize = Database::Get().GetTypeDesc(d->GetType()).GetSize();
        if (mOpInfo == kOpRmvAttrib)
        {
            if (d->IsArray())
            {
                mOriginalArray = RetrieveAttribArrayPointer(*mEditSpec, d);
            }
            else
            {
                unsigned __int64 t;
                mOriginalImage = RetrieveAttribDbDataPointer(*mEditSpec, t, d);
            }
        }
        Collection *collection = mEditSpec->GetCollection();
        if (collection == NULL)
            return kDecodeFailedToRemoveAttribute;
        if (!collection->RemoveAttribute(mEditSpec->GetAttribKey()))
            return kDecodeFailedToRemoveAttribute;
        return kDecodeSuccessful;
    }

    /**
      \brief Sets the length of an array attribute (value: the length in decimal, at most 0xFFFF).
      Arrays in the class layout or static data are resized but report failure.
    */
    // 0x830EE1C8
    EDecodeResult ProcessSetLength(const char *value)
    {
        if (mOpInfo == kOpNone)
            mOpInfo = kOpSetLength;
        if (mEditSpec->GetAttribKey() != 0)
        {
            const Definition *d;
            Array *array = RetrieveAttribArrayPointer(*mEditSpec, d);
            if (array != NULL)
            {
                unsigned int count = atoi(value);
                if (count <= 0xFFFF)
                {
                    if (mOriginalArray == NULL)
                    {
                        mOriginalArray = array;
                        mOriginalLength = array->GetCount();
                    }
                    if (array->SetCount(count) && !d->InLayout() && !d->IsStatic())
                        return kDecodeSuccessful;
                }
            }
        }
        return kDecodeFailedToSetAttributeLength;
    }
};

/// The edits made so far, by what they edited.
class EditTable : public std::map<EditSpecifier, EditRecord>
{
public:
    // 0x830EC068
    static void *operator new(unsigned int bytes)
    {
        // Straight from the game's allocator: not counted by AllocationAccounting.
        return Sk8::UserAttribAlloc(bytes, "Attrib::gLiveLinkEditTable");
    }

    static void operator delete(void *, unsigned int);
};

/// An attribute whose element pointer can be read (to edit the value in place).
class TweakableAttribute : public Attribute
{
public:
    // 0x830EC078
    TweakableAttribute(Attribute &a)
        : Attribute(a)
    {
    }

    /// \return  The address of element index, or NULL when there is none.
    // 0x830EC0A8
    void *GetPointer(unsigned int index) const
    {
        return GetElementPointer(index);
    }
};

/// Sets the function told about each applied edit.
// 0x830EC0D0
void SetEditNotifier(void (*func)(const Collection *, unsigned __int64))
{
    gEditNotifier = func;
}

/// Sets the function the tweak messages go out through.
// 0x830EC0E0
void SetMessageSender(void (*func)(const char *))
{
    gMessageSender = func;
}

/// The lower case hexadecimal digit of v (0 to 15).
static inline char HexDigitChar(unsigned char v)
{
    return (char)(v > 9 ? v - 10 + 'a' : v + '0');
}

/// Appends a string (terminated) to dest. \return  The terminator's address.
static inline char *AppendText(char *dest, const char *text)
{
    while (*text != '\0')
        *dest++ = *text++;
    *dest = '\0';
    return dest;
}

/// Appends value in decimal. \return  The end of the digits.
static inline char *AppendDecimal(char *dest, unsigned int value)
{
    bool started = false;
    for (unsigned int divisor = 1000000000; divisor != 0; divisor /= 10)
    {
        unsigned int digit = value / divisor;
        if (started || digit != 0)
        {
            *dest++ = (char)('0' + digit);
            value -= digit * divisor;
            started = true;
        }
    }
    if (!started)
        *dest++ = '0';
    return dest;
}

// 0x830EC2A8
void ValueToText(const void *value, unsigned int bytes, char *text)
{
    const unsigned char *src = static_cast<const unsigned char *>(value);
    for (; bytes != 0; --bytes)
    {
        unsigned char byte = *src++;
        *text++ = HexDigitChar(byte >> 4);
        *text++ = HexDigitChar(byte & 0xF);
    }
    *text = '\0';
}

/**
  \brief Writes the start of a tweak message:
  "AttribSys.xenon\<class>\<collection>\<attribute>\<index>\<fieldName>\[]:", the keys in hexadecimal.
  \return  Its length.
*/
// 0x830EC3C0
static unsigned int FormatTweakHeader(Attribute &a, unsigned int index, const char *fieldName, char *msg)
{
    unsigned __int64 key;
    char classText[32];
    char collectionText[32];
    char attribText[32];

    key = GetCollectionClassKey(a.GetCollection());
    ValueToText(&key, sizeof(key), classText);
    key = GetCollectionKey(a.GetCollection());
    ValueToText(&key, sizeof(key), collectionText);
    key = a.GetKey();
    ValueToText(&key, sizeof(key), attribText);

    char *p = AppendText(msg, "AttribSys.xenon");
    *p++ = '\\';
    p = AppendText(p, classText);
    *p++ = '\\';
    p = AppendText(p, collectionText);
    *p++ = '\\';
    p = AppendText(p, attribText);
    *p++ = '\\';
    p = AppendDecimal(p, index);
    *p++ = '\\';
    p = AppendText(p, fieldName);
    p = AppendText(p, "\\[]:");
    return (unsigned int)(p - msg);
}

/// Sends the tool a tweak of a field of an attribute element, the value as text.
// 0x830EC948
void TweakAttribute(Attribute &a, unsigned int index, const char *fieldName, const char *value)
{
    char msg[1024];
    strcpy(msg + FormatTweakHeader(a, index, fieldName, msg), value);
    if (gMessageSender != NULL)
        gMessageSender(msg);
}

/// Sends the tool a tweak of a field of an attribute element, the value as bytes.
// 0x830EC9B8
void TweakAttribute(Attribute &a, unsigned int index, const char *fieldName, const void *data, unsigned int bytes)
{
    char msg[1024];
    ValueToText(data, bytes, msg + FormatTweakHeader(a, index, fieldName, msg));
    if (gMessageSender != NULL)
        gMessageSender(msg);
}

/**
  \brief Finds the value an edit names.
  \param editSpec  The edit.
  \param t         Receives the value's type.
  \param d         Receives the attribute's definition.
  \return          The value (element editSpec.GetIndex() of an array), or NULL.
*/
// 0x830ED040
static unsigned char *RetrieveAttribDbDataPointer(const EditSpecifier &editSpec, unsigned __int64 &t,
                                                  const Definition *&d)
{
    Class *aclass = editSpec.GetClass();
    if (aclass == NULL)
        return NULL;
    d = aclass->GetDefinition(editSpec.GetAttribKey());
    if (d == NULL)
        return NULL;

    unsigned char *dataptr = NULL;
    const Collection *container = editSpec.GetCollection();
    if (container != NULL)
    {
        // A value the collection holds itself.
        Instance instance(container, 0);
        Attribute attrib = instance.Get(editSpec.GetAttribKey());
        if (attrib.IsValid() && attrib.GetLength() != 0 && attrib.GetLength() > editSpec.GetIndex() &&
            !attrib.IsInherited())
        {
            TweakableAttribute tAttrib(attrib);
            dataptr = static_cast<unsigned char *>(tAttrib.GetPointer(editSpec.GetIndex()));
            t = tAttrib.GetType();
        }
        if (dataptr != NULL)
            return dataptr;
    }

    // Otherwise the field in the collection's layout or the class's static data.
    t = d->GetType();
    if (d->InLayout() && container != NULL)
        dataptr = static_cast<unsigned char *>(container->GetLayout());
    else if (d->IsStatic())
        dataptr = static_cast<unsigned char *>(ClassStaticDesc::GetStatic(aclass->GetKey())->mStruct);
    else
        return dataptr;
    if (dataptr != NULL)
    {
        dataptr += d->GetOffset();
        if (d->IsArray())
        {
            Array *array = reinterpret_cast<Array *>(dataptr);
            if (array->GetCount() != 0 && array->GetCount() > editSpec.GetIndex())
                return static_cast<unsigned char *>(array->GetData(editSpec.GetIndex()));
            return NULL;
        }
    }
    return dataptr;
}

/**
  \brief Finds the array an edit names.
  \param d  Receives the attribute's definition.
  \return   The array, or NULL.
*/
// 0x830ED230
static Array *RetrieveAttribArrayPointer(const EditSpecifier &editSpec, const Definition *&d)
{
    Class *aclass = editSpec.GetClass();
    if (aclass == NULL)
        return NULL;
    d = aclass->GetDefinition(editSpec.GetAttribKey());
    if (d == NULL)
        return NULL;

    const Collection *container = editSpec.GetCollection();
    if (container != NULL)
    {
        const Collection *owner;
        Node *node = container->GetNode(editSpec.GetAttribKey(), owner);
        if (owner == container && node != NULL)
        {
            if (node->IsArray())
                return node->GetArray(container->GetLayout(), container);
            // As shipped: the class is forgotten here, so a static field would read through NULL.
            aclass = NULL;
        }
    }

    if (!d->IsArray())
        return NULL;
    unsigned char *layout;
    if (d->InLayout() && container != NULL)
        layout = static_cast<unsigned char *>(container->GetLayout());
    else if (d->IsStatic())
        layout = static_cast<unsigned char *>(ClassStaticDesc::GetStatic(aclass->GetKey())->mStruct);
    else
        return NULL;
    if (layout != NULL)
        return reinterpret_cast<Array *>(layout + d->GetOffset());
    return NULL;
}

/// Undoes the recorded edits that spec matches under fieldMask, in operation order.
// 0x830EEE58
static void RevertMatchingEdits(const EditSpecifier &spec, unsigned int fieldMask)
{
    if (gLiveLinkEditTable == NULL)
        return;
    for (unsigned char op = EditRecord::kOpAddCollect; op <= EditRecord::kOpReplace; ++op)
    {
        for (EditTable::iterator iter = gLiveLinkEditTable->begin(); iter != gLiveLinkEditTable->end(); ++iter)
        {
            if (spec.EqualUnderFieldMask((*iter).first, fieldMask))
                (*iter).second.Revert(op);
        }
    }
}

/// Undoes the edits of a class.
// 0x830EF120
void RevertClassEdits(unsigned __int64 classKey)
{
    RevertMatchingEdits(EditSpecifier(classKey, 0, 0, 0), EditSpecifier::kMatchClass);
}

/// Undoes the edits of a collection.
// 0x830EF160
void RevertCollectionEdits(unsigned __int64 classKey, unsigned __int64 collectionKey)
{
    RevertMatchingEdits(EditSpecifier(classKey, collectionKey, 0, 0),
                        EditSpecifier::kMatchClass | EditSpecifier::kMatchCollection);
}

/// Undoes the edits of an attribute.
// 0x830EF1A8
void RevertAttributeEdits(unsigned __int64 classKey, unsigned __int64 collectionKey, unsigned __int64 attribKey)
{
    RevertMatchingEdits(EditSpecifier(classKey, collectionKey, attribKey, 0),
                        EditSpecifier::kMatchClass | EditSpecifier::kMatchCollection | EditSpecifier::kMatchAttrib);
}

/// Undoes the edits of one element of an attribute.
// 0x830EF1F0
void RevertEdit(unsigned __int64 classKey, unsigned __int64 collectionKey, unsigned __int64 attribKey,
                unsigned int index)
{
    RevertMatchingEdits(EditSpecifier(classKey, collectionKey, attribKey, index),
                        EditSpecifier::kMatchClass | EditSpecifier::kMatchCollection | EditSpecifier::kMatchAttrib |
                            EditSpecifier::kMatchIndex);
}

/// Undoes every edit and forgets them.
// 0x830F0218
void RevertAllEdits()
{
    if (gLiveLinkEditTable != NULL)
    {
        RevertMatchingEdits(EditSpecifier(0, 0, 0, 0), 0);
        gLiveLinkEditTable->clear();
    }
}

/**
  \brief Decodes a live link message and applies its edit (recording it, the first time the value
  is edited, so it can be undone); tells the edit notifier on success.
  \param data  The message.
*/
// 0x830F0628
EDecodeResult DecodeLiveLinkMessage(const char *data)
{
    EditSpecifier editSpec(0, 0, 0, 0);
    const char *msgBody = editSpec.Decode(data);
    if (msgBody == NULL)
        return kDecodeMalformedObjectName;

    if (gLiveLinkEditTable == NULL)
        gLiveLinkEditTable = new EditTable;

    EditTable::iterator editIter = gLiveLinkEditTable->find(editSpec);
    if (editIter == gLiveLinkEditTable->end())
    {
        editIter = gLiveLinkEditTable->insert(EditTable::value_type(editSpec, EditRecord())).first;
        if (editIter == gLiveLinkEditTable->end())
            return kDecodeUnableToAllocateEditRecord;
        (*editIter).second.SetEditSpecifier((*editIter).first);
    }

    EDecodeResult result = (*editIter).second.Process(msgBody);
    if (result == kDecodeSuccessful && gEditNotifier != NULL)
        gEditNotifier(editSpec.GetCollection(), editSpec.GetAttribKey());
    return result;
}

} // namespace Attrib
