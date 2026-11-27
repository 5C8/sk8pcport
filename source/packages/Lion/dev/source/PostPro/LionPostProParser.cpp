// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProParser: reads the post-processing descriptors of a Lion effect's text into a
/// cLionPostProEffect, and writes them back.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the file statics are reconstructions; the token arrays are dumped from the
/// binary in their order).

#include "lionpostproparser.h"
#include "lionpostprobehaviour.h"
#include "lionpostprodescriptor.h"
#include "lionpostproeffect.h"
#include "lionpostproeffectmanager.h"
#include "lionpostproplugin.h"
#include "lionpostpropluginmanager.h"
#include "liontokeniser.h"
#include "xcore/impl/util.h"

#include <stddef.h>

// The map puts the singleton in LionPostProParser.obj.
cLionPostProParser cLionPostProParser::mSingleton;

/// Members of a post-processing effect the text sets (0x8448B6C4). No code reads its table.
static sLionMemberToken sPostProEffectTokens[2] =
{
    { eLMT_U32, NULL, offsetof(cLionPostProEffect, mRenderGroup), "RENDER_GROUP", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Members of a post-processing descriptor the text sets (0x8448B6F0).
static sLionMemberToken sPostProDescriptorTokens[12] =
{
    { eLMT_FLAG, (void *)cLionPostProDescriptor::eFLAG_DISABLED, offsetof(cLionPostProDescriptor, mFlags), "DO_DISABLED", 0 },
    { eLMT_FLAG, (void *)cLionPostProDescriptor::eFLAG_INFINITE, offsetof(cLionPostProDescriptor, mFlags), "DO_INFINITE", 0 },
    { eLMT_FLAG, (void *)cLionPostProDescriptor::eFLAG_LOOPING, offsetof(cLionPostProDescriptor, mFlags), "DO_LOOPING", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProDescriptor, mDuration), "DURATION", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProDescriptor, mFadeInTime), "FADE_IN_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProDescriptor, mFadeOutTime), "FADE_OUT_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProDescriptor, mPauseTime), "PAUSE_TIME", 0 },
    { eLMT_FP32, NULL, offsetof(cLionPostProDescriptor, mLoopTime), "LOOP_TIME", 0 },
    { eLMT_S32, NULL, offsetof(cLionPostProDescriptor, mPriority), "PRIORITY", 0 },
    { eLMT_U32, NULL, offsetof(cLionPostProDescriptor, mRenderGroup), "RENDER_GROUP", 0 },
    { eLMT_STRING, NULL, offsetof(cLionPostProDescriptor, mpLayerGroupName), "LAYERGROUPNAME", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// The words of the post-processing chunks (0x8448B7E0), for GetChunkCount.
static sKeyString sPostProKeywordStrings[11] =
{
    { 0, "null", 0 },
    { 1, "<", 0 },
    { 2, ">", 0 },
    { 3, "{", 0 },
    { 4, "}", 0 },
    { 5, "=", 0 },
    { 6, "LION_POSTPRO_ANIM", 0 },
    { 7, "LION_POSTPRO_BEHAVIOUR", 0 },
    { 8, "LION_POSTPRO_CHANNEL", 0 },
    { 9, "LION_POSTPRO_EFFECT", 0 },
    { 10, "LION_POSTPRO_DESCRIPTOR", 0 }
};

/// Keys of sPostProKeywordStrings GetChunkCount tests.
enum
{
    kKEYWORD_CHUNK_OPEN = 1,    ///< "<": a chunk header.
    kKEYWORD_BLOCK_OPEN = 3,    ///< "{".
    kKEYWORD_BLOCK_CLOSE = 4    ///< "}".
};

/// Key table of sPostProKeywordStrings (0x8448B864; dynamic initializer 0x841F7AB8).
static cKeyStringTable sPostProKeywordTable(sPostProKeywordStrings, 11);

/// Token table of sPostProDescriptorTokens (0x8448B86C; dynamic initializer 0x841F7AF8).
static cLionTokenTable sPostProDescriptorTokenTable(sPostProDescriptorTokens);

/// Token table of sPostProEffectTokens (0x8448B870; dynamic initializer 0x841F7B30).
static cLionTokenTable sPostProEffectTokenTable(sPostProEffectTokens);

// 0x831D6880
void cLionPostProParser::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x831D6888
void cLionPostProParser::AppDeInit()
{
}

/**
  \brief Builds a post-processing effect from the LION_POSTPRO_DESCRIPTOR chunks of an effect's text.

         Each descriptor chunk names its plugin (fifth argument of the header; chunks of unknown
         plugins, and other chunks, are skipped); its member lines go through the descriptor token
         table, and its LION_POSTPRO_BEHAVIOUR chunks add a behaviour (key frame) read through the
         plugin's token table. The parse ends at the end of the text or when the block it started in
         closes.

  \param apText  The effect's text.
  \param aEnd    End offset of the text.
  \param aPos    Offset to read from; advanced past the lines read.
  \param apName  The effect's name.
  \return        The effect (made before the text is read, so possibly empty).
*/
// 0x831D6890
cLionPostProEffect *cLionPostProParser::TextLoad(const char *apText, const unsigned int aEnd, unsigned int &aPos, const char *apName)
{
    enum
    {
        kMODE_FIND,             // looking for a LION_POSTPRO_DESCRIPTOR chunk
        kMODE_DESCRIPTOR_READ,  // inside a descriptor's block
        kMODE_BEHAVIOUR_READ    // inside a descriptor's LION_POSTPRO_BEHAVIOUR block
    };

    cLionArgsParser args;
    unsigned int done = false;
    int depth = 0;
    unsigned int mode = kMODE_FIND;
    cLionPostProEffect *pEffect = cLionPostProEffectManager::GetMe()->EffectCreate(apName);
    cLionPostProDescriptor *pDescriptor = NULL;
    cLionPostProBehaviour *pBehaviour = NULL;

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
                    if (xcore::stricmp("LION_POSTPRO_DESCRIPTOR", args.GetpArg(1)) == 0
                        && cLionPostProPluginManager::GetMe()->GetpPlugin(args.GetpArg(4)) != NULL)
                    {
                        pDescriptor = pEffect->DescriptorAdd(args.GetpArg(4));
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
                        if (--depth == 0)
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
                    if (xcore::stricmp("LION_POSTPRO_BEHAVIOUR", args.GetpArg(1)) == 0)
                    {
                        pBehaviour = pDescriptor->BehaviourAdd();
                        mode = kMODE_BEHAVIOUR_READ;
                    }
                }
                else if (args.GetpArg(0)[0] == '}')
                {
                    mode = kMODE_FIND;
                }
                else
                {
                    sPostProDescriptorTokenTable.MemberBuild(args, pDescriptor, NULL);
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
                    pDescriptor->mpPlugin->GetpTokenTable()->MemberBuild(args, pBehaviour, NULL);
                }
            }
            break;
        }
    }

    return pEffect;
}

