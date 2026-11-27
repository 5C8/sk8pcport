// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ServiceHub: the interface through which a title reaches PlasmaSDK's services and managers.

#ifndef FESL_SERVICEHUB_H
#define FESL_SERVICEHUB_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class AccountService;
class AchievementManager;
class AssociationManager;
class BlobService;
class ChunkService;
class ClubManager;
class Communicator;
class ContentService;
class DomainPartition;
class ExtensibleMessageService;
class FeedbackService;
class FindPlayerService;
class GameBrowser;
class GameManager;
class GameSummaryService;
class HTTPFileService;
class PlasmaUserManager;
class PlayGroupManager;
class PresenceService;
class ProfanityFilterService;
class RankingService;
class RecordService;
class SubscriptionService;
class TelemetryManager;
class TitleParameters;

/// PlasmaSDK's front door (HubSingle::Instance): a getter per service and manager, in vtable order.
class ServiceHub
{
public:
    virtual ~ServiceHub()
    {
    }

    virtual AccountService *GetAccountService() = 0;

    virtual PresenceService *GetPresenceService() = 0;

    virtual FeedbackService *GetFeedbackService() = 0;

    virtual SubscriptionService *GetSubscriptionService() = 0;

    virtual BlobService *GetBlobService() = 0;

    virtual GameSummaryService *GetGameSummaryService() = 0;

    virtual HTTPFileService *GetHTTPFileService() = 0;

    virtual ChunkService *GetChunkService() = 0;

    virtual RankingService *GetRankingService() = 0;

    virtual RecordService *GetRecordService() = 0;

    virtual FindPlayerService *GetFindPlayerService() = 0;

    virtual ContentService *GetContentService() = 0;

    virtual ProfanityFilterService *GetProfanityFilterService() = 0;

    virtual ExtensibleMessageService *GetExtensibleMessageService() = 0;

    virtual GameBrowser *GetGameBrowser() = 0;

    virtual GameManager *GetGameManager() = 0;

    virtual PlayGroupManager *GetPlayGroupManager() = 0;

    virtual Communicator *GetCommunicator() = 0;

    virtual AchievementManager *GetAchievementManager() = 0;

    virtual TelemetryManager *GetTelemetryManager() = 0;

    virtual AssociationManager *GetAssociationManager() = 0;

    virtual PlasmaUserManager *GetPlasmaUserManager() = 0;

    virtual ClubManager *GetClubManager() = 0;

    virtual const DomainPartition *GetDefaultDomainPartition() const = 0;

    virtual const TitleParameters *GetTitleParameters() const = 0;
};

} // namespace Fesl

#endif // FESL_SERVICEHUB_H
