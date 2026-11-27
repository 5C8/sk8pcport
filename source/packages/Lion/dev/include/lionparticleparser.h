// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionParticleParser: reader and writer of the Lion particle effect text format.

#ifndef LIONPARTICLEPARSER_H
#define LIONPARTICLEPARSER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionArgsParser;
class cLionParticleEffect;
class cLionTokenTable;
class cParticleDescriptor;
class cParticleEmitCurve;
class cParticleTrajectoryCurve;
class cParticleWaveForm;
class iLionTokeniserWriter;

/// Singleton that loads a cLionParticleEffect from its text description (descriptors, behaviours,
/// materials, waveforms, emission and trajectory curves, through the token tables) and writes it
/// back, with rescale factors for the alpha and RGB values.
class cLionParticleParser
{
public:
    enum
    {
        eMODE_FIND = 0,
        eMODE_DESCRIPTOR_READ = 1,
        eMODE_BEHAVIOUR_READ = 2,
        eMODE_MATERIAL_READ = 3,
        eMODE_WAVEFORM_READ = 4,
        eMODE_EMITCURVE_READ = 5,
        eMODE_TRAJCURVE_READ = 6,
        eMODE_LIMIT = 7,
    };

private:
    static cLionParticleParser mSingleton;
    EA::Allocator::ITaggedAllocator *mpAllocator;
    float mAlphaReScale;
    float mRGBReScale;

public:
    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionParticleEffect *TextLoad(const char *, const unsigned int, unsigned int &, const char *);

    void TextSave(cLionParticleEffect *, iLionTokeniserWriter *);

    cLionTokenTable *GetpBehaviourTokenTable();

    cLionTokenTable *GetpDescriptorTokenTable();

    cLionTokenTable *GetpMaterialTokenTable();

    cLionTokenTable *GetpWaveFormTokenTable();

    cLionTokenTable *GetpEmitCurveTokenTable();

    cLionTokenTable *GetpTrajCurveTokenTable();

    void SetAlphaReScale(const float);

    void SetRGBReScale(const float);

    EA::Allocator::ITaggedAllocator *GetpAllocator();

    // 0x82A3CA58
    static cLionParticleParser *GetMe()
    {
        return &cLionParticleParser::mSingleton;
    }

private:
    void DescriptorTextLoad(cParticleDescriptor *, const char *, const unsigned int, unsigned int &, const unsigned int);

    void DescriptorRemoveDisabled(cParticleDescriptor *);

    unsigned int GetChunkCount(cLionArgsParser &, const char *, const unsigned int, const unsigned int, const unsigned int);

    void ArrayValueWrite(void *, const unsigned int, const unsigned int, char *);

    void DescriptorWrite(cParticleDescriptor *, iLionTokeniserWriter *);

    void WaveFormWrite(cParticleWaveForm *, const char *, iLionTokeniserWriter *);

    void EmitCurveWrite(cParticleEmitCurve *, iLionTokeniserWriter *);

    void TrajectoryCurveWrite(cParticleTrajectoryCurve *, iLionTokeniserWriter *);
};

#endif // LIONPARTICLEPARSER_H
