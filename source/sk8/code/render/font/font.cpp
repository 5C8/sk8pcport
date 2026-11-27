// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Render::cFont: loading a bitmap font (.gfn file: glyph table and texture) and drawing, measuring and
/// formatting text with it.

#include "font.h"

#include "fontmanager.h"
#include "materialman/materialman.h"
#include "receffects/stateshadow.h"
#include "render/materials/scopeman.h"
#include "render/renderman.h"
#include "render/RenderView.h"
#include "renderengine/texture2d.h"
#include "renderengine/vertexdescriptor.h"
#include "renderengine/vertexiterator.h"
#include "rw/math/vpu/scalar.h"
#include "scaffold/singletons/thexallocator.h"
#include "scope/scope.h"
#include "scope/scopetemplates.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/print.h"

#include <math.h>
#include <string.h>

// The six font effects: default, depth tested, depth tested and written, each for a 32-bit and an 8-bit
// font texture (see DrawstringLocal).
static const char *pEffectNames[6] = { "Font_default", "Font_default8", "Font_depthTested", "Font_depthTested8", "Font_depthTestedAndWrite", "Font_depthTestedAndWrite8" };

namespace Sk8 {
namespace Render {

enum
{
    // Shape type of an 8-bit font texture (anything else holds 16-bit A1R5G5B5 / A4R4G4B4 texels).
    kShapeType8Bit = 25,

