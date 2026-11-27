// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Intents: logging the intents for the synchronisation check.

#include "intents.h"

#include "util/synclog.h"

namespace Sk8 {

/**
  \brief Logs every intent (name and value) in a table "Intents".
  \param log  The log.
*/
// 0x82A54BB8
void Intents::GetSyncLog(SyncLog &log) const
{
    log.AddToken(MakeTableToken(log, "Intents", TableSyncToken::PUSH));

    for (const_iterator it = begin(); it != end(); ++it)
    {
        DoCRC(log, it->first);
        log.AddToken(MakeValueToken(log, "Name", it->first));
        DoCRC(log, it->second);
        log.AddToken(MakeValueToken(log, "Value", it->second));
    }

    log.AddToken(MakeTableToken(log, NULL, TableSyncToken::POP));
}

} // namespace Sk8
