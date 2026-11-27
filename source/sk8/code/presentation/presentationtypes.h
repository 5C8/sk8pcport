// (c) Electronic Arts. All Rights Reserved.
/// \file
/// PresentationObj, the data-system wrapper of each presentation object, and the compressed
/// transform helpers presentation data is recorded with.

#ifndef PRESENTATION_PRESENTATIONTYPES_H
#define PRESENTATION_PRESENTATIONTYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/shared/quatcompress.h"
#include "command/commanddata.h"
#include "dataman/dataprovider.h"
#include "dataman/iprovideable.h"
#include "dataman/irestoreable.h"
#include "debug/debugoverlay.h"
#include "main/simpres/interfaces/idatasysclient.h"    // PresentationObj's destructor calls DeleteProvider
#include "rw/math/vpu/detail/quatpos_operation_inline.h"
#include "sim/sim.h"
#include "util/debugstringref.h"

namespace Sk8 {

class IDataSysClient;

/**
  \brief Packs a transform into one vector: the translation in x, y, z and the rotation, compressed
         by Anim::QuatCompress to 32 bits, in the bits of w.
  \param quatPos  The transform.
  \return         The compressed transform.
*/
// 0x82E86A80
inline rw::math::vpu::Vector4 CompressedFromQuatPos(const rw::math::vpu::QuatPos &quatPos)
{
    unsigned int rotation;
    Anim::QuatCompress(quatPos.quat, rotation);
    return rw::math::vpu::Vector4(quatPos.pos, *reinterpret_cast<const float *>(&rotation));
}

/**
  \brief Packs the rigid transform of an affine matrix as CompressedFromQuatPos does.
  \param mat  The matrix.
  \return     The compressed transform.
*/
// 0x82E86B08
inline rw::math::vpu::Vector4 CompressedFromMatrix44Affine(const rw::math::vpu::Matrix44Affine &mat)
{
    const rw::math::vpu::QuatPos quatPos = rw::math::vpu::QuatPosFromMatrix44Affine(mat);
    unsigned int compressedQuat;
    Anim::QuatCompress(quatPos.quat, compressedQuat);
    return rw::math::vpu::Vector4(quatPos.pos, *reinterpret_cast<const float *>(&compressedQuat));
}

/**
  \brief Unpacks a transform CompressedFromQuatPos packed.
  \param compressed  The compressed transform.
  \return            The transform.
*/
// 0x82E86B88
inline rw::math::vpu::QuatPos QuatPosFromCompressed(const rw::math::vpu::Vector4 &compressed)
{
    rw::math::vpu::QuatPos quatPos;
    quatPos.pos = rw::math::vpu::GetXYZ(compressed);
    // w holds the 32-bit compressed rotation, not a float value.
    const float rot = compressed.GetW();
    Anim::QuatDecompress(*reinterpret_cast<const unsigned int *>(&rot), quatPos.quat);
    return quatPos;
}

/**
  \brief Unpacks a transform CompressedFromQuatPos packed into a matrix.
  \param compressed  The compressed transform.
  \return            The transform as a matrix.
*/
// 0x82E86C00
inline rw::math::vpu::Matrix44 Matrix44FromCompressed(const rw::math::vpu::Vector4 &compressed)
{
    const rw::math::vpu::Vector3 translation = rw::math::vpu::GetXYZ(compressed);
    const float compressedQuat = compressed.GetW();
    rw::math::vpu::Quaternion rotation;
    Anim::QuatDecompress(*reinterpret_cast<const unsigned int *>(&compressedQuat), rotation);
    return rw::math::vpu::Matrix44FromQuaternionTranslation(rotation, translation);
}

/// A presentation object T (AudioPresentation, SkaterPresentation, VisualDirector::VDManager, ...)
/// registered with the data system: as provider it submits T's data from its simulation source
/// (T::SourceObject) each frame, as restoreable it hands recorded data back to T. T makes it a
/// friend: SourceObject, GetMaxBufferSize, DoSubmit and DoRestore are private to T.
template <typename T>
class PresentationObj : private DataSystem::IProvideable, private DataSystem::IRestoreable
{
    typedef typename T::SourceObject SourceObject;
protected:
    IDataSysClient &mDataSys;
    DataSystem::DataProvider *mProvider;
    const SourceObject *mSource;
    T mObject;

public:
    /**
      \brief Builds the object and requests its data provider.
      \param dataSys     The data system.
      \param presSource  The provider id.
      \param source      The simulation object the data is read from.
    */
    // 0x82E4EDB8: PresentationObj<DebugOverlayPresentation>
    // 0x82E4EE78: PresentationObj<LivingWorldPresentation>
    // 0x82E4EF30: PresentationObj<SkaterPresentation>
    // 0x82E4EFE0: PresentationObj<AudioPresentation>
    // 0x82E4F148: PresentationObj<VisualDirector::VDManager>
    // 0x82E4F1F8: PresentationObj<SimPresentation>
    // 0x82E4F3F0: PresentationObj<CACPresentation>
    // 0x82E4F4A0: PresentationObj<PresUnlockableManager>
    // 0x82E4F550: PresentationObj<WorldPresentation>
    // 0x82E537B8: PresentationObj<CameraPresentation>
    PresentationObj(IDataSysClient &dataSys, PresentationSource presSource, const SourceObject *source)
        : mDataSys(dataSys), mProvider(NULL), mSource(source), mObject()
    {
        // The buffer size is rounded up to a multiple of 128 bytes.
        mProvider = mDataSys.RequestProvider(presSource, this, this, (mObject.GetMaxBufferSize() + 127) & ~127u);
    }

