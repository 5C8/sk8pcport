// (c) Electronic Arts. All Rights Reserved.

/// \file
/// LionRECBuilder: builds the vertices of the Lion particle emitters of one render job (sprites,
/// quads, tilted quads and ribbons) and records each emitter's run of vertices as a LionRECBucket.

#include "sparticle.h"
#include "lionrec/lionrecbuilder.h"
#include "lionrec/lionrecvertexformats.h"
#include "renderengine/vertexiterator.h"
#include "scaffold/core/math/math.h"
#include "particleemitter.h"  // cParticleEmitter (Lion)
#include "particlelocator.h"  // cParticleLocator (Lion)
#include <math.h>
#include <string.h>

namespace vpu = rw::math::vpu;

/// The job's vertex iterator over LionRECVertexFormat1 vertices.
typedef renderengine::VertexIterator4<renderengine::VertexTypeFloat3, renderengine::VertexTypeUByte4N, renderengine::VertexTypeFloat4, renderengine::VertexTypeFloat2> VertexFmt1Iterator;

/// cParticleDescriptor::mShape values, in the order of the Lion particle parser's SHAPE names.
#define kShapeSprite      0
#define kShapeQuad        1
#define kShapeBox         2
#define kShapeTilt        3
#define kShapeAxis        4
#define kShapeRibbonQuad  5
#define kShapeRibbonTilt  6
#define kShapeRibbonAxis  7
#define kShapeMesh        8
#define kShapeMeshSprites 9

/// cParticleMaterial::mShader values, in the order of the Lion particle parser's shader names.
#define kShaderLion              0
#define kShaderLionNorm          1
#define kShaderLionParallax      2
#define kShaderLionWarp          3
#define kShaderLionIncandescence 4
#define kShaderLionEnvironment   5
#define kShaderLionBloom         6
#define kShaderLionCube          7

/// cParticleMaterial::mAnimTexOptions values: how a particle steps through the texture's frames.
enum
{
    kAnimTexNone = 0,
    kAnimTexRandomPlayback = 1,
    kAnimTexPlaybackOnce = 2,
    kAnimTexPlayOverLifetime = 3
};

/// cParticleMaterial::mUCoordOption and mVCoordOption values.
enum
{
    kCoordNormal = 0,
    kCoordFlipped = 1,
    kCoordRandom = 2    ///< Flipped for the particles whose sParticle::mUVOptions bit says so.
};

/// sParticle::mUVOptions bits.
enum
{
    kUVOptionFlipU = 1,             ///< Flip U when the material's U option is kCoordRandom.
    kUVOptionFlipV = 2,             ///< Flip V when the material's V option is kCoordRandom.
    kUVOptionRibbonEmitNumberU = 4  ///< Ribbon U from the particle's emission number.
};

/// cParticleBehaviour::mFlags bits of the end-on handling of tilted quads and ribbons.
enum
{
    kBehaviourEndOnActive = 1 << cParticleBehaviour::eDO_ENDON_ACTIVE_SHIFT,
    kBehaviourEndOnSprite = 1 << cParticleBehaviour::eDO_ENDON_SPRITE_SHIFT
};

/**
  \brief Renders an emitter into a cube map: not supported by this renderer, does nothing.
  \param apEmitter  The emitter.
  \param aTime      Time to read the particles at.
*/
// 0x837AC760
void LionRECBuilder::EmitterCubeRender(cParticleEmitter *apEmitter, const cTime &aTime)
{
}

/**
  \brief Builds the vertices of a screen-space emitter (eDO_SCREENRENDER): every particle becomes a
         2 x 2 quad at the origin, which covers the screen in clip space.
  \param apEmitter      The emitter.
  \param aTime          Time to read the particles at.
  \param aEmitterIndex  Index of the emitter in the job; only the first mData.mEmitterRender
                        emitters are built.
*/
// 0x837B31D8
void LionRECBuilder::EmitterScreenRender(cParticleEmitter *apEmitter, const cTime &aTime, unsigned int aEmitterIndex)
{
    sParticle lParticle[cParticleBucket::ePARTICLE_LIMIT];

    RenderGroupBegin(apEmitter->mpBindings->mWorldIndex, apEmitter);

    for (cParticleBucket *pBucket = apEmitter->mpBucket; pBucket != NULL; pBucket = pBucket->mpEmitterNext)
    {
        unsigned int particleCount = 0;
        if (pBucket->GetFirst(&lParticle[0], aTime, apEmitter->mpBindings->mWorldIndex))
        {
            do
            {
                // Only the z rotation of a screen particle is kept.
                sParticle &particle = lParticle[particleCount];
                particle.mPos.SetX(0.0f);
                particle.mPos.SetY(0.0f);
                particle.mPos.SetZ(0.0f);
                particle.mSize.Set(2.0f, 2.0f, 1.0f, 0.0f);
                particle.mRot.SetX(0.0f);
                particle.mRot.SetY(0.0f);
                ++particleCount;
            }
            while (pBucket->GetNext(&lParticle[particleCount], apEmitter->mpBindings->mWorldIndex));

            if (particleCount != 0 && aEmitterIndex < mData.mEmitterRender)
            {
                Render(lParticle, cParticleBucket::GetRenderMatrices(apEmitter->mpBindings->mWorldIndex), particleCount, apEmitter);
            }
        }
    }

    RenderGroupEnd(apEmitter->mpBindings->mWorldIndex, apEmitter);
}

/**
  \brief Builds the vertices of an emitter's particles, bucket by bucket (nothing when the emitter
         has no behaviour or its group has faded out).
  \param apEmitter      The emitter.
  \param aTime          Time to read the particles at.
  \param aEmitterIndex  Index of the emitter in the job; only the first mData.mEmitterRender
                        emitters are built.
*/
// 0x837B33E0
void LionRECBuilder::EmitterRender(cParticleEmitter *apEmitter, const cTime &aTime, unsigned int aEmitterIndex)
{
    sParticle lParticle[16];
    vpu::Matrix44 lParticlePoints[17];

    RenderGroupBegin(apEmitter->mpBindings->mWorldIndex, apEmitter);

    if (apEmitter->mpDescriptor->mpBehaviour != NULL && mAlpha > 0.0f)
    {
        for (cParticleBucket *pBucket = apEmitter->mpBucket; pBucket != NULL; pBucket = pBucket->mpEmitterNext)
        {
            unsigned int particleCount = 0;
            if (pBucket->GetFirst(&lParticle[0], aTime, apEmitter->mpBindings->mWorldIndex))
            {
                do
                {
                    ++particleCount;
                }
                while (pBucket->GetNext(&lParticle[particleCount], apEmitter->mpBindings->mWorldIndex));

                if (particleCount != 0 && aEmitterIndex < mData.mEmitterRender)
                {
                    Render_2(lParticle, cParticleBucket::GetRenderMatrices(apEmitter->mpBindings->mWorldIndex), lParticlePoints, particleCount, apEmitter);
                }
            }
        }
    }

    RenderGroupEnd(apEmitter->mpBindings->mWorldIndex, apEmitter);
}

/**
  \brief Builds the job's vertices (the work function of its CParticleBuildJob): takes the vertex
         stream, buckets and depth biases from mData, then builds every used emitter that is not
         cell-rendered, screen-space emitters through EmitterScreenRender and visible ones through
         EmitterRender.
*/
// 0x837B3500
void LionRECBuilder::DoWork()
{
    if (mData.mEmitterCount != 0)
    {
        mpNumBuckets = static_cast<unsigned int *>(mData.mpNumBuckets);
        *mpNumBuckets = 0;
        mNearBias = mData.mNearBias;
        mFarBias = mData.mFarBias;
        mNumCurrentVertexFmt1 = 0;
        mNumPrevEmitters = 0;
        mCurrentVertexFmt1Pos = static_cast<LionRECVertexFormat1 *>(mData.mpVertexPositions[0]);
        mpVertexFmt1Iterator = static_cast<VertexFmt1Iterator *>(mData.mpVertexIterators[0]);
        mpBuckets = static_cast<LionRECBucket *>(mData.mpBuckets);

        cParticleEmitter *pEmitters = static_cast<cParticleEmitter *>(mData.mpEmitters);
        for (unsigned int emitterIndex = 0; emitterIndex < mData.mEmitterCount; ++emitterIndex)
        {
            cParticleEmitter *pEmitter = &pEmitters[emitterIndex];
            if (pEmitter->GetUsedFlag() && (pEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_CELLRENDER) == 0)
            {
                if ((pEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER) != 0)
                {
                    EmitterScreenRender(pEmitter, mData.mTime, emitterIndex);
                }
                else if (pEmitter->GetVisibleFlag())
                {
                    EmitterRender(pEmitter, mData.mTime, emitterIndex);
                }
            }
        }
    }
}

