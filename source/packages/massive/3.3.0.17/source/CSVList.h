// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 debug CSV list: the zones and subscribers the client met, saved as an inventory spreadsheet.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef CSVLIST_H
#define CSVLIST_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveList.h"

namespace MassiveAdClient3 {

/// Inventory of zones and their subscribers (20 bytes), filled while MAD_CREATE_DEBUG_CSV is set and written by
/// SaveList to <DEFAULT_SAVE_PATH><sku>InventoryElements-<sku>.csv. Each zone keeps the subscribers seen in it with a
/// count; subscribers are added to the zone entered last. Member of CLog; its functions are in Log.cpp.
class CCSVList
{
public:
    /// A subscriber of a zone (260 bytes): its name and how often it was added.
    class CCSVSubList
    {
    public:
        // 0x834A7B98
        CCSVSubList()
        {
            m_iCount = 1;
            m_szName[0] = '\0';
        }

        char m_szName[256];
        int m_iCount;
    };

    /// A zone (272 bytes): its name and the list of its CCSVSubList subscribers.
    class CCSVZoneList
    {
    public:
        // 0x834A7BB0
        CCSVZoneList()
        {
            m_szName[0] = '\0';
        }

        // 0x834A7F68: ~CCSVZoneList (implicit)

        char m_szName[256];
        CMassiveList m_SubscriberList;
    };

    // 0x834A7BD0: CCSVList() (implicit)
    // 0x834A7BE8: ~CCSVList() (implicit)

    int AddSubscriber(const char *szName);

    int SaveList();

    int AddZone(const char *szName);

private:
    CMassiveList m_ZoneList;
    CCSVZoneList *m_pCurrentZone;
};

} // namespace MassiveAdClient3

#endif // CSVLIST_H
