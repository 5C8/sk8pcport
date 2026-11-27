// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionParticleParser: reads the particle part of a Lion effect's text (descriptors, behaviours,
/// materials, wave forms, emission and trajectory curves) into a cLionParticleEffect, and writes one back.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the file statics are reconstructions). The key and token arrays are dumped from
/// the binary (_tests\strip66_gentok.py: token offsets resolved against the Skate 1 PDB layouts) in their
/// address order. The binary keeps the arrays first, then the 14 key tables (dynamic initializers
/// 0x841F74D8.., 0x40 apart) and the 6 token tables (0x841F7858.., 0x38 apart), as this file defines them.

#include "lionparticleparser.h"
#include "lionparticleeffect.h"
#include "lionparticleeffectmanager.h"
#include "liontokeniser.h"
#include "particlebehaviour.h"
#include "particlecurve.h"
#include "particledescriptor.h"
#include "particlematerial.h"
#include "particlewaveform.h"

#include <stddef.h>

// The map puts the singleton in LionParticleParser.obj.
cLionParticleParser cLionParticleParser::mSingleton;

/// How a behaviour varies its RGBA per particle (RGBA_VARIANCE_MODE) (0x8447F8B4).
static sKeyString sVarianceModeStrings[3] =
{
    { 0, "NONE", 0 },
    { 1, "INDEPENDENT", 0 },
    { 2, "LINEAR", 0 }
};

/// Chunk names of the effect text; the key is the parser mode the chunk opens (0x8447F8D8).
static sKeyString sChunkNameStrings[7] =
{
    { cLionParticleParser::eMODE_FIND, "null", 0 },
    { cLionParticleParser::eMODE_DESCRIPTOR_READ, "DESCRIPTOR", 0 },
    { cLionParticleParser::eMODE_BEHAVIOUR_READ, "BEHAVIOUR", 0 },
    { cLionParticleParser::eMODE_MATERIAL_READ, "MATERIAL", 0 },
    { cLionParticleParser::eMODE_WAVEFORM_READ, "WAVEFORM", 0 },
    { cLionParticleParser::eMODE_EMITCURVE_READ, "EMITCURVE", 0 },
    { cLionParticleParser::eMODE_TRAJCURVE_READ, "TRAJCURVE", 0 }
};

/// The wave form slots of a behaviour (name of a WAVEFORM chunk; the key is the slot WaveFormAdd takes) (0x8447F92C).
static sKeyString sWaveFormNameStrings[5] =
{
    { 0, "WAVEFORM_ALPHA", 0 },
    { 1, "WAVEFORM_RGB", 0 },
    { 2, "WAVEFORM_X", 0 },
    { 3, "WAVEFORM_Y", 0 },
    { 4, "WAVEFORM_Z", 0 }
};

/// Particle shapes of a descriptor (SHAPE) (0x8447F968).
static sKeyString sShapeStrings[10] =
{
    { 0, "SPRITE", 0 },
    { 1, "QUAD", 0 },
    { 2, "BOX", 0 },
    { 3, "TILT", 0 },
    { 4, "AXIS", 0 },
    { 5, "RIBBON_QUAD", 0 },
    { 6, "RIBBON_TILT", 0 },
    { 7, "RIBBON_AXIS", 0 },
    { 8, "MESH", 0 },
    { 9, "MESH_SPRITES", 0 }
};

/// Collision volume of a descriptor (COLLISION_TYPE) (0x8447F9E0).
static sKeyString sCollisionTypeStrings[3] =
{
    { 0, "SPHERE", 0 },
    { 1, "BOUNDING_BOX", 0 },
    { 2, "MESH", 0 }
};

/// Render groups of a descriptor (RENDERGROUP) (0x8447FA04).
static sKeyString sRenderGroupStrings[3] =
{
    { 0, "NONE", 0 },
    { 1, "ENVIRONMENT", 0 },
    { 2, "CHARACTER", 0 }
};

/// Alpha test comparison of a material (ALPHA_TEST_MODE) (0x8447FA28).
static sKeyString sAlphaTestModeStrings[8] =
{
    { 0, "NEVER", 0 },
    { 1, "ALWAYS", 0 },
    { 2, "LESS", 0 },
    { 3, "LEQUAL", 0 },
    { 4, "EQUAL", 0 },
    { 5, "GEQUAL", 0 },
    { 6, "GREATER", 0 },
    { 7, "NOTEQUAL", 0 }
};

/// Blend modes of a material (BLEND_MODE) (0x8447FA88).
static sKeyString sBlendModeStrings[26] =
{
    { 0, "COPYRGB", 0 },
    { 1, "SRCALPHA", 0 },
    { 2, "SRCALPHA_KEEP", 0 },
    { 3, "COPYALPHA", 0 },
    { 4, "DESTALPHA", 0 },
    { 5, "DESTALPHA_KEEP", 0 },
    { 6, "SRCALPHA_ADD", 0 },
    { 7, "DESTALPHA_ADD", 0 },
    { 8, "SRCALPHA_SUB", 0 },
    { 9, "DESTALPHA_SUB", 0 },
    { 10, "SRCDEST_5050", 0 },
    { 11, "SRCALPHA_ADD_KEEP", 0 },
    { 12, "DESTALPHA_ADD_KEEP", 0 },
    { 13, "COPYRGB_KEEP", 0 },
    { 14, "SRCINVALPHA", 0 },
    { 15, "SRCINVALPHA_KEEP", 0 },
    { 16, "DESTINVALPHA", 0 },
    { 17, "DESTINVALPHA_KEEP", 0 },
    { 18, "SRCALPHA_LIGHTMAP", 0 },
    { 19, "SRCALPHA_LIGHTMAP_KEEP", 0 },
    { 20, "ADD_SRCALPHA", 0 },
    { 21, "ADD_SRCALPHA_KEEP", 0 },
    { 22, "ZWRITE_ONLY", 0 },
    { 23, "SRCMINUSDEST", 0 },
    { 24, "DESTMINUSSRC", 0 },
    { 25, "SRCADDDEST", 0 }
};

