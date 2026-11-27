// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SplashMan: loads the splash texture pack and draws the splash screen (letterboxed on 4:3),
/// with the legal text, the ESRB rating (North America) and a pulsing "loading" text.

#include "splashman.h"

#include "assets/gameassetmanager.h"
#include "assets/gameassets.h"
#include "fe/localize/languagemanager.h"
#include "receffects/stateman.h"
#include "render/font/font.h"
#include "render/font/fontmanager.h"
#include "render/graphicsman.h"
#include "render/RenderView.h"
#include "render/simpledraw.h"
#include "render/texturepackmanager.h"
#include "scaffold/util/singletonholder.h"

namespace Sk8 {

typedef cStateHandle<cDepthStateDefinition, renderengine::DepthStencilState>::AutoSetAndRestore AutoDepthState;
typedef cStateHandle<cBlendStateDefinition, renderengine::BlendState>::AutoSetAndRestore AutoBlendState;

/// \brief Constructs the splash manager: nothing loaded, enabled, the loading text fading in.
#line 24
SplashMan::SplashMan() : mbLoaded(false), mbLoadPending(false), mbUnloadPending(false)
{
    // mSplashTexPackID starts as the invalid asset ID (cAssetID()).

    mSplashTexture = NULL; mbShowLoad = false; mbEnabled = true;
    mAlpha = 0.0f; mAlphaDir = 0.01f; mLegalAlpha = 0.0f;
}

/// \brief Destroys the splash manager; the splash textures must have been unloaded.
// 0x82BEDB88
#line 33
SplashMan::~SplashMan()
{
    XCORE_ASSERT(mbLoaded==false);
}

/// \brief Starts loading the splash texture pack; Update finishes the load.
// 0x82BFA6F0
#line 40
void SplashMan::Load()
{
    mSplashTexPackID = SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> >::Get().LoadTexturePack("data\\content/textures/splashtextures" ASSMANEX_ARENA_EXT);
    mbLoadPending = true;
}

/// \brief Starts unloading the splash texture pack; Update finishes the unload.
// 0x82BFA790
#line 48
void SplashMan::Unload()
{
    SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> >::Get().UnloadTexturePack(mSplashTexPackID);
    mbUnloadPending = true;
}

/// \brief Finishes a pending load (gets the splash texture) or unload once the texture pack is in or out.
// 0x82BFA820
#line 56
void SplashMan::Update()
{
    if (mbLoadPending)
    {
        XCORE_ASSERT(!mbLoaded);
        if (SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> >::Get().IsTexturePackLoaded(mSplashTexPackID))
        {
            mbLoaded = true;
            mbLoadPending = false;

            tGameTextureAsset *splashAsset = SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> >::Get().GetRegistryObject<tGameTextureAsset>(assman::cAssetID("splash_screen.Texture"));
            mSplashTexture = splashAsset->mTexture;
            XCORE_ASSERT(mSplashTexture);
        }
    }

    if (mbUnloadPending)
    {
        XCORE_ASSERT(mbLoaded);
        if (!SingletonHolder<cTexturePackManager, DynamicMemorySingletonTypeTraits<cTexturePackManager> >::Get().IsTexturePackLoaded(mSplashTexPackID))
        {
            mbLoaded = false;
            mbUnloadPending = false;
            mSplashTexture = NULL;
        }
    }
}

/**
  \brief Draws the splash screen: the splash texture over a black screen, letterboxed to 16:9 on a
         4:3 screen; with ShowLoad, also the legal text (fading in), the ESRB rating (North America)
         and the loading text (pulsing). Without the texture, or when disabled, the screen is black.
*/
// 0x82C042B0
#line 87
void SplashMan::Render()
{
    if (mSplashTexture != NULL && mbEnabled)
    {
        rw::math::vpu::Vector4 blackVerts[4];
        rw::math::vpu::Vector4 verts[4];
        rw::math::vpu::Vector2 uv[4];
        char ScratchBuffer[32];
        char LegalBuffer[256];
        char ESRBBuffer[256];
        char esrbtitle[128];
        char FinalBuff[256];

        // The whole screen is black; the splash (16:9) covers the full screen in widescreen and a
        // centred letterbox band on a 4:3 screen.

        const unsigned int screenWidth = Render::GfxMan->GetScreenWidth();
        const unsigned int screenHeight = Render::GfxMan->GetScreenHeight();

        blackVerts[0] = rw::math::vpu::Vector4(0.0f, 0.0f, 0.5f, 1.0f);
        blackVerts[1] = rw::math::vpu::Vector4(static_cast<float>(screenWidth), 0.0f, 0.5f, 1.0f);
        blackVerts[2] = rw::math::vpu::Vector4(static_cast<float>(screenWidth), static_cast<float>(screenHeight), 0.5f, 1.0f);
        blackVerts[3] = rw::math::vpu::Vector4(0.0f, static_cast<float>(screenHeight), 0.5f, 1.0f);

        float top;
        float bottom;
        float left = 0.0f;
        float right = static_cast<float>(screenWidth);
#if !defined(EA_PLATFORM_XENON)
        // PC: any aspect: the 16:9 splash fitted inside the screen and centred (pillar- or letterboxed).
        {
            float splashWidth = static_cast<float>(screenWidth);
            if (splashWidth * 9.0f > static_cast<float>(screenHeight) * 16.0f)
                splashWidth = static_cast<float>(screenHeight) * 16.0f / 9.0f;
            const float splashHeight = splashWidth * 0.5625f;
            left = (static_cast<float>(screenWidth) - splashWidth) * 0.5f;
            right = left + splashWidth;
            top = (static_cast<float>(screenHeight) - splashHeight) * 0.5f;
            bottom = top + splashHeight;
        }
#else
        if (Render::GfxMan->IsWidescreen())
        {
            top = 0.0f; bottom = static_cast<float>(screenHeight);
        }
        else
        {
            const float splashHeight = static_cast<float>(screenWidth) * 0.5625f;  // 9/16 of the width
            top = (static_cast<float>(screenHeight) - splashHeight) * 0.5f;
            bottom = top + splashHeight;
        }
#endif

        verts[0] = rw::math::vpu::Vector4(left, top, 0.5f, 1.0f);
        verts[1] = rw::math::vpu::Vector4(right, top, 0.5f, 1.0f);
        verts[2] = rw::math::vpu::Vector4(right, bottom, 0.5f, 1.0f);
        verts[3] = rw::math::vpu::Vector4(left, bottom, 0.5f, 1.0f);
        uv[0] = rw::math::vpu::Vector2(0.0f, 0.0f);
        uv[1] = rw::math::vpu::Vector2(1.0f, 0.0f);
        uv[2] = rw::math::vpu::Vector2(1.0f, 1.0f);
        uv[3] = rw::math::vpu::Vector2(0.0f, 1.0f);

        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
        AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

        Render::SimpleDraw::QuadList(4, blackVerts, xcore::tRGBA::kBlack).Draw();
        Render::SimpleDraw::Draw_QuadListTextured(4, verts, uv, mSplashTexture, xcore::tRGBA::kWhite);

        // Loading: the legal text, the ESRB rating and the loading text, centred near the bottom.
        if (mbShowLoad)
        {
            Render::cFont *font = Render::GfxMan->fontMan->GetFont(Render::eFont_Trade);
            if (font != NULL)
            {
                const float centreX = static_cast<float>(screenWidth / 2);
                const float textY = static_cast<float>(screenHeight) * 0.8f;

                const unsigned int legalHash = EA::Localizer::LocalizerManager::StringHash("ID_LEGAL_LICENSE");
                EA::Localizer::LocalizerManager::GetPackedString(LegalBuffer, sizeof(LegalBuffer), legalHash, true);

                font->SetColor(xcore::tRGBA(1.0f, 1.0f, 1.0f, mLegalAlpha));
                font->CenterTextf(centreX, textY - 40.0f, 22.0f, 22.0f, LegalBuffer);

                // North America shows the ESRB rating: "<title> <description>".
                if (FE::LanguageManager::IsNorthAmerica())
                {
                    // The localizer labels (string hashes) of the ESRB description and title.
                    EA::Localizer::LocalizerManager::FormatString(ESRBBuffer, 0x28D18EFB);

                    // Both texts are used from their second character, as in the binary.
                    EA::Localizer::LocalizerManager::FormatString(esrbtitle, 0xDA775A1B);
                    rw::core::stdc::Snprintf(FinalBuff, 256, "%s %s", esrbtitle + 1, ESRBBuffer + 1);
                    font->CenterTextf(centreX, textY, 20.0f, 20.0f, FinalBuff);
                }

                // The legal text fades in; the loading text pulses (mAlpha between 0 and 1).
                const unsigned int loadingHash = EA::Localizer::LocalizerManager::StringHash("ID_COMMON_LOADING");
                EA::Localizer::LocalizerManager::GetPackedString(ScratchBuffer, sizeof(ScratchBuffer), loadingHash, true);

                if (mLegalAlpha < 1.0f)
                {
                    mLegalAlpha += 0.1f;
                }
                else
                {
                    mLegalAlpha = 1.0f;
                }

                font->SetColor(xcore::tRGBA(1.0f, 1.0f, 1.0f, mAlpha));
                font->CenterTextf(centreX, textY - 100.0f, 22.0f, 22.0f, ScratchBuffer);

                mAlpha += mAlphaDir;

                if (mAlpha >= 1.0f)
                {
                    mAlpha = 1.0f;
                    mAlphaDir = -0.01f;
                }
                else if (mAlpha <= 0.0f)
                {
                    mAlpha = 0.0f;
                    mAlphaDir = 0.01f;
                }
            }
        }
    }
    else
    {
        // No splash texture (or disabled): a black screen.
        rw::math::vpu::Vector4 verts[4];

        const unsigned int screenWidth = Render::GfxMan->GetScreenWidth();
        const unsigned int screenHeight = Render::GfxMan->GetScreenHeight();
        Render::GfxMan->SetCurrentCameraIndex(Render::CAMERAIDX_ORTHO_SCREENSPACE);
        AutoDepthState depthState(States::ZTestDisable_ZWriteDisable);
        AutoBlendState blendState(States::CSrcSrcAlpha_CDestInvSrcAlpha_Add);

        verts[0] = rw::math::vpu::Vector4(0.0f, 0.0f, 0.5f, 1.0f);
        verts[1] = rw::math::vpu::Vector4(static_cast<float>(screenWidth), 0.0f, 0.5f, 1.0f);
        verts[2] = rw::math::vpu::Vector4(static_cast<float>(screenWidth), static_cast<float>(screenHeight), 0.5f, 1.0f);
        verts[3] = rw::math::vpu::Vector4(0.0f, static_cast<float>(screenHeight), 0.5f, 1.0f);

        Render::SimpleDraw::QuadList(4, verts, xcore::tRGBA::kBlack).Draw();
    }
}

} // namespace Sk8