/**
  \brief Builds a run of particles with the renderer of the emitter's shape (boxes, ribbon quads
         and meshes are not built).
  \param apParticles     The particles.
  \param ppMatrices      Each particle's world matrix.
  \param aParticleCount  Number of particles.
  \param apEmitter       Their emitter.
*/
// 0x837B2F08
void LionRECBuilder::Render(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    if (aParticleCount != 0)
    {
        switch (apEmitter->mpDescriptor->mShape)
        {
            case kShapeSprite:
                RenderSprite(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            case kShapeQuad:
                RenderQuad(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            case kShapeTilt:
            case kShapeAxis:
                RenderTilt(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            case kShapeRibbonTilt:
            case kShapeRibbonAxis:
                RenderRibbonTilt(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            // RenderMesh/RenderMeshSprites are empty: the calls vanish once inlined, but their cases
            // keep the jump table at all ten shapes, as in the binary.
            case kShapeMesh:
                RenderMesh(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            case kShapeMeshSprites:
                RenderMeshSprites(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            default:
                break;
        }
    }
}

/**
  \brief Builds a run of particles as Render does, sprites and quads through the vector unit
         versions, which write each particle's corners into pParticlePoints.
  \param apParticles      The particles.
  \param ppMatrices       Each particle's world matrix.
  \param pParticlePoints  Receives each sprite's or quad's corners (one per row).
  \param aParticleCount   Number of particles.
  \param apEmitter        Their emitter.
*/
// 0x837B2F78
void LionRECBuilder::Render_2(sParticle *apParticles, cMatrix **ppMatrices, vpu::Matrix44 *pParticlePoints, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    if (aParticleCount != 0)
    {
        switch (apEmitter->mpDescriptor->mShape)
        {
            case kShapeSprite:
                RenderSprite_2(apParticles, reinterpret_cast<vpu::Matrix44 **>(ppMatrices), pParticlePoints, aParticleCount, apEmitter);
                break;

            case kShapeQuad:
                RenderQuad_2(apParticles, reinterpret_cast<vpu::Matrix44 **>(ppMatrices), pParticlePoints, aParticleCount, apEmitter);
                break;

            case kShapeTilt:
            case kShapeAxis:
                RenderTilt(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            case kShapeRibbonTilt:
            case kShapeRibbonAxis:
                RenderRibbonTilt(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            // RenderMesh/RenderMeshSprites are empty: the calls vanish once inlined, but their cases
            // keep the jump table at all ten shapes, as in the binary.
            case kShapeMesh:
                RenderMesh(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            case kShapeMeshSprites:
                RenderMeshSprites(apParticles, ppMatrices, aParticleCount, apEmitter);
                break;

            default:
                break;
        }
    }
}

/**
  \brief Starts an emitter's vertices: no particles yet, and mAlpha from the emitter's squared
         horizontal (x/z) distance to the camera: 0 below mNearBias, 1 beyond mFarBias, linear in
         between.
  \param aIndex     Render group; unused.
  \param apEmitter  The emitter.
*/
// 0x837AC768
void LionRECBuilder::RenderGroupBegin(const unsigned int aIndex, cParticleEmitter *apEmitter)
{
    mNumParticles = 0;

    const cMatrix &locatorMatrix = apEmitter->mpBindings->mpLocator->GetMat();
    const float distanceX = locatorMatrix.wa.GetX() - mData.mCameraMatrix.wa.GetX();
    const float distanceZ = locatorMatrix.wa.GetZ() - mData.mCameraMatrix.wa.GetZ();
    const float distanceSquared = distanceX * distanceX + distanceZ * distanceZ;

    if (distanceSquared > mFarBias)
    {
        mAlpha = 1.0f;
    }
    else if (distanceSquared < mNearBias)
    {
        mAlpha = 0.0f;
    }
    else
    {
        mAlpha = (distanceSquared - mNearBias) / (mFarBias - mNearBias);
    }
}

/**
  \brief Ends an emitter's vertices: records the vertices built since RenderGroupBegin as a bucket,
         sorted by the emitter's squared distance to the camera.
  \param aIndex     Render group of the bucket.
  \param apEmitter  The emitter.
*/
// 0x837AE0D8
void LionRECBuilder::RenderGroupEnd(const unsigned int aIndex, cParticleEmitter *apEmitter)
{
    if (mNumParticles != 0)
    {
        const cMatrix &locatorMatrix = apEmitter->mpBindings->mpLocator->GetMat();
        const float distanceX = locatorMatrix.wa.GetX() - mData.mCameraMatrix.wa.GetX();
        const float distanceY = locatorMatrix.wa.GetY() - mData.mCameraMatrix.wa.GetY();
        const float distanceZ = locatorMatrix.wa.GetZ() - mData.mCameraMatrix.wa.GetZ();

        unsigned int verticesPerParticle;
        switch (apEmitter->mpDescriptor->mShape)
        {
            case kShapeRibbonQuad:
            case kShapeRibbonTilt:
            case kShapeRibbonAxis:
                // A ribbon point: one vertex on each side.
                verticesPerParticle = 2;
                break;

            case kShapeMesh:
                verticesPerParticle = 1;
                break;

            default:
                verticesPerParticle = 4;
                break;
        }

        const unsigned int firstVertex = mNumCurrentVertexFmt1;
        mNumCurrentVertexFmt1 = mNumParticles * verticesPerParticle + firstVertex;
        AddBucket(distanceX * distanceX + distanceY * distanceY + distanceZ * distanceZ, apEmitter, firstVertex, mNumParticles, aIndex);
    }
}

/**
  \brief Builds the emitter's locator matrix turned to face the camera: the locator's position, the
         z axis towards the camera, the x axis perpendicular to it and to world up (0, 1, 0).
  \param aLocator   Receives the matrix.
  \param apEmitter  The emitter.
*/
// 0x837AC808
void LionRECBuilder::BuildCameraOrientatedLocator(cMatrix &aLocator, cParticleEmitter *apEmitter)
{
    aLocator = apEmitter->mpBindings->mpLocator->GetMat();

    cVector zAxis;
    zAxis.Sub(mData.mCameraMatrix.wa, aLocator.wa);
    zAxis.Normalise();

    const cVector up(0.0f, 1.0f, 0.0f);
    cVector xAxis;
    xAxis.Cross(up, zAxis);
    xAxis.Normalise();

    cVector yAxis;
    yAxis.Cross(zAxis, xAxis);

    aLocator.SetAxisX(xAxis.GetX(), xAxis.GetY(), xAxis.GetZ(), 0.0f);
    aLocator.SetAxisY(yAxis.GetX(), yAxis.GetY(), yAxis.GetZ(), 0.0f);
    aLocator.SetAxisZ(zAxis.GetX(), zAxis.GetY(), zAxis.GetZ(), 0.0f);
}

/**
  \brief Vector unit version of BuildCameraOrientatedLocator: a look-at matrix from the locator's
         position to the camera, world y up.
  \param aLocator   Receives the matrix.
  \param apEmitter  The emitter.
*/
// 0x837AC9B0
void LionRECBuilder::BuildCameraOrientatedLocator_2(vpu::Matrix44 &aLocator, cParticleEmitter *apEmitter)
{
    vpu::Matrix44 cameraMatrix;
    memcpy(&cameraMatrix, &mData.mCameraMatrix, sizeof(cameraMatrix));

    const cMatrix &locatorMatrix = apEmitter->mpBindings->mpLocator->GetMat();
    aLocator = Math::Matrix44FromLookAtUpEyePos(vpu::Vector3(cameraMatrix.wAxis), vpu::GetVector3_YAxis(), vpu::Vector3(reinterpret_cast<const __vector4 &>(locatorMatrix.wa)));
}

/**
  \brief Builds camera-facing quads (sprites): the particle's size around the behaviour's pivot
         point, turned by its z rotation and laid along the camera's x and y axes at its world
         position (through its matrix, or the camera-oriented locator with eDO_FACECAMERA).
         Screen-space emitters keep the quads as they are.
  \param apParticles     The particles.
  \param ppMatrices      Each particle's world matrix.
  \param aParticleCount  Number of particles.
  \param apEmitter       Their emitter.
*/
// 0x837B1A10
void LionRECBuilder::RenderSprite(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    cParticleDescriptor *pDescriptor = apEmitter->mpDescriptor;
    cParticleMaterial *pMaterial = pDescriptor->mpMaterial;
    const float pivotOffsetX = pDescriptor->mpBehaviour->mPivotPoint.GetX();
    const float pivotOffsetY = pDescriptor->mpBehaviour->mPivotPoint.GetY();
    cVector Points[4];
    cMatrix currLoc;

    if ((pDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
    {
        BuildCameraOrientatedLocator(currLoc, apEmitter);
    }

    sParticle *pParticle = apParticles;
    for (unsigned int particlesLeft = aParticleCount; particlesLeft != 0; --particlesLeft)
    {
        // Corners: left/bottom, left/top, right/bottom, right/top, the pivot point at the origin.
        const float left = -(pParticle->mSize.GetX() * pivotOffsetX);
        const float bottom = -(pParticle->mSize.GetY() * pivotOffsetY);
        const float right = pParticle->mSize.GetX() + left;
        const float top = pParticle->mSize.GetY() + bottom;

        const float angle = pParticle->mRot.GetZ();
        if (angle == 0.0f)
        {
            Points[0].Set(left, bottom, 0.0f);
            Points[1].Set(left, top, 0.0f);
            Points[2].Set(right, bottom, 0.0f);
            Points[3].Set(right, top, 0.0f);
        }
        else
        {
            const float cosAngle = cosf(angle);
            const float sinAngle = sinf(angle);
            Points[0].Set(cosAngle * left + sinAngle * bottom, cosAngle * bottom - sinAngle * left, 0.0f);
            Points[1].Set(cosAngle * left + sinAngle * top, cosAngle * top - sinAngle * left, 0.0f);
            Points[2].Set(cosAngle * right + sinAngle * bottom, cosAngle * bottom - sinAngle * right, 0.0f);
            Points[3].Set(cosAngle * right + sinAngle * top, cosAngle * top - sinAngle * right, 0.0f);
        }

        if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER) == 0)
        {
            cVector position;
            if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
            {
                position = currLoc.Apply(pParticle->mPos);
            }
            else
            {
                position = (*ppMatrices)->Apply(pParticle->mPos);
            }

            // operator+ adds x, y and z; the w of the sum (and so of the points) is left unset.
            for (unsigned int point = 0; point < 4; ++point)
            {
                Points[point] = mData.mCameraMatrix.ApplyAxes(Points[point]) + position;
            }
        }

        BuildQuadFmt1(Points, pMaterial, apEmitter, pParticle);
        ++pParticle;
        ++ppMatrices;
    }
}

/**
  \brief Vector unit version of RenderSprite: the unit quad around the pivot point, scaled by the
         particle's size and rotated by its xyz rotation, laid along the camera's axes at its world
         position; the corners go to pParticlePoints, then BuildQuadFmt1_2 writes the vertices.
  \param apParticles      The particles.
  \param ppMatrices       Each particle's world matrix.
  \param pParticlePoints  Receives each quad's corners (one per row).
  \param aParticleCount   Number of particles.
  \param apEmitter        Their emitter.
*/
// 0x837B1DE0
void LionRECBuilder::RenderSprite_2(sParticle *apParticles, vpu::Matrix44 **ppMatrices, vpu::Matrix44 *pParticlePoints, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    cParticleMaterial *pMaterial = apEmitter->mpDescriptor->mpMaterial;

    // Corners of the unit quad, one per row, moved so that the pivot point is the origin.
    vpu::Matrix44 unitQuadPoints(vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f),
                                 vpu::Vector4(0.0f, 1.0f, 0.0f, 1.0f),
                                 vpu::Vector4(1.0f, 1.0f, 0.0f, 1.0f),
                                 vpu::Vector4(1.0f, 0.0f, 0.0f, 1.0f));
    {
        const vpu::Vector3 &pivotPoint = reinterpret_cast<const vpu::Vector3 &>(apEmitter->mpDescriptor->mpBehaviour->mPivotPoint);
        const vpu::Matrix44 pivotTranslation = vpu::Matrix44FromTranslation(-pivotPoint);
        unitQuadPoints = vpu::Mult(unitQuadPoints, pivotTranslation);
    }

    // The camera's axes; its translation becomes each particle's world position.
    vpu::Matrix44 backMat;
    {
        vpu::Matrix44 cameraMatrix;
        memcpy(&cameraMatrix, &mData.mCameraMatrix, sizeof(cameraMatrix));
        backMat = cameraMatrix;
    }

    vpu::Matrix44 currLoc;
    if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
    {
        BuildCameraOrientatedLocator_2(currLoc, apEmitter);
    }

    sParticle *pParticle = apParticles;
    vpu::Matrix44 *pPoints = pParticlePoints;
    for (unsigned int particlesLeft = aParticleCount; particlesLeft != 0; --particlesLeft)
    {
        const vpu::Quaternion rotQuat = vpu::QuaternionFromEulerXYZ(reinterpret_cast<const vpu::Vector3 &>(pParticle->mRot));
        const vpu::Matrix44 transformMat = vpu::Matrix44FromScaleQuaternion(reinterpret_cast<const vpu::Vector3 &>(pParticle->mSize), rotQuat);
        *pPoints = vpu::Mult(unitQuadPoints, transformMat);

        if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER) == 0)
        {
            vpu::Vector4 position(reinterpret_cast<const __vector4 &>(pParticle->mPos));
            position.SetW(1.0f);

            const vpu::Matrix44 &locator = ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0) ? currLoc : **ppMatrices;
            backMat.wAxis = vpu::Mult(position, locator);
            *pPoints = vpu::Mult(*pPoints, backMat);
        }

        ++pParticle;
        ++ppMatrices;
        ++pPoints;
    }

    BuildQuadFmt1_2(pParticlePoints, pMaterial, apEmitter, apParticles, aParticleCount);
}

/**
  \brief Builds quads in the particle's own frame: the size around the behaviour's pivot point
         (the pivot's z as a depth offset), rotated by the particle's rotation, moved to its
         position and transformed by its matrix (or the camera-oriented locator with
         eDO_FACECAMERA); screen-space emitters skip the transform.
  \param apParticles     The particles.
  \param ppMatrices      Each particle's world matrix.
  \param aParticleCount  Number of particles.
  \param apEmitter       Their emitter.
*/
// 0x837B2180
void LionRECBuilder::RenderQuad(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    cParticleDescriptor *pDescriptor = apEmitter->mpDescriptor;
    const cVector &pivotPoint = pDescriptor->mpBehaviour->mPivotPoint;
    cParticleMaterial *pMaterial = pDescriptor->mpMaterial;
    const float pivotOffsetX = pivotPoint.GetX();
    const float pivotOffsetY = pivotPoint.GetY();
    const float pivotOffsetZ = pivotPoint.GetZ();
    cVector Points[4];
    cMatrix RotMat;
    cMatrix currLoc;

    sParticle *pParticle = apParticles;
    for (unsigned int particlesLeft = aParticleCount; particlesLeft != 0; --particlesLeft)
    {
        // Corners: left/bottom, left/top, right/bottom, right/top, the pivot point at the origin.
        const float left = -(pParticle->mSize.GetX() * pivotOffsetX);
        const float bottom = -(pParticle->mSize.GetY() * pivotOffsetY);
        const float right = pParticle->mSize.GetX() + left;
        const float top = pParticle->mSize.GetY() + bottom;
        const float depth = pParticle->mSize.GetZ() * pivotOffsetZ;

        if (pParticle->mRot.GetX() == 0.0f && pParticle->mRot.GetY() == 0.0f)
        {
            const float angle = pParticle->mRot.GetZ();
            if (angle == 0.0f)
            {
                Points[0].Set(left, bottom, depth);
                Points[1].Set(left, top, depth);
                Points[2].Set(right, bottom, depth);
                Points[3].Set(right, top, depth);
            }
            else
            {
                const float cosAngle = cosf(angle);
                const float sinAngle = sinf(angle);
                Points[0].Set(cosAngle * left + sinAngle * bottom, cosAngle * bottom - sinAngle * left, depth);
                Points[1].Set(cosAngle * left + sinAngle * top, cosAngle * top - sinAngle * left, depth);
                Points[2].Set(cosAngle * right + sinAngle * bottom, cosAngle * bottom - sinAngle * right, depth);
                Points[3].Set(cosAngle * right + sinAngle * top, cosAngle * top - sinAngle * right, depth);
            }
        }
        else
        {
            // ApplyAxes leaves the w of its result (and so of the points) unset.
            RotMat.BuildRotate(pParticle->mRot);
            Points[0].Set(left, bottom, depth);
            Points[1].Set(left, top, depth);
            Points[2].Set(right, bottom, depth);
            Points[3].Set(right, top, depth);
            for (unsigned int point = 0; point < 4; ++point)
            {
                Points[point] = RotMat.ApplyAxes(Points[point]);
            }
        }

        for (unsigned int point = 0; point < 4; ++point)
        {
            Points[point].Add(Points[point], pParticle->mPos);
        }

        if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER) == 0)
        {
            if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
            {
                BuildCameraOrientatedLocator(currLoc, apEmitter);
                for (unsigned int point = 0; point < 4; ++point)
                {
                    Points[point] = currLoc.Apply(Points[point]);
                }
            }
            else
            {
                for (unsigned int point = 0; point < 4; ++point)
                {
                    Points[point] = (*ppMatrices)->Apply(Points[point]);
                }
            }
        }

        BuildQuadFmt1(Points, pMaterial, apEmitter, pParticle);
        ++pParticle;
        ++ppMatrices;
    }
}

/**
  \brief Vector unit version of RenderQuad: the unit quad around the pivot point, scaled by the
         particle's size, rotated by its xyz rotation and moved to its position times the
         behaviour's mScale, then transformed by its matrix (or the camera-oriented locator with
         eDO_FACECAMERA); the corners go to pParticlePoints, then BuildQuadFmt1_2 writes the
         vertices.
  \param apParticles      The particles.
  \param ppMatrices       Each particle's world matrix.
  \param pParticlePoints  Receives each quad's corners (one per row).
  \param aParticleCount   Number of particles.
  \param apEmitter        Their emitter.
*/
// 0x837B27B0
void LionRECBuilder::RenderQuad_2(sParticle *apParticles, vpu::Matrix44 **ppMatrices, vpu::Matrix44 *pParticlePoints, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    cParticleBehaviour *pBehaviour = apEmitter->mpDescriptor->mpBehaviour;
    cParticleMaterial *pMaterial = apEmitter->mpDescriptor->mpMaterial;

    // Corners of the unit quad, one per row, moved so that the pivot point is the origin.
    vpu::Matrix44 unitQuadPoints(vpu::Vector4(0.0f, 0.0f, 0.0f, 1.0f),
                                 vpu::Vector4(0.0f, 1.0f, 0.0f, 1.0f),
                                 vpu::Vector4(1.0f, 1.0f, 0.0f, 1.0f),
                                 vpu::Vector4(1.0f, 0.0f, 0.0f, 1.0f));
    {
        const vpu::Vector3 &pivotPoint = reinterpret_cast<const vpu::Vector3 &>(pBehaviour->mPivotPoint);
        const vpu::Matrix44 pivotTranslation = vpu::Matrix44FromTranslation(-pivotPoint);
        unitQuadPoints = vpu::Mult(unitQuadPoints, pivotTranslation);
    }

    vpu::Matrix44 currLoc;
    if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
    {
        BuildCameraOrientatedLocator_2(currLoc, apEmitter);
    }

    sParticle *pParticle = apParticles;
    vpu::Matrix44 *pPoints = pParticlePoints;
    for (unsigned int particlesLeft = aParticleCount; particlesLeft != 0; --particlesLeft)
    {
        const vpu::Quaternion rotQuat = vpu::QuaternionFromEulerXYZ(reinterpret_cast<const vpu::Vector3 &>(pParticle->mRot));
        const vpu::Vector3 &position = reinterpret_cast<const vpu::Vector3 &>(pParticle->mPos);
        const vpu::Matrix44 transformMat = vpu::Matrix44FromScaleQuaternionTranslation(reinterpret_cast<const vpu::Vector3 &>(pParticle->mSize), rotQuat, position * pBehaviour->mScale);
        *pPoints = vpu::Mult(unitQuadPoints, transformMat);

        if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_SCREENRENDER) == 0)
        {
            const vpu::Matrix44 &locator = ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0) ? currLoc : **ppMatrices;
            *pPoints = vpu::Mult(*pPoints, locator);
        }

        ++pParticle;
        ++ppMatrices;
        ++pPoints;
    }

    BuildQuadFmt1_2(pParticlePoints, pMaterial, apEmitter, apParticles, aParticleCount);
}

