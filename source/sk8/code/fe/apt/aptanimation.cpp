// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Front-end Apt geometry: AptShape, AptGeometryInfo (the shape table of a movie's .geo data) and AptAnimation.

#include "aptanimation.h"
#include "aptloadingintegration.h"
#include "aptrenderingunit.h"
#include <string.h>

// The #line directives put each assert on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/**
  \brief Builds the shape's rendering units from its cast data.
  \param type           What kind of shape this is.
  \param pCastAptShape  The shape in the movie's resolved .geo data.
*/
// 0x837B3648
void AptShape::Initialize(eAptShapeType type, tAptCastShape *pCastAptShape)
{
    Type = type;
    ID = pCastAptShape->ID;
    NumUnits = pCastAptShape->NumElements;

    if (NumUnits > 0)
    {
        ppRenderingUnits = new (kMemCategory_FE, "AptRender", EA::Allocator::MEM_PERM) AptRenderingUnit *[NumUnits];

        for (int j = 0; j < NumUnits; j++)
        {
            ppRenderingUnits[j] = AptRenderingUnitFactory::GenerateUnit(pCastAptShape->ppRenderingElements[j]);
        }
    }
    else
    {
        ppRenderingUnits = NULL;
    }
}

/**
  \brief Deletes the shape's rendering units and their table.
*/
// 0x837B3780
AptShape::~AptShape()
{
    if (NumUnits != 0)
    {
        for (int i = 0; i < NumUnits; i++)
        {
            if (ppRenderingUnits[i] != NULL)
            {
                delete ppRenderingUnits[i];
            }
        }
        delete[] ppRenderingUnits;
    }
}

/**
  \brief Gives the game texture to the shape's textured units that use Apt texture nID.
  \param nID           The Apt texture id.
  \param pTextureInfo  The loaded game texture.
  \return              true when a unit took the texture.
*/
// 0x837B3878
bool AptShape::BindTexture(int nID, tAptTextureInfo *pTextureInfo)
{
    bool boundTexture = false;

    if (pTextureInfo->texture != NULL)
    {
        for (int i = 0; i < NumUnits; i++)
        {
            if (ppRenderingUnits[i] != NULL
                && (ppRenderingUnits[i]->GetType() == APTRENDERTYPE_TEXTURECLAMPED
                    || ppRenderingUnits[i]->GetType() == APTRENDERTYPE_TEXTUREWRAPPED))
            {
                AptTextureUnit *pAptTextureUnit = static_cast<AptTextureUnit *>(ppRenderingUnits[i]);
                if (pAptTextureUnit->GetAptTextureID() == nID)
                {
                    pAptTextureUnit->SetGameTextureInfo(pTextureInfo);
                    boundTexture = true;
                }
            }
        }
    }
    return boundTexture;
}

#if !defined(EA_PLATFORM_XENON)
// PC: the accessors the binary inlined (the full-screen stretch of AptRenderingIntegration reads the units).
int AptShape::GetNumUnits()
{
    return NumUnits;
}

AptRenderingUnit *AptShape::GetRenderingUnit(int index)
{
    return index >= 0 && index < NumUnits ? ppRenderingUnits[index] : NULL;
}
#endif

/**
  \brief Draws the shape's rendering units; nothing when the colour scale makes it transparent.
*/
// 0x837B3988
void AptShape::Draw(const rw::math::vpu::Matrix44 &vertexTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth)
{
    if (colourScale.Alpha() <= 0.0f)
    {
        return;
    }

    for (int i = 0; i < NumUnits; i++)
    {
        if (ppRenderingUnits[i] != NULL)
        {
            ppRenderingUnits[i]->Draw(vertexTransform, colourScale, colourTranslate, overrideZDepth, zDepth);
        }
    }
}

/**
  \brief Builds the shape table from a movie's resolved .geo data (header "Sk8").
*/
// 0x837B3AA0
AptGeometryInfo::AptGeometryInfo(tAptCastGeometryInfo *pAptCastGeo)
{
#line 97
    XCORE_ASSERT('S' == pAptCastGeo->Header[0]);
    XCORE_ASSERT('k' == pAptCastGeo->Header[1]);
    XCORE_ASSERT('8' == pAptCastGeo->Header[2]);

    NumShapes = pAptCastGeo->NumShapes;

    if (NumShapes > 0)
    {
        pShapes = new (kMemCategory_FE, "AptRender", EA::Allocator::MEM_PERM) AptShape[NumShapes];

        for (int i = 0; i < NumShapes; i++)
        {
            tAptCastShape *pCastAptShape = pAptCastGeo->pShapes[i];

            pShapes[i].Initialize(eAptShapeType_Geometry, pCastAptShape);
        }
    }
    else
    {
        pShapes = NULL;
    }
}

/**
  \brief Deletes the shape table.
*/
// 0x837B3CE0
AptGeometryInfo::~AptGeometryInfo()
{
    if (NumShapes > 0)
    {
        delete[] pShapes;
    }
}

