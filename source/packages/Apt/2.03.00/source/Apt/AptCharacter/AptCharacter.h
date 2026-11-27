// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptCharacter: the character definitions of a loaded movie (shapes, texts, buttons, sprites...).
/// Apt.lib shipped without debug info: this header was rebuilt from the binary and the Apt 3.02.02
/// AptCharacter/AptCharacter.h (its location in this version is UNPROVEN: no file list names it).
/// Layouts from the binary's accesses (AptCharacter.cpp, AptAnimation.cpp, the render items) and
/// the Skate 2 PDB (Apt 2.07.01). In this version a shape holds the game's rendering unit (zID)
/// and render() takes no render item; Apt was built without APT_USE_BUTTONS and
/// APT_USE_SOUND_OBJECT, so AptCharacterButton and AptCharacterSound are empty and the union is
/// AptCharacterAnimation's 52 bytes (AptCharacter 68 bytes; Skate 2 with buttons: 72).

#ifndef APT_APTCHARACTER_APTCHARACTER_H
#define APT_APTCHARACTER_APTCHARACTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "apt.h"  // AptMaskRenderOperation, AptStringAlignment
#include "aptinputkeycode.h"  // AptInputType
#include "aptsharedptr.h"
#include "AptStd/aptrect.h"
#include "AptStd/aptmatrix.h"
#include "AptMovie.h"

struct AptConstFile;
struct AptCharacter;
struct AptFile;
struct AptRenderingContext;
class AptCIH;

/// A shape: its bounds and the game's rendering unit (passed to pfnDrawRenderingUnit).
struct AptCharacterShape
{
    AptRect rBounds;
    void *zID;
};

/// A morph shape: the start and end shapes it blends between.
struct AptCharacterMorph
{
    AptCharacter *pStartCharacter;
    AptCharacter *pEndCharacter;
};

/// A dynamic (edit) text field definition.
struct AptCharacterText
{
    AptRect rBounds;
    int nFontID;
    AptStringAlignment eAlignment;
    unsigned int nColour;
    float fFontHeight;
    int bReadOnly;
    int bMultiLine;
    int bWordWrap;
    char *szInitialText;
    char *szVariable;
};

/// A font: its name and glyph shapes.
struct AptCharacterFont
{
    char *szName;
    int nGlyphs;
    AptCharacter **apGlyphs;
};

/// A button (no members: Apt was built without APT_USE_BUTTONS).
struct AptCharacterButton
{
};

/// A sprite (movie clip): its frame list.
struct AptCharacterSprite
{
    AptMovie movie;
};

/// A sound (no members: Apt was built without APT_USE_SOUND_OBJECT).
struct AptCharacterSound
{
};

/// A bitmap: the game's texture handle.
struct AptCharacterBitmap
{
    void *zID;
};

struct AptImport;
struct AptExport;

/// An animation (a loaded .apt movie): its main movie, every character it defines, its stage
/// size and frame rate, and the characters it imports from and exports to other movies.
struct AptCharacterAnimation : public AptCharacterSprite
{
    // all characters defined in the animation
    int nCharacters;
    AptCharacter **apCharacters;

    unsigned int nWidth;
    unsigned int nHeight;

    unsigned int nMillisecondsPerFrame;

    int nImports;
    AptImport *aImports;

    int nExports;
    AptExport *aExports;

    int nCurrentConstantIndex;

    void Resolve(void *pAptData, AptConstFile *pConstFile, void *pUserData, AptSharedPtr<AptFile> pFile);

    void Link(AptCharacter *pMainCharacter, void *pUserData);
    void Unresolve(void *pAptData);
    void ExecuteInitActions(AptCIH *pInst, int nID);   // runs every DoInitAction block of the movie clips
    void ExecuteInitAction(AptCIH *pInst, int nID);    // runs the DoInitAction block of one item
    void ResetInitIndicators();                        // lets the movie clips be initialized again
    int IsImport(int nID);
    int GetIDFromImportFile(int nID);

    void ClearCharacterList() const;
    void IncCharacterList(AptSharedPtr<AptFile> pFile) const;

private:
    void Fixup(void *pAptData, AptConstFile *pConstFile, void *pUserData, AptSharedPtr<AptFile> pFile);