/**
  \brief Builds the four vertices of a quad and adds them to the vertex stream: positions from the
         points, UVs of the particle's animation frame, the colour with the group's alpha, and
         per shader the frame blend factor and/or warp factor in mMiscData.
  \param pPoints    The corners: left/bottom, left/top, right/bottom, right/top.
  \param pMaterial  The emitter's material.
  \param pEmitter   The emitter.
  \param pParticle  The particle.
*/
// 0x837AF578
void LionRECBuilder::BuildQuadFmt1(cVector *pPoints, cParticleMaterial *pMaterial, cParticleEmitter *pEmitter, sParticle *pParticle)
{
    LionRECVertexFormat1 Vertices[4];

    Vertices[0].SetXYZ(pPoints[0]);
    Vertices[1].SetXYZ(pPoints[1]);
    Vertices[2].SetXYZ(pPoints[2]);
    Vertices[3].SetXYZ(pPoints[3]);

    // With interframe blending the shader mixes this frame and the next by the fraction of the frame.
    float frameBlend = 0.0f;
    float nextFrame;
    if ((pMaterial->mFlags & cParticleMaterial::eFLAG_INTERFRAMEBLEND) != 0)
    {
        frameBlend = pParticle->mFrame - static_cast<float>(static_cast<int>(pParticle->mFrame));
        switch (pMaterial->mAnimTexOptions)
        {
            case kAnimTexRandomPlayback:
            case kAnimTexPlaybackOnce:
            case kAnimTexPlayOverLifetime:
                nextFrame = pParticle->mFrameNext;
                break;

            default:
                nextFrame = pParticle->mFrame + 1.0f;
                break;
        }
    }
    else
    {
        nextFrame = 0.0f;
    }
    BuildUVFmt1(Vertices, pMaterial, pParticle->mFrame, nextFrame, pParticle->mUVOptions);

    // mRGBA has red in the low byte, the vertex colour is a D3DCOLOR (ARGB): swap red and blue.
    const unsigned int rgba = pParticle->mRGBA;
    const unsigned char alpha = static_cast<unsigned char>(static_cast<float>(rgba >> 24) * mAlpha);
    const unsigned int color = (static_cast<unsigned int>(alpha) << 24) | ((rgba & 0xFF) << 16) | (rgba & 0xFF00) | ((rgba >> 16) & 0xFF);
    Vertices[0].SetColor(color);
    Vertices[1].SetColor(color);
    Vertices[2].SetColor(color);
    Vertices[3].SetColor(color);

    switch (pMaterial->mShader)
    {
        case kShaderLion:
        case kShaderLionNorm:
        case kShaderLionParallax:
        case kShaderLionEnvironment:
            Vertices[0].mMiscData.SetX(frameBlend);
            Vertices[1].mMiscData.SetX(frameBlend);
            Vertices[2].mMiscData.SetX(frameBlend);
            Vertices[3].mMiscData.SetX(frameBlend);
            break;

        case kShaderLionWarp:
            Vertices[0].mMiscData.SetX(pParticle->mWarpFactor);
            Vertices[1].mMiscData.SetX(pParticle->mWarpFactor);
            Vertices[2].mMiscData.SetX(pParticle->mWarpFactor);
            Vertices[3].mMiscData.SetX(pParticle->mWarpFactor);
            break;

        case kShaderLionIncandescence:
            Vertices[0].mMiscData.SetX(frameBlend);
            Vertices[1].mMiscData.SetX(frameBlend);
            Vertices[2].mMiscData.SetX(frameBlend);
            Vertices[3].mMiscData.SetX(frameBlend);
            Vertices[0].mMiscData.SetY(pParticle->mWarpFactor);
            Vertices[1].mMiscData.SetY(pParticle->mWarpFactor);
            Vertices[2].mMiscData.SetY(pParticle->mWarpFactor);
            Vertices[3].mMiscData.SetY(pParticle->mWarpFactor);
            break;

        default:
            break;
    }

    AddQuadVertFmt1(Vertices, pEmitter->mpBindings->mWorldIndex);
}