/**
  \brief Finds a shape by its id.
  \return  The shape, or NULL when the table has none with that id.
*/
// 0x837B3DA8
AptShape *AptGeometryInfo::GetGEO(int ID)
{
    for (int i = 0; i < NumShapes; i++)
    {
        if (pShapes[i].GetID() == ID)
        {
            return &pShapes[i];
        }
    }

    return NULL;
}

/**
  \brief Gives the game texture to every shape that uses Apt texture ID (asserts one did).
*/
// 0x837B3E40
void AptGeometryInfo::BindTexture(int ID, tAptTextureInfo *pTextureInfo)
{
    bool boundTexture = false;

    if (pTextureInfo->texture != NULL)
    {
        for (int i = 0; i < NumShapes; i++)
        {
            boundTexture |= pShapes[i].BindTexture(ID, pTextureInfo);
        }

#line 158
        XCORE_ASSERT(boundTexture);
    }
}

/**
  \brief Takes a loaded movie's data and builds its geometry.
  \param basename            The movie's base file name.
  \param aptData             The .apt data (deleted by the destructor).
  \param constData           The .const data (deleted by the destructor or FreeConstantTable).
  \param geoData             The .geo data.
  \param resolveGeo          true when the .geo data still holds offsets in place of pointers.
  \param deleteTextureArena  Whether the texture arena is deleted with the movie.
  \param textureAssetID      The asset of the movie's textures.
  \param scrname             The movie's file path; its file name (from the last '\' or '/') is the screen name.
*/
// 0x837B3F18
AptAnimation::AptAnimation(char *basename, char *aptData, char *constData, char *geoData, bool resolveGeo, bool deleteTextureArena, assman::cAssetID textureAssetID, char *scrname)
    : GEOData(NULL), AptData(aptData), ConstData(constData), DeleteTextureArena(deleteTextureArena), TextureAssetID(textureAssetID)
{
#line 178
    XCORE_ASSERT(aptData);
    XCORE_ASSERT(constData);
    XCORE_ASSERT(geoData);
    XCORE_ASSERT(scrname);
    BaseFileName = basename;

    // The screen name is scrname's file name: everything after its last path separator.

    int scrlength = strlen(scrname);
    int count = scrlength;

    while (count--)
    {
        if (scrname[count] == '\\' || scrname[count] == '/')
        {
            count++;
            break;
        }
    }

    int i = count;
    for (i = count; i < scrlength; i++)
    {
        mpScreenName[i - count] = scrname[i];
    }

    mpScreenName[i - count] = 0;
    XCORE_ASSERT(count>0 && count<xcore::kMaxFilenameSize);

    LoadGeometry(geoData, resolveGeo);
}

/**
  \brief Deletes the .const and .apt data and the geometry.
*/
// 0x837B4180
AptAnimation::~AptAnimation()
{
    if (ConstData != NULL)
    {
        delete[] ConstData;
        ConstData = NULL;
    }

    if (AptData != NULL)
    {
        delete[] AptData;
        AptData = NULL;
    }

    if (GEOData != NULL)
    {
        delete GEOData;
        GEOData = NULL;
    }
}

/**
  \brief Turns an offset from the start of the .geo data into a pointer (NULL stays NULL).
*/
// 0x8382FE90: AptResolve<tAptCastShape>
template <typename T>
static T *AptResolve(T *ptr, void *pBase)
{
    if (ptr != NULL)
    {
        return reinterpret_cast<T *>(reinterpret_cast<unsigned int>(ptr) + reinterpret_cast<unsigned int>(pBase));
    }
    return ptr;
}

/**
  \brief Builds the geometry from the .geo data.
  \param geoData        The .geo data (a tAptCastGeometryInfo).
  \param resolveBuffer  true when its shape and element pointers are still offsets from its start:
                        they are resolved in place first.
*/
// 0x837B4278
void AptAnimation::LoadGeometry(char *geoData, bool resolveBuffer)
{
    tAptCastGeometryInfo *pAptCastGeo = reinterpret_cast<tAptCastGeometryInfo *>(geoData);
#line 252
    XCORE_ASSERT_MSG(pAptCastGeo != NULL, "Couldn't find .geo file");

    void *pBase = pAptCastGeo;

    if (resolveBuffer)
    {
        for (int i = 0; i < pAptCastGeo->NumShapes; i++)
        {
            pAptCastGeo->pShapes[i] = AptResolve(pAptCastGeo->pShapes[i], pBase);

            for (int j = 0; j < pAptCastGeo->pShapes[i]->NumElements; j++)
            {
                pAptCastGeo->pShapes[i]->ppRenderingElements[j] = AptResolve(pAptCastGeo->pShapes[i]->ppRenderingElements[j], pBase);
            }
        }
    }

    GEOData = new (kMemCategory_FE, "AptRender", EA::Allocator::MEM_PERM) AptGeometryInfo(pAptCastGeo);
}

/**
  \brief Frees the .const data early, when pConstTable is it.
  \return  true when it was freed.
*/
// 0x837B4440
bool AptAnimation::FreeConstantTable(char *pConstTable)
{
    if (pConstTable != NULL && pConstTable == ConstData)
    {
        delete[] ConstData;
        ConstData = NULL;
        return true;
    }

    return false;
}

} // namespace FE
} // namespace Sk8