    // The font shapes store their texels tile by tile: 8 x 4 texel tiles for 8-bit shapes, 4 x 4 tiles
    // for 16-bit ones.
    TILE_WIDTH_P8 = 8,
    TILE_HEIGHT_P8 = 4,
    TILE_WIDTH_ARGB16 = 4,
    TILE_HEIGHT_ARGB16 = 4,
};

/// What FindChar returns for a character the font lacks: an empty glyph.
cFont::tGlyph tMissingCharGlyph;

/**
  \brief An empty font (no glyphs, no texture yet) with the default colours (white text, black shadow)
         and a shadow offset of 2 pixels; creates the font effects.
*/
// 0x82F45530
cFont::cFont()
: m_numGlyphs(0),
  m_glyphs(NULL),
  m_firstCode(0),
  m_lastLinearCode(0),
  m_maxCharHeight(0),
  m_offset(0.0f, 0.0f),
  m_UVScaleX(0.0f),
  m_UVScaleY(0.0f),
  m_drawShadow(false),
  m_testDepth(false),
  m_writeDepth(false),
  m_shadowOffset(2.0f, 2.0f),
  m_baseScale(1.0f, 1.0f),
  m_scaleX(1.0f),
  m_scaleY(1.0f),
  m_color(1.0f, 1.0f, 1.0f, 1.0f),
  m_shadowColor(0.0f, 0.0f, 0.0f, 1.0f),
  m_colorToUse(0.0f, 0.0f, 0.0f, 1.0f),
  m_outlineColor(0.0f, 0.0f, 0.0f, 1.0f),
  m_mat(rw::math::vpu::GetMatrix44_Identity()),
  m_matTranspose(rw::math::vpu::GetMatrix44_Identity()),
  m_fontType(FONTTYPE_INVALID)
{
    InitGraphics();

    tMissingCharGlyph.code = 0;
    tMissingCharGlyph.width = 0.0f;
    tMissingCharGlyph.height = 0.0f;
    tMissingCharGlyph.u = 0.0f;
    tMissingCharGlyph.v = 0.0f;
    tMissingCharGlyph.advance = 0.0f;
    tMissingCharGlyph.xoffset = 0.0f;
    tMissingCharGlyph.yoffset = 0.0f;
}

/**
  \brief A font loaded from data\fonts\<name>.gfn (no UV padding).
  \param name  Name of the font file.
*/
// 0x82F457A8
cFont::cFont(const char *name)
: m_numGlyphs(0),
  m_glyphs(NULL),
  m_firstCode(0),
  m_lastLinearCode(0),
  m_maxCharHeight(0),
  m_offset(0.0f, 0.0f),
  m_UVScaleX(0.0f),
  m_UVScaleY(0.0f),
  m_drawShadow(false),
  m_testDepth(false),
  // Shipped bug, kept: m_writeDepth is not initialized here (the default constructor clears it), and
  // the shadow offset is 0 instead of the default constructor's 2.
  m_shadowOffset(0.0f, 0.0f),
  m_baseScale(1.0f, 1.0f),
  m_scaleX(1.0f),
  m_scaleY(1.0f),
  m_color(1.0f, 1.0f, 1.0f, 1.0f),
  m_shadowColor(0.0f, 0.0f, 0.0f, 1.0f),
  m_colorToUse(0.0f, 0.0f, 0.0f, 1.0f),
  m_outlineColor(0.0f, 0.0f, 0.0f, 1.0f),
  m_mat(rw::math::vpu::GetMatrix44_Identity()),
  m_matTranspose(rw::math::vpu::GetMatrix44_Identity()),
  m_fontType(FONTTYPE_INVALID)
{
    InitGraphics();
    LoadFont(name, 0.0f);

    tMissingCharGlyph.code = 0;
    tMissingCharGlyph.width = 0.0f;
    tMissingCharGlyph.height = 0.0f;
    tMissingCharGlyph.u = 0.0f;
    tMissingCharGlyph.v = 0.0f;
    tMissingCharGlyph.advance = 0.0f;
    tMissingCharGlyph.xoffset = 0.0f;
    tMissingCharGlyph.yoffset = 0.0f;
}

/**
  \brief Creates the vertex descriptor of the glyph quads (position xyz, texture uv) and the font effect
         list; gives each effect the vertex program state for the descriptor and points its matWorld
         and colour parameters at the font's transposed transformation and current colour.
*/
// 0x82F44320
void cFont::InitGraphics()
{
    renderengine::VertexDescriptor::Parameters vertexDescriptorParams;
    vertexDescriptorParams.SetElementStream(0, 0);
    vertexDescriptorParams.SetElementFormat(0, renderengine::VERTEXFORMAT_FLOAT3);
    vertexDescriptorParams.SetElementOffset(0, 0);
    vertexDescriptorParams.SetElementType(0, renderengine::VertexDescriptor::ELEMENTTYPE_XYZ);
    vertexDescriptorParams.SetElementStream(1, 0);
    vertexDescriptorParams.SetElementOffset(1, 12);
    vertexDescriptorParams.SetElementFormat(1, renderengine::VERTEXFORMAT_FLOAT2);
    vertexDescriptorParams.SetElementType(1, renderengine::VertexDescriptor::ELEMENTTYPE_TEX0);

    const rw::ResourceDescriptor vertexDescriptorResDesc = renderengine::VertexDescriptor::GetResourceDescriptor(vertexDescriptorParams);
    const rw::Resource vertexDescriptorResource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(vertexDescriptorResDesc, NULL);
    m_vertexDescriptor = renderengine::VertexDescriptor::Initialize(vertexDescriptorResource, vertexDescriptorParams);

    m_fontEffectList = GfxMan->CreateEffectListFromEffectName(pEffectNames, 6);
    for (cEffectList::tEffectIterator it = m_fontEffectList->GetEffectsBegin(), itEnd = m_fontEffectList->GetEffectsEnd(); it != itEnd; ++it)
    {
        cInstanceScope *scope = it->second.scope;
        const renderengine::ProgramBuffer *pVertexProgramBuffer = scope->GetEffectScope()->GetEffectResolver()->GetEffectHandle()->GetVertexShaderHandle().GetProgramBuffer();
#line 145
        XCORE_ASSERT(pVertexProgramBuffer != NULL && m_vertexDescriptor != NULL);
        it->second.vpstate = const_cast<renderengine::VertexProgramState *>(StateShadow::GetStateFactoryInstance()->GetVertexProgramState(m_vertexDescriptor, pVertexProgramBuffer));

        scope->SetParamPointer<rw::math::vpu::Vector4>(gVertexParam, Util::PooledString("matWorld"), &m_matTranspose.xAxis, 4);
        scope->SetParamPointer<rw::math::vpu::Vector4>(gPixelParam, Util::PooledString("colour"), &m_colorToUse, 1);
    }
}

/**
  \brief Frees the glyphs and the font effects (Purge).
*/
// 0x82F44928
cFont::~cFont()
{
    Purge();
}

/**
  \brief Loads data\fonts\<name>.gfn: builds the glyph table and the texture from it.
  \param name       Name of the font file.
  \param uvPadding  Texels added around each glyph (LinkFont does not use it).
*/
// 0x82F2E5B8
void cFont::LoadFont(const char *name, const float uvPadding)
{
    char filename[MAX_PATH];
    sprintf(filename, "%sfonts/%s.gfn", "data\\", name);

    xcore::XAllocator &xallocator = TheXAllocator::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    char *data = static_cast<char *>(fileLoader.SyncLoad(filename, NULL, EA::Allocator::MEM_PERM, 16, &xallocator.GetCoreAllocator(kMemCategory_Render)));
#line 171
    XCORE_ASSERT(data);

    LinkFont(data, uvPadding);
    DownloadTexture(data);
    delete[] data;
}

/**
  \brief The texels of a shape: right after its header, or at the offset the word after the header
         gives when the shape is referenced.
  \param shp  The shape.
  \return     Its texel data.
*/
// 0x82EE9438
const void *tShape_data(const tShape *shp)
{
    if (shp->referenced)
        return reinterpret_cast<const char *>(shp) + *reinterpret_cast<const unsigned int *>(shp + 1);
    else
        return shp + 1;
}

/**
  \brief Builds the glyph table from a font file: the font offset, then one glyph per character
         table entry. m_lastLinearCode is the end of the run of consecutive codes the table starts
         with (FindChar indexes those directly), m_maxCharHeight the largest yoffset + height.
  \param data       The font file.
  \param uvPadding  Unused.
*/
// 0x82EE9468
void cFont::LinkFont(const char *data, const float uvPadding)
{
    const tFontHeader *header = reinterpret_cast<const tFontHeader *>(data);
    const tCharTbl *charTbl = reinterpret_cast<const tCharTbl *>(data + header->chartbl);

#line 198
    XCORE_ASSERT(header->id[0] == 'F' && header->id[1] == 'n' && header->id[2] == 't' && header->id[3] == 'G');
#line 200
    XCORE_ASSERT(header->version >= 200);

    m_offset = rw::math::vpu::Vector2((float)header->xcenter, (float)header->ycenter);

    m_numGlyphs = header->num;
    m_glyphs = new (kMemCategory_Render, "LinkFont", EA::Allocator::MEM_PERM) tGlyph[m_numGlyphs];
    m_maxCharHeight = 0;
    m_firstCode = charTbl[0].index;
    m_lastLinearCode = m_firstCode;

    for (int i = 0; i < m_numGlyphs; ++i)
    {
        m_glyphs[i].code = charTbl[i].index;
        m_glyphs[i].width = (float)charTbl[i].width;
        m_glyphs[i].height = (float)charTbl[i].height;
        m_glyphs[i].u = (float)charTbl[i].u;
        m_glyphs[i].v = (float)charTbl[i].v;
        m_glyphs[i].advance = (float)charTbl[i].advance;
        m_glyphs[i].xoffset = (float)charTbl[i].xoffset;
        m_glyphs[i].yoffset = (float)charTbl[i].yoffset;

        if (i != 0 && m_glyphs[i].code == m_lastLinearCode + 1)
            m_lastLinearCode = m_lastLinearCode + 1;

        if (m_maxCharHeight < charTbl[i].yoffset + charTbl[i].height)
            m_maxCharHeight = charTbl[i].yoffset + charTbl[i].height;
    }
}

/**
  \brief Creates the texture of an 8-bit font shape (format LIN_A8) and fills it: the shape's texels
         come tile by tile (TILE_WIDTH_P8 x TILE_HEIGHT_P8), the texture is linear; each value is
         doubled.
  \param textureParameters  Size and mip levels of the texture; the format is set here.
  \param shape              The shape.
*/
// 0x82F0DEE8
void cFont::DownloadTexture_L8(renderengine::Texture2D::Parameters &textureParameters, tShape *shape)
{
    m_fontType = FONTTYPE_8BIT;
    textureParameters.SetFormat(renderengine::PIXELFORMAT_LIN_A8);

    const rw::ResourceDescriptor textureResourceDescriptor = renderengine::Texture2D::GetResourceDescriptor(textureParameters);
    const rw::Resource textureResource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(textureResourceDescriptor, NULL);
    m_texture = renderengine::Texture2D::Initialize(textureResource, textureParameters);

#line 254
    XCORE_ASSERT(shape->width % TILE_WIDTH_P8 == 0);
    XCORE_ASSERT(shape->height % TILE_HEIGHT_P8 == 0);

    const unsigned char *src = static_cast<const unsigned char *>(tShape_data(shape));

    renderengine::Texture::Locked locked;
    if (m_texture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, locked))
    {
        unsigned char *dst = static_cast<unsigned char *>(locked.pixelData);
        memset(dst, 0, shape->height * shape->width);

        const uint32_t numXTiles = shape->width / TILE_WIDTH_P8;
        uint32_t curXTile = 0;
        uint32_t curYTile = 0;
        uint32_t xInTile = 0;
        uint32_t yInTile = 0;
        const uint32_t numTexels = shape->height * shape->width;
        for (uint32_t i = 0; i < numTexels; ++i)
        {
            const uint32_t dstIndex = (curYTile * TILE_HEIGHT_P8 + yInTile) * shape->width + curXTile * TILE_WIDTH_P8 + xInTile;
#line 285
            XCORE_ASSERT(2*(*src) + 1 <= 255);
            dst[dstIndex] = 2 * (*src);
            ++src;

            // Next texel of the tile, next tile of the row, next row of tiles.
            if (++xInTile >= TILE_WIDTH_P8)
            {
                xInTile = 0;
                if (++yInTile >= TILE_HEIGHT_P8)
                {
                    yInTile = 0;
                    if (++curXTile >= numXTiles)
                    {
                        curXTile = 0;
                        ++curYTile;
#line 304
                        XCORE_ASSERT(curYTile <= uint32_t(shape->height / TILE_HEIGHT_P8));
                    }
                }
            }
        }

        m_texture->Unlock(locked);
    }
}

/**
  \brief Creates the texture of a 16-bit font shape (format LIN_A8R8G8B8) and fills it: the shape's
         texels come tile by tile (TILE_WIDTH_ARGB16 x TILE_HEIGHT_ARGB16), the texture is linear. A
         texel with the top bit set is A1R5G5B5 (opaque), otherwise A4R4G4B4; each is widened to 8 bits
         per channel (low bits zero).
  \param textureParameters  Size and mip levels of the texture; the format is set here.
  \param shape              The shape.
*/
// 0x82F0E248
void cFont::DownloadTexture_ARGB8888(renderengine::Texture2D::Parameters &textureParameters, tShape *shape)
{
    m_fontType = FONTTYPE_32BIT;
    textureParameters.SetFormat(renderengine::PIXELFORMAT_LIN_A8R8G8B8);

    const rw::ResourceDescriptor textureResourceDescriptor = renderengine::Texture2D::GetResourceDescriptor(textureParameters);
    const rw::Resource textureResource = TheXAllocator::Get().GetResourceAllocator(kMemCategory_Render).Allocate(textureResourceDescriptor, NULL);
    m_texture = renderengine::Texture2D::Initialize(textureResource, textureParameters);

#line 330
    XCORE_ASSERT(shape->width % TILE_WIDTH_ARGB16 == 0);
    XCORE_ASSERT(shape->height % TILE_HEIGHT_ARGB16 == 0);

    const unsigned short *src = static_cast<const unsigned short *>(tShape_data(shape));

    renderengine::Texture::Locked locked;
    if (m_texture->Lock(renderengine::Texture::LOCK_WRITE, 0, 0, locked))
    {
        unsigned char *dst = static_cast<unsigned char *>(locked.pixelData);
        memset(dst, 0, shape->height * shape->width * 4);

        const uint32_t numXTiles = shape->width / TILE_WIDTH_ARGB16;
        uint32_t curXTile = 0;
        uint32_t curYTile = 0;
        uint32_t xInTile = 0;
        uint32_t yInTile = 0;
        const uint32_t numTexels = shape->height * shape->width;
        for (uint32_t i = 0; i < numTexels; ++i)
        {
            const uint32_t dstOffset = 4 * ((curYTile * TILE_HEIGHT_ARGB16 + yInTile) * shape->width + curXTile * TILE_WIDTH_ARGB16 + xInTile);
            const unsigned short texel = *src;

            unsigned char alpha;
            unsigned char red;
            unsigned char green;
            unsigned char blue;
            if (texel & 0x8000)
            {
                // A1R5G5B5
                alpha = 0xFF;
                red = (unsigned char)((texel >> 7) & 0xF8);
                green = (unsigned char)((texel >> 2) & 0xF8);
                blue = (unsigned char)(texel << 3);
            }
            else
            {
                // A4R4G4B4 (the top alpha bit is the clear format bit, so only three alpha bits are taken)
                alpha = (unsigned char)((texel >> 8) & 0x70);
                red = (unsigned char)((texel >> 4) & 0xF0);
                green = (unsigned char)(texel & 0xF0);
                blue = (unsigned char)(texel << 4);
            }

#if !defined(EA_PLATFORM_XENON)
            // PC: LIN_A8R8G8B8 is B8G8R8A8 in memory (the console's big-endian word 0xAARRGGBB is
            // A, R, G, B bytes). In the console order the alpha came from the blue byte: the glyph
            // quads' transparent texels (alpha 0, colour set) drew as boxes behind the text.
            dst[dstOffset + 0] = blue;
            dst[dstOffset + 1] = green;
            dst[dstOffset + 2] = red;
            dst[dstOffset + 3] = alpha;
#else
            dst[dstOffset + 0] = alpha;
            dst[dstOffset + 1] = red;
            dst[dstOffset + 2] = green;
            dst[dstOffset + 3] = blue;
#endif
            ++src;

            // Next texel of the tile, next tile of the row, next row of tiles.
            if (++xInTile >= TILE_WIDTH_ARGB16)
            {
                xInTile = 0;
                if (++yInTile >= TILE_HEIGHT_ARGB16)
                {
                    yInTile = 0;
                    if (++curXTile >= numXTiles)
                    {
                        curXTile = 0;
                        ++curYTile;
#line 403
                        XCORE_ASSERT(curYTile <= uint32_t(shape->height / TILE_HEIGHT_ARGB16));
                    }
                }
            }
        }

        m_texture->Unlock(locked);
    }
}

/**
  \brief Creates the font texture from the font file's shape (its height rounded up to a power of
         two, one mip level), sets the texel to UV scales and points the textureSampler parameter of
         every font effect at the texture.
  \param data  The font file.
*/
// 0x82F1ED68
void cFont::DownloadTexture(const char *data)
{
    const tFontHeader *header = reinterpret_cast<const tFontHeader *>(data);
    tShape *shape = reinterpret_cast<tShape *>(const_cast<char *>(data) + header->shape);

    renderengine::Texture2D::Parameters textureParameters;
    textureParameters.SetWidth(shape->width);
    const int adjustedHeight = (int)rw::math::vpu::Pow(2.0f, rw::math::vpu::Ceil(rw::math::vpu::Log((float)shape->height) / rw::math::vpu::Log(2.0f))).GetFloat();
    textureParameters.SetHeight(adjustedHeight);
    textureParameters.SetMipLevels(1);

    m_UVScaleY = 1.0f / (float)adjustedHeight;
    m_UVScaleX = 1.0f / (float)shape->width;

    if (shape->type == kShapeType8Bit)
        DownloadTexture_L8(textureParameters, shape);
    else
        DownloadTexture_ARGB8888(textureParameters, shape);

    for (cEffectList::tEffectIterator it = m_fontEffectList->GetEffectsBegin(), itEnd = m_fontEffectList->GetEffectsEnd(); it != itEnd; ++it)
    {
        // The parameter holds the texture pointer itself.
        cInstanceScope *scope = it->second.scope;
        scope->SetParamPointer<renderengine::Texture *>(gPixelParam, Util::PooledString("textureSampler"), reinterpret_cast<renderengine::Texture *const *>(m_texture), 1);
    }
}

/**
  \brief Frees the glyphs, the font effects' instance scopes and the effect list.
*/
// 0x82F43188
void cFont::Purge()
{
    delete[] m_glyphs;
    m_glyphs = NULL;
    m_numGlyphs = 0;

    for (cEffectList::tEffectIterator it = m_fontEffectList->GetEffectsBegin(), itEnd = m_fontEffectList->GetEffectsEnd(); it != itEnd; ++it)
        GfxMan->GetMaterialMan().Destroy(it->second.scope);

    delete m_fontEffectList;
}

/**
  \brief Formats text (vsnprintf into a 1024-byte static buffer) and draws it at (x, y).
  \param x    Left edge.
  \param y    Top edge.
  \param fmt  Format string.
  \param va   Its arguments.
*/
// 0x82F3DA90
void cFont::VTextf(float x, float y, const char *fmt, char *va)
{
    static char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, va);
    Text(x, y, buf);
}

