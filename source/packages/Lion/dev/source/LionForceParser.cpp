// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionForceParser: reads the FORCE chunk of a Lion effect's text into a cLionForceEffect.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters, locals and the file statics are reconstructions).

#include "lionforceparser.h"
#include "lionforce.h"
#include "lionforcemanager.h"
#include "liontokeniser.h"
#include "xcore/impl/util.h"

#include <stddef.h>

// The map puts the singleton in LionForceParser.obj.
cLionForceParser cLionForceParser::mSingleton;

/// Members of a force the text sets (0x8447F880): only its vector.
static sLionMemberToken sParticleForceTokens[2] =
{
    { eLMT_VECTOR, NULL, offsetof(cParticleForce, mForce), "VECTOR", 0 },
    { eLMT_NONE, NULL, 0, NULL, 0 }
};

/// Token table of sParticleForceTokens (0x8447F8A8; its dynamic initializer 0x841F74A0 builds the name
/// hashes and registers the destructor).
static cLionTokenTable sParticleForceTokenTable(sParticleForceTokens);

// 0x831CFD60
void cLionForceParser::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
}

// 0x831CFD68
void cLionForceParser::AppDeInit()
{
}

/**
  \brief Builds a force effect from the FORCE chunk of an effect's text.

         The text holds one FORCE chunk header per force, each followed by a { } block of members; the
         forces' count is taken first (cLionArgsParser::GetChunkCount), then the lines are read until the
         block the parse started in closes: a FORCE header starts a force, its member lines are read
         through the token table until its closing brace.

  \param apText  The effect's text.
  \param aEnd    End offset of the text.
  \param aPos    Offset to read from; advanced past the lines read.
  \param apName  The effect's name (unused).
  \return        The effect (its mForceCount the forces read), or NULL when the text has no FORCE chunk.
*/
// 0x831CFD70
cLionForceEffect *cLionForceParser::TextLoad(const char *apText, const unsigned int aEnd, unsigned int &aPos, const char *apName)
{
    enum
    {
        kSTATE_SEARCH,      // looking for a FORCE chunk header
        kSTATE_FORCE        // inside a force's member block
    };

    cLionArgsParser args;
    unsigned int depth = 0;
    unsigned int done = false;
    const unsigned int forceCount = args.GetChunkCount(apText, aPos, aEnd, "FORCE");
    unsigned int forceIndex = 0;
    unsigned int state = kSTATE_SEARCH;
    cLionForceEffect *pEffect = NULL;

    if (forceCount != 0)
    {
        pEffect = cLionForceManager::GetMe()->EffectCreate("FORCE", forceCount);
    }

    if (pEffect != NULL)
    {
        while (aPos < aEnd && !done)
        {
            aPos = args.BuildArgs(apText, aPos, aEnd);

            switch (state)
            {
            case kSTATE_SEARCH:
                if (args.GetArgCount() != 0)
                {
                    if (args.IsChunkHeader())
                    {
                        if (xcore::stricmp("FORCE", args.GetpArg(1)) == 0)
                        {
                            state = kSTATE_FORCE;
                        }
                    }
                    else
                    {
                        // Braces outside the forces: the parse ends when the enclosing block closes.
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

            case kSTATE_FORCE:
                if (args.GetArgCount() != 0)
                {
                    if (args.GetpArg(0)[0] == '}')
                    {
                        ++forceIndex;
                        state = kSTATE_SEARCH;
                    }
                    else
                    {
                        sParticleForceTokenTable.MemberBuild(args, &pEffect->mpForces[forceIndex], NULL);
                    }
                }
                break;
            }
        }

        pEffect->mForceCount = forceIndex;
    }

    return pEffect;
}
