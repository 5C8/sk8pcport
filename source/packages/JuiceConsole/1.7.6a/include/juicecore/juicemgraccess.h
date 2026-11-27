// (c) Electronic Arts. All Rights Reserved.

/// \file
/// JuiceMgrAccess: the Juice managers' self-registered instance pointers.

#ifndef JUICECORE_JUICEMGRACCESS_H
#define JUICECORE_JUICEMGRACCESS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Juice {

class ReplayManager;
class PadConfigManager;
class RemoteFileManager;
class ThreadManager;
class MonitorManager;
class LoggingManager;
class JuiceScreenshotMgr;
class SystemManager;
class CoverageManager;
class RemoteProcedureManager;
class JuiceOnlinePlayMgr;
class ErrorManager;
class FEManager;
class MemMetricsMgr;
class JobManager;

/// The instance of each Juice manager: a manager's constructor stores itself here, JuiceHook
/// clears them all before the managers are activated and collects them into its processor table,
/// and the other managers reach each other through them (NULL while a manager is not active).
///
/// Not in the PDB (no member functions); recreated from the binary's symbols
/// (?pJuiceCoverageMgr@JuiceMgrAccess@Juice@@2PAVCoverageManager@2@A: public static members,
/// in this address order from 0x845EBB9C).
class JuiceMgrAccess
{
public:
    static ReplayManager *pJuiceReplayMgr;
    static PadConfigManager *pJuicePadConfigMgr;
    static RemoteFileManager *pJuiceRemoteFileMgr;
    static ThreadManager *pJuiceThreadMgr;
    static MonitorManager *pJuiceMonitorMgr;
    static LoggingManager *pJuiceLoggingMgr;
    static JuiceScreenshotMgr *pJuiceScreenshotMgr;
    static SystemManager *pJuiceSystemMgr;
    static CoverageManager *pJuiceCoverageMgr;
    static RemoteProcedureManager *pJuiceRPCMgr;
    static JuiceOnlinePlayMgr *pJuiceOnlineMgr;
    static ErrorManager *pJuiceErrorMgr;
    static FEManager *pJuiceFeMgr;
    static MemMetricsMgr *pMemMetricsMgr;
    static JobManager *pJuiceJobMonitorMgr;
};

} // namespace Juice

#endif // JUICECORE_JUICEMGRACCESS_H