/// Z test comparison of a material (Z_TEST_MODE) (0x8447FBC0).
static sKeyString sZTestModeStrings[6] =
{
    { 0, "NEVER", 0 },
    { 1, "ALWAYS", 0 },
    { 2, "GEQUAL", 0 },
    { 3, "GREATER", 0 },
    { 4, "LEQUAL", 0 },
    { 5, "LESS", 0 }
};

/// Texture animation playback of a material (TEX_ANIM_OPTIONS) (0x8447FC08).
static sKeyString sAnimTexOptionStrings[4] =
{
    { 0, "NONE", 0 },
    { 1, "RANDOM_PLAYBACK", 0 },
    { 2, "PLAYBACK_ONCE", 0 },
    { 3, "PLAY_OVER_LIFTIME", 0 }
};

/// Shaders of a material (SHADER) (0x8447FC38).
static sKeyString sShaderStrings[8] =
{
    { 0, "LION", 0 },
    { 1, "LION_NORM", 0 },
    { 2, "LION_PARALLAX", 0 },
    { 3, "LION_WARP", 0 },
    { 4, "LION_INCANDESCENCE", 0 },
    { 5, "LION_ENVIRONMENT", 0 },
    { 6, "LION_BLOOM", 0 },
    { 7, "LION_CUBE", 0 }
};

/// Where a material takes its particle normals from (NORMAL_OPTION) (0x8447FC98).
static sKeyString sNormalOptionStrings[4] =
{
    { 0, "NONE", 0 },
    { 1, "LOCATOR", 0 },
    { 2, "LOCATOR_VEL", 0 },
    { 3, "PARTICLE_VEL", 0 }
};

/// Texture coordinate direction of a material (U_COORD_OPTION, V_COORD_OPTION) (0x8447FCC8).
static sKeyString sCoordOptionStrings[3] =
{
    { 0, "NORMAL", 0 },
    { 1, "FLIPPED", 0 },
    { 2, "RANDOM", 0 }
};

/// Wave form types (TYPE of a WAVEFORM chunk) (0x8447FCF0).
static sKeyString sWaveFormTypeStrings[8] =
{
    { cParticleWaveForm::eTYPE_NONE, "null", 0 },
    { cParticleWaveForm::eTYPE_NOISE, "NOISE", 0 },
    { cParticleWaveForm::eTYPE_NOISE_SMOOTH, "NOISE_SMOOTH", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH, "SAW", 0 },
    { cParticleWaveForm::eTYPE_SAWTOOTH_INV, "SAW_INV", 0 },
    { cParticleWaveForm::eTYPE_SQUARE, "SQUARE", 0 },
    { cParticleWaveForm::eTYPE_SIN, "SIN", 0 },
    { cParticleWaveForm::eTYPE_TRIANGLE, "TRIANGLE", 0 }
};

/// Key table of sChunkNameStrings (0x84480DE4).
static cKeyStringTable sChunkNameTable(sChunkNameStrings, 7);
/// Key table of sShapeStrings (0x84480DEC).
static cKeyStringTable sShapeTable(sShapeStrings, 10);
/// Key table of sCollisionTypeStrings (0x84480DF4).
static cKeyStringTable sCollisionTypeTable(sCollisionTypeStrings, 3);
/// Key table of sRenderGroupStrings (0x84480DFC).
static cKeyStringTable sRenderGroupTable(sRenderGroupStrings, 3);
/// Key table of sAlphaTestModeStrings (0x84480E04).
static cKeyStringTable sAlphaTestModeTable(sAlphaTestModeStrings, 8);
/// Key table of sBlendModeStrings (0x84480E0C).
static cKeyStringTable sBlendModeTable(sBlendModeStrings, 26);
/// Key table of sZTestModeStrings (0x84480E14).
static cKeyStringTable sZTestModeTable(sZTestModeStrings, 6);
/// Key table of sAnimTexOptionStrings (0x84480E1C).
static cKeyStringTable sAnimTexOptionTable(sAnimTexOptionStrings, 4);
/// Key table of sShaderStrings (0x84480E24).
static cKeyStringTable sShaderTable(sShaderStrings, 8);
/// Key table of sNormalOptionStrings (0x84480E2C).
static cKeyStringTable sNormalOptionTable(sNormalOptionStrings, 4);
/// Key table of sCoordOptionStrings (0x84480E34).
static cKeyStringTable sCoordOptionTable(sCoordOptionStrings, 3);
/// Key table of sWaveFormTypeStrings (0x84480E3C).
static cKeyStringTable sWaveFormTypeTable(sWaveFormTypeStrings, 8);
/// Key table of sWaveFormNameStrings (0x84480E44).
static cKeyStringTable sWaveFormNameTable(sWaveFormNameStrings, 5);
/// Key table of sVarianceModeStrings (0x84480E4C).
static cKeyStringTable sVarianceModeTable(sVarianceModeStrings, 3);

