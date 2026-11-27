// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The visual director's ribbon markers: arrows and signup markers (one entity), boxes and gates (a box
/// entity and its posts), placed each frame from the visual director's data.
#include "ribbontypes.h"

#include "ribbonpresentity.h"
#include "presentation/presentation.h"

namespace Sk8 {

using rw::math::vpu::Matrix44;
using rw::math::vpu::Matrix44Affine;
using rw::math::vpu::Vector3;
using rw::math::vpu::Vector4;

// The shader data holds 16-byte aligned attribute vectors; the ribbons read them as vpu vectors.
#define VPU_VECTOR4(attribVector) (*reinterpret_cast<const Vector4 *>(&(attribVector)))

/// Creates the arrow with the render data of the visual treatment datakey; its entity comes later.
// 0x82E05A20
#line 8
cRibbonArrow::cRibbonArrow(const unsigned __int64 &datakey) : mRenderData(datakey, 0)
{

    mEnable = false;
    mGraffiti = NULL;
}

/// Frees the entity; the arrow must have been purged (disabled) first.
// 0x82E05AB8
#line 12
cRibbonArrow::~cRibbonArrow()
{
    XCORE_ASSERT_MSG(!mEnable, "Call Purge() before deleting... ");
    delete mGraffiti;

    mGraffiti = NULL;
}

/// Removes the entity from the render views (when shown) and frees it; the arrow ends disabled.
// 0x82DF2030
#line 18
void cRibbonArrow::Purge()
{

    if (mGraffiti != NULL)
    {
        if (mEnable)
        {
            Presentation::Get()->GetRibbonPresentation().RmvRibbonEntityFrmRender(mGraffiti);
        }
        delete mGraffiti;
        mGraffiti = NULL;
    }
    mEnable = false;
}

/**
  \brief Shows or hides the arrow: enables its entity and adds it to or removes it from the render views.
  \param enable  True to show the arrow.
*/
// 0x82DF20E0
#line 32
void cRibbonArrow::SetEnable(bool enable)
{
    if (mEnable != enable)
    {
        mEnable = enable;
        if (mGraffiti != NULL)
        {
            mGraffiti->SetEnable(enable);
            RibbonPresentation &ribbons = Presentation::Get()->GetRibbonPresentation();


            if (enable)
            {
                ribbons.AddRibbonEntityToRender(mGraffiti);
            }
            else
            {
                ribbons.RmvRibbonEntityFrmRender(mGraffiti);
            }
        }
    }
}

/**
  \brief Creates the arrow's entity from a model instance (purging the previous one).
  \param pInstance  The arrow model.
*/
// 0x82E32B18
#line 51
void cRibbonArrow::AddInstance(pegasus::tInstance *pInstance)
{
    if (mGraffiti != NULL)
    {
        Purge();
    }
    mGraffiti = new (kMemCategory_Render, "RibbonPresEntity", EA::Allocator::MEM_PERM) RibbonPresEntity(pInstance);
    XCORE_ASSERT_MSG(mGraffiti != NULL, "Error: Can't create RibbonPresEntity, Maybe out of memory?");
}

/**
  \brief Places the arrow at point, facing the camera horizontally, and updates its look: beyond the
         technique distance it draws on top, scaled up with the distance; it fades out between the
         fade-out distances.
  \param point   World position of the arrow.
  \param dRealT  Real frame time.
*/
// 0x82E14E70
#line 60
void cRibbonArrow::Update(Vector3 point, float dRealT)
{
    if (mGraffiti != NULL)
    {
        const float techniqueDistance = mRenderData.technique_distance();
        Matrix44Affine mat(rw::math::vpu::GetMatrix44Affine_Identity());
        mat = Presentation::Get()->GetCameraPresentation().GetMatrix();
        const float distance = rw::math::vpu::Magnitude(point - mat.GetW());

        if (distance > techniqueDistance)
        {
            mTechniqueHash = Render::RenderMan::GetOnTheTopEffectHash();
            mScaleFactor = distance / techniqueDistance;
        }
        else
        {
            mTechniqueHash = Render::RenderMan::GetDefaultEffectHash();
            mScaleFactor = 1.0f;
        }

        mat = Presentation::Get()->GetCameraPresentation().GetMatrix();

        // Face the camera: the arrow's z axis is the camera's view direction flattened onto the ground.
        Vector3 vec = -mat.GetZ();
        vec.SetY(0.0f);
        vec = rw::math::vpu::Normalize(vec);
        const Vector3 right(vec.GetZ(), vec.GetY(), -vec.GetX());
        const Vector3 at(vec.GetX(), vec.GetY(), vec.GetZ());

        if (!mEnable)
        {
            SetEnable(true);
        }

        mat = Matrix44Affine(right, rw::math::vpu::GetVector3_YAxis(), at, point);
        mGraffiti->UpdateMatrix(Matrix44(mat));
        SetRenderData(mGraffiti);
        const float fadeoutEnd = mRenderData.fadeout_end();
        const float fadeoutStart = mRenderData.fadeout_start();
        mGraffiti->SetAlpha(rw::math::Min(rw::math::Max((distance - fadeoutEnd) / (fadeoutStart - fadeoutEnd), 0.0f), 1.0f));


        mGraffiti->Update(dRealT);
    }
}

/**
  \brief Gives an entity the arrow's look: the regular shader's colours and lights, the current
         technique and scale, the animation duration.
  \param pEntity  The entity.
*/
// 0x82E15348
#line 110
void cRibbonArrow::SetRenderData(RibbonPresEntity *pEntity)
{
    const Render::tVTShaderData &shader = mRenderData.regular_shader();
    pEntity->SetColour2d(VPU_VECTOR4(shader.m2DColor));
    pEntity->SetColour3d(VPU_VECTOR4(shader.m3DColor));
    pEntity->SetLightA(VPU_VECTOR4(shader.mLightADir), VPU_VECTOR4(shader.mLightAColor));
    pEntity->SetLightB(VPU_VECTOR4(shader.mLightBDir), VPU_VECTOR4(shader.mLightBColor));
    pEntity->SetTechnique(mTechniqueHash);
    pEntity->SetScaleFactor(mScaleFactor);
    pEntity->SetAnimDuration(mRenderData.anim_duration());
}

// 0x82E05B90
#line 123
cRibbonSignup::cRibbonSignup(const unsigned __int64 &datakey) : cRibbonArrow(datakey)
{
}

// 0x82E05BE0
#line 125
cRibbonSignup::~cRibbonSignup()
{
}

/**
  \brief Gives an entity the signup marker's look: the shader of its signup type (trasher, skater
         magazine, else regular), then as an arrow.
  \param pEntity  The entity.
*/
// 0x82E154E8
#line 129
void cRibbonSignup::SetRenderData(RibbonPresEntity *pEntity)
{
    const Render::tVTShaderData *pShader;
    if (mSignupType == VisualDirector::kVD_Signup_Type_Trasher)
        pShader = &mRenderData.trasher_shader();
    else if (mSignupType == VisualDirector::kVD_Signup_Type_SBM)
        pShader = &mRenderData.skatermag_shader();
    else
        pShader = &mRenderData.regular_shader();
    const Render::tVTShaderData &shader = *pShader;
    pEntity->SetColour2d(VPU_VECTOR4(shader.m2DColor));
    pEntity->SetColour3d(VPU_VECTOR4(shader.m3DColor));
    pEntity->SetLightA(VPU_VECTOR4(shader.mLightADir), VPU_VECTOR4(shader.mLightAColor));
    pEntity->SetLightB(VPU_VECTOR4(shader.mLightBDir), VPU_VECTOR4(shader.mLightBColor));
    pEntity->SetTechnique(mTechniqueHash);
    pEntity->SetScaleFactor(mScaleFactor);
    pEntity->SetAnimDuration(mRenderData.anim_duration());
}

/// Creates the box with the render data of the visual treatment datakey, a unit size and no entities.
// 0x82E05BF8
#line 145
cRibbonBox::cRibbonBox(const unsigned __int64 &datakey)
    : mRenderData(datakey, 0)
{
    mEnable = false;
    mGraffiti = NULL;
    mPostCount = 0;
    mBoxSize = Vector3(1.0f, 1.0f, 1.0f);
    for (unsigned char i = 0; i < kPostCount; ++i)
    {
        mPosts[i] = NULL;
    }
}

/// Frees the box and post entities; the box must have been purged (disabled) first.
// 0x82E05CF8
#line 155
cRibbonBox::~cRibbonBox()
{
    XCORE_ASSERT_MSG(!mEnable, "Call Purge() before deleting... ");
    delete mGraffiti;
    mGraffiti = NULL;
    for (unsigned char i = 0; i < mPostCount; ++i)
    {
        delete mPosts[i];
        mPosts[i] = NULL;
    }
}

/// Removes and frees the box and post entities; the box ends disabled.
// 0x82DFA7D0
#line 167
void cRibbonBox::Purge()
{
    RmvBox();
    RmvPost();
    mEnable = false;
}

/**
  \brief Shows or hides the box: enables its entities and adds them to or removes them from the render views.
  \param enable  True to show the box.
*/
// 0x82DF2190
#line 174
void cRibbonBox::SetEnable(bool enable)
{
    if (mEnable != enable)
    {
        mEnable = enable;
        RibbonPresentation &ribbons = Presentation::Get()->GetRibbonPresentation();
        if (mGraffiti != NULL)
        {
            mGraffiti->SetEnable(enable);


            if (enable)
            {
                ribbons.AddRibbonEntityToRender(mGraffiti);
            }
            else
            {
                ribbons.RmvRibbonEntityFrmRender(mGraffiti);
            }
        }
        if (mPosts[0] != NULL)
        {
            for (unsigned char i = 0; i < mPostCount; ++i)
            {
                mPosts[i]->SetEnable(enable);


                if (enable)
                {
                    ribbons.AddRibbonEntityToRender(mPosts[i]);
                }
                else
                {
                    ribbons.RmvRibbonEntityFrmRender(mPosts[i]);
                }
            }
        }
    }
}

/**
  \brief Creates the box entity from a model instance (purging the previous box) and takes the box
         size from its bounds: half the extent, measured from the ground (y = 0), each side at least
         0.01.
  \param pInstance  The box model.
*/
// 0x82E32BC8
#line 207
void cRibbonBox::AddBox(pegasus::tInstance *pInstance)
{
    if (mGraffiti != NULL)
    {
        Purge();
    }
    mGraffiti = new (kMemCategory_Render, "RibbonPresEntity", EA::Allocator::MEM_PERM) RibbonPresEntity(pInstance);
    XCORE_ASSERT_MSG(mGraffiti != NULL, "Error: Can't create RibbonPresEntity, Maybe out of memory?");




    const rw::math::vpu::VecFloat zero(0.0f);
    const rw::math::vpu::VecFloat minimumSize(0.01f);
    const rw::math::vpu::VecFloat half(0.5f);
    const pegasus::tAABB &bounds = mGraffiti->GetAABB();
    Vector4 boundsMin = bounds.m_Min;
    boundsMin.SetY(zero);
    mBoxSize = Vector3((bounds.m_Max - boundsMin) * half);
    if (zero >= mBoxSize.GetX()) mBoxSize.SetX(minimumSize);
    if (zero >= mBoxSize.GetY()) mBoxSize.SetY(minimumSize);
    if (zero >= mBoxSize.GetZ()) mBoxSize.SetZ(minimumSize);

}

/// Removes the box entity from the render views (when shown) and frees it.
// 0x82DF22B8
#line 228
void cRibbonBox::RmvBox()
{

    if (mGraffiti != NULL)
    {
        if (mEnable)
        {
            Presentation::Get()->GetRibbonPresentation().RmvRibbonEntityFrmRender(mGraffiti);
        }
        delete mGraffiti;
        mGraffiti = NULL;
    }
}

/**
  \brief Creates the post entities from a model instance (removing the previous ones).
  \param pInstance  The post model.
*/
// 0x82E32DC8
#line 241
void cRibbonBox::AddPost(pegasus::tInstance *pInstance)
{
    if (mPosts[0] != NULL)
    {
        RmvPost();
    }
    for (unsigned char i = 0; i < mPostCount; ++i)
    {
        mPosts[i] = new (kMemCategory_Render, "RibbonPresEntity", EA::Allocator::MEM_PERM) RibbonPresEntity(pInstance);
        XCORE_ASSERT_MSG(mPosts[i] != NULL, "Error: Can't create RibbonPresEntity, Maybe out of memory?");
    }
}

/// Removes the post entities from the render views (when shown) and frees them.
// 0x82DF2358
#line 253
void cRibbonBox::RmvPost()
{
    if (mPosts[0] != NULL)
    {

        RibbonPresentation &ribbons = Presentation::Get()->GetRibbonPresentation();
        for (unsigned char i = 0; i < mPostCount; ++i)
        {
            if (mEnable)
            {
                ribbons.RmvRibbonEntityFrmRender(mPosts[i]);
            }
            delete mPosts[i];
            mPosts[i] = NULL;
        }
    }
}

/**
  \brief Gives an entity the box's look: the regular shader's colours and lights, the current
         technique and scale, the animation duration.
  \param pEntity  The entity.
*/
// 0x82E156D8
#line 270
void cRibbonBox::SetRenderData(RibbonPresEntity *pEntity)
{
    const Render::tVTShaderData &shader = mRenderData.regular_shader();
    pEntity->SetColour2d(VPU_VECTOR4(shader.m2DColor));
    pEntity->SetColour3d(VPU_VECTOR4(shader.m3DColor));
    pEntity->SetLightA(VPU_VECTOR4(shader.mLightADir), VPU_VECTOR4(shader.mLightAColor));
    pEntity->SetLightB(VPU_VECTOR4(shader.mLightBDir), VPU_VECTOR4(shader.mLightBColor));
    pEntity->SetTechnique(mTechniqueHash);
    pEntity->SetScaleFactor(mScaleFactor);
    pEntity->SetAnimDuration(mRenderData.anim_duration());
}

/**
  \brief The scale from the model's box size to a box size.
  \param boxSize  The size wanted.
  \return         boxSize / mBoxSize, per axis.
*/
// 0x82DF2430
#line 282
Vector3 cRibbonBox::GetScaleFactor(const Vector3 &boxSize)
{
    return boxSize / mBoxSize;
}

/**
  \brief The box entity's transform for a visual director box: the box's transform scaled to its size
         and lowered by its height (the model stands on the ground); also picks the technique (drawn on
         top beyond the technique distance, scaled up with the distance).
  \param boxdata  The box.
  \return         The transform.
*/
// 0x82E15878
#line 286
Matrix44 cRibbonBox::CalculateTransformMatrix(const VisualDirector::VD_BoxInfo *boxdata)
{
    Matrix44 transform(boxdata->mFullTransform);
    const Vector3 scale = GetScaleFactor(boxdata->mSize);



    transform.GetX() *= scale.GetX();
    transform.GetY() *= scale.GetY();
    transform.GetZ() *= scale.GetZ();
    transform.GetW().GetY() -= boxdata->mSize.GetY();
    const Vector3 position(transform.GetW().mV);


    const float distance = rw::math::vpu::Magnitude(position - Presentation::Get()->GetCameraPresentation().GetMatrix().GetW());
    const float techniqueDistance = mRenderData.technique_distance();
    if (distance > techniqueDistance)
    {
        mTechniqueHash = Render::RenderMan::GetOnTheTopEffectHash();
        mScaleFactor = distance / techniqueDistance;
    }
    else
    {
        // Unlike cRibbonArrow::Update, the scale factor keeps its last value here (as the binary).
        mTechniqueHash = Render::RenderMan::GetDefaultEffectHash();
    }

    return transform;
}

/**
  \brief Places the box and its posts on a visual director box (only while the box is enabled). The
         posts stand at the corners of the box, scaled to its height only.
  \param boxdata  The box.
  \param dRealT   Real frame time.
*/
// 0x82E15B40
#line 311
void cRibbonBox::Update(const VisualDirector::VD_BoxInfo *boxdata, float dRealT)
{
    if (mEnable)
    {

        const Matrix44 mat = CalculateTransformMatrix(boxdata);

        if (mGraffiti != NULL)
        {
            mGraffiti->UpdateMatrix(mat);
            SetRenderData(mGraffiti);
            mGraffiti->Update(dRealT);
        }
        if (mPosts[0] != NULL)
        {
            // The corners of the box in its model space, on the ground.





            const Vector4 points[kPostCount] =
            {
                Vector4(static_cast<float>(mBoxSize.GetX()), 0.0f, static_cast<float>(mBoxSize.GetZ()), 1.0f),
                Vector4(-static_cast<float>(mBoxSize.GetX()), 0.0f, static_cast<float>(mBoxSize.GetZ()), 1.0f),
                Vector4(-static_cast<float>(mBoxSize.GetX()), 0.0f, -static_cast<float>(mBoxSize.GetZ()), 1.0f),
                Vector4(static_cast<float>(mBoxSize.GetX()), 0.0f, -static_cast<float>(mBoxSize.GetZ()), 1.0f),
            };
            for (int i = 0; i < mPostCount; ++i)
            {
                Matrix44 postMat(boxdata->mFullTransform);
                postMat.GetY() *= GetScaleFactor(boxdata->mSize).GetY();
                postMat.GetW() = points[i] * mat;
                RibbonPresEntity *post = mPosts[i];
                post->UpdateMatrix(postMat);
                SetRenderData(post);
                post->Update(dRealT);
            }
        }
    }
}

// 0x82E05E58
#line 346
cRibbon4PostBox::cRibbon4PostBox(const unsigned __int64 &datakey)
    : cRibbonBox(datakey)
{
    mPostCount = kPostCount;
}

// 0x82E05EB0
#line 349
cRibbon4PostBox::~cRibbon4PostBox()
{
}

/// A race gate: a box with two posts.
// 0x82E05EC8
#line 357
cRibbonRaceGate::cRibbonRaceGate(const unsigned __int64 &datakey)
    : cRibbonBox(datakey)
{
    mPostCount = 2;
    mIsFinish = 0;
}

/// Frees the gate entity; the gate must have been purged (disabled) first.
// 0x82E05F30
#line 361
cRibbonRaceGate::~cRibbonRaceGate()
{
    XCORE_ASSERT_MSG(!mEnable, "Call Purge() before deleting... ");
    delete mGraffiti;
    mGraffiti = NULL;
}

/**
  \brief Gives an entity the gate's look: the finish line, next gate or regular shader, then as a box.
  \param pEntity  The entity.
*/
// 0x82E16198
#line 367
void cRibbonRaceGate::SetRenderData(RibbonPresEntity *pEntity)
{
    const Render::tVTShaderData *pShader;
    if (mIsFinish)
        pShader = &mRenderData.finishgate_shader();
    else if (mIsNextGate)
        pShader = &mRenderData.nextgate_shader();
    else
        pShader = &mRenderData.regular_shader();
    const Render::tVTShaderData &shader = *pShader;
    pEntity->SetColour2d(VPU_VECTOR4(shader.m2DColor));
    pEntity->SetColour3d(VPU_VECTOR4(shader.m3DColor));
    pEntity->SetLightA(VPU_VECTOR4(shader.mLightADir), VPU_VECTOR4(shader.mLightAColor));
    pEntity->SetLightB(VPU_VECTOR4(shader.mLightBDir), VPU_VECTOR4(shader.mLightBColor));
    pEntity->SetTechnique(mTechniqueHash);
    pEntity->SetScaleFactor(mScaleFactor);
    pEntity->SetAnimDuration(mRenderData.anim_duration());
}

/**
  \brief Places the gate and its two posts on a visual director race gate and shows it; hides it while
         the gate is not valid. The posts stand at the two ends of the gate, scaled to its height only.
  \param gatedata  The gate.
  \param dRealT    Real frame time.
*/
// 0x82E16390
#line 381
void cRibbonRaceGate::Update(const VisualDirector::VD_RaceGate *gatedata, float dRealT)
{
    if (gatedata->IsValid())
    {
        const Matrix44 mat = CalculateTransformMatrix(gatedata);


        mIsFinish = gatedata->IsFinishLine();
        mIsNextGate = gatedata->IsNextGate();
        if (mGraffiti != NULL)
        {
            mGraffiti->UpdateMatrix(mat);
            SetRenderData(mGraffiti);
            mGraffiti->Update(dRealT);
        }
        if (mPosts[0] != NULL)
        {
            // The ends of the gate in its model space, on the ground.
            const Vector4 points[2] =
            {
                Vector4(static_cast<float>(mBoxSize.GetX()), 0.0f, 0.0f, 1.0f),
                Vector4(-static_cast<float>(mBoxSize.GetX()), 0.0f, 0.0f, 1.0f),
            };
            for (int i = 0; i < mPostCount; ++i)
            {
                Matrix44 postMat(gatedata->mFullTransform);
                postMat.GetY() *= GetScaleFactor(gatedata->mSize).GetY();
                postMat.GetW() = points[i] * mat;
                RibbonPresEntity *post = mPosts[i];
                post->UpdateMatrix(postMat);
                SetRenderData(post);
                post->Update(dRealT);
            }
        }
        if (!mEnable)
        {
            SetEnable(true);
        }
    }
    else
    {
        if (mEnable)
        {
            SetEnable(false);
        }
    }
}

/// A spot gate: a box with four posts.
// 0x82E05FF0
#line 429
cRibbonSpotGate::cRibbonSpotGate(const unsigned __int64 &datakey)
    : cRibbonBox(datakey)
{
    mPostCount = kPostCount;
    mIsFinish = 0;
}

// 0x82E06058
#line 433
cRibbonSpotGate::~cRibbonSpotGate()
{
}

/**
  \brief Gives an entity the gate's look: the finish line, next gate or regular shader, then as a box.
  \param pEntity  The entity.
*/
// 0x82E16B20
#line 436
void cRibbonSpotGate::SetRenderData(RibbonPresEntity *pEntity)
{
    const Render::tVTShaderData *pShader;
    if (mIsFinish)
        pShader = &mRenderData.finishgate_shader();
    else if (mIsNextGate)
        pShader = &mRenderData.nextgate_shader();
    else
        pShader = &mRenderData.regular_shader();
    const Render::tVTShaderData &shader = *pShader;
    pEntity->SetColour2d(VPU_VECTOR4(shader.m2DColor));
    pEntity->SetColour3d(VPU_VECTOR4(shader.m3DColor));
    pEntity->SetLightA(VPU_VECTOR4(shader.mLightADir), VPU_VECTOR4(shader.mLightAColor));
    pEntity->SetLightB(VPU_VECTOR4(shader.mLightBDir), VPU_VECTOR4(shader.mLightBColor));
    pEntity->SetTechnique(mTechniqueHash);
    pEntity->SetScaleFactor(mScaleFactor);
    pEntity->SetAnimDuration(mRenderData.anim_duration());
}

/**
  \brief Places the gate and its four posts on a visual director spot gate and shows it; hides it
         while the gate is not valid. The posts stand at the corners of the gate, scaled to its height only.
  \param gatedata  The gate.
  \param dRealT    Real frame time.
*/
// 0x82E16D18
#line 450
void cRibbonSpotGate::Update(const VisualDirector::VD_Gate *gatedata, float dRealT)
{
    if (gatedata->IsValid())
    {
        const Matrix44 mat = CalculateTransformMatrix(gatedata);


        mIsFinish = gatedata->IsFinishLine();
        mIsNextGate = gatedata->IsNextGate();
        if (mGraffiti != NULL)
        {
            mGraffiti->UpdateMatrix(mat);
            SetRenderData(mGraffiti);
            mGraffiti->Update(dRealT);
        }
        if (mPosts[0] != NULL)
        {
            // The corners of the gate in its model space, on the ground.
            const Vector4 points[kPostCount] =
            {
                Vector4(static_cast<float>(mBoxSize.GetX()), 0.0f, static_cast<float>(mBoxSize.GetZ()), 1.0f),
                Vector4(-static_cast<float>(mBoxSize.GetX()), 0.0f, static_cast<float>(mBoxSize.GetZ()), 1.0f),
                Vector4(-static_cast<float>(mBoxSize.GetX()), 0.0f, -static_cast<float>(mBoxSize.GetZ()), 1.0f),
                Vector4(static_cast<float>(mBoxSize.GetX()), 0.0f, -static_cast<float>(mBoxSize.GetZ()), 1.0f),
            };
            for (int i = 0; i < mPostCount; ++i)
            {
                Matrix44 postMat(gatedata->mFullTransform);
                postMat.GetY() *= GetScaleFactor(gatedata->mSize).GetY();
                postMat.GetW() = points[i] * mat;
                RibbonPresEntity *post = mPosts[i];
                post->UpdateMatrix(postMat);
                SetRenderData(post);
                post->Update(dRealT);
            }
        }
        if (!mEnable)
        {
            SetEnable(true);
        }
    }
    else
    {
        if (mEnable)
        {
            SetEnable(false);
        }
    }
}

} // namespace Sk8
