// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Audio::SFXCTL_3DObjPos: the 3D object position controller. It feeds the mixer the distances,
/// 16-bit azimuths and twist of a sound relative to the camera and player microphones, and the
/// Doppler (relative speed) inputs.

#include "sfxctl_3dobjpos.hpp"

#include <new>

#include "audio/microphone.hpp"
#include "audio/music/musictasks.h"
#include "rw/math/fpu/constants.h"
#include "rw/math/vpu.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/print.h"

// The asserts and prints report the original source lines (#line before each function and print).

/// Attribute collection "default" (Attrib::StringToKey("default")).
#define SFXCTL_3DOBJPOS_COLLECTION_DEFAULT 0xD7EDBD362D7D2152ull

namespace Sk8 {
namespace Audio {

typedef SingletonHolder<MicrophoneMan, DynamicMemorySingletonTypeTraits<MicrophoneMan> > MicrophoneManSingleton;

enum
{
    // Inputs of the 3D mixer preset this controller drives.
    kMixIn3DPlayerDistance = 0,     ///< distance to the player microphone in centimetres, -1 when detached
    kMixIn3DCameraDistance = 1,     ///< distance to the camera microphone in centimetres, -1 when detached
    kMixIn3DPlayerAzimuth = 2,      ///< angle of the object around the player microphone (0..0xFFFF)
    kMixIn3DCameraAzimuth = 3,      ///< angle of the object around the camera microphone (0..0xFFFF)
    kMixIn3DDirectional5 = 5,       ///< direction inputs cleared when the object has no direction
    kMixIn3DDirectional6 = 6,
    kMixIn3DTwist = 10,             ///< angle between the object's facing and the camera (0..0xFFFF)
    kMixIn3DPlayerRef = 11,         ///< m_PlayerRef
    kMixIn3DCarVelocity = 13,       ///< speed relative to the player microphone x 100, negative approaching
    kMixIn3DCameraVelocity = 14,    ///< speed relative to the camera microphone x 100, negative approaching
    kMixIn3DFlags = 15,             ///< kMixFlag* bits

    // Bits of kMixIn3DFlags.
    kMixFlagPositioned = 0x1,               ///< the controller follows a position
    kMixFlagCameraDopplerFlip = 0x40000000, ///< the camera-relative speed changed sign (passed the camera)
    kMixFlagCarDopplerFlip = 0x80000000,    ///< the player-relative speed changed sign (passed the player)