/// Members of a descriptor the DESCRIPTOR chunk sets (0x8447FD50).
static sLionMemberToken sDescriptorTokens[24] =
{
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_CELLRENDER, offsetof(cParticleDescriptor, mFlags), "CELL_RENDER_FLAG", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_IGNOREROT, offsetof(cParticleDescriptor, mFlags), "DO_IGNORE_ROT", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_PREFORM, offsetof(cParticleDescriptor, mFlags), "DO_PREFORM", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_REPEAT, offsetof(cParticleDescriptor, mFlags), "DO_REPEAT", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_DYNAMICPLACE, offsetof(cParticleDescriptor, mFlags), "DYNAMIC_PLACEMENT_FLAG", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_USE_MATRICES, offsetof(cParticleDescriptor, mFlags), "DO_USE_MATRICES", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_FACECAMERA, offsetof(cParticleDescriptor, mFlags), "ORIENT_TO_CAMERA_FLAG", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_WORLD_ACC, offsetof(cParticleDescriptor, mFlags), "DO_WORLD_ACC", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_PHYSICS, offsetof(cParticleDescriptor, mFlags), "DO_PHYSICS", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_DISABLED, offsetof(cParticleDescriptor, mFlags), "DISABLED_FLAG", 0 },
    { eLMT_FLAG, (void *)cParticleDescriptor::eDO_SCREENRENDER, offsetof(cParticleDescriptor, mFlags), "SCREEN_RENDER_FLAG", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleDescriptor, mEmitterLifeBase), "EMITTER_LIFE_BASE", 0 },
    { eLMT_U32, NULL, offsetof(cParticleDescriptor, mEmitterLifeInfiniteFlag), "EMITTER_LIFE_INFINITE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleDescriptor, mEmitterLifeVariance), "EMITTER_LIFE_VARIANCE", 0 },
    { eLMT_U32, NULL, offsetof(cParticleDescriptor, mLodGroup), "LODGROUP", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleDescriptor, mPauseTime), "PAUSE_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleDescriptor, mPauseTimeVariance), "PAUSE_TIME_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleDescriptor, mRepeatTime), "REPEAT_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleDescriptor, mRepeatTimeVariance), "REPEAT_TIME_VARIANCE", 0 },
    { eLMT_U32, &sRenderGroupTable, offsetof(cParticleDescriptor, mRenderGroup), "RENDERGROUP", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleDescriptor, mpName), "NAME", 0 },
    { eLMT_U32, &sShapeTable, offsetof(cParticleDescriptor, mShape), "SHAPE", 0 },
    { eLMT_U32, &sCollisionTypeTable, offsetof(cParticleDescriptor, mCollisionType), "COLLISION_TYPE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Members of a behaviour the BEHAVIOUR chunk sets (0x8447FF30).
static sLionMemberToken sBehaviourTokens[90] =
{
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_BURST_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_BURST", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_DRAG_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_DRAG", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_INHERITVEL_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_INHERITVEL", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_ROTATE_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_ROTATE", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_REVERSE_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_REVERSE", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_RADIAL_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_RADIAL", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_OFFSETROT_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_OFFSETROT", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_ROTXYZ_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_ROTXYZ", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_SIZEXYZ_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_SIZEXYZ", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_CLONE_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_CLONE", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_WAVEALPHA_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_WAVEALPHA", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_WAVERGB_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_WAVERGB", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_WAVEX_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_WAVEX", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_WAVEY_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_WAVEY", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_WAVEZ_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_WAVEZ", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_COLOURSTEP0_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_COLOURSTEP0", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_COLOURSTEP1_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_COLOURSTEP1", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_COLOURSTEP2_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_COLOURSTEP2", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_COLOURSTEP3_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_COLOURSTEP3", 0 },
    // The binary pairs these two names with the other one's bit (PDB enumerators); kept.
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_ENDON_ACTIVE_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_ENDON_SPRITE", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_ENDON_SPRITE_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_ENDON_ACTIVE", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_PROPORTIONAL_SCALE_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_PROPORTIONAL", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_EMITTER_WEIGHTING_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_EMITTER_WEIGHTING", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_SPLINE_EMIT_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_SPLINE_EMIT", 0 },
    { eLMT_FLAG, (void *)(1 << cParticleBehaviour::eDO_SPLINE_TRAJ_SHIFT), offsetof(cParticleBehaviour, mFlags), "DO_SPLINE_TRAJ", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mAccBase), "ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mAccVariance), "ACC_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mAxisBase), "AXIS_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEndOnAlphaFade), "END_ON_ALPHA_FADE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEndOnScale), "END_ON_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEndOnStartAngle), "END_ON_START_ANGLE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEndOnEndAngle), "END_ON_END_ANGLE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mOffsetRotXYZBase), "OFFSETROTXYZ_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mOffsetRotXYZVariance), "OFFSETROTXYZ_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mOffsetRotXYZVelBase), "OFFSETROTXYZ_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mOffsetRotXYZVelVariance), "OFFSETROTXYZ_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mOffsetRotXYZAccBase), "OFFSETROTXYZ_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mOffsetRotXYZAccVariance), "OFFSETROTXYZ_ACC_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mPosBase), "POS_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mPosVariance), "POS_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mPivotPoint), "PIVOT_POINT", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mRingRadius), "RING_RADIUS", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mRotXYZBase), "ROTXYZ_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mRotXYZVariance), "ROTXYZ_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mRotXYZVelBase), "ROTXYZ_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mRotXYZVelVariance), "ROTXYZ_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mRotXYZAccBase), "ROTXYZ_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mRotXYZAccVariance), "ROTXYZ_ACC_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mSizeXYZBase), "SIZEXYZ_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mSizeXYZVariance), "SIZEXYZ_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mSizeXYZVelBase), "SIZEXYZ_VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mSizeXYZVelVariance), "SIZEXYZ_VEL_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mSizeXYZAccBase), "SIZEXYZ_ACC_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mSizeXYZAccVariance), "SIZEXYZ_ACC_VARIANCE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mVelBase), "VEL_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleBehaviour, mVelVariance), "VEL_VARIANCE", 0 },
    { eLMT_RGBA, NULL, offsetof(cParticleBehaviour, mColour[0]), "COLOUR0", 0 },
    { eLMT_RGBA, NULL, offsetof(cParticleBehaviour, mColour[1]), "COLOUR1", 0 },
    { eLMT_RGBA, NULL, offsetof(cParticleBehaviour, mColour[2]), "COLOUR2", 0 },
    { eLMT_RGBA, NULL, offsetof(cParticleBehaviour, mColour[3]), "COLOUR3", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mColourTime[0]), "COLOUR_TIME0", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mColourTime[1]), "COLOUR_TIME1", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mColourTime[2]), "COLOUR_TIME2", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mColourTime[3]), "COLOUR_TIME3", 0 },
    { eLMT_U32, &sVarianceModeTable, offsetof(cParticleBehaviour, mRGBAVarianceMode), "RGBA_VARIANCE_MODE", 0 },
    { eLMT_RGBA, NULL, offsetof(cParticleBehaviour, mRGBA0), "RGBA0", 0 },
    { eLMT_RGBA, NULL, offsetof(cParticleBehaviour, mRGBA1), "RGBA1", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mAlphaFadeIn), "ALPHA_FADEIN", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mAlphaFadeOut), "ALPHA_FADEOUT", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mCellSize), "CELL_SIZE", 0 },
    { eLMT_U32, NULL, offsetof(cParticleBehaviour, mRibbonParticleCount), "RIBBON_PARTICLE_COUNT", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mCloneScaleInTime), "CLONE_SCALEIN_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mDragFactorVel), "DRAG_FACTOR_VEL", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mDragFactorRot), "DRAG_FACTOR_ROT", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mDragFactorScale), "DRAG_FACTOR_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mMass), "MASS", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEmissionRateBase), "EMISSION_RATE_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEmissionRateVariance), "EMISSION_RATE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEmitterStartWeight), "EMITTER_START_WEIGHT", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEmitterEndWeight), "EMITTER_END_WEIGHT", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mEmitterVelWeight), "EMITTER_VEL_WEIGHT", 0 },
    { eLMT_U32, NULL, offsetof(cParticleBehaviour, mEmissionCountClamp), "EMISSION_COUNT_CLAMP", 0 },
    { eLMT_U32, NULL, offsetof(cParticleBehaviour, mEmissionCountClampVariance), "EMISSION_CLAMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mLifeBase), "LIFE_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mLifeVariance), "LIFE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mRadius), "RADIUS", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mScale), "SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mTimeScale), "TIME_SCALE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleBehaviour, mTimeScaleVariance), "TIME_SCALE_VARIANCE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Members of a material the MATERIAL chunk sets (0x84480638).