/**
  \brief Number of characters of a zero-terminated string.
  \param string  The string (char or unsigned short characters).
  \return        Its length.
*/
// 0x82EEE430: StringLengthLocal<char>
// 0x82EEE468: StringLengthLocal<unsigned short>
// 0x82EF0BF8: StringLengthLocal<const char>
// 0x82EF0DA8: StringLengthLocal<const unsigned short>
template <typename T>
unsigned int StringLengthLocal(T *string)
{
    unsigned int length = 0;
    while (*string != 0)
    {
        ++string;
        ++length;
    }

    return length;
}

/**
  \brief Draws a string as one quad per character, with the effect for the depth test/write settings
         and the texture type, in the shadow colour (shadow) or the font colour.
  \param x        Left edge.
  \param y        Top edge.
  \param z        Depth.
  \param str      Characters (char or unsigned short), zero-terminated.
  \param shadow   Whether this is the drop shadow pass.
  \param outline  Unused.
*/
// 0x82F36AF0: DrawstringLocal<char>
// 0x82F37150: DrawstringLocal<unsigned short>
template <typename T>
void cFont::DrawstringLocal(float x, float y, float z, const T *str, const bool shadow, const bool outline)
{
    const unsigned int numChars = StringLengthLocal(str);
    if (numChars == 0)
        return;

    static const Util::PooledString default_hash("Font_default");
    static const Util::PooledString depthTested_hash("Font_depthTested");
    static const Util::PooledString depthTestedAndWrite_hash("Font_depthTestedAndWrite");
    static const Util::PooledString default8_hash("Font_default8");
    static const Util::PooledString depthTested8_hash("Font_depthTested8");
    static const Util::PooledString depthTestedAndWrite8_hash("Font_depthTestedAndWrite8");

    m_colorToUse = shadow ? m_shadowColor : m_color;

    if (!m_testDepth && !m_writeDepth && m_fontType == FONTTYPE_32BIT)
        m_fontEffectList->SetCurrentEffect(default_hash);
    else if (m_testDepth && !m_writeDepth && m_fontType == FONTTYPE_32BIT)
        m_fontEffectList->SetCurrentEffect(depthTested_hash);
    else if (!m_testDepth && !m_writeDepth && m_fontType == FONTTYPE_8BIT)
        m_fontEffectList->SetCurrentEffect(default8_hash);
    else if (m_testDepth && !m_writeDepth && m_fontType == FONTTYPE_8BIT)
        m_fontEffectList->SetCurrentEffect(depthTested8_hash);
    else if (m_testDepth && m_writeDepth && m_fontType == FONTTYPE_32BIT)
        m_fontEffectList->SetCurrentEffect(depthTestedAndWrite_hash);
    else if (m_testDepth && m_writeDepth && m_fontType == FONTTYPE_8BIT)
        m_fontEffectList->SetCurrentEffect(depthTestedAndWrite8_hash);
    else
    {
#line 541
        XCORE_ASSERT(0);
    }

    GfxMan->GetMaterialMan().Dispatch(m_fontEffectList->GetCurrentInstanceScope(), cMaterialManager::DISPATCHFLAG_FORCE_EFFECT_MATERIAL_AND_INSTANCE);
    StateShadow::SetVertexProgramState(m_fontEffectList->GetCurrentVertexProgramState());

    renderengine::Device::DirectDraw::Parameters directDrawParams;
    directDrawParams.SetPrimitiveType(renderengine::PRIMITIVETYPE_QUADS);
    renderengine::Device::DirectDraw::BatchIterator directDrawBatchIterator;

    // Texels added around each glyph quad (the font's FE_Fonts UV padding).
    const float uvPadding = GfxMan->fontMan->GetFontFileMapping(this)->uvPadding;

    renderengine::Device::BeginDirectDraw(directDrawParams, directDrawBatchIterator);

    typedef renderengine::VertexIterator5<renderengine::VertexTypeFloat1,renderengine::VertexTypeFloat1,renderengine::VertexTypeFloat1,renderengine::VertexTypeFloat1,renderengine::VertexTypeFloat1> VertexIteratorXYZUV;
    VertexIteratorXYZUV vertexIterator;
    if (directDrawBatchIterator.BeginBatch(4 * numChars, vertexIterator))
    {
        while (*str != 0)
        {
            const tGlyph *c = FindChar(*str);
            ++str;

            // The glyph's quad on screen and in the texture, grown by the padding on each side.
            const float left = x - uvPadding + c->xoffset * m_scaleX;
            const float top = y - uvPadding + c->yoffset * m_scaleY;
            const float right = left + (c->width * m_scaleX + uvPadding * 2.0f);
            const float bottom = top + (c->height * m_scaleY + uvPadding * 2.0f);
            const float u0 = (c->u - uvPadding) * m_UVScaleX;
            const float v0 = (c->v - uvPadding) * m_UVScaleY;
            const float u1 = (c->width + c->u + uvPadding) * m_UVScaleX;
            const float v1 = (c->height + c->v + uvPadding) * m_UVScaleY;

            vertexIterator.Write(left, top, z, u0, v0);
            vertexIterator.Write(right, top, z, u1, v0);
            vertexIterator.Write(right, bottom, z, u1, v1);
            vertexIterator.Write(left, bottom, z, u0, v1);

            x += c->advance * m_scaleX;
        }

        directDrawBatchIterator.EndBatch(vertexIterator);
    }

    renderengine::Device::EndDirectDraw(directDrawBatchIterator);
}