/**
  \brief Vector unit version of BuildQuadFmt1 for a run of particles: writes each quad's vertices
         straight into the vertex stream. Unlike BuildQuadFmt1 the warp shader gets the warp factor
         in mMiscData.y (x is 0), and shaders without misc data get zeros.
  \param pPoints         Each particle's corners, one per row (left/bottom, left/top, right/top,
                         right/bottom).
  \param pMaterial       The emitter's material.
  \param pEmitter        The emitter.
  \param pParticles      The particles.
  \param aParticleCount  Number of particles.
*/
// 0x837AF790
void LionRECBuilder::BuildQuadFmt1_2(vpu::Matrix44 *pPoints, cParticleMaterial *pMaterial, cParticleEmitter *pEmitter, sParticle *pParticles, const unsigned int aParticleCount)
{
    LionRECVertexFormat1 *pVertices[4];

    for (unsigned int particleIndex = 0; particleIndex < aParticleCount; ++particleIndex)
    {
        sParticle &particle = pParticles[particleIndex];
        const vpu::Matrix44 &points = pPoints[particleIndex];

        pVertices[0] = mCurrentVertexFmt1Pos;
        pVertices[1] = mCurrentVertexFmt1Pos + 1;
        pVertices[2] = mCurrentVertexFmt1Pos + 2;
        pVertices[3] = mCurrentVertexFmt1Pos + 3;
        mCurrentVertexFmt1Pos += 4;

        // mRGBA has red in the low byte, the vertex colour is a D3DCOLOR (ARGB): swap red and blue.
        const unsigned int rgba = particle.mRGBA;
        const unsigned char alpha = static_cast<unsigned char>(static_cast<float>(rgba >> 24) * mAlpha);
        const unsigned int color = (static_cast<unsigned int>(alpha) << 24) | ((rgba & 0xFF) << 16) | (rgba & 0xFF00) | ((rgba >> 16) & 0xFF);

        float frameBlend = 0.0f;
        float nextFrame;
        if ((pMaterial->mFlags & cParticleMaterial::eFLAG_INTERFRAMEBLEND) != 0)
        {
            frameBlend = particle.mFrame - static_cast<float>(static_cast<int>(particle.mFrame));
            switch (pMaterial->mAnimTexOptions)
            {
                case kAnimTexRandomPlayback:
                case kAnimTexPlaybackOnce:
                case kAnimTexPlayOverLifetime:
                    nextFrame = particle.mFrameNext;
                    break;

                default:
                    nextFrame = particle.mFrame + 1.0f;
                    break;
            }
        }
        else
        {
            nextFrame = 0.0f;
        }
        BuildUVFmt1_2(pVertices, pMaterial, particle.mFrame, nextFrame, particle.mUVOptions);

        float miscX = 0.0f;
        float miscY = 0.0f;
        switch (pMaterial->mShader)
        {
            case kShaderLion:
            case kShaderLionNorm:
            case kShaderLionParallax:
            case kShaderLionEnvironment:
                miscX = frameBlend;
                break;

            case kShaderLionWarp:
                miscY = particle.mWarpFactor;
                break;

            case kShaderLionIncandescence:
                miscX = frameBlend;
                miscY = particle.mWarpFactor;
                break;

            default:
                break;
        }

        pVertices[0]->SetXYZ(points.xAxis);
        pVertices[0]->SetColor(color);
        pVertices[0]->mMiscData.SetX(miscX);
        pVertices[0]->mMiscData.SetY(miscY);
        pVertices[1]->SetXYZ(points.yAxis);
        pVertices[1]->SetColor(color);
        pVertices[1]->mMiscData.SetX(miscX);
        pVertices[1]->mMiscData.SetY(miscY);
        pVertices[2]->SetXYZ(points.zAxis);
        pVertices[2]->SetColor(color);
        pVertices[2]->mMiscData.SetX(miscX);
        pVertices[2]->mMiscData.SetY(miscY);
        pVertices[3]->SetXYZ(points.wAxis);
        pVertices[3]->SetColor(color);
        pVertices[3]->mMiscData.SetX(miscX);
        pVertices[3]->mMiscData.SetY(miscY);
        ++mNumParticles;
    }
}