static sLionMemberToken sMaterialTokens[69] =
{
    { eLMT_U8, &sAlphaTestModeTable, offsetof(cParticleMaterial, mAlphaTestMode), "ALPHA_TEST_MODE", 0 },
    { eLMT_U8, &sBlendModeTable, offsetof(cParticleMaterial, mBlendMode), "BLEND_MODE", 0 },
    { eLMT_U8, &sZTestModeTable, offsetof(cParticleMaterial, mZTestMode), "Z_TEST_MODE", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_MULTIFRAME, offsetof(cParticleMaterial, mFlags), "FLAG_MULTIFRAME", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_INTERFRAMEBLEND, offsetof(cParticleMaterial, mFlags), "FLAG_INTERFRAMEBLEND", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_ALPHATESTENABLE, offsetof(cParticleMaterial, mFlags), "ALPHA_TEST_ENABLE", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_ZTESTENABLE, offsetof(cParticleMaterial, mFlags), "Z_TEST_ENABLE", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_ZWRITEENABLE, offsetof(cParticleMaterial, mFlags), "Z_WRITE_ENABLE", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_LAYERGROUP, offsetof(cParticleMaterial, mFlags), "FLAG_LAYERGROUP", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_WRAPU, offsetof(cParticleMaterial, mFlags), "FLAG_WRAP_U", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_WRAPV, offsetof(cParticleMaterial, mFlags), "FLAG_WRAP_V", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_ZBLEND, offsetof(cParticleMaterial, mFlags), "Z_BLEND", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_WARPFACTORENABLE, offsetof(cParticleMaterial, mFlags), "WARP_FACTOR_ENABLE", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eFLAG_LOWRES_BACKBUFFER, offsetof(cParticleMaterial, mFlags), "LOWRES_BACKBUFFER", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH0, offsetof(cParticleMaterial, mFlags), "DO_MESH0", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH1, offsetof(cParticleMaterial, mFlags), "DO_MESH1", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH2, offsetof(cParticleMaterial, mFlags), "DO_MESH2", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH3, offsetof(cParticleMaterial, mFlags), "DO_MESH3", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH4, offsetof(cParticleMaterial, mFlags), "DO_MESH4", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH5, offsetof(cParticleMaterial, mFlags), "DO_MESH5", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH6, offsetof(cParticleMaterial, mFlags), "DO_MESH6", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH7, offsetof(cParticleMaterial, mFlags), "DO_MESH7", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH8, offsetof(cParticleMaterial, mFlags), "DO_MESH8", 0 },
    { eLMT_FLAG, (void *)cParticleMaterial::eDO_MESH9, offsetof(cParticleMaterial, mFlags), "DO_MESH9", 0 },
    { eLMT_S32, NULL, offsetof(cParticleMaterial, mFrameBase), "FRAME_BASE", 0 },
    { eLMT_S32, NULL, offsetof(cParticleMaterial, mFrameVariance), "FRAME_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mFPS), "FPS", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mFPSVariance), "FPS_VARIANCE", 0 },
    { eLMT_U8, NULL, offsetof(cParticleMaterial, mXFrames), "XFRAMES", 0 },
    { eLMT_U8, NULL, offsetof(cParticleMaterial, mYFrames), "YFRAMES", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mRibbonStretch), "RIBBON_TEX_STRETCH", 0 },
    { eLMT_U8, NULL, offsetof(cParticleMaterial, mAlphaTestValue), "ALPHA_TEST_VALUE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mZBlendDistance), "Z_BLEND_DISTANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mNormalBlend), "NORMAL_BLEND_VALUE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mKeyLightAmount), "KEY_LIGHT_VALUE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mIBLAmount), "IBL_VALUE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleMaterial, mWarpFactorBase), "WARP_FACTOR_BASE", 0 },
    { eLMT_VECTOR, NULL, offsetof(cParticleMaterial, mWarpFactorVariance), "WARP_FACTOR_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mBumpScaleBase), "BUMP_SCALE_BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleMaterial, mBumpScaleVariance), "BUMP_SCALE_VARIANCE", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[0]), "MESH0", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[1]), "MESH1", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[2]), "MESH2", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[3]), "MESH3", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[4]), "MESH4", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[5]), "MESH5", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[6]), "MESH6", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[7]), "MESH7", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[8]), "MESH8", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpMeshNames[9]), "MESH9", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[0]), "MESH_PERCENT0", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[1]), "MESH_PERCENT1", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[2]), "MESH_PERCENT2", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[3]), "MESH_PERCENT3", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[4]), "MESH_PERCENT4", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[5]), "MESH_PERCENT5", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[6]), "MESH_PERCENT6", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[7]), "MESH_PERCENT7", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[8]), "MESH_PERCENT8", 0 },
    { eLMT_U32, NULL, offsetof(cParticleMaterial, mPercentages[9]), "MESH_PERCENT9", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpTextureName), "TEXTURE", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpLayerGroupName), "LAYERGROUPNAME", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleMaterial, mpNormalMapName), "NORMAL_MAP", 0 },
    { eLMT_U8, &sAnimTexOptionTable, offsetof(cParticleMaterial, mAnimTexOptions), "TEX_ANIM_OPTIONS", 0 },
    { eLMT_U8, &sShaderTable, offsetof(cParticleMaterial, mShader), "SHADER", 0 },
    { eLMT_U8, &sNormalOptionTable, offsetof(cParticleMaterial, mNormalOption), "NORMAL_OPTION", 0 },
    { eLMT_U8, &sCoordOptionTable, offsetof(cParticleMaterial, mUCoordOption), "U_COORD_OPTION", 0 },
    { eLMT_U8, &sCoordOptionTable, offsetof(cParticleMaterial, mVCoordOption), "V_COORD_OPTION", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Members of a wave form the WAVEFORM chunk sets (0x84480BA0).
static sLionMemberToken sWaveFormTokens[14] =
{
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mAmp), "AMP", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mBase), "BASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMin), "CLAMP_MIN", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMax), "CLAMP_MAX", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mFreq), "FREQ", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mPhase), "PHASE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mAmpVariance), "AMP_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mBaseVariance), "BASE_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMinVariance), "CLAMPMIN_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mClampMaxVariance), "CLAMPMAX_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mFreqVariance), "FREQ_VARIANCE", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleWaveForm, mPhaseVariance), "PHASE_VARIANCE", 0 },
    { eLMT_U32, &sWaveFormTypeTable, offsetof(cParticleWaveForm, mType), "TYPE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Members of an emission curve the EMITCURVE chunk sets (0x84480CB8).
static sLionMemberToken sEmitCurveTokens[10] =
{
    { eLMT_FLAG, (void *)cParticleEmitCurve::eDO_RANDOM, offsetof(cParticleEmitCurve, mFlags), "DO_RANDOM", 0 },
    { eLMT_FLAG, (void *)cParticleEmitCurve::eDO_CHASE, offsetof(cParticleEmitCurve, mFlags), "DO_CHASE", 0 },
    { eLMT_FLAG, (void *)cParticleEmitCurve::eDO_SYNC, offsetof(cParticleEmitCurve, mFlags), "DO_SYNC", 0 },
    { eLMT_FLAG, (void *)cParticleEmitCurve::eDO_OFFSET_X, offsetof(cParticleEmitCurve, mFlags), "DO_OFFSET_X", 0 },
    { eLMT_FLAG, (void *)cParticleEmitCurve::eDO_OFFSET_Y, offsetof(cParticleEmitCurve, mFlags), "DO_OFFSET_Y", 0 },
    { eLMT_FLAG, (void *)cParticleEmitCurve::eDO_OFFSET_Z, offsetof(cParticleEmitCurve, mFlags), "DO_OFFSET_Z", 0 },
    { eLMT_FP32, NULL, offsetof(cParticleEmitCurve, mChaseRate), "CHASE_RATE", 0 },
    { eLMT_U32, NULL, offsetof(cParticleEmitCurve, mNumEmissionPoints), "NUM_EMIT_POINTS", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleEmitCurve, mpSplineName), "CURVE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Members of a trajectory curve the TRAJCURVE chunk sets (0x84480D80).
static sLionMemberToken sTrajCurveTokens[5] =
{
    { eLMT_FLAG, (void *)cParticleTrajectoryCurve::eDO_OFFSET_X, offsetof(cParticleTrajectoryCurve, mFlags), "DO_OFFSET_X", 0 },
    { eLMT_FLAG, (void *)cParticleTrajectoryCurve::eDO_OFFSET_Y, offsetof(cParticleTrajectoryCurve, mFlags), "DO_OFFSET_Y", 0 },
    { eLMT_FLAG, (void *)cParticleTrajectoryCurve::eDO_OFFSET_Z, offsetof(cParticleTrajectoryCurve, mFlags), "DO_OFFSET_Z", 0 },
    { eLMT_STRING, NULL, offsetof(cParticleTrajectoryCurve, mpSplineName), "CURVE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of sDescriptorTokens (0x84480E54).
static cLionTokenTable sDescriptorTokenTable(sDescriptorTokens);
/// Token table of sBehaviourTokens (0x84480E58).
static cLionTokenTable sBehaviourTokenTable(sBehaviourTokens);
/// Token table of sMaterialTokens (0x84480E5C).
static cLionTokenTable sMaterialTokenTable(sMaterialTokens);
/// Token table of sWaveFormTokens (0x84480E60).
static cLionTokenTable sWaveFormTokenTable(sWaveFormTokens);
/// Token table of sEmitCurveTokens (0x84480E64).
static cLionTokenTable sEmitCurveTokenTable(sEmitCurveTokens);
/// Token table of sTrajCurveTokens (0x84480E68).
static cLionTokenTable sTrajCurveTokenTable(sTrajCurveTokens);

// 0x831D02C8
void cLionParticleParser::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mAlphaReScale = 1.0f;
    mRGBReScale = 1.0f;
}

// 0x831D02E0
void cLionParticleParser::AppDeInit()
{
}

/**
  \brief Removes the disabled (eDO_DISABLED) descendants of a descriptor, depth first.
  \param apDescriptor  The descriptor whose children are checked (may be NULL).
*/
// 0x831D02E8
void cLionParticleParser::DescriptorRemoveDisabled(cParticleDescriptor *apDescriptor)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    cParticleDescriptor *pChild = apDescriptor->mpChild;

    while (pChild != NULL)
    {
        cParticleDescriptor *pNext = pChild->mpNext;

        DescriptorRemoveDisabled(pChild);

        if (pChild->mFlags & cParticleDescriptor::eDO_DISABLED)
        {
            apDescriptor->DescriptorRemove(pChild);
        }

        pChild = pNext;
    }
}

/**
  \brief Reads one DESCRIPTOR chunk (its opening line already read) into a descriptor.

         A state machine over the chunk's lines: member lines go through the token table of the
         chunk being read; BEHAVIOUR and MATERIAL chunks open inside a descriptor, WAVEFORM (one of the
         sWaveFormNameStrings slots, others are skipped), EMITCURVE and TRAJCURVE chunks inside a
         behaviour. A nested DESCRIPTOR chunk is read recursively as a child. Each closing brace builds
         what it closes and returns to the enclosing mode; the descriptor's own closing brace ends the read.

  \param apDescriptor  The descriptor to fill.
  \param apText        The effect's text.
  \param aEnd          End offset of the text.
  \param aPos          Offset to read from; advanced past the lines read.
  \param aLayerOffset  Added to the descriptor's render group to give its material's layer.
*/
// 0x831D0350
void cLionParticleParser::DescriptorTextLoad(cParticleDescriptor *apDescriptor, const char *apText, const unsigned int aEnd, unsigned int &aPos, const unsigned int aLayerOffset)
{
    cLionArgsParser args;
    cParticleBehaviour *pBehaviour = NULL;
    cParticleEmitCurve *pEmitCurve = NULL;
    cParticleTrajectoryCurve *pTrajCurve = NULL;
    cParticleMaterial *pMaterial = NULL;
    unsigned int done = false;
    unsigned int mode = eMODE_DESCRIPTOR_READ;
    cParticleWaveForm *pWaveForm = NULL;

    while (aPos < aEnd && !done)
    {
        aPos = args.BuildArgs(apText, aPos, aEnd);

        switch (mode)
        {
        case eMODE_DESCRIPTOR_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    switch (sChunkNameTable.GetKey(args.GetpArg(1)))
                    {
                    case eMODE_DESCRIPTOR_READ:
                        DescriptorTextLoad(apDescriptor->DescriptorAdd(), apText, aEnd, aPos, aLayerOffset);
                        break;

                    case eMODE_BEHAVIOUR_READ:
                        pBehaviour = apDescriptor->BehaviourAdd();
                        mode = eMODE_BEHAVIOUR_READ;
                        break;

                    case eMODE_MATERIAL_READ:
                        pMaterial = apDescriptor->MaterialAdd();
                        mode = eMODE_MATERIAL_READ;
                        break;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    apDescriptor->Build();
                    done = true;
                }
                else
                {
                    sDescriptorTokenTable.MemberBuild(args, apDescriptor, mpAllocator);
                }
            }
            break;

        case eMODE_BEHAVIOUR_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    pBehaviour->AlphaReScale(mAlphaReScale);
                    pBehaviour->RGBReScale(mRGBReScale);
                    pBehaviour->Build();
                    mode = eMODE_DESCRIPTOR_READ;
                }
                else if (args.IsChunkHeader())
                {
                    switch (sChunkNameTable.GetKey(args.GetpArg(1)))
                    {
                    case eMODE_WAVEFORM_READ:
                        // The chunk's name (fifth argument) says which wave form slot it fills.
                        if (sWaveFormNameTable.IsStringInTable(args.GetpArg(4)))
                        {
                            pWaveForm = pBehaviour->WaveFormAdd(sWaveFormNameTable.GetKey(args.GetpArg(4)));
                            mode = eMODE_WAVEFORM_READ;
                        }
                        else
                        {
                            aPos = args.ChunkSkip(apText, aPos, aEnd);
                        }
                        break;

                    case eMODE_EMITCURVE_READ:
                        pEmitCurve = pBehaviour->EmitCurveAdd();
                        mode = eMODE_EMITCURVE_READ;
                        break;

                    case eMODE_TRAJCURVE_READ:
                        pTrajCurve = pBehaviour->TrajectoryCurveAdd();
                        mode = eMODE_TRAJCURVE_READ;
                        break;
                    }
                }
                else
                {
                    sBehaviourTokenTable.MemberBuild(args, pBehaviour, NULL);
                }
            }
            break;

        case eMODE_MATERIAL_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    mode = eMODE_DESCRIPTOR_READ;
                    pMaterial->mLayer = apDescriptor->mRenderGroup + aLayerOffset;
                    pMaterial->Build();
                }
                else
                {
                    sMaterialTokenTable.MemberBuild(args, pMaterial, mpAllocator);
                }
            }
            break;

        case eMODE_WAVEFORM_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    mode = eMODE_BEHAVIOUR_READ;
                }
                else
                {
                    sWaveFormTokenTable.MemberBuild(args, pWaveForm, NULL);
                }
            }
            break;

        case eMODE_EMITCURVE_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    mode = eMODE_BEHAVIOUR_READ;
                }
                else
                {
                    sEmitCurveTokenTable.MemberBuild(args, pEmitCurve, mpAllocator);
                }
            }
            break;

        case eMODE_TRAJCURVE_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    mode = eMODE_BEHAVIOUR_READ;
                }
                else
                {
                    sTrajCurveTokenTable.MemberBuild(args, pTrajCurve, mpAllocator);
                }
            }
            break;
        }
    }
}