/**
  \brief Draws a string of char (DrawstringLocal).
*/
// 0x82F39008
void cFont::Drawstring(float x, float y, float z, const char *str, const bool shadow, const bool outline)
{
    DrawstringLocal(x, y, z, str, shadow, outline);
}

/**
  \brief Draws a string of unsigned short characters (DrawstringLocal).
*/
// 0x82F39010
void cFont::Drawstring(float x, float y, float z, const unsigned short *str, const bool shadow, const bool outline)
{
    DrawstringLocal(x, y, z, str, shadow, outline);
}

/**
  \brief Number of characters of a zero-terminated string.
*/
// 0x82EFBD20
unsigned int cFont::StringLength(char *string) const
{
    return StringLengthLocal(string);
}

/**
  \brief Number of characters of a zero-terminated string of unsigned short.
*/
// 0x82EFBD50
unsigned int cFont::StringLength(unsigned short *string) const
{
    return StringLengthLocal(string);
}

/**
  \brief The glyph of a character code: codes from m_firstCode to m_lastLinearCode by index, the
         others by binary search in the rest of the table (sorted by code). A missing code prints a
         warning and gives tMissingCharGlyph.
  \param c  Character code; a negative one is a signed char and taken modulo 256.
  \return   The glyph.
*/
// 0x82EE97C0
const cFont::tGlyph *cFont::FindChar(int c) const
{
    if (c < 0)
        c += 256;

    if (c < m_firstCode)
    {
#line 638
        XCORE_PRINT("FE", "--- WARNING --- font: missing character %c requested\n", (char)c);
    }
    else
    {
        if (c <= m_lastLinearCode)
            return &m_glyphs[c - m_firstCode];

        int low = m_lastLinearCode - m_firstCode;
        int high = m_numGlyphs;
        do
        {
            const int mid = (low + high) >> 1;
            const tGlyph *glyph = &m_glyphs[mid];
            if (c == glyph->code)
                return glyph;
            else if (c < glyph->code)
                high = mid;
            else
                low = mid + 1;
        }
        while (low < high);

#line 660
        XCORE_PRINT("FE", "--- WARNING --- font: missing character %c requested\n", (char)c);
    }

    return &tMissingCharGlyph;
}