/**
  \brief Builds the two vertices of a ribbon point and adds them to the vertex stream: U runs along
         the ribbon (from the previous point's emission number plus the particle's U scale, or from
         the particle's own emission number), V across it (0 on the first vertex, 1 on the
         second).
  \param pPoints    The two sides of the ribbon at the particle.
  \param pMaterial  The emitter's material.
  \param pEmitter   The emitter.
  \param pParticle  The particle.
*/
// 0x837AE198
void LionRECBuilder::BuildRibbonPointFmt1(cVector *pPoints, cParticleMaterial *pMaterial, cParticleEmitter *pEmitter, sParticle *pParticle)
{
    LionRECVertexFormat1 Vertices[2];

    Vertices[0].SetXYZ(pPoints[0]);
    Vertices[1].SetXYZ(pPoints[1]);

    float u;
    if ((pParticle->mUVOptions & kUVOptionRibbonEmitNumberU) == 0)
    {
        u = (static_cast<float>(mNumPrevEmitters) + pParticle->mUScale) * pMaterial->mRibbonStretch;
    }
    else
    {
        u = static_cast<float>(pParticle->mEmitNumber) * pMaterial->mRibbonStretch;
    }
    Vertices[0].SetUs(u, u);
    Vertices[0].SetVs(0.0f, 0.0f);
    Vertices[1].SetUs(u, u);
    Vertices[1].SetVs(1.0f, 1.0f);

    // mRGBA has red in the low byte, the vertex colour is a D3DCOLOR (ARGB): swap red and blue.
    const unsigned int rgba = pParticle->mRGBA;
    const unsigned char alpha = static_cast<unsigned char>(static_cast<float>(rgba >> 24) * mAlpha);
    const unsigned int color = (static_cast<unsigned int>(alpha) << 24) | ((rgba & 0xFF) << 16) | (rgba & 0xFF00) | ((rgba >> 16) & 0xFF);
    Vertices[0].SetColor(color);
    Vertices[1].SetColor(color);

    if (pMaterial->mShader == kShaderLionWarp)
    {
        Vertices[0].mMiscData.SetX(pParticle->mWarpFactor);
        Vertices[1].mMiscData.SetX(pParticle->mWarpFactor);
    }
    else if (pMaterial->mShader == kShaderLionIncandescence)
    {
        Vertices[0].mMiscData.SetY(pParticle->mWarpFactor);
        Vertices[1].mMiscData.SetY(pParticle->mWarpFactor);
    }

    AddRibbonPointFmt1(Vertices, pEmitter->mpBindings->mWorldIndex);

    // The next point's U continues from this particle's emission number.
    mNumPrevEmitters = pParticle->mEmitNumber;
}

