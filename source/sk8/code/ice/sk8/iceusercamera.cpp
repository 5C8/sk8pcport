// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICECamera: the game's ICE camera, which drives the presentation's camera (matrix, field of view, depth of
/// field, letter box, fade) from ICE.

#include "iceusercamera.h"

#include "iceuserconversions.h"
#include "ICE/runtime/common/icemath.h"
#include "presentation/presentation.h"
#include "scene/isceneplayer.h"
#include "scene/scenemanager.h"

typedef SingletonHolder<Sk8::Scene::SceneManager, DynamicMemorySingletonTypeTraits<Sk8::Scene::SceneManager> > SceneManagerSingleton;

/**
  \brief Creates the camera.
*/
// 0x82A6ABC0
User_ICECamera::User_ICECamera()
{
}

/**
  \brief Creates the camera; the view is not used.
  \param viewID  The view.
*/
// 0x82A6ABD8
User_ICECamera::User_ICECamera(int viewID)
{
}

/**
  \brief Destroys the camera.
*/
// 0x82A6ABF0
User_ICECamera::~User_ICECamera()
{
}

/**
  \brief Resets the camera: nothing to do.
*/
// 0x82A6AC08
void User_ICECamera::Reset()
{
}

/**
  \brief Field of view of the presentation's ICE camera.
  \return  The field of view as an ICE angle (65536ths of a turn).
*/
// 0x82A71860
unsigned short User_ICECamera::GetFieldOfView() const
{
    return ICE::DegToAng(Sk8::Presentation::Get()->GetCameraPresentation().GetICEFOV());
}

/**
  \brief Sets the presentation's ICE camera matrix from an ICE camera matrix (converted to the game's axes).
  \param worldCamera  The camera matrix in ICE axes.
  \param t            Not used.
*/
// 0x82A718A0
void User_ICECamera::SetCameraMatrix(const ICE::Matrix4 &worldCamera, float t)
{
    ICE::Matrix4 w;
    ICE::User::ConvertMatrix4ToSkate(&w, &worldCamera);
    rw::math::vpu::Matrix44Affine mat;
    ICE::User::ConvertMatrix4Type(&mat, &w);
    Sk8::Presentation::Get()->GetCameraPresentation().SetICEMatrix(mat);
}

/**
  \brief Position of the presentation's camera in ICE axes.
  \return  The position (a function-local static, overwritten by each call).
*/
// 0x82A76E30
const ICE::Vector3 *User_ICECamera::GetPosition() const
{
    static ICE::Vector3 iceVec(0.0f, 0.0f, 0.0f);

    const rw::math::vpu::Matrix44Affine mat = Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix();
    const rw::math::vpu::Vector3 rwVec = mat.GetW();
    // Taken as an ICE vector in the game's axes first, then reordered to ICE's (x, y, z = game z, x, y).
    const ICE::Vector3 skatePosition(rwVec.GetX(), rwVec.GetY(), rwVec.GetZ());
    iceVec.x = skatePosition.z;
    iceVec.y = skatePosition.x;
    iceVec.z = skatePosition.y;
    return &iceVec;
}

/**
  \brief View direction of the presentation's camera in ICE axes: the camera's -z axis.
  \return  The direction (a function-local static, overwritten by each call).
*/
// 0x82A76EF8
const ICE::Vector3 *User_ICECamera::GetDirection() const
{
    static ICE::Vector3 iceVec(1.0f, 0.0f, 0.0f);

    const rw::math::vpu::Matrix44Affine mat = Sk8::Presentation::Get()->GetCameraPresentation().GetMatrix();
    const rw::math::vpu::Vector4 rwVec = rw::math::vpu::Mult(rw::math::vpu::Vector4(0.0f, 0.0f, -1.0f, 0.0f), mat);
    const ICE::Vector3 skateDirection(rwVec.GetX(), rwVec.GetY(), rwVec.GetZ());
    iceVec.x = skateDirection.z;
    iceVec.y = skateDirection.x;
    iceVec.z = skateDirection.y;
    return &iceVec;
}

/**
  \brief Sets the ICE screen fade colour.
  \param r  Red.
  \param g  Green.
  \param b  Blue.
  \param a  Opacity of the fade.
*/
// 0x82A6AC10
void User_ICECamera::SetFadeColor(float r, float g, float b, float a)
{
    Sk8::Presentation::Get()->GetPostfxPresentation().SetICEScreenFadeColor(r, g, b, a);
}

/**
  \brief Sets the playback speed of the current scene.
  \param multiplier  Scene time multiplier.
*/
// 0x82A77050
void User_ICECamera::SetSimTimeMultiplier(float multiplier)
{
    if (SceneManagerSingleton::IsValid())
    {
        Sk8::Scene::IScenePlayer *player = SceneManagerSingleton::Get().Player();
        if (player != NULL)
            player->SetSceneTimeMult(multiplier);
    }
}

/**
  \brief Sets the ICE letter box height.
  \param f  Height.
*/
// 0x82A719A0
void User_ICECamera::SetLetterBox(float f)
{
    Sk8::Presentation::Get()->GetCameraPresentation().SetICELetterBoxHeight(f);
}

/**
  \brief Sets the ICE depth of field depth.
  \param f  Depth.
*/
// 0x82A719B8
void User_ICECamera::SetDepthOfField(float f)
{
    Sk8::Presentation::Get()->GetCameraPresentation().SetICEDOFDepth(f);
}

/**
  \brief Sets the ICE depth of field focal distance.
  \param f  Focal distance.
*/
// 0x82A719D0
void User_ICECamera::SetFocalDistance(float f)
{
    Sk8::Presentation::Get()->GetCameraPresentation().SetICEDOFFocalDistance(f);
}

/**
  \brief Sets the ICE depth of field blur falloff.
  \param f  Falloff.
*/
// 0x82A719E8
void User_ICECamera::SetDOFFalloff(float f)
{
    Sk8::Presentation::Get()->GetCameraPresentation().SetICEDOFBlurFalloff(f);
}

/**
  \brief Sets the ICE depth of field maximum blur intensity.
  \param f  Intensity.
*/
// 0x82A71A00
void User_ICECamera::SetDOFMaxIntensity(float f)
{
    Sk8::Presentation::Get()->GetCameraPresentation().SetICEDOFBlurIntensity(f);
}

/**
  \brief Sets the field of view of the presentation's ICE camera.
  \param fov  The field of view as an ICE angle (65536ths of a turn).
*/
// 0x82A71A18
void User_ICECamera::SetFieldOfView(unsigned short fov)
{
    Sk8::Presentation::Get()->GetCameraPresentation().SetICEFOV(ICE::AngToDeg(fov));
}

/**
  \brief Sets the target distance: not used by the game.
  \param f  Distance.
*/
// 0x82A6AC48
void User_ICECamera::SetTargetDistance(float f)
{
}
