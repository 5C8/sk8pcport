// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Front-end Apt geometry: shapes made of rendering units, the shape table of a movie, and AptAnimation.

#ifndef FE_APT_APTANIMATION_H
#define FE_APT_APTANIMATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe/fe_thumbnail.h"

namespace Sk8 {
namespace FE {
class AptRenderingUnit;
struct tAptTextureInfo;
} // namespace FE
} // namespace Sk8

namespace rw {
namespace core { namespace arena { class Arena; } }
namespace math { namespace vpu { class Matrix44; } }
} // namespace rw

namespace xcore {
struct tRGBA;
} // namespace xcore

namespace Sk8 {
namespace FE {

/// One shape of an Apt movie's geometry: its id, type and the rendering units that draw it.
class AptShape
{
    int ID;
    eAptShapeType Type;
    int NumUnits;
    AptRenderingUnit **ppRenderingUnits;

public:
    AptShape() : ID(-1), Type(eAptShapeType_None), NumUnits(0) {}

    virtual ~AptShape();

    void Initialize(eAptShapeType type, tAptCastShape *pCastAptShape);

    int GetID() { return ID; }
    int GetNumUnits();
    eAptShapeType GetType() { return Type; }

    AptRenderingUnit *GetRenderingUnit(int index);

    bool BindTexture(int nID, tAptTextureInfo *pTextureInfo);

    void Draw(const rw::math::vpu::Matrix44 &vertexTransform, xcore::tRGBA &colourScale, xcore::tRGBA &colourTranslate, bool overrideZDepth, float zDepth);
};

/// The shape table built from an Apt movie's cast geometry (.geo data).
class AptGeometryInfo
{
    int NumShapes;
    AptShape *pShapes;

public:
    AptGeometryInfo(tAptCastGeometryInfo *pAptCastGeo);

    virtual ~AptGeometryInfo();

    int GetNumShapes();

    AptShape *GetGEO(int ID);

    void BindTexture(int ID, tAptTextureInfo *pTextureInfo);
};

/// A loaded Apt movie: its .apt and .const data, its geometry, the texture arena and asset of its
/// textures, and the screen name it is shown under.
class AptAnimation
{
    char *BaseFileName;

    AptGeometryInfo *GEOData;

    char *AptData;

    char *ConstData;

    rw::core::arena::Arena *TextureArena;

    bool DeleteTextureArena;

    assman::cAssetID TextureAssetID;

    char mpScreenName[256];

public:
    AptAnimation(char *basename,
                 char *aptData,
                 char *constData,
                 char *geoData,
                 bool resolveGeo,
                 bool deleteTextureArena,
                 assman::cAssetID textureAssetID,
                 char *scrname);

    virtual ~AptAnimation();

    const char *GetBaseName();


    char *GetAptData() { return AptData; }
    char *GetConstData() { return ConstData; }

    assman::cAssetID GetTextureAssetID() { return TextureAssetID; }
    char *GetScreenName() { return mpScreenName; }

    void ClearTextureArenaPointer();

    bool NeedsTextureArenaDelete();

    // The asserts pass the binary's __LINE__ (123, 126): keep these functions on their lines.
    AptShape *GetGEO(int ID) { XCORE_ASSERT(this->GEOData); return GEOData->GetGEO(ID); }

    void BindTexture(int ID, tAptTextureInfo *pTextureInfo)
    { XCORE_ASSERT(this->GEOData); GEOData->BindTexture(ID, pTextureInfo); }

    bool FreeConstantTable(char *pConstTable);

private:
    void LoadGeometry(char *geoData, bool resolveBuffer);
};

} // namespace FE
} // namespace Sk8

#endif // FE_APT_APTANIMATION_H