    int UnmapCharacter(AptCharacter *pCharacter);
    void ExportClassDefinitionAssets(AptCIH *pInst);
};

struct AptCharacterStaticTextRecords;

/// A static text: bounds, transform and its font records.
struct AptCharacterStaticText
{
    AptRect rBounds;
    AptMatrix matrix;
    int nFontRecords;
    AptCharacterStaticTextRecords *aRecords;
};

// The reference count and flags word of a character (one union in AptCharacter, by type).

/// Shape flags: m_bNotLoaded (top bit of the second halfword) and the bitmap character's id.
typedef struct AptCharacterShapeData_t
{
    mutable unsigned short m_nRef;      // reference count
    unsigned short m_bNotLoaded : 1;    // the texture still needs loading
    unsigned short m_textID : 15;       // bitmap character id in the parent animation (0: no texture)
} AptCharacterShapeDataT;

/// Bitmap flags: loaded, and bound to the shapes of an importing movie.
typedef struct AptCharacterBitmapData_t
{
    mutable unsigned short m_nRef;      // reference count
    unsigned short m_bLoaded : 1;
    unsigned short m_bBinded : 1;
} AptCharacterBitmapDataT;

/// Flags of the other character types.
typedef struct AptCharacterData_t
{
    mutable unsigned short m_nRef;      // reference count
    unsigned short m_nDynamic : 1;
} AptCharacterDataT;

const static unsigned int APT_RENDER_MAX_REFCOUNT = 0xffff;

/// The kind of a character (an AptCharacter's first word, and AptCharacterInst::mnCharInstType).
/// Values from Apt 3.02.02; the binary uses Shape 1, Text 2, Button 4, Sprite 5, Morph 8,
/// Animation 9, StaticText 10, Level 15 and CustomControl 16 (AptCharacterInst::Is*Inst,
/// CreateCharacterInst). Image (17) of 3.02.02 is a later addition.
enum AptCharacterType
{
    AptCharacterType_Shape = 1,
    AptCharacterType_Text = 2,
    AptCharacterType_Font = 3,
    AptCharacterType_Button = 4,
    AptCharacterType_Sprite = 5,
    AptCharacterType_Sound = 6,
    AptCharacterType_Bitmap = 7,
    AptCharacterType_Morph = 8,
    AptCharacterType_Animation = 9,
    AptCharacterType_StaticText = 10,
    AptCharacterType_None = 11,
    AptCharacterType_Video = 12,
    AptCharacterType_Level = 15,            // Apt-specific type for Apt level instances
    AptCharacterType_CustomControl = 16     // Apt-specific type for custom controls
};

/// A character definition of a loaded movie: its type, the animation that defines it, its
/// reference count (render items and instances), the movie file that keeps it alive, and the
/// definition of its kind. Characters live in the loaded movie data (resolved in place).
struct AptCharacter
{
    AptCharacterType eType;
    AptCharacter *pParentAnim;

    union
    {
        AptCharacterDataT m_data;
        AptCharacterShapeDataT m_shapeData;
        AptCharacterBitmapDataT m_bitmapData;
    };
    mutable AptSharedPtr<AptFile> m_pAnimFile;

    union
    {
        AptCharacterShape shape;
        AptCharacterMorph morph;
        AptCharacterText text;
        AptCharacterFont font;
        AptCharacterButton button;
        AptCharacterSprite sprite;
        AptCharacterBitmap bitmap;
        AptCharacterAnimation animation;
        AptCharacterStaticText statictext;
    };

public:
    void render(AptRenderingContext *pRenderingContext, AptMaskRenderOperation eMaskOperation, int nMaskDepth);
    void GetBoundingRect(AptRenderingContext *pRenderingContext, const AptMatrix *pCurrentTransform, AptRect *pRect) const;

    void SetupCharacter();

    void AddCharacterReference() const;
    void ReleaseCharacterReference() const;

private:
    void ReleaseAnimationFile() const;
};

#endif // APT_APTCHARACTER_APTCHARACTER_H