/**
  \brief Writes one wave form as a WAVEFORM chunk.
  \param apWaveForm  The wave form (nothing is written when NULL).
  \param apName      The chunk's name: the behaviour slot it fills.
  \param apWriter    Destination of the text (nothing is written when NULL).
*/
// 0x831D06F8
void cLionParticleParser::WaveFormWrite(cParticleWaveForm *apWaveForm, const char *apName, iLionTokeniserWriter *apWriter)
{
    if (apWaveForm != NULL && apWriter != NULL)
    {
        apWriter->Write("<WAVEFORM name =\"");
        apWriter->Write(apName);
        apWriter->Write("\">\n");
        apWriter->Write("{\n");
        sWaveFormTokenTable.StructWrite(apWaveForm, apWriter);
        apWriter->Write("}\n");
    }
}

/**
  \brief Writes an emission curve as an EMITCURVE chunk.
  \param apCurve   The curve (nothing is written when NULL).
  \param apWriter  Destination of the text (nothing is written when NULL).
*/
// 0x831D07C0
void cLionParticleParser::EmitCurveWrite(cParticleEmitCurve *apCurve, iLionTokeniserWriter *apWriter)
{
    if (apCurve != NULL && apWriter != NULL)
    {
        apWriter->Write("<EMITCURVE name =\"curve\">\n");
        apWriter->Write("{\n");
        sEmitCurveTokenTable.StructWrite(apCurve, apWriter);
        apWriter->Write("}\n");
    }
}