/**
  \brief Builds quads along each particle's segment (mPos to mPos1). Normally a tilted quad: the
         segment, mSize.y long and widened by mSize.x across the view direction, its pivot point at
         mPos; with eDO_ENDON_SPRITE it is kept at least mEndOnScale wide and faded out as the view
         lines up with the segment. With eDO_ENDON_ACTIVE as well, an end-on sprite instead: a
         camera-facing quad at the segment's pivot point, faded in as the view lines up with the
         segment.
  \param apParticles     The particles; the end-on handling changes their alpha.
  \param ppMatrices      Each particle's world matrix.
  \param aParticleCount  Number of particles.
  \param apEmitter       Their emitter.
*/
// 0x837AF9E0
void LionRECBuilder::RenderTilt(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    cParticleDescriptor *pDescriptor = apEmitter->mpDescriptor;
    cParticleBehaviour *pBehaviour = pDescriptor->mpBehaviour;
    cParticleMaterial *pMaterial = pDescriptor->mpMaterial;
    const unsigned int behaviourFlags = pBehaviour->mFlags;
    const float pivotOffsetX = pBehaviour->mPivotPoint.GetX();
    const float pivotOffsetY = pBehaviour->mPivotPoint.GetY();
    cVector Points[4];

    if ((behaviourFlags & kBehaviourEndOnActive) != 0 && (behaviourFlags & kBehaviourEndOnSprite) != 0)
    {
        sParticle *pParticle = apParticles;
        for (unsigned int particlesLeft = aParticleCount; particlesLeft != 0; --particlesLeft)
        {
            // The sprite's corners, as RenderSprite builds them.
            const float left = -(pParticle->mSize.GetX() * pivotOffsetX);
            const float bottom = -(pParticle->mSize.GetY() * pivotOffsetY);
            const float right = pParticle->mSize.GetX() + left;
            const float top = pParticle->mSize.GetY() + bottom;

            const float angle = pParticle->mRot.GetZ();
            if (angle == 0.0f)
            {
                Points[0].Set(left, bottom, 0.0f);
                Points[1].Set(left, top, 0.0f);
                Points[2].Set(right, bottom, 0.0f);
                Points[3].Set(right, top, 0.0f);
            }
            else
            {
                const float cosAngle = cosf(angle);
                const float sinAngle = sinf(angle);
                Points[0].Set(cosAngle * left + sinAngle * bottom, cosAngle * bottom - sinAngle * left, 0.0f);
                Points[1].Set(cosAngle * left + sinAngle * top, cosAngle * top - sinAngle * left, 0.0f);
                Points[2].Set(cosAngle * right + sinAngle * bottom, cosAngle * bottom - sinAngle * right, 0.0f);
                Points[3].Set(cosAngle * right + sinAngle * top, cosAngle * top - sinAngle * right, 0.0f);
            }

            const float endOnEndAngle = pBehaviour->mEndOnEndAngle;
            const float endOnStartAngle = pBehaviour->mEndOnStartAngle;

            cVector start;
            cVector end;
            if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
            {
                cMatrix currLoc;
                BuildCameraOrientatedLocator(currLoc, apEmitter);
                start = currLoc.Apply(pParticle->mPos);
                end = currLoc.Apply(pParticle->mPos1);
            }
            else
            {
                start = (*ppMatrices)->Apply(pParticle->mPos);
                end = (*ppMatrices)->Apply(pParticle->mPos1);
            }

            // Unit direction of the segment; straight up when its ends coincide.
            cVector direction;
            direction.Sub(end, start);
            direction.Normalise();
            if (direction.SquaredLength() == 0.0f)
            {
                direction.Set(0.0f, 1.0f, 0.0f);
            }

            // The segment, mSize.y long, its pivot point at the start.
            cVector length;
            length.Mul(direction, pParticle->mSize.GetY());
            cVector pivotOffset;
            pivotOffset.Mul(length, pivotOffsetY);
            cVector segmentStart;
            segmentStart.Sub(start, pivotOffset);
            cVector segmentEnd;
            segmentEnd.Add(segmentStart, length);

            // Fade in as the view from the segment's middle lines up with the segment.
            cVector segmentMiddle;
            segmentMiddle.Lerp(segmentStart, segmentEnd, 0.5f);
            cVector toCamera;
            toCamera.Sub(mData.mCameraMatrix.wa, segmentMiddle);
            toCamera.Normalise();
            const float alignment = toCamera.Dot(direction);
            const float alignmentSquared = alignment * alignment;
            float fade = 0.0f;
            if (alignmentSquared > endOnStartAngle)
            {
                if (alignmentSquared >= endOnEndAngle)
                {
                    fade = 1.0f;
                }
                else
                {
                    fade = (alignmentSquared - endOnStartAngle) / (endOnEndAngle - endOnStartAngle);
                }
            }
            const float alpha = static_cast<float>(pParticle->mRGBA >> 24) * (1.0f / 255.0f);
            pParticle->mRGBA = (static_cast<int>(fade * alpha * 255.0f) << 24) | (pParticle->mRGBA & 0x00FFFFFF);

            // Lay the sprite along the camera's axes at the segment's pivot point. operator+ adds
            // x, y and z; the w of the sum (and so of the points) is left unset.
            cVector centre;
            centre.Add(segmentStart, pivotOffset);
            for (unsigned int point = 0; point < 4; ++point)
            {
                Points[point] = mData.mCameraMatrix.ApplyAxes(Points[point]) + centre;
            }

            BuildQuadFmt1(Points, pMaterial, apEmitter, pParticle);
            ++pParticle;
            ++ppMatrices;
        }
    }
    else
    {
        sParticle *pParticle = apParticles;
        for (unsigned int particlesLeft = aParticleCount; particlesLeft != 0; --particlesLeft)
        {
            cVector start;
            cVector end;
            if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
            {
                cMatrix currLoc;
                BuildCameraOrientatedLocator(currLoc, apEmitter);
                start = currLoc.Apply(pParticle->mPos);
                end = currLoc.Apply(pParticle->mPos1);
            }
            else
            {
                start = (*ppMatrices)->Apply(pParticle->mPos);
                end = (*ppMatrices)->Apply(pParticle->mPos1);
            }

            // Unit direction of the segment; straight up when its ends coincide.
            cVector segment;
            segment.Sub(end, start);
            cVector direction = segment;
            direction.Normalise();
            if (direction.SquaredLength() == 0.0f)
            {
                direction.Set(0.0f, 1.0f, 0.0f);
            }

            // Widen across the view from the pivot point of the segment.
            cVector pivot;
            pivot.Mul(segment, pivotOffsetY);
            pivot.Add(pivot, start);
            cVector toCamera;
            toCamera.Sub(mData.mCameraMatrix.wa, pivot);
            toCamera.Normalise();
            cVector width;
            width.Cross(direction, toCamera);
            const bool endOnSprite = (pBehaviour->mFlags & kBehaviourEndOnSprite) != 0;
            if (endOnSprite)
            {
                // Keep the quad at least mEndOnScale wide when it is seen end-on.
                float widthScale = width.Length();
                width.Normalise();
                if (pBehaviour->mEndOnScale > widthScale)
                {
                    widthScale = pBehaviour->mEndOnScale;
                }
                width.Mul(width, widthScale);
            }

            // The segment, mSize.y long and mSize.x wide, its pivot point at the start.
            cVector length;
            length.Mul(direction, pParticle->mSize.GetY());
            width.Mul(width, pParticle->mSize.GetX());
            cVector pivotOffset;
            pivotOffset.Mul(length, pivotOffsetY);
            cVector segmentStart;
            segmentStart.Sub(start, pivotOffset);
            cVector segmentEnd;
            segmentEnd.Add(segmentStart, length);

            if (endOnSprite)
            {
                // Fade out as the view from the segment's middle lines up with the segment, down
                // to mEndOnAlphaFade.
                const float endOnAlphaFade = pBehaviour->mEndOnAlphaFade;
                const float endOnStartAngle = pBehaviour->mEndOnStartAngle;
                const float endOnEndAngle = pBehaviour->mEndOnEndAngle;
                cVector segmentMiddle;
                segmentMiddle.Lerp(segmentStart, segmentEnd, 0.5f);
                cVector toMiddle;
                toMiddle.Sub(mData.mCameraMatrix.wa, segmentMiddle);
                toMiddle.Normalise();
                const float alignment = toMiddle.Dot(direction);
                const float alignmentSquared = alignment * alignment;
                float fade = 1.0f;
                if (alignmentSquared > endOnStartAngle)
                {
                    if (alignmentSquared >= endOnEndAngle)
                    {
                        fade = 0.0f;
                    }
                    else
                    {
                        fade = 1.0f - (alignmentSquared - endOnStartAngle) / (endOnEndAngle - endOnStartAngle);
                    }
                }
                if (endOnAlphaFade > fade)
                {
                    fade = endOnAlphaFade;
                }
                const float alpha = static_cast<float>(pParticle->mRGBA >> 24) * (1.0f / 255.0f);
                pParticle->mRGBA = (static_cast<int>(fade * alpha * 255.0f) << 24) | (pParticle->mRGBA & 0x00FFFFFF);
            }

            // Corners: start/left, end/left, start/right, end/right, the pivot point's x across.
            cVector widthOffset;
            widthOffset.Mul(width, pivotOffsetX);
            Points[0].Sub(segmentStart, widthOffset);
            Points[1].Sub(segmentEnd, widthOffset);
            Points[2].Add(Points[0], width);
            Points[3].Add(Points[1], width);
            for (unsigned int point = 0; point < 4; ++point)
            {
                Points[point].SetW(0.0f);
            }

            BuildQuadFmt1(Points, pMaterial, apEmitter, pParticle);
            ++pParticle;
            ++ppMatrices;
        }
    }
}

