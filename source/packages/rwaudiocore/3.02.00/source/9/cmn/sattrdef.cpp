// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SND9 sample attributes: SND_attrsetdef, which fills an SNDSAMPLEATTR with its defaults.
/// rwaudiocore.lib shipped without debug info: this file was rebuilt from the binary (BB_runtime.rwaudiocore.obj);
/// SND_attrsetdef is in the Skate 2 sattrdef.cpp (line 24), parameter name from the Skate 2 PDB.

#include "snd/sndo.h"
#include "sndcmn.h"

/// Defaults of a sample's attributes.
enum
{
    kSndAttrDefaultVol = 127,   ///< Full volume.
    kSndAttrDefaultPan = 64     ///< Center.
};

/**
  \brief Fills sample attributes with their defaults: full volume, centered, no detune, priority, effect level,
         azimuths or data blocks (tsdatasize is left as it is).
  \param pssa  The sample attributes.
  \return      0.
*/
// 0x8312A5F8
int SND_attrsetdef(SNDSAMPLEATTR *pssa)
{
    pssa->priority = 0;
    pssa->detune = 0;
    pssa->vol = kSndAttrDefaultVol;
    pssa->pan = kSndAttrDefaultPan;
    pssa->fxlevel0 = 0;
    pssa->platformver = 0;

    for (int block = 0; block < 4; ++block)
    {
        pssa->puserdata[block] = NULL;
        pssa->userdatasize[block] = 0;
    }

    for (int channel = 0; channel < 6; ++channel)
    {
        pssa->azimuth[channel] = 0;
        pssa->ptsdata[channel] = NULL;
    }

    return kSndErrorNone;
}
