// (c) Electronic Arts. All Rights Reserved.

/// \file
/// DirtySock Voip private functions (C linkage): the memory group the Voip modules allocate from
/// (defined in voipprivxbox.c).

#ifndef CORE_SOURCE_VOIP_XBOX_VOIPPRIV_H
#define CORE_SOURCE_VOIP_XBOX_VOIPPRIV_H

#if defined _MSC_VER
    #pragma once
#endif

#ifdef __cplusplus
extern "C" {
#endif

int VoipMemGroupQuery(void);

void VoipMemGroupSet(int iMemGroup);

#ifdef __cplusplus
}
#endif

#endif // CORE_SOURCE_VOIP_XBOX_VOIPPRIV_H
