// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The 3D object position sound controller: positions, pans and Doppler-shifts a sound from the
/// vectors of the object it follows.

#ifndef AUDIO_SFXCTL_SFXCTL_3DOBJPOS_HPP
#define AUDIO_SFXCTL_SFXCTL_3DOBJPOS_HPP

#if defined _MSC_VER
    #pragma once
#endif

#include "sfxctl.hpp"
#include "generated/attribsys/classes/aud_camera.h"
#include "rw/math/vpu/vector2.h"
#include "rw/math/vpu/vector3.h"

// The enumerations are defined in audio/eaxsoundenums.hpp (e3DPlayerMix) and audio/music/musictasks.h
// (ePOSMIXTYPE), whose include chains are far heavier than this header: declared ahead (MSVC
// forward-declared enums) for the declarations below.
enum e3DPlayerMix : int;

namespace Sk8 {
namespace Audio {

enum ePOSMIXTYPE : int;

/// Sound controller that places a sound in 3D at an object (96 bytes): it follows the direction,
/// position and velocity vectors assigned to it, computes the distances, angles and twist of the sound
/// relative to the camera and the player for the 3D mix, and the Doppler shift from the velocities.
class SFXCTL_3DObjPos : public SFXCTL
{
    /// The direction, position and velocity of a 3D reference: the vectors themselves, or pointers to
    /// the vectors of the object a sound follows.
    template <typename T>
    struct Ref3D
    {
        T dir;
        T pos;
        T vel;

        // 0x82922010: Ref3D<rw::math::vpu::Vector3 *>
        // 0x82922060: Ref3D<rw::math::vpu::Vector3>
        Ref3D()
        {
        }

        // 0x82922018: Ref3D<rw::math::vpu::Vector3 *>
        // 0x82922030: Ref3D<rw::math::vpu::Vector2>
        Ref3D(T direction, T position, T velocity)
            : dir(direction),
              pos(position),
              vel(velocity)
        {
        }
    };

protected:
    static SndBase::TypeInfo s_TypeInfo;
    SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector3 *> m_v3Obj;
    static SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> m_v2ObjCopy;
    float m_fDistToRef[2][2];
    int m_PlayerRef;
    static e3DPlayerMix PlayerMixMode;
    static SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> m_v2CameraAzimRef;
    static SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> m_v2PlayerAzimRef;
    static int m_CameraAngle;
    static int m_PlayerAngle;
    float m_fdvelmag_car[2];
    float m_fdvelmag_cam[2];
    Attrib::Gen::aud_camera mCameraAttrib;
    float mCameraOffset;

public:
    virtual SndBase::TypeInfo *GetTypeInfo() const;

    virtual const char *GetTypeName() const;

    // 0x82905750
    static SndBase::TypeInfo *GetStaticTypeInfo()
    {
        return &SFXCTL_3DObjPos::s_TypeInfo;
    }

    static SndBase *CreateObject(unsigned int allocator);

    SFXCTL_3DObjPos();

    virtual ~SFXCTL_3DObjPos();

    virtual void UpdateParams(float t);

    virtual void Generate3DParams(int nplayer);

    virtual void AssignPositionVector(rw::math::vpu::Vector3 *pV3ObjPos);

    virtual void AssignDirectionVector(const rw::math::vpu::Vector3 *pV3ObjDir);

    virtual void AssignVelocityVector(const rw::math::vpu::Vector3 *pV3ObjVel);

    virtual void Detach();

    void SetPlayerRef(int i);

private:
    int CalculateAngle(SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> v2azimRef);

    int CalculateTwist(SFXCTL_3DObjPos::Ref3D<rw::math::vpu::Vector2> v2azimRef, int intangle);

    void GenerateSinglePlayerMix();

protected:
    void UpdateDoppler(int PlayerNum, float t);

    void TestCalculations();
};

extern ePOSMIXTYPE POSMIXTYPE;

} // namespace Audio
} // namespace Sk8

#endif // AUDIO_SFXCTL_SFXCTL_3DOBJPOS_HPP
