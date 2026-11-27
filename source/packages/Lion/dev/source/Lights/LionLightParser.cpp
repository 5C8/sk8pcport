// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightParser: reads the light descriptors of a Lion effect's text into a cLionLightEffect, and
/// writes them back.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the file statics are reconstructions; the token arrays are dumped from the
/// binary in their order).

#include "lionlightparser.h"
#include "lionlightbehaviour.h"
#include "lionlightdescriptor.h"
#include "lionlighteffect.h"
#include "lionlighteffectmanager.h"
#include "liontokeniser.h"
#include "xcore/impl/util.h"

#include <stddef.h>

// The map puts the singleton in LionLightParser.obj.
cLionLightParser cLionLightParser::mSingleton;

/// Names of the light types (0x8448B884), for the descriptor's "TYPE" token.
static sKeyString sLightTypeStrings[5] =
{
    { cLionLightDescriptor::eTYPE_NONE, "NONE", 0 },
    { cLionLightDescriptor::eTYPE_AMBIENT, "AMBIENT", 0 },
    { cLionLightDescriptor::eTYPE_DIRECTIONAL, "DIRECTIONAL", 0 },
    { cLionLightDescriptor::eTYPE_POINT, "POINT", 0 },
    { cLionLightDescriptor::eTYPE_SPOTLIGHT, "SPOTLIGHT", 0 }
};

/// Key table of sLightTypeStrings (0x8448B9E4; dynamic initializer 0x841F7B68).
static cKeyStringTable sLightTypeTable(sLightTypeStrings, 5);

/// Members of a light descriptor the text sets (0x8448B8C0).
static sLionMemberToken sLightDescriptorTokens[8] =
{
    { eLMT_FLAG, (void *)cLionLightDescriptor::eFLAG_INFINITE, offsetof(cLionLightDescriptor, mFlags), "DO_INFINITE", 0 },
    { eLMT_FLAG, (void *)cLionLightDescriptor::eFLAG_REPEAT, offsetof(cLionLightDescriptor, mFlags), "DO_REPEAT", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightDescriptor, mDuration), "DURATION", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightDescriptor, mFadeInTime), "FADE_IN_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cLionLightDescriptor, mFadeOutTime), "FADE_OUT_TIME", 0 },
    { eLMT_S32, NULL, offsetof(cLionLightDescriptor, mPriority), "PRIORITY", 0 },
    { eLMT_U32, &sLightTypeTable, offsetof(cLionLightDescriptor, mType), "TYPE", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// The words of the light chunks (0x8448B960), for GetChunkCount.
static sKeyString sLightKeywordStrings[11] =
{
    { 0, "null", 0 },
    { 1, "<", 0 },
    { 2, ">", 0 },
    { 3, "{", 0 },
    { 4, "}", 0 },
    { 5, "=", 0 },
    { 6, "LION_LIGHT_ANIM", 0 },
    { 7, "LION_LIGHT_BEHAVIOUR", 0 },
    { 8, "LION_LIGHT_CHANNEL", 0 },
    { 9, "LION_LIGHT_EFFECT", 0 },
    { 10, "LION_LIGHT_DESCRIPTOR", 0 }
};

/// Keys of sLightKeywordStrings GetChunkCount tests.
enum
{
    kKEYWORD_CHUNK_OPEN = 1,    ///< "<": a chunk header.
    kKEYWORD_BLOCK_OPEN = 3,    ///< "{".
    kKEYWORD_BLOCK_CLOSE = 4    ///< "}".
};

/// Key table of sLightKeywordStrings (0x8448B9EC; dynamic initializer 0x841F7BA8).
static cKeyStringTable sLightKeywordTable(sLightKeywordStrings, 11);

/// Token table of sLightDescriptorTokens (0x8448B9F4; dynamic initializer 0x841F7BE8).
static cLionTokenTable sLightDescriptorTokenTable(sLightDescriptorTokens);

// 0x831D7790
void cLionLightParser::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x831D7798
void cLionLightParser::AppDeInit()
{
}

/**
  \brief Builds a light effect from the LION_LIGHT_DESCRIPTOR chunks of an effect's text.

         Other chunks are skipped. A descriptor's member lines go through the descriptor token table,
         its LION_LIGHT_BEHAVIOUR chunks add a key frame read through cLionLightBehaviour's table. The
         parse ends at the end of the text or when the block it started in closes.

  \param apText        The effect's text.
  \param aEnd          End offset of the text.
  \param aPos          Offset to read from; advanced past the lines read.
  \param apName        The effect's name.
  \param apDefinition  The definition the effect belongs to.
  \return              The effect (made before the text is read, so possibly empty).
*/
// 0x831D77A0
cLionLightEffect *cLionLightParser::TextLoad(const char *apText, const unsigned int aEnd, unsigned int &aPos, const char *apName, cLionEffectDefinition *apDefinition)
{
    // The binary's mode values (3 and 4 for the descriptor modes).
    enum
    {
        kMODE_FIND = 0,             // looking for a LION_LIGHT_DESCRIPTOR chunk
        kMODE_DESCRIPTOR_READ = 3,  // inside a descriptor's block
        kMODE_BEHAVIOUR_READ = 4    // inside a descriptor's LION_LIGHT_BEHAVIOUR block
    };

    cLionArgsParser args;
    cLionLightBehaviour *pBehaviour = NULL;
    unsigned int done = false;
    int depth = 0;
    unsigned int mode = kMODE_FIND;
    cLionLightEffect *pEffect = cLionLightEffectManager::GetMe()->EffectCreate(apName, apDefinition);
    cLionLightDescriptor *pDescriptor = NULL;

    while (aPos < aEnd && !done)
    {
        aPos = args.BuildArgs(apText, aPos, aEnd);

        switch (mode)
        {
        case kMODE_FIND:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp("LION_LIGHT_DESCRIPTOR", args.GetpArg(1)) == 0)
                    {
                        pDescriptor = pEffect->DescriptorAdd();
                        mode = kMODE_DESCRIPTOR_READ;
                    }
                    else
                    {
                        aPos = args.ChunkSkip(apText, aPos, aEnd);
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
                        if (--depth <= 0)
                        {
                            done = true;
                        }
                    }
                }
            }
            break;

        case kMODE_DESCRIPTOR_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.IsChunkHeader())
                {
                    if (xcore::stricmp("LION_LIGHT_BEHAVIOUR", args.GetpArg(1)) == 0)
                    {
                        mode = kMODE_BEHAVIOUR_READ;
                        pBehaviour = pDescriptor->BehaviourAdd();
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    mode = kMODE_FIND;
                }
                else
                {
                    sLightDescriptorTokenTable.MemberBuild(args, pDescriptor, NULL);
                }
            }
            break;

        case kMODE_BEHAVIOUR_READ:
            if (args.GetArgCount() != 0)
            {
                if (args.GetpArg(0)[0] == '}')
                {
                    mode = kMODE_DESCRIPTOR_READ;
                }
                else
                {
                    cLionLightBehaviour::GetpTokenTable()->MemberBuild(args, pBehaviour, NULL);
                }
            }
            break;
        }
    }

    return pEffect;
}