/**
  \brief Writes a trajectory curve as a TRAJCURVE chunk.
  \param apCurve   The curve (nothing is written when NULL).
  \param apWriter  Destination of the text (nothing is written when NULL).
*/
// 0x831D0850
void cLionParticleParser::TrajectoryCurveWrite(cParticleTrajectoryCurve *apCurve, iLionTokeniserWriter *apWriter)
{
    if (apCurve != NULL && apWriter != NULL)
    {
        apWriter->Write("<TRAJCURVE name =\"curve\">\n");
        apWriter->Write("{\n");
        sTrajCurveTokenTable.StructWrite(apCurve, apWriter);
        apWriter->Write("}\n");
    }
}

// 0x831D08E0
cLionTokenTable *cLionParticleParser::GetpBehaviourTokenTable()
{
    return &sBehaviourTokenTable;
}

// 0x831D08F0
cLionTokenTable *cLionParticleParser::GetpDescriptorTokenTable()
{
    return &sDescriptorTokenTable;
}

// 0x831D0900
cLionTokenTable *cLionParticleParser::GetpMaterialTokenTable()
{
    return &sMaterialTokenTable;
}

// 0x831D0910
cLionTokenTable *cLionParticleParser::GetpWaveFormTokenTable()
{
    return &sWaveFormTokenTable;
}