    kAngleMax = 0xFFFF,             ///< 16-bit angles: 0..0xFFFF is a full turn
    kAngleWrap = 0x10000
};

/// Shortest vector whose angle is computed (shorter ones give angle 0).
#define SFXCTL_3DOBJPOS_MIN_LENGTH 0.0001f

/// Metres to the centimetres of the distance and velocity mixer inputs.
#define SFXCTL_3DOBJPOS_METRES_TO_CM 100.0f

#line 16
SndBase::TypeInfo SFXCTL_3DObjPos::s_TypeInfo = { 65552, "SFXCTL_3DObjPos", &SFXCTL::s_TypeInfo, SFXCTL_3DObjPos::CreateObject };

// 0x82905760
#line 16
SndBase::TypeInfo *SFXCTL_3DObjPos::GetTypeInfo() const
{
    return &SFXCTL_3DObjPos::s_TypeInfo;
}

// 0x82905770
#line 16
const char *SFXCTL_3DObjPos::GetTypeName() const
{
    return SFXCTL_3DObjPos::s_TypeInfo.typeName;
}

/**
  \brief Creates a 3D object position controller.
  \param allocator  Non-zero: allocate in the memory category named after the type; zero: in the audio
                    memory category.
  \return           The new controller, or NULL when out of memory.
*/
// 0x82929138
#line 16
SndBase *SFXCTL_3DObjPos::CreateObject(unsigned int allocator)
{
    if (allocator == 0)
        return new (kMemCategory_Audio, "SFXCTL_3DObjPos", EA::Allocator::MEM_PERM) SFXCTL_3DObjPos;
    else
        return new (xcore::MemCategoryID(s_TypeInfo.typeName), EA::Allocator::MEM_PERM) SFXCTL_3DObjPos;
}

#line 18
int SFXCTL_3DObjPos::m_CameraAngle;
int SFXCTL_3DObjPos::m_PlayerAngle;
e3DPlayerMix SFXCTL_3DObjPos::PlayerMixMode;
ePOSMIXTYPE POSMIXTYPE;
SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> SFXCTL_3DObjPos::m_v2CameraAzimRef(rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(0.0f, 0.0f));
SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> SFXCTL_3DObjPos::m_v2PlayerAzimRef(rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(0.0f, 0.0f));
SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> SFXCTL_3DObjPos::m_v2ObjCopy(rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(0.0f, 0.0f), rw::math::vpu::Vector2(0.0f, 0.0f));

// 0x82922460
#line 30
SFXCTL_3DObjPos::SFXCTL_3DObjPos()
{
    m_fDistToRef[0][0] = 0.0f;
    m_fDistToRef[0][1] = 0.0f;
    m_fDistToRef[1][0] = 0.0f;
    m_fDistToRef[1][1] = 0.0f;
    m_v3Obj = SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector3 *>(NULL, NULL, NULL);
    m_PlayerRef = 0;

    mCameraAttrib.Change(SFXCTL_3DOBJPOS_COLLECTION_DEFAULT);
    mCameraOffset = mCameraAttrib.Camera_Offset();
}

// 0x82905788
#line 46
SFXCTL_3DObjPos::~SFXCTL_3DObjPos()
{
}

// 0x829057F0
#line 50
void SFXCTL_3DObjPos::SetPlayerRef(int i)
{
    m_PlayerRef = i;
}

/**
  \brief The angle of the object (m_v2ObjCopy) around a reference: the angle between the reference's
         direction and the vector from the reference to the object.
  \param v2azimRef  The reference (a microphone), flattened to the ground plane.
  \return           The angle as a 16-bit fraction of a full turn (0..0xFFFF), clockwise; 0 when the
                    object is at the reference or the reference has no direction.
*/
// 0x82929220
#line 55
int SFXCTL_3DObjPos::CalculateAngle(SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> v2azimRef)
{
    using namespace rw::math::vpu;

    int angle = 0;

    const Vector2 v2ToObj = m_v2ObjCopy.pos - v2azimRef.pos;
    const VecFloat minLength(SFXCTL_3DOBJPOS_MIN_LENGTH);
    const VecFloat distToObj = Magnitude(v2ToObj);
    const VecFloat refLength = Magnitude(v2azimRef.dir);

    if (distToObj >= minLength && refLength >= minLength)
    {
        const Vector2 v2ToObjNorm = v2ToObj / distToObj;
        const Vector2 v2RefDirNorm = v2azimRef.dir / refLength;
        const VecFloat cosAngle = Clamp(Dot(v2ToObjNorm, v2RefDirNorm), VecFloat(-1.0f), VecFloat(1.0f));

        // ACos gives 0..pi: the sign of the cross product tells which side of the reference the
        // object is on.
        angle = (int)(ACos(cosAngle) * 65535.0f * (1.0f / rw::math::fpu::TWO_PI)).GetFloat();
        if (Cross(v2ToObjNorm, v2RefDirNorm) > 0.0f)
            angle = kAngleMax - angle;
    }

    return angle;
}

/**
  \brief The twist of the object: how far its facing (m_v2ObjCopy.dir) turns away from a reference.
  \param v2azimRef  The reference (a microphone), flattened to the ground plane.
  \param intangle   The object's angle around the reference (CalculateAngle).
  \return           The angle of the vector from the object to the reference around the object's
                    facing, less intangle, as a 16-bit fraction of a full turn (0..0xFFFF).
*/
// 0x82929590
#line 84
int SFXCTL_3DObjPos::CalculateTwist(SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> v2azimRef, int intangle)
{
    using namespace rw::math::vpu;

    int emitterangle = 0;

    const Vector2 v2ToRef = v2azimRef.pos - m_v2ObjCopy.pos;
    const VecFloat minLength(SFXCTL_3DOBJPOS_MIN_LENGTH);
    const VecFloat objDirLength = Magnitude(m_v2ObjCopy.dir);
    const VecFloat distToRef = Magnitude(v2ToRef);

    if (objDirLength >= minLength && distToRef >= minLength)
    {
        const Vector2 v2ToRefNorm = v2ToRef / distToRef;
        const Vector2 v2ObjDirNorm = m_v2ObjCopy.dir / objDirLength;
        const VecFloat cosAngle = Clamp(Dot(v2ToRefNorm, v2ObjDirNorm), VecFloat(-1.0f), VecFloat(1.0f));

        emitterangle = (int)(ACos(cosAngle) * 65535.0f * (1.0f / rw::math::fpu::TWO_PI)).GetFloat();
        if (Cross(v2ToRefNorm, v2ObjDirNorm) < 0.0f)
            emitterangle = kAngleMax - emitterangle;
    }

    int twist;
    if (emitterangle > intangle)
        twist = emitterangle - intangle;
    else
        twist = intangle - emitterangle;

    if (twist < 0)
        twist += kAngleWrap;

    return twist;
}

/**
  \brief Feeds the mixer the single player 3D inputs: distances and angles of the object relative to
         the camera and player microphones, and its twist relative to the camera.
*/
// 0x82929920
#line 160
void SFXCTL_3DObjPos::GenerateSinglePlayerMix()
{
    using namespace rw::math::vpu;

    if (m_v3Obj.pos == NULL)
    {
        Set3DMix_Input(kMixIn3DCameraAzimuth, 0);
        Set3DMix_Input(kMixIn3DCameraDistance, -1);
        Set3DMix_Input(kMixIn3DPlayerAzimuth, 0);
        Set3DMix_Input(kMixIn3DPlayerDistance, -1);
    }
    else
    {
        m_v2ObjCopy.pos = Vector2(m_v3Obj.pos->X(), m_v3Obj.pos->Z());
        if (m_v3Obj.dir != NULL)
            m_v2ObjCopy.dir = Vector2(m_v3Obj.dir->X(), m_v3Obj.dir->Z());

        switch (POSMIXTYPE)
        {
        case SINGLE_PLAYER:
            m_CameraAngle = CalculateAngle(m_v2CameraAzimRef);
            Set3DMix_Input(kMixIn3DCameraAzimuth, m_CameraAngle);
            Set3DMix_Input(kMixIn3DCameraDistance, (int)(Magnitude(m_v2CameraAzimRef.pos - m_v2ObjCopy.pos) * SFXCTL_3DOBJPOS_METRES_TO_CM).GetFloat());

            m_PlayerAngle = CalculateAngle(m_v2PlayerAzimRef);
            Set3DMix_Input(kMixIn3DPlayerAzimuth, m_PlayerAngle);
            Set3DMix_Input(kMixIn3DPlayerDistance, (int)(Magnitude(m_v2PlayerAzimRef.pos - m_v2ObjCopy.pos) * SFXCTL_3DOBJPOS_METRES_TO_CM).GetFloat());
            break;

        case TPMIX_AVE_CAM:
        case TPMIX_AVE_CAR:
        case TPMIX_AVE_CAM_CAR:
            break;

        default:
#line 202
            XCORE_ASSERT(0);
            break;
        }

        if (m_v3Obj.dir != NULL)
        {
            const int cameraAngle = CalculateAngle(m_v2CameraAzimRef);
            Set3DMix_Input(kMixIn3DTwist, CalculateTwist(m_v2CameraAzimRef, cameraAngle));
        }
        else
        {
            Set3DMix_Input(kMixIn3DDirectional5, 0);
            Set3DMix_Input(kMixIn3DDirectional6, 0);
            Set3DMix_Input(kMixIn3DTwist, 0);
        }
    }
}

/**
  \brief Updates the microphone references (single player mix only) and the 3D mixer inputs.
  \param nplayer  The player the sound belongs to (the single player mix always uses player 0).
*/
// 0x82948C98
#line 227
void SFXCTL_3DObjPos::Generate3DParams(int nplayer)
{
    if (m_v3Obj.pos != NULL)
    {
        m_PlayerRef = nplayer;
        if (SFXCTL_3DObjPos::PlayerMixMode == EAXS3D_SINGLE_PLAYER_MIX)
        {
            POSMIXTYPE = SINGLE_PLAYER;
            m_PlayerRef = 0;

            m_v2CameraAzimRef.pos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get2dCurPosition();
            m_v2CameraAzimRef.dir = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get2dDirection();

            // The camera reference sits mCameraOffset behind the camera, along its direction.
            const rw::math::vpu::Vector2 v2CameraDir = Normalize(m_v2CameraAzimRef.dir);
            mCameraOffset = mCameraAttrib.Camera_Offset();
            m_v2CameraAzimRef.pos -= v2CameraDir * mCameraOffset;

            m_v2PlayerAzimRef.pos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_PLAYER).Get2dCurPosition();
            m_v2PlayerAzimRef.dir = MicrophoneManSingleton::Get().GetMicrophone(eMIC_PLAYER).Get2dDirection();

            GenerateSinglePlayerMix();
        }
    }
}

// 0x82905800
#line 275
void SFXCTL_3DObjPos::AssignPositionVector(rw::math::vpu::Vector3 *pV3ObjPos)
{
    m_v3Obj.pos = pV3ObjPos;
}

// 0x82905810
#line 290
void SFXCTL_3DObjPos::AssignDirectionVector(const rw::math::vpu::Vector3 *pV3ObjDir)
{
    m_v3Obj.dir = const_cast<rw::math::vpu::Vector3 *>(pV3ObjDir);
}

// 0x82905820
#line 295
void SFXCTL_3DObjPos::AssignVelocityVector(const rw::math::vpu::Vector3 *pV3ObjVel)
{
    m_v3Obj.vel = const_cast<rw::math::vpu::Vector3 *>(pV3ObjVel);
}

// 0x82905830
#line 300
void SFXCTL_3DObjPos::Detach()
{
    m_v3Obj.pos = NULL;
    m_v3Obj.dir = NULL;
}

/**
  \brief Per-frame update: while attached to a position, flags it, updates the 3D and Doppler inputs;
         otherwise resets the distance and angle inputs.
  \param t  Frame time.
*/
// 0x82948F50
#line 306
void SFXCTL_3DObjPos::UpdateParams(float t)
{
    if (m_v3Obj.pos == NULL)
    {
        Set3DMix_Input(kMixIn3DCameraAzimuth, 0);
        Set3DMix_Input(kMixIn3DCameraDistance, -1);
        Set3DMix_Input(kMixIn3DPlayerAzimuth, 0);
        Set3DMix_Input(kMixIn3DPlayerDistance, -1);
        Set3DMix_Input(kMixIn3DFlags, GetDMIX_InputValue(kMixIn3DFlags) & ~kMixFlagPositioned);
    }
    else
    {
        Set3DMix_Input(kMixIn3DFlags, GetDMIX_InputValue(kMixIn3DFlags) | kMixFlagPositioned);
        Set3DMix_Input(kMixIn3DPlayerRef, m_PlayerRef);
        Generate3DParams(0);
        UpdateDoppler(m_PlayerRef, t);
    }
}

/**
  \brief Updates the Doppler inputs: the object's speed relative to the player and camera microphones,
         negative while it approaches them, and a flag when it passes one.
  \param PlayerNum  Unused.
  \param t          Unused.
*/
// 0x82929F88
#line 335
void SFXCTL_3DObjPos::UpdateDoppler(int PlayerNum, float t)
{
    using namespace rw::math::vpu;

    if (m_v3Obj.vel != NULL)
    {
        MicrophoneMan &microphones = MicrophoneManSingleton::Get();
        const Vector3 v3Velocity = *m_v3Obj.vel;
        const Vector3 v3VelToPlayer = v3Velocity - microphones.GetMicrophone(eMIC_PLAYER).Get3dVelocity();
        const Vector3 v3VelToCamera = v3Velocity - microphones.GetMicrophone(eMIC_CAMERA).Get3dVelocity();

        // [n][0] is this frame's distance, [n][1] the last frame's.
        m_fDistToRef[0][1] = m_fDistToRef[0][0];
        m_fDistToRef[0][0] = Magnitude(MicrophoneManSingleton::Get().GetMicrophone(eMIC_PLAYER).Get3dCurPosition() - *m_v3Obj.pos);
        m_fDistToRef[1][1] = m_fDistToRef[1][0];
        m_fDistToRef[1][0] = Magnitude(MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get3dCurPosition() - *m_v3Obj.pos);

        m_fdvelmag_car[1] = m_fdvelmag_car[0];
        m_fdvelmag_car[0] = Magnitude(v3VelToPlayer);
        m_fdvelmag_cam[1] = m_fdvelmag_cam[0];
        m_fdvelmag_cam[0] = Magnitude(v3VelToCamera);

        // Getting closer: the speed counts as negative.
        if (m_fDistToRef[0][1] > m_fDistToRef[0][0])
            m_fdvelmag_car[0] *= -1.0f;
        if (m_fDistToRef[1][1] > m_fDistToRef[1][0])
            m_fdvelmag_cam[0] *= -1.0f;

        if ((m_fdvelmag_car[1] < 0.0f && m_fdvelmag_car[0] > 0.0f) || (m_fdvelmag_car[1] > 0.0f && m_fdvelmag_car[0] < 0.0f))
            Set3DMix_Input(kMixIn3DFlags, GetDMIX_InputValue(kMixIn3DFlags) | kMixFlagCarDopplerFlip);

        if ((m_fdvelmag_cam[1] < 0.0f && m_fdvelmag_cam[0] > 0.0f) || (m_fdvelmag_cam[1] > 0.0f && m_fdvelmag_cam[0] < 0.0f))
            Set3DMix_Input(kMixIn3DFlags, GetDMIX_InputValue(kMixIn3DFlags) | kMixFlagCameraDopplerFlip);

        Set3DMix_Input(kMixIn3DCarVelocity, (int)(m_fdvelmag_car[0] * SFXCTL_3DOBJPOS_METRES_TO_CM));
        Set3DMix_Input(kMixIn3DCameraVelocity, (int)(m_fdvelmag_cam[0] * SFXCTL_3DOBJPOS_METRES_TO_CM));
    }
}

/**
  \brief Debug test of the angle and twist calculations: puts the camera at its microphone facing +z,
         then for 16 object positions around it and 16 object directions prints the camera azimuth,
         distance and twist the mix gets. Restores the controller's vectors afterwards.
*/
// 0x829491A8
#line 385
void SFXCTL_3DObjPos::TestCalculations()
{
    using namespace rw::math::vpu;

    rw::math::vpu::Vector3 *savedDir = m_v3Obj.dir;
    rw::math::vpu::Vector3 *savedPos = m_v3Obj.pos;
    rw::math::vpu::Vector3 *savedVel = m_v3Obj.vel;

    const Vector3 v3Zero(0.0f, 0.0f, 0.0f);
    Vector3 testPos = v3Zero;
    Vector3 testDir = v3Zero;
    Vector3 testVel = v3Zero;
    AssignPositionVector(&testPos);
    AssignDirectionVector(&testDir);
    AssignVelocityVector(&testVel);

    m_v2CameraAzimRef.pos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get2dCurPosition();
    m_v2CameraAzimRef.dir = MicrophoneManSingleton::Get().GetMicrophone(eMIC_CAMERA).Get2dDirection();
    m_v2PlayerAzimRef.pos = MicrophoneManSingleton::Get().GetMicrophone(eMIC_PLAYER).Get2dCurPosition();
    m_v2PlayerAzimRef.dir = MicrophoneManSingleton::Get().GetMicrophone(eMIC_PLAYER).Get2dDirection();

    // The border of the 5 x 5 square around the origin, clockwise from (-2, 2): object offsets from
    // the camera, and object directions. The last three entries repeat (2, -1), (2, 0) and (2, 1)
    // where (-2, -1), (-2, 0) and (-2, 1) close the square (values as the binary has them).
    Vector2 testVectors[16] =
    {
        Vector2(-2.0f, 2.0f), Vector2(-1.0f, 2.0f), Vector2(0.0f, 2.0f), Vector2(1.0f, 2.0f),
        Vector2(2.0f, 2.0f), Vector2(2.0f, 1.0f), Vector2(2.0f, 0.0f), Vector2(2.0f, -1.0f),
        Vector2(2.0f, -2.0f), Vector2(1.0f, -2.0f), Vector2(0.0f, -2.0f), Vector2(-1.0f, -2.0f),
        Vector2(-2.0f, -2.0f), Vector2(2.0f, -1.0f), Vector2(2.0f, 0.0f), Vector2(2.0f, 1.0f)
    };

    m_v2CameraAzimRef.dir = Vector2(0.0f, 1.0f);

#line 426
    XCORE_PRINT("Audio", "Given camera position {%.2f,%.2f} and direction {%.2f,%.2f} : \n", m_v2CameraAzimRef.pos.X().GetFloat(), m_v2CameraAzimRef.pos.Y().GetFloat(), m_v2CameraAzimRef.dir.X().GetFloat(), m_v2CameraAzimRef.dir.Y().GetFloat());

    for (int i = 0; i < 16; ++i)
    {
        const Vector2 objPos = m_v2CameraAzimRef.pos + testVectors[i];
        testPos.SetX(objPos.X());
        testPos.SetZ(objPos.Y());

#line 451
        XCORE_PRINT("Audio", "  and object position {%.2f,%.2f} ( relative {%.2f,%.2f} ) : ", objPos.X().GetFloat(), objPos.Y().GetFloat(), testVectors[i].X().GetFloat(), testVectors[i].Y().GetFloat());

        for (int j = 0; j < 16; ++j)
        {
            testDir.SetX(testVectors[j].X());
            testDir.SetZ(testVectors[j].Y());
            GenerateSinglePlayerMix();

            const int azimuth = GetDMIX_InputValue(kMixIn3DCameraAzimuth);
            const int distance = GetDMIX_InputValue(kMixIn3DCameraDistance);
            const int twist = GetDMIX_InputValue(kMixIn3DTwist);

            if (j == 0)
            {
#line 484
                XCORE_PRINT("Audio", " azi = %d (%d\xb0), dist = %d\n     twist values for object direction :\n", azimuth, azimuth * 360 / kAngleWrap, distance);
            }

#line 490
            XCORE_PRINT("Audio", "     {%.2f,%.2f} = %d (%d\xb0)\n", testDir.X().GetFloat(), testDir.Z().GetFloat(), twist, twist * 360 / kAngleWrap);
        }
    }

    AssignPositionVector(savedPos);
    AssignDirectionVector(savedDir);
    AssignVelocityVector(savedVel);
}

} // namespace Audio
} // namespace Sk8
