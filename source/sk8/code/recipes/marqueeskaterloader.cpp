// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MarqueeSkaterLoader: loads a marquee (pro) skater's recipe file and applies its player attributes.
#include "marqueeskaterloader.h"

#include "be/be_players.h"
#include "scaffold/core/memory/memcategories.h"

namespace Schema {

/**
  \brief Loads the recipe of a marquee skater.
  \param marqueeID  The skater (its name is the recipe file).
*/
// 0x82ECD1E0
#line 14
MarqueeSkaterLoader::MarqueeSkaterLoader(eMarqueeRecipe marqueeID)
{
    GetSkaterName(mFilename, kCharacterNameMaxLength, marqueeID);
}

/**
  \brief Loads a recipe file by name.
  \param byName  The recipe file.
*/
// 0x82ECD2C8
#line 22
MarqueeSkaterLoader::MarqueeSkaterLoader(const char *byName)
{
    rw::core::stdc::StringnCopy(mFilename, byName, kCharacterNameMaxLength);
}

/// Loads the recipe file as a marquee schema.
// 0x82EC8E30

void MarqueeSkaterLoader::LoadImpl()
{
    XCORE_ASSERT(*mFilename);
    LoadSchemaFromFile(mFilename, CharacterSchema::Category_Marquee, kMemCategory_CharMarquee);
}

/**
  \brief Writes a marquee skater's name (its recipe file) into a buffer.
  \param buffer  Receives the name (always terminated).
  \param buflen  Size of buffer.
  \param id      The skater.
  \return        buffer, or NULL when id is not a marquee skater.
*/
// 0x82EB7448
#line 38
char *MarqueeSkaterLoader::GetSkaterName(char *buffer, int buflen, eMarqueeRecipe id)
{
    char *result = buffer;

    switch (id)
    {
        case eMarqueeRecipe_alex_chalmers: rw::core::stdc::StringnCopy(buffer, "Alex_chalmers", buflen); break;
        case eMarqueeRecipe_ali_boulala: rw::core::stdc::StringnCopy(buffer, "ali_boulala", buflen); break;
        case eMarqueeRecipe_a_hero_skater: rw::core::stdc::StringnCopy(buffer, "a_hero_skater", buflen); break;
        case eMarqueeRecipe_big_black: rw::core::stdc::StringnCopy(buffer, "Big_black", buflen); break;
        case eMarqueeRecipe_chris_cole: rw::core::stdc::StringnCopy(buffer, "Chris_Cole", buflen); break;
        case eMarqueeRecipe_chris_haslam: rw::core::stdc::StringnCopy(buffer, "Chris_haslam", buflen); break;
        case eMarqueeRecipe_colin_mckay: rw::core::stdc::StringnCopy(buffer, "Colin_Mckay", buflen); break;
        case eMarqueeRecipe_danny_way: rw::core::stdc::StringnCopy(buffer, "danny_way", buflen); break;
        case eMarqueeRecipe_dem_bones: rw::core::stdc::StringnCopy(buffer, "dem_bones", buflen); break;
        case eMarqueeRecipe_dennis_busenitz: rw::core::stdc::StringnCopy(buffer, "Dennis_busenitz", buflen); break;
        case eMarqueeRecipe_jason_dill: rw::core::stdc::StringnCopy(buffer, "jason_dill", buflen); break;
        case eMarqueeRecipe_jerry_hsu: rw::core::stdc::StringnCopy(buffer, "Jerry_Hsu", buflen); break;
        case eMarqueeRecipe_john_rattray: rw::core::stdc::StringnCopy(buffer, "john_rattray", buflen); break;
        case eMarqueeRecipe_mark_gonzales: rw::core::stdc::StringnCopy(buffer, "mark_gonzales", buflen); break;
        case eMarqueeRecipe_mike_carroll: rw::core::stdc::StringnCopy(buffer, "mike_carroll", buflen); break;
        case eMarqueeRecipe_pat_duffy: rw::core::stdc::StringnCopy(buffer, "pat_duffy", buflen); break;
        case eMarqueeRecipe_paul_rodriguez: rw::core::stdc::StringnCopy(buffer, "Paul_rodriguez", buflen); break;
        case eMarqueeRecipe_pj_ladd: rw::core::stdc::StringnCopy(buffer, "pj_ladd", buflen); break;
        case eMarqueeRecipe_rhyan_gallant: rw::core::stdc::StringnCopy(buffer, "rhyan_gallant", buflen); break;
        case eMarqueeRecipe_rob_dyrdek: rw::core::stdc::StringnCopy(buffer, "rob_dyrdek", buflen); break;
        case eMarqueeRecipe_ryan_smith: rw::core::stdc::StringnCopy(buffer, "ryan_smith", buflen); break;
        case eMarqueeRecipe_terry_kennedy: rw::core::stdc::StringnCopy(buffer, "terry_kennedy", buflen); break;

        case eMarqueeRecipe_ip_eric: rw::core::stdc::StringnCopy(buffer, "ip_eric", buflen); break;
        case eMarqueeRecipe_ip_fabio: rw::core::stdc::StringnCopy(buffer, "ip_fabio", buflen); break;
        case eMarqueeRecipe_ip_freeway: rw::core::stdc::StringnCopy(buffer, "ip_freeway", buflen); break;
        case eMarqueeRecipe_ip_joel: rw::core::stdc::StringnCopy(buffer, "IP_joel", buflen); break;
        case eMarqueeRecipe_ip_mike1: rw::core::stdc::StringnCopy(buffer, "ip_mike1", buflen); break;
        case eMarqueeRecipe_ip_sammy: rw::core::stdc::StringnCopy(buffer, "ip_sammy", buflen); break;
        case eMarqueeRecipe_ip_shingo: rw::core::stdc::StringnCopy(buffer, "IP_shingo", buflen); break;
        case eMarqueeRecipe_ip_slappy: rw::core::stdc::StringnCopy(buffer, "ip_slappy", buflen); break;
        case eMarqueeRecipe_tutorial_skater: rw::core::stdc::StringnCopy(buffer, "tutorial_skater", buflen); break;

        case eMarqueeRecipe_Ambient_Skater_01: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_01", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_02: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_02", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_03: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_03", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_04: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_04", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_05: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_05", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_06: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_06", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_07: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_07", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_08: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_08", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_09: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_09", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_10: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_10", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_11: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_11", buflen); break;
        case eMarqueeRecipe_Ambient_Skater_12: rw::core::stdc::StringnCopy(buffer, "Ambient_Skater_12", buflen); break;

        default:
            result = NULL; break;
    }
    buffer[buflen - 1] = '\0';

    return result;
}

/// The hat a marquee skater wears.
// 0x82EB7B70



eHatType MarqueeSkaterLoader::GetSkaterHatType(eMarqueeRecipe marqueeID) const
{
    switch (marqueeID)
    {
        case eMarqueeRecipe_colin_mckay:
        case eMarqueeRecipe_john_rattray:
        case eMarqueeRecipe_pat_duffy:
        case eMarqueeRecipe_pj_ladd:
        case eMarqueeRecipe_rob_dyrdek:
        case eMarqueeRecipe_ryan_smith:
        case eMarqueeRecipe_ip_joel:
        case eMarqueeRecipe_ip_sammy:
        case eMarqueeRecipe_Ambient_Skater_01:
        case eMarqueeRecipe_Ambient_Skater_02:
        case eMarqueeRecipe_Ambient_Skater_05:
        case eMarqueeRecipe_Ambient_Skater_08:
            return eHatType_FrontBrimOnly;

        case eMarqueeRecipe_ali_boulala:
            return eHatType_FullBrim;

        default:
            return eHatType_None;
    }


}

/// Whether a marquee skater rides regular (else goofy).
// 0x82EB7C80

bool MarqueeSkaterLoader::IsSkaterRegular(eMarqueeRecipe marqueeID) const
{
    switch (marqueeID)
    {
        case eMarqueeRecipe_chris_cole:
        case eMarqueeRecipe_danny_way:
        case eMarqueeRecipe_jason_dill:
        case eMarqueeRecipe_john_rattray:
        case eMarqueeRecipe_pj_ladd:
        case eMarqueeRecipe_ryan_smith:
        case eMarqueeRecipe_terry_kennedy:
            return true;
        default:
            return false;
    }
}

/**
  \brief Finds the marquee skater with a name.
  \param marqueeName  The name (recipe file).
  \return             The skater, or eMarqueeRecipe_None.
*/
// 0x82EB7D20
#line 153
eMarqueeRecipe MarqueeSkaterLoader::GetIDForName(const char *marqueeName)
{

    eMarqueeRecipe result = eMarqueeRecipe_None;
    eMarqueeRecipe id = eMarqueeRecipe_None;
    char name[kCharacterNameMaxLength];
    name[0] = '\0';
    do
    {
        if (GetSkaterName(name, kCharacterNameMaxLength, id) != NULL)
        {
            if (rw::core::stdc::StringCompare(name, marqueeName) == 0)
            {
                result = id;
                id = eMarqueeRecipe_MAX;    // ends the loop
            }
        }
    } while ((id = (eMarqueeRecipe)(id + 1)) < eMarqueeRecipe_MAX);


    return result;
}

/**
  \brief Sets the player's character, stance and hat type for the marquee skater.
  \param playerId  The player.
*/
// 0x82EB7DA8
#line 176
void MarqueeSkaterLoader::ApplyAttributesImpl(int playerId)
{



    Sk8::BE::PlayersBackEnd *players = static_cast<Sk8::BE::PlayersBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_PLAYERS));
    const eMarqueeRecipe marqueeID = GetIDForName(mFilename);


    players->SetPlayerCharacter(playerId, marqueeID);
    players->SetPlayerStance(playerId, IsSkaterRegular(marqueeID));
    players->SetHatType(playerId, GetSkaterHatType(marqueeID));
}

} // namespace Schema