// 0x831D7998
void cLionLightParser::TextUnLoad(const char *apText, const unsigned int aEnd)
{
}

// 0x831D79A0
void cLionLightParser::UnLoad(const unsigned int aHandle)
{
}

// 0x831D79A8
cLionTokenTable *cLionLightParser::GetpDescriptorTokenTable()
{
    return &sLightDescriptorTokenTable;
}

/**
  \brief Counts the chunks of one kind in the block that starts at aStart (nested blocks included).
  \param aArgs      Parser for the lines.
  \param apText     The text.
  \param aStart     Offset of the block.
  \param aEnd       End offset of the text.
  \param aChunkKey  Key (sLightKeywordStrings) of the chunk name to count.
  \return           Number of chunk headers with that name before the block closes.
*/
// 0x831D79B8
unsigned int cLionLightParser::GetChunkCount(cLionArgsParser &aArgs, const char *apText, unsigned int aStart, unsigned int aEnd, unsigned int aChunkKey)
{
    unsigned int count = 0;
    unsigned int pos = aStart;
    int depth = 0;
    unsigned int done = false;

    while (pos < aEnd && !done)
    {
        pos = aArgs.BuildArgs(apText, pos, aEnd);

        if (aArgs.GetArgCount() != 0)
        {
            switch (sLightKeywordTable.GetKey(aArgs.GetpArg(0)))
            {
            case kKEYWORD_CHUNK_OPEN:
                if (aChunkKey == sLightKeywordTable.GetKey(aArgs.GetpArg(1)))
                {
                    ++count;
                }
                break;

            case kKEYWORD_BLOCK_OPEN:
                ++depth;
                break;

            case kKEYWORD_BLOCK_CLOSE:
                if (--depth == 0)
                {
                    done = true;
                }
                break;
            }
        }
    }

    return count;
}

/**
  \brief Writes one value of an array member: not implemented in this build.
*/
// 0x831D7A90
void cLionLightParser::ArrayValueWrite(void *apArray, unsigned int aIndex, unsigned int aType, char *apText)
{
}

/**
  \brief Writes a descriptor as a LION_LIGHT_DESCRIPTOR chunk: its members, then each key frame as a
         LION_LIGHT_BEHAVIOUR chunk.
  \param apDescriptor  The descriptor (nothing is written when NULL).
  \param apWriter      Destination of the text.
*/
// 0x831D7A98
void cLionLightParser::DescriptorWrite(cLionLightDescriptor *apDescriptor, iLionTokeniserWriter *apWriter)
{
    if (apDescriptor == NULL)
    {
        return;
    }

    apWriter->Write("<LION_LIGHT_DESCRIPTOR name =\"light\">\n");
    apWriter->Write("{\n");
    sLightDescriptorTokenTable.StructWrite(apDescriptor, apWriter);

    cLionLightBehaviour *pBehaviour = apDescriptor->mpBehaviours;

    // StructWrite is not const; cLionLightBehaviour hands its table out as const.
    cLionTokenTable *pBehaviourTable = const_cast<cLionTokenTable *>(cLionLightBehaviour::GetpTokenTable());

    for (; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
    {
        apWriter->Write("<LION_LIGHT_BEHAVIOUR name =\"light\">\n");
        apWriter->Write("{\n");
        pBehaviourTable->StructWrite(pBehaviour, apWriter);
        apWriter->Write("}\n");
    }

    apWriter->Write("}\n");
}

/**
  \brief Writes a light effect as a LION_LIGHT_EFFECT block of descriptor chunks.
  \param apEffect  The effect (nothing is written when NULL).
  \param apWriter  Destination of the text (nothing is written when NULL).
*/
// 0x831D7B98
void cLionLightParser::TextSave(cLionLightEffect *apEffect, iLionTokeniserWriter *apWriter)
{
    if (apEffect != NULL && apWriter != NULL)
    {
        apWriter->Write("<LION_LIGHT_EFFECT name=\"tool.lef\">\n");
        apWriter->Write("{\n");

        for (cLionLightDescriptor *pDescriptor = apEffect->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            DescriptorWrite(pDescriptor, apWriter);
        }

        apWriter->Write("}\n");
    }
}