// 0x831D0920
cLionTokenTable *cLionParticleParser::GetpEmitCurveTokenTable()
{
    return &sEmitCurveTokenTable;
}

// 0x831D0930
cLionTokenTable *cLionParticleParser::GetpTrajCurveTokenTable()
{
    return &sTrajCurveTokenTable;
}

/**
  \brief Builds a particle effect from the DESCRIPTOR chunks of an effect's text.

         Other chunks are skipped. The parse ends at the end of the text or when the block it started
         in closes; then disabled descriptors (eDO_DISABLED), top level and nested, are removed.

  \param apText  The effect's text.
  \param aEnd    End offset of the text.
  \param aPos    Offset to read from; advanced past the lines read.
  \param apName  The effect's name.
  \return        The effect (made before the text is read, so possibly empty).
*/
// 0x831D0940
cLionParticleEffect *cLionParticleParser::TextLoad(const char *apText, const unsigned int aEnd, unsigned int &aPos, const char *apName)
{
    cLionArgsParser args;
    unsigned int done = false;
    int depth = 0;

    // Each descriptor's materials are layered by how many DESCRIPTOR chunks follow it.
    unsigned int layerOffset = args.GetChunkCount(apText, 0, aEnd, "DESCRIPTOR");
    cLionParticleEffect *pEffect = cLionParticleEffectManager::GetMe()->EffectCreate(apName);

    while (aPos < aEnd && !done)
    {
        aPos = args.BuildArgs(apText, aPos, aEnd);

        if (args.GetArgCount() != 0)
        {
            if (args.IsChunkHeader())
            {
                switch (sChunkNameTable.GetKey(args.GetpArg(1)))
                {
                case eMODE_FIND:
                    // Not a chunk this parser knows.
                    aPos = args.ChunkSkip(apText, aPos, aEnd);
                    break;

                case eMODE_DESCRIPTOR_READ:
                    DescriptorTextLoad(pEffect->DescriptorAdd(), apText, aEnd, aPos, layerOffset--);
                    break;
                }
            }
            else
            {
                // Braces outside the descriptors: the parse ends when the enclosing block closes.
                const char token = args.GetpArg(0)[0];

                if (token == '{')
                {
                    ++depth;
                }
                else if (token == '}')
                {
                    if (--depth == 0)
                    {
                        done = true;
                    }
                }
            }
        }
    }

    cParticleDescriptor *pDescriptor = pEffect->mpDescriptors;

    while (pDescriptor != NULL)
    {
        cParticleDescriptor *pNext = pDescriptor->mpNext;

        DescriptorRemoveDisabled(pDescriptor);

        if (pDescriptor->mFlags & cParticleDescriptor::eDO_DISABLED)
        {
            pEffect->DescriptorRemove(pDescriptor);
        }

        pDescriptor = pNext;
    }

    return pEffect;
}