/**
  \brief Builds a ribbon point per particle: the segment mPos to mPos1 is shortened to mSize.y
         around the pivot point and widened by mSize.x across the view direction, and its start
         becomes the two sides of the ribbon (see RenderTilt for the eDO_ENDON_SPRITE handling).
  \param apParticles     The particles; the end-on handling changes their alpha.
  \param ppMatrices      Each particle's world matrix.
  \param aParticleCount  Number of particles.
  \param apEmitter       Their emitter.
*/
// 0x837AE348
void LionRECBuilder::RenderRibbonTilt(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
    cParticleDescriptor *pDescriptor = apEmitter->mpDescriptor;
    cParticleBehaviour *pBehaviour = pDescriptor->mpBehaviour;
    cParticleMaterial *pMaterial = pDescriptor->mpMaterial;
    const float pivotOffsetX = pBehaviour->mPivotPoint.GetX();
    const float pivotOffsetY = pBehaviour->mPivotPoint.GetY();
    cVector Points[2];
    cMatrix currLoc;

    if (aParticleCount == 0)
    {
        return;
    }

    Points[0].SetW(0.0f);
    Points[1].SetW(0.0f);

    sParticle *pParticle = apParticles;
    for (unsigned int particlesLeft = aParticleCount; particlesLeft != 0; --particlesLeft)
    {
        cVector start;
        cVector end;
        if ((apEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_FACECAMERA) != 0)
        {
            BuildCameraOrientatedLocator(currLoc, apEmitter);
            start = currLoc.Apply(pParticle->mPos);
            end = currLoc.Apply(pParticle->mPos1);
        }
        else
        {
            start = (*ppMatrices)->Apply(pParticle->mPos);
            end = (*ppMatrices)->Apply(pParticle->mPos1);
        }

        // Unit direction of the segment; straight up when its ends coincide.
        cVector segment;
        segment.Sub(end, start);
        cVector direction = segment;
        direction.Normalise();
        if (direction.SquaredLength() == 0.0f)
        {
            direction.Set(0.0f, 1.0f, 0.0f);
        }

        // Widen across the view from the pivot point of the segment.
        cVector pivot;
        pivot.Mul(segment, pivotOffsetY);
        pivot.Add(pivot, start);
        cVector toCamera;
        toCamera.Sub(mData.mCameraMatrix.wa, pivot);
        toCamera.Normalise();
        cVector width;
        width.Cross(direction, toCamera);
        const bool endOnSprite = (pBehaviour->mFlags & kBehaviourEndOnSprite) != 0;
        if (endOnSprite)
        {
            // Keep the ribbon at least mEndOnScale wide when it is seen end-on.
            float widthScale = width.Length();
            width.Normalise();
            if (pBehaviour->mEndOnScale > widthScale)
            {
                widthScale = pBehaviour->mEndOnScale;
            }
            width.Mul(width, widthScale);
        }

        // The segment, mSize.y long and mSize.x wide, its pivot point at the start.
        width.Mul(width, pParticle->mSize.GetX());
        cVector length;
        length.Mul(direction, pParticle->mSize.GetY());
        cVector pivotOffset;
        pivotOffset.Mul(length, pivotOffsetY);
        cVector segmentStart;
        segmentStart.Sub(start, pivotOffset);

        if (endOnSprite)
        {
            // Fade out as the view from the segment's middle lines up with the segment, down to
            // mEndOnAlphaFade.
            cVector segmentEnd;
            segmentEnd.Add(segmentStart, length);
            cVector segmentMiddle;
            segmentMiddle.Lerp(segmentStart, segmentEnd, 0.5f);
            cVector toMiddle;
            toMiddle.Sub(mData.mCameraMatrix.wa, segmentMiddle);
            toMiddle.Normalise();
            const float alignment = toMiddle.Dot(direction);
            const float alignmentSquared = alignment * alignment;
            float fade = 1.0f;
            if (alignmentSquared > pBehaviour->mEndOnStartAngle)
            {
                if (alignmentSquared >= pBehaviour->mEndOnEndAngle)
                {
                    fade = 0.0f;
                }
                else
                {
                    fade = 1.0f - (alignmentSquared - pBehaviour->mEndOnStartAngle) / (pBehaviour->mEndOnEndAngle - pBehaviour->mEndOnStartAngle);
                }
            }
            if (pBehaviour->mEndOnAlphaFade > fade)
            {
                fade = pBehaviour->mEndOnAlphaFade;
            }
            const float alpha = static_cast<float>(pParticle->mRGBA >> 24) * (1.0f / 255.0f);
            pParticle->mRGBA = (static_cast<int>(fade * alpha * 255.0f) << 24) | (pParticle->mRGBA & 0x00FFFFFF);
        }

        // The two sides of the ribbon, the pivot point's x across.
        cVector widthOffset;
        widthOffset.Mul(width, pivotOffsetX);
        Points[0].Sub(segmentStart, widthOffset);
        Points[1].Add(Points[0], width);

        BuildRibbonPointFmt1(Points, pMaterial, apEmitter, pParticle);
        ++pParticle;
        ++ppMatrices;
    }
}

/**
  \brief Builds mesh particles: not supported by this renderer, does nothing.
*/
// 0x837ACA78
void LionRECBuilder::RenderMesh(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
}

/**
  \brief Builds mesh sprite particles: not supported by this renderer, does nothing.
*/
// 0x837ACA80
void LionRECBuilder::RenderMeshSprites(sParticle *apParticles, cMatrix **ppMatrices, const unsigned int aParticleCount, cParticleEmitter *apEmitter)
{
}

/**
  \brief Sets the UVs of a quad's four vertices (left/bottom, left/top, right/bottom, right/top):
         set 1 the current frame's rectangle, set 2 the next frame's (the whole texture without
         multiframe), flipped per the material's U and V options.
  \param pVertices           The four vertices.
  \param pMaterial           The emitter's material.
  \param aCurrFrame          Current animation frame.
  \param aNextFrame          Next animation frame (interframe blending).
  \param aUVOptions          The particle's mUVOptions (kUVOptionFlipU/kUVOptionFlipV).
*/
// 0x837AE860
void LionRECBuilder::BuildUVFmt1(LionRECVertexFormat1 *pVertices, cParticleMaterial *pMaterial, const float aCurrFrame, const float aNextFrame, const unsigned int aUVOptions)
{
    float u0Set1;
    float v0Set1;
    float u1Set1;
    float v1Set1;
    float u0Set2;
    float v0Set2;
    float u1Set2;
    float v1Set2;

    if ((pMaterial->mFlags & cParticleMaterial::eFLAG_MULTIFRAME) != 0)
    {
        const float frameWidth = 1.0f / pMaterial->mXFrames;
        const float frameHeight = 1.0f / pMaterial->mYFrames;
        BuildMultiFrameUV(pMaterial, aCurrFrame, frameWidth, frameHeight, u0Set1, v0Set1, u1Set1, v1Set1);
        BuildMultiFrameUV(pMaterial, aNextFrame, frameWidth, frameHeight, u0Set2, v0Set2, u1Set2, v1Set2);
    }
    else
    {
        u0Set1 = 0.0f;
        v0Set1 = 0.0f;
        u1Set1 = 1.0f;
        v1Set1 = 1.0f;
        u0Set2 = 0.0f;
        v0Set2 = 0.0f;
        u1Set2 = 1.0f;
        v1Set2 = 1.0f;
    }

    const unsigned int uOption = pMaterial->mUCoordOption;
    if (uOption == kCoordFlipped || (uOption == kCoordRandom && (aUVOptions & kUVOptionFlipU) != 0))
    {
        pVertices[0].SetUs(u1Set1, u1Set2);
        pVertices[1].SetUs(u1Set1, u1Set2);
        pVertices[2].SetUs(u0Set1, u0Set2);
        pVertices[3].SetUs(u0Set1, u0Set2);
    }
    else if (uOption == kCoordNormal || uOption == kCoordRandom)
    {
        pVertices[0].SetUs(u0Set1, u0Set2);
        pVertices[1].SetUs(u0Set1, u0Set2);
        pVertices[2].SetUs(u1Set1, u1Set2);
        pVertices[3].SetUs(u1Set1, u1Set2);
    }

    const unsigned int vOption = pMaterial->mVCoordOption;
    if (vOption == kCoordFlipped || (vOption == kCoordRandom && (aUVOptions & kUVOptionFlipV) != 0))
    {
        pVertices[0].SetVs(v0Set1, v0Set2);
        pVertices[1].SetVs(v1Set1, v1Set2);
        pVertices[2].SetVs(v0Set1, v0Set2);
        pVertices[3].SetVs(v1Set1, v1Set2);
    }
    else if (vOption == kCoordNormal || vOption == kCoordRandom)
    {
        pVertices[0].SetVs(v1Set1, v1Set2);
        pVertices[1].SetVs(v0Set1, v0Set2);
        pVertices[2].SetVs(v1Set1, v1Set2);
        pVertices[3].SetVs(v0Set1, v0Set2);
    }
}

