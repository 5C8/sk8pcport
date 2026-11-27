// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionTextParser: reads a Lion effect text file into an effect definition (each part through its own
/// parser), writes one back, and reads a text's version.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals, the file statics and the enumerators are reconstructions; the key array is dumped
/// from the binary, 0x844B3FC0).

#include "liontextparser.h"
#include "lioneffect.h"
#include "lioneffectmanager.h"
#include "lionforcemanager.h"
#include "lionforceparser.h"
#include "liongeomeffectmanager.h"
#include "liongeomparser.h"
#include "lionlighteffectmanager.h"
#include "lionlightparser.h"
#include "lionparticleeffectmanager.h"
#include "lionparticleparser.h"
#include "lionpostproeffectmanager.h"
#include "lionpostproparser.h"
#include "liontokeniser.h"
#include "ext-include/common/keytable.h"
#include "xcore/impl/util.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

// The map puts the singleton in LionTextParser.obj.
cLionTextParser cLionTextParser::mSingleton;

/// Chunk names of an effect text (the key of each name).
enum
{
    eCHUNK_NULL,
    eCHUNK_LION_EFFECT,
    eCHUNK_LION_FORCES,
    eCHUNK_LION_GEOM_EFFECT,
    eCHUNK_LION_LIGHT_EFFECT,
    eCHUNK_LION_PARTICLES,
    eCHUNK_LION_POSTPRO_EFFECT,
    eCHUNK_LION_EDITOR_METADATA,
    eCHUNK_BEHAVIOUR,
    eCHUNK_DESCRIPTOR,
    eCHUNK_MATERIAL,
    eCHUNK_WAVEFORM
};

/// What TextLoad is reading.
enum
{
    eMODE_FIND,             ///< Looking for the LION_EFFECT chunk.
    eMODE_EFFECT_READ,      ///< Inside it: each part chunk goes to its parser.
    eMODE_BLOCK_SKIP,       ///< Skipping a block (never entered: nothing sets this mode).
    eMODE_DONE              ///< The effect's block has closed; the rest is read and ignored.
};

/// Chunk names of an effect text (0x844B3FC0).
static sKeyString sChunkNameStrings[12] =
{
    { eCHUNK_NULL, "NULL", 0 },
    { eCHUNK_LION_EFFECT, "LION_EFFECT", 0 },
    { eCHUNK_LION_FORCES, "LION_FORCES", 0 },
    { eCHUNK_LION_GEOM_EFFECT, "LION_GEOM_EFFECT", 0 },
    { eCHUNK_LION_LIGHT_EFFECT, "LION_LIGHT_EFFECT", 0 },
    { eCHUNK_LION_PARTICLES, "LION_PARTICLES", 0 },
    { eCHUNK_LION_POSTPRO_EFFECT, "LION_POSTPRO_EFFECT", 0 },
    { eCHUNK_LION_EDITOR_METADATA, "LION_EDITOR_METADATA", 0 },
    { eCHUNK_BEHAVIOUR, "BEHAVIOUR", 0 },
    { eCHUNK_DESCRIPTOR, "DESCRIPTOR", 0 },
    { eCHUNK_MATERIAL, "MATERIAL", 0 },
    { eCHUNK_WAVEFORM, "WAVEFORM", 0 }
};

// 0x844B4050; its dynamic initializer is 0x842070D0 (BuildHashes, Validate).
static cKeyStringTable sChunkNameTable(sChunkNameStrings, 12);

/**
  \brief Keeps the allocator (nothing uses it).
  \param apAllocator  The allocator.
*/
// 0x83A44B50
void cLionTextParser::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x83A44B58
void cLionTextParser::AppDeInit()
{
}

/**
  \brief Reads the first LION_EFFECT chunk of a text into a new effect definition.

         Each part chunk inside it (forces, geometry, lights, particles, post-processing) is read by
         its parser and attached to its manager; other chunks there are passed over line by line.

  \param apText  The effect's text.
  \param aEnd    Length of the text.
  \return        The definition, NULL when the text has no LION_EFFECT chunk.
*/
// 0x83A44B60
cLionEffectDefinition *cLionTextParser::TextLoad(const char *apText, unsigned int aEnd)
{
    cLionArgsParser args;
    cLionEffectDefinition *pDefinition = NULL;
    unsigned int mode = eMODE_FIND;
    int depth = 0;
    unsigned int pos = 0;

    while (pos < aEnd)
    {
        pos = args.BuildArgs(apText, pos, aEnd);

        switch (mode)
        {
        case eMODE_FIND:
            if (args.IsChunkHeader())
            {
                if (sChunkNameTable.GetKey(args.GetpArg(1)) != eCHUNK_LION_EFFECT)
                {
                    pos = args.ChunkSkip(apText, pos, aEnd);
                }
                else
                {
                    mode = eMODE_EFFECT_READ;
                    pDefinition = cLionEffectManager::GetMe()->EffectDefinitionCreate(args.GetpArg(4));
                }
            }
            break;

        case eMODE_EFFECT_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    switch (sChunkNameTable.GetKey(args.GetpArg(1)))
                    {
                    case eCHUNK_LION_FORCES:
                        pDefinition->mpForces = cLionForceParser::GetMe()->TextLoad(apText, aEnd, pos, args.GetpArg(4));
                        cLionForceManager::GetMe()->DefinitionAttach(pDefinition);
                        break;

                    case eCHUNK_LION_GEOM_EFFECT:
                        pDefinition->mpGeom = cLionGeomParser::GetMe()->TextLoad(apText, aEnd, pos, args.GetpArg(4));
                        cLionGeomEffectManager::GetMe()->DefinitionAttach(pDefinition);
                        break;

                    case eCHUNK_LION_LIGHT_EFFECT:
                        pDefinition->mpLights =
                            cLionLightParser::GetMe()->TextLoad(apText, aEnd, pos, args.GetpArg(4), pDefinition);
                        cLionLightEffectManager::GetMe()->DefinitionAttach(pDefinition);
                        break;

                    case eCHUNK_LION_PARTICLES:
                        pDefinition->mpParticles = cLionParticleParser::GetMe()->TextLoad(apText, aEnd, pos, args.GetpArg(4));
                        cLionParticleEffectManager::GetMe()->DefinitionAttach(pDefinition);
                        break;

                    case eCHUNK_LION_POSTPRO_EFFECT:
                        pDefinition->mpPostPro = cLionPostProParser::GetMe()->TextLoad(apText, aEnd, pos, args.GetpArg(4));
                        cLionPostProEffectManager::GetMe()->DefinitionAttach(pDefinition);
                        break;
                    }
                }
                else
                {
                    const char token = args.GetpArg(0)[0];

                    if (token == '{')
                    {
                        ++depth;
                    }
                    else if (token == '}')
                    {
                        if (--depth <= 0)
                        {
                            mode = eMODE_DONE;
                        }
                    }
                }
            }
            break;

        case eMODE_BLOCK_SKIP:
            if (args.GetArgCount() != 0)
            {
                const char token = args.GetpArg(0)[0];

                if (token == '{')
                {
                    ++depth;
                }
                else if (token == '}')
                {
                    if (--depth <= 0)
                    {
                        mode = eMODE_FIND;
                    }
                }
            }
            break;
        }
    }

    return pDefinition;
}