/**
  \brief Formats text (vsnprintf style) into a string, sized to fit.
  \param fmt  Format string.
  \param va   Its arguments.
  \param out  Receives the text (its size includes the terminating zero).
*/
// 0x82F2E710
void vformatf(const char *fmt, char *va, xcore::xstring<37,0> &out)
{
    const int length = vsnprintf(NULL, 0, fmt, va);
    if (length != 0)
    {
        out.resize(length + 1);
        vsnprintf(out.begin(), out.size(), fmt, va);
    }
}

/**
  \brief Width of formatted text at the current scale.
  \param fmt  Format string; the arguments follow.
  \return     The width.
*/
// 0x82F2E7C8
float cFont::TextExtentf(const char *fmt, ...) const
{
    xcore::xstring<37,0> txt;
    va_list va;
    va_start(va, fmt);
    vformatf(fmt, va, txt);
    va_end(va);
    return TextExtent(txt.c_str());
}

/**
  \brief Pen advance of a character.
  \param c          The character.
  \param baseScale  Whether to scale it by the base scale.
  \return           The advance.
*/
// 0x82EFBD88
float cFont::CharAdvance(char c, bool baseScale) const
{
    float advance = 0.0f;
    const tGlyph *glyph = FindChar(c);
    if (glyph != NULL)
        advance = glyph->advance;

    if (baseScale)
        return m_baseScale.X().GetFloat() * advance;
    else
        return advance;
}