/**
  \brief BuildUVFmt1 for the vertex order of BuildQuadFmt1_2 (left/bottom, left/top, right/top,
         right/bottom), the vertices given by pointer.
  \param ppVertices          The four vertices.
  \param pMaterial           The emitter's material.
  \param aCurrFrame          Current animation frame.
  \param aNextFrame          Next animation frame (interframe blending).
  \param aUVOptions          The particle's mUVOptions (kUVOptionFlipU/kUVOptionFlipV).
*/
// 0x837AEA38
void LionRECBuilder::BuildUVFmt1_2(LionRECVertexFormat1 **ppVertices, cParticleMaterial *pMaterial, const float aCurrFrame, const float aNextFrame, const unsigned int aUVOptions)
{
    float u0Set1;
    float v0Set1;
    float u1Set1;
    float v1Set1;
    float u0Set2;
    float v0Set2;
    float u1Set2;
    float v1Set2;

    if ((pMaterial->mFlags & cParticleMaterial::eFLAG_MULTIFRAME) != 0)
    {
        const float frameWidth = 1.0f / pMaterial->mXFrames;
        const float frameHeight = 1.0f / pMaterial->mYFrames;
        BuildMultiFrameUV(pMaterial, aCurrFrame, frameWidth, frameHeight, u0Set1, v0Set1, u1Set1, v1Set1);
        BuildMultiFrameUV(pMaterial, aNextFrame, frameWidth, frameHeight, u0Set2, v0Set2, u1Set2, v1Set2);
    }
    else
    {
        u0Set1 = 0.0f;
        v0Set1 = 0.0f;
        u1Set1 = 1.0f;
        v1Set1 = 1.0f;
        u0Set2 = 0.0f;
        v0Set2 = 0.0f;
        u1Set2 = 1.0f;
        v1Set2 = 1.0f;
    }

    const unsigned int uOption = pMaterial->mUCoordOption;
    if (uOption == kCoordFlipped || (uOption == kCoordRandom && (aUVOptions & kUVOptionFlipU) != 0))
    {
        ppVertices[0]->SetUs(u1Set1, u1Set2);
        ppVertices[1]->SetUs(u1Set1, u1Set2);
        ppVertices[2]->SetUs(u0Set1, u0Set2);
        ppVertices[3]->SetUs(u0Set1, u0Set2);
    }
    else if (uOption == kCoordNormal || uOption == kCoordRandom)
    {
        ppVertices[0]->SetUs(u0Set1, u0Set2);
        ppVertices[1]->SetUs(u0Set1, u0Set2);
        ppVertices[2]->SetUs(u1Set1, u1Set2);
        ppVertices[3]->SetUs(u1Set1, u1Set2);
    }

    const unsigned int vOption = pMaterial->mVCoordOption;
    if (vOption == kCoordFlipped || (vOption == kCoordRandom && (aUVOptions & kUVOptionFlipV) != 0))
    {
        ppVertices[0]->SetVs(v0Set1, v0Set2);
        ppVertices[1]->SetVs(v1Set1, v1Set2);
        ppVertices[2]->SetVs(v1Set1, v1Set2);
        ppVertices[3]->SetVs(v0Set1, v0Set2);
    }
    else if (vOption == kCoordNormal || vOption == kCoordRandom)
    {
        ppVertices[0]->SetVs(v1Set1, v1Set2);
        ppVertices[1]->SetVs(v0Set1, v0Set2);
        ppVertices[2]->SetVs(v0Set1, v0Set2);
        ppVertices[3]->SetVs(v1Set1, v1Set2);
    }
}

/**
  \brief The UV rectangle of one frame of a multiframe texture (frames in rows of mXFrames; frames
         from mFrameCount on wrap to frame 0).
  \param pMaterial  The material.
  \param aFrame     The frame (its integer part is used).
  \param aXFrames   Width of a frame in UV space (1 / mXFrames).
  \param aYFrames   Height of a frame in UV space (1 / mYFrames).
  \param aU0        Receives the left U.
  \param aV0        Receives the top V.
  \param aU1        Receives the right U.
  \param aV1        Receives the bottom V.
*/
// 0x837ACA88
void LionRECBuilder::BuildMultiFrameUV(cParticleMaterial *pMaterial, const float aFrame, const float aXFrames, const float aYFrames, float &aU0, float &aV0, float &aU1, float &aV1)
{
    // Frames past the last one wrap to frame 0, written branch-free in the original: the sign of
    // frm - mFrameCount is a mask that keeps frm only while it is below the frame count.
    int frm = static_cast<int>(aFrame);
    frm &= (frm - pMaterial->mFrameCount) >> 31;

    const int row = static_cast<int>(static_cast<float>(frm) * aXFrames);
    aU0 = static_cast<float>(frm - row * pMaterial->mXFrames);
    aV0 = static_cast<float>(row);
    aU0 *= aXFrames;
    aV0 *= aYFrames;
    aU1 = aU0 + aXFrames;
    aV1 = aV0 + aYFrames;
}

/**
  \brief Adds a quad's four vertices to the vertex stream in strip order (0, 1, 3, 2) and counts the
         particle.
  \param pVertices  The vertices: left/bottom, left/top, right/bottom, right/top.
  \param aGroup     Render group; unused.
*/
// 0x837ACB48
void LionRECBuilder::AddQuadVertFmt1(LionRECVertexFormat1 *pVertices, const unsigned int aGroup)
{
    *mCurrentVertexFmt1Pos = pVertices[0];
    ++mCurrentVertexFmt1Pos;
    *mCurrentVertexFmt1Pos = pVertices[1];
    ++mCurrentVertexFmt1Pos;
    *mCurrentVertexFmt1Pos = pVertices[3];
    ++mCurrentVertexFmt1Pos;
    *mCurrentVertexFmt1Pos = pVertices[2];
    ++mCurrentVertexFmt1Pos;
    ++mNumParticles;
}

/**
  \brief Adds a ribbon point's two vertices to the vertex stream and counts the particle.
  \param pVertices  The two vertices.
  \param aGroup     Render group; unused.
*/
// 0x837ACC10
void LionRECBuilder::AddRibbonPointFmt1(LionRECVertexFormat1 *pVertices, const unsigned int aGroup)
{
    *mCurrentVertexFmt1Pos = pVertices[0];
    ++mCurrentVertexFmt1Pos;
    *mCurrentVertexFmt1Pos = pVertices[1];
    ++mCurrentVertexFmt1Pos;
    ++mNumParticles;
}

/**
  \brief Records a run of vertices as the next bucket for LionRECRender: emitter, depth (0 for
         cell-rendered emitters), first vertex, particle count, the material's shader, render group
         and job.
  \param z             Depth of the bucket (squared distance to the camera).
  \param pEmitter      The emitter.
  \param index         First vertex of the run.
  \param numParticles  Number of particles in the run.
  \param aGroup        Render group.
*/
// 0x837ACC80
void LionRECBuilder::AddBucket(float z, cParticleEmitter *pEmitter, unsigned int index, unsigned int numParticles, unsigned int aGroup)
{
    if ((pEmitter->mpDescriptor->mFlags & cParticleDescriptor::eDO_CELLRENDER) != 0)
    {
        z = 0.0f;
    }

    mpBuckets[*mpNumBuckets].mDepth = z;
    mpBuckets[*mpNumBuckets].mpEmitter = pEmitter;
    mpBuckets[*mpNumBuckets].mIndex = index;
    mpBuckets[*mpNumBuckets].mNumParticles = numParticles;
    mpBuckets[*mpNumBuckets].mShader = pEmitter->mpDescriptor->mpMaterial->mShader;
    mpBuckets[*mpNumBuckets].mGroup = aGroup;
    mpBuckets[*mpNumBuckets].mJob = mData.mJob;
    ++*mpNumBuckets;
}