// 0x83A44E58: nothing to do.
void cLionTextParser::TextUnLoad(const char *, unsigned int)
{
}

/**
  \brief Destroys a definition TextLoad made.
  \param apDefinition  The definition.
*/
// 0x83A44E60
void cLionTextParser::UnLoad(cLionEffectDefinition *apDefinition)
{
    cLionEffectManager::GetMe()->EffectDefinitionDestroy(apDefinition);
}

/**
  \brief Writes a definition as effect text: a LION_EFFECT chunk (named "tool.lef") holding its particle,
         post-processing and light parts (forces and geometry are not written).
  \param apDefinition  The definition (NULL writes nothing).
  \param apWriter      Destination of the text (NULL writes nothing).
*/
// 0x83A44E70
void cLionTextParser::TextSave(cLionEffectDefinition *apDefinition, iLionTokeniserWriter *apWriter)
{
    if (apDefinition == NULL || apWriter == NULL)
    {
        return;
    }

    apWriter->Write("<LION_EFFECT name=\"tool.lef\">\n");
    apWriter->Write("{\n");
    cLionParticleParser::GetMe()->TextSave(apDefinition->mpParticles, apWriter);
    cLionPostProParser::GetMe()->TextSave(apDefinition->mpPostPro, apWriter);
    cLionLightParser::GetMe()->TextSave(apDefinition->mpLights, apWriter);
    apWriter->Write("}\n");
}

/**
  \brief Version of an effect text.

         A text that starts with a LION_EFFECT chunk is version 3; one that starts with a bare
         BEHAVIOUR, DESCRIPTOR, MATERIAL or WAVEFORM chunk is the old format (version 0). Otherwise a
         LION_EDITOR_METADATA chunk named VERSION gives it: "VERSION = <major>, <minor>" or
         "VERSION = <version>".

  \param apText  The effect's text.
  \param aEnd    Length of the text.
  \return        The version, 0 when none is found.
*/
// 0x83A44F28
float cLionTextParser::GetVersion(const char *apText, unsigned int aEnd)
{
    unsigned int found = false;
    float version = 0.0f;

    if (apText != NULL && aEnd != 0)
    {
        cLionArgsParser args;
        unsigned int pos = 0;
        unsigned int inMetadata = false;

        while (pos < aEnd && !found)
        {
            pos = args.BuildArgs(apText, pos, aEnd);

            if (!inMetadata)
            {
                if (args.IsChunkHeader())
                {
                    switch (sChunkNameTable.GetKey(args.GetpArg(1)))
                    {
                    case eCHUNK_LION_EDITOR_METADATA:
                        if (xcore::stricmp("VERSION", args.GetpArg(4)) == 0)
                        {
                            inMetadata = true;
                        }
                        else
                        {
                            pos = args.ChunkSkip(apText, pos, aEnd);
                        }
                        break;

                    case eCHUNK_LION_EFFECT:
                        version = 3.0f;
                        found = true;
                        break;

                    case eCHUNK_BEHAVIOUR:
                    case eCHUNK_DESCRIPTOR:
                    case eCHUNK_MATERIAL:
                    case eCHUNK_WAVEFORM:
                        version = 0.0f;
                        found = true;
                        break;

                    default:
                        pos = args.ChunkSkip(apText, pos, aEnd);
                        break;
                    }
                }
            }
            else if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    inMetadata = false;
                }
                else
                {
                    if (args.GetArgCount() >= 4 && xcore::stricmp("VERSION", args.GetpArg(0)) == 0)
                    {
                        char text[128];

                        sprintf(text, "%s.%s", args.GetpArg(2), args.GetpArg(3));
                        version = (float)atof(text);
                        found = true;
                    }

                    // Binary bug, kept: no else, so a "major, minor" line is read again here and its
                    // version becomes the major number alone.
                    if (args.GetArgCount() >= 3 && xcore::stricmp("VERSION", args.GetpArg(0)) == 0)
                    {
                        version = (float)atof(args.GetpArg(2));
                        found = true;
                    }
                }
            }
        }
    }

    return version;
}