/**
  \brief Draws text centered on x.
*/
// 0x82F3DB30
void cFont::CenterText(float x, float y, const char *txt)
{
    Text(x - TextExtent(txt) * 0.5f, y, txt);
}

/**
  \brief Draws text centered on x, at depth z.
*/
// 0x82F3C270
void cFont::CenterText(float x, float y, float z, const char *txt)
{
    Text(x - TextExtent(txt) * 0.5f, y, z, txt);
}

/**
  \brief Formats text and draws it centered on x.
*/
// 0x82F3DBD0
void cFont::VCenterTextf(float x, float y, const char *fmt, char *va)
{
    xcore::xstring<37,0> txt;
    vformatf(fmt, va, txt);
    CenterText(x, y, txt.c_str());
}

/**
  \brief Draws text right-aligned to x.
*/
// 0x82F3DC80
void cFont::RightText(float x, float y, const char *txt)
{
    Text(x - TextExtent(txt), y, txt);
}

/**
  \brief Formats text and draws it right-aligned to x.
*/
// 0x82F3DD18
void cFont::VRightTextf(float x, float y, const char *fmt, char *va)
{
    xcore::xstring<37,0> txt;
    vformatf(fmt, va, txt);
    RightText(x, y, txt.c_str());
}

} // namespace Render
} // namespace Sk8