/**
  \brief Writes a descriptor as a DESCRIPTOR chunk: its members, each behaviour (with its wave forms
         and curves), its material, then its first child (only that one: the child's siblings are not
         written).
  \param apDescriptor  The descriptor (nothing is written when NULL).
  \param apWriter      Destination of the text.
*/
// 0x831D0AE0
void cLionParticleParser::DescriptorWrite(cParticleDescriptor *apDescriptor, iLionTokeniserWriter *apWriter)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    apWriter->Write("<DESCRIPTOR name =\"des\">\n");
    apWriter->Write("{\n");
    sDescriptorTokenTable.StructWrite(apDescriptor, apWriter);

    for (cParticleBehaviour *pBehaviour = apDescriptor->mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
    {
        apWriter->Write("<BEHAVIOUR name =\"beh\">\n");
        apWriter->Write("{\n");
        sBehaviourTokenTable.StructWrite(pBehaviour, apWriter);
        WaveFormWrite(pBehaviour->mpWaveFormAlpha, "WAVEFORM_ALPHA", apWriter);
        WaveFormWrite(pBehaviour->mpWaveFormRGB, "WAVEFORM_RGB", apWriter);
        WaveFormWrite(pBehaviour->mpWaveFormX, "WAVEFORM_X", apWriter);
        WaveFormWrite(pBehaviour->mpWaveFormY, "WAVEFORM_Y", apWriter);
        WaveFormWrite(pBehaviour->mpWaveFormZ, "WAVEFORM_Z", apWriter);

        // The curves are written here as EmitCurveWrite/TrajectoryCurveWrite do (the binary has no
        // writer test here, so they are not calls the compiler inlined).
        cParticleEmitCurve *pEmitCurve = pBehaviour->mpEmitCurve;

        if (pEmitCurve != NULL)
        {
            apWriter->Write("<EMITCURVE name =\"curve\">\n");
            apWriter->Write("{\n");
            sEmitCurveTokenTable.StructWrite(pEmitCurve, apWriter);
            apWriter->Write("}\n");
        }

        cParticleTrajectoryCurve *pTrajCurve = pBehaviour->mpTrajectoryCurve;

        if (pTrajCurve != NULL)
        {
            apWriter->Write("<TRAJCURVE name =\"curve\">\n");
            apWriter->Write("{\n");
            sTrajCurveTokenTable.StructWrite(pTrajCurve, apWriter);
            apWriter->Write("}\n");
        }

        apWriter->Write("}\n");
    }

    if (apDescriptor->mpMaterial != NULL)
    {
        // The material chunk is named "beh" as the behaviours are.
        apWriter->Write("<MATERIAL name =\"beh\">\n");
        apWriter->Write("{\n");
        sMaterialTokenTable.StructWrite(apDescriptor->mpMaterial, apWriter);
        apWriter->Write("}\n");
    }

    if (apDescriptor->mpChild != NULL)
    {
        DescriptorWrite(apDescriptor->mpChild, apWriter);
    }

    apWriter->Write("}\n");
}

/**
  \brief Writes a particle effect as a LION_PARTICLES block of DESCRIPTOR chunks.
  \param apEffect  The effect (nothing is written when NULL).
  \param apWriter  Destination of the text (nothing is written when NULL).
*/
// 0x831D0DA0
void cLionParticleParser::TextSave(cLionParticleEffect *apEffect, iLionTokeniserWriter *apWriter)
{
    if (apEffect != NULL && apWriter != NULL)
    {
        apWriter->Write("<LION_PARTICLES name=\"tool.lef\">\n");
        apWriter->Write("{\n");

        for (cParticleDescriptor *pDescriptor = apEffect->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            DescriptorWrite(pDescriptor, apWriter);
        }

        apWriter->Write("}\n");
    }
}
