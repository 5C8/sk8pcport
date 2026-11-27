// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Recipe defs header of the game's recipes code.
///
/// Schema::eMarqueeRecipe, the character recipes that can be asked for by id.
///
/// Recreated (files1): the PDB names it in the file lists of 44 modules (activity_lib.obj, ai_lib.obj, ...),
/// but no function or line record of the binary comes from it. game310 moved its type here from
/// the generator's recipes_lib.h.

#ifndef SK8_RECIPES_RECIPEDEFS_H
#define SK8_RECIPES_RECIPEDEFS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Schema {

/// Character recipes that can be asked for by id: the pro skaters, the ip_ characters (Eric, Fabio, Freeway,
/// Joel, Mike, Sammy, Shingo, Slappy), the tutorial skater, twelve ambient skaters, and a recipe loaded
/// by file name.
enum eMarqueeRecipe
{
    eMarqueeRecipe_None = 0,
    eMarqueeRecipe_alex_chalmers = 1,
    eMarqueeRecipe_ali_boulala = 2,
    eMarqueeRecipe_a_hero_skater = 3,
    eMarqueeRecipe_big_black = 4,
    eMarqueeRecipe_chris_cole = 5,
    eMarqueeRecipe_chris_haslam = 6,
    eMarqueeRecipe_colin_mckay = 7,
    eMarqueeRecipe_danny_way = 8,
    eMarqueeRecipe_dem_bones = 9,
    eMarqueeRecipe_dennis_busenitz = 10,
    eMarqueeRecipe_jason_dill = 11,
    eMarqueeRecipe_jerry_hsu = 12,
    eMarqueeRecipe_john_rattray = 13,
    eMarqueeRecipe_mark_gonzales = 14,
    eMarqueeRecipe_mike_carroll = 15,
    eMarqueeRecipe_pat_duffy = 16,
    eMarqueeRecipe_paul_rodriguez = 17,
    eMarqueeRecipe_pj_ladd = 18,
    eMarqueeRecipe_rhyan_gallant = 19,
    eMarqueeRecipe_rob_dyrdek = 20,
    eMarqueeRecipe_ryan_smith = 21,
    eMarqueeRecipe_terry_kennedy = 22,
    eMarqueeRecipe_ip_eric = 23,
    eMarqueeRecipe_ip_fabio = 24,
    eMarqueeRecipe_ip_freeway = 25,
    eMarqueeRecipe_ip_joel = 26,
    eMarqueeRecipe_ip_mike1 = 27,
    eMarqueeRecipe_ip_sammy = 28,
    eMarqueeRecipe_ip_shingo = 29,
    eMarqueeRecipe_ip_slappy = 30,
    eMarqueeRecipe_tutorial_skater = 31,
    eMarqueeRecipe_Ambient_Skater_01 = 32,
    eMarqueeRecipe_Ambient_Skater_02 = 33,
    eMarqueeRecipe_Ambient_Skater_03 = 34,
    eMarqueeRecipe_Ambient_Skater_04 = 35,
    eMarqueeRecipe_Ambient_Skater_05 = 36,
    eMarqueeRecipe_Ambient_Skater_06 = 37,
    eMarqueeRecipe_Ambient_Skater_07 = 38,
    eMarqueeRecipe_Ambient_Skater_08 = 39,
    eMarqueeRecipe_Ambient_Skater_09 = 40,
    eMarqueeRecipe_Ambient_Skater_10 = 41,
    eMarqueeRecipe_Ambient_Skater_11 = 42,
    eMarqueeRecipe_Ambient_Skater_12 = 43,
    eMarqueeRecipe_by_filename = 44,
    eMarqueeRecipe_MAX = 45,
};

} // namespace Schema

#endif // SK8_RECIPES_RECIPEDEFS_H