    // 0x82E49930: PresentationObj<DebugOverlayPresentation>
    // 0x82E49A28: PresentationObj<LivingWorldPresentation>
    // 0x82E49B30: PresentationObj<SkaterPresentation>
    // 0x82E49C38: PresentationObj<VisualDirector::VDManager>
    // 0x82E49D50: PresentationObj<CACPresentation>
    // 0x82E49E68: PresentationObj<PresUnlockableManager>
    // 0x82E49F80: PresentationObj<WorldPresentation>
    // 0x82E4F0B0: PresentationObj<AudioPresentation>
    // 0x82E4F2F8: PresentationObj<SimPresentation>
    // 0x82E53878: PresentationObj<CameraPresentation>
    virtual ~PresentationObj() { mDataSys.DeleteProvider(mProvider); }

    // 0x828C9608: PresentationObj<AudioPresentation>
    // 0x82CAE718: PresentationObj<SkaterPresentation>
    // 0x82CAE728: PresentationObj<SimPresentation>
    // 0x82E49D40: PresentationObj<CameraPresentation>
    const T &GetObject() const { return mObject; }
    // 0x827FB810: PresentationObj<CameraPresentation>
    // 0x828C9618: PresentationObj<VisualDirector::VDManager>
    // 0x82922128: PresentationObj<LivingWorldPresentation>
    // 0x82A70CB8: PresentationObj<SkaterPresentation>
    // 0x82CAE738: PresentationObj<WorldPresentation>
    // 0x82E49A18: PresentationObj<DebugOverlayPresentation>
    // 0x82E49DE8: PresentationObj<CACPresentation>
    // 0x82E49F00: PresentationObj<PresUnlockableManager>
    // 0x82E4F090: PresentationObj<AudioPresentation>
    // 0x82E4F2D8: PresentationObj<SimPresentation>
    T &GetObject() { return mObject; }

private:
    /**
      \brief IProvideable: submits this frame's data of the source object.
    */
    // 0x82E49AC0: PresentationObj<LivingWorldPresentation>
    // 0x82E49BC8: PresentationObj<SkaterPresentation>
    // 0x82E49CD0: PresentationObj<VisualDirector::VDManager>
    // 0x82E49DF8: PresentationObj<CACPresentation>
    // 0x82E49F10: PresentationObj<PresUnlockableManager>
    // 0x82E4A018: PresentationObj<WorldPresentation>
    // 0x82E4F390: PresentationObj<SimPresentation>
    // 0x82E580E8: PresentationObj<DebugOverlayPresentation>
    // 0x82E58198: PresentationObj<CameraPresentation>
    // 0x82E82E30: PresentationObj<AudioPresentation>
    virtual void SubmitNow()
    {
        mProvider->BeginSubmissions();
        mObject.DoSubmit(mProvider, mSource);
        mProvider->EndSubmissions();
    }

    /**
      \brief IRestoreable: hands recorded data back to the presentation object.
      \param restoredata  The recorded data.
      \param percent      Blend position between the recorded frames.
    */
    // 0x82E49B20: PresentationObj<LivingWorldPresentation>
    // 0x82E49C28: PresentationObj<SkaterPresentation>
    // 0x82E49D30: PresentationObj<VisualDirector::VDManager>
    // 0x82E49E58: PresentationObj<CACPresentation>
    // 0x82E49F70: PresentationObj<PresUnlockableManager>
    // 0x82E4A078: PresentationObj<WorldPresentation>
    // 0x82E4EE68: PresentationObj<DebugOverlayPresentation>
    // 0x82E53798: PresentationObj<AudioPresentation>
    // 0x82E537A8: PresentationObj<SimPresentation>
    // 0x82E53910: PresentationObj<CameraPresentation>
    virtual void Restore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent)
    {
        mObject.DoRestore(restoredata, percent);
    }
};

} // namespace Sk8

#endif // PRESENTATION_PRESENTATIONTYPES_H