// 0x831D6AB0
void cLionPostProParser::TextUnLoad(const char *apText, const unsigned int aEnd)
{
}

// 0x831D6AB8
void cLionPostProParser::UnLoad(const unsigned int aHandle)
{
}

/**
  \brief Counts the chunks of one kind in the block that starts at aStart (nested blocks included).
  \param aArgs       Parser for the lines.
  \param apText      The text.
  \param aStart      Offset of the block.
  \param aEnd        End offset of the text.
  \param aChunkKey   Key (sPostProKeywordStrings) of the chunk name to count.
  \return            Number of chunk headers with that name before the block closes.
*/
// 0x831D6AC0
unsigned int cLionPostProParser::GetChunkCount(cLionArgsParser &aArgs, const char *apText, unsigned int aStart, unsigned int aEnd, unsigned int aChunkKey)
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
            switch (sPostProKeywordTable.GetKey(aArgs.GetpArg(0)))
            {
            case kKEYWORD_CHUNK_OPEN:
                if (aChunkKey == sPostProKeywordTable.GetKey(aArgs.GetpArg(1)))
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

// 0x831D6B98
cLionTokenTable *cLionPostProParser::GetpDescriptorTokenTable()
{
    return &sPostProDescriptorTokenTable;
}

/**
  \brief Writes a descriptor as a LION_POSTPRO_DESCRIPTOR chunk named after its plugin: its members,
         then each behaviour (key frame) as a LION_POSTPRO_BEHAVIOUR chunk.
  \param apDescriptor  The descriptor (nothing is written when NULL or without a plugin).
  \param apWriter      Destination of the text.
*/
// 0x831D6BA8
void cLionPostProParser::DescriptorWrite(cLionPostProDescriptor *apDescriptor, iLionTokeniserWriter *apWriter)
{
    if (apDescriptor == NULL || apDescriptor->mpPlugin == NULL)
    {
        return;
    }

    apWriter->Write("<LION_POSTPRO_DESCRIPTOR name =\"");
    apWriter->Write(apDescriptor->mpPlugin->GetpName());
    apWriter->Write("\">\n");
    apWriter->Write("{\n");
    sPostProDescriptorTokenTable.StructWrite(apDescriptor, apWriter);

    // StructWrite is not const; the plugin hands its table out as const.
    cLionTokenTable *pBehaviourTable = const_cast<cLionTokenTable *>(apDescriptor->mpPlugin->GetpTokenTable());

    for (cLionPostProBehaviour *pBehaviour = apDescriptor->mpBehaviours; pBehaviour != NULL; pBehaviour = pBehaviour->mpNext)
    {
        apWriter->Write("<LION_POSTPRO_BEHAVIOUR name =\"");
        apWriter->Write(apDescriptor->mpPlugin->GetpName());
        apWriter->Write("\">\n");
        apWriter->Write("{\n");
        pBehaviourTable->StructWrite(pBehaviour, apWriter);
        apWriter->Write("}\n");
    }

    apWriter->Write("}\n");
}

/**
  \brief Writes a post-processing effect as a LION_POSTPRO_EFFECT block of descriptor chunks.
  \param apEffect  The effect (nothing is written when NULL).
  \param apWriter  Destination of the text (nothing is written when NULL).
*/
// 0x831D6D50
void cLionPostProParser::TextSave(cLionPostProEffect *apEffect, iLionTokeniserWriter *apWriter)
{
    if (apEffect != NULL && apWriter != NULL)
    {
        apWriter->Write("<LION_POSTPRO_EFFECT name=\"tool.lef\">\n");
        apWriter->Write("{\n");

        for (cLionPostProDescriptor *pDescriptor = apEffect->mpDescriptors; pDescriptor != NULL; pDescriptor = pDescriptor->mpNext)
        {
            DescriptorWrite(pDescriptor, apWriter);
        }

        apWriter->Write("}\n");
    }
}
