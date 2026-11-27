// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Schema::MarqueeSkaterLoader: loads the character recipe of a marquee (pro) skater.

#ifndef RECIPES_MARQUEESKATERLOADER_H
#define RECIPES_MARQUEESKATERLOADER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "characterrecipeloader.h"

namespace Schema {

/// A character recipe loader for the marquee (pro) skaters, chosen by name or by eMarqueeRecipe: loads the
/// skater's recipe file and applies its attributes (hat type, stance) to the player.
class MarqueeSkaterLoader : public CharacterRecipeLoader
{
public:
    // A COMDAT in the binary (0x820342A8): initialized in the class.
    static const int kCharacterNameMaxLength = 64;
private:
    char mFilename[64];

public:
    MarqueeSkaterLoader(const char *byName);

    MarqueeSkaterLoader(eMarqueeRecipe marqueeID);

    static eMarqueeRecipe GetIDForName(const char *marqueeName);

    static char *GetSkaterName(char *buffer, int buflen, eMarqueeRecipe id);

protected:
    virtual void LoadImpl();

    // 0x82ECD250
    virtual void LoadCompleteImpl()
    {
    }

    virtual void ApplyAttributesImpl(int playerId);

private:
    eHatType GetSkaterHatType(eMarqueeRecipe marqueeID) const;

    bool IsSkaterRegular(eMarqueeRecipe marqueeID) const;
};

} // namespace Schema

#endif // RECIPES_MARQUEESKATERLOADER_H
