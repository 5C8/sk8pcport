// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutModule_PathRecording: passes the local skater's path recording output (new, updated and potential end
/// nodes, trick data, air trajectories) to the AI path being recorded.

#include "pathrecordingsystem.h"

#include "ai/aipaths/aipathdebug.h"
#include "ai/aipaths/aipathfilter.h"
#include "ai/aipaths/aipathmanager.h"
#include "ai/aipaths/aipathrecording.h"
#include "entity/actor.h"
#include "entity/SkaterManager.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_pathrecording.h"
#include "physics/output/data/physout_scoring.h"
#include "sim/sim.h"

namespace Sk8 {
namespace Physics {

/**
  \brief Stores the skater's air trajectory in a path node while one still needs storing.
  \param physOut                    The skater's physics output; its trajectory must be valid.
  \param newTrajectoryNeedsStoring  Whether the trajectory still needs a node; cleared once a node took it.
  \param node                       The node to store it in, or NULL.
*/
// 0x82D56B20
#line 19
void AddTrajectoryIfRequired(const PhysOut *physOut, bool &newTrajectoryNeedsStoring, Sk8::AIPath::Node *node)
{
    if (newTrajectoryNeedsStoring)
    {
        XCORE_ASSERT(GetPhysOutVar( physOut, Air, IsTrajValid ));

        if (node != NULL)
        {
            if (node->AddTrajectoryData(physOut))
            {
                newTrajectoryNeedsStoring = false;
            }
        }
    }
}

/**
  \brief Updates the AI path being recorded for the local skater from its path recording output: updates the last
         node, stores a new air trajectory on the trick's start node or the last node, passes completed trick data
         to the trick's start node, adds the new node and the potential end node.
  \param updateMask  The simulation flags of the actors to update.
*/
// 0x82D5F7B8
#line 41
void PhysOutModule_PathRecording::Update(Sk8::SimulationFlags updateMask)
{
    SkaterManager &skaterManager = TheSimulation::Get().GetSkaterManager();
    const Actor *localSkater = skaterManager.GetLocal();
    if (localSkater != NULL && (localSkater->GetFlags() & updateMask))
    {
        const PhysOut *physOut = localSkater->GetPhysOut();
        const PhysOut_PathRecording *pathRecording = physOut->GetPathRecording();
        AIPath::PathManager &pathManager = AIPath::ThePathManager::Get();

        AIPath::PathRecording *recording = pathManager.GetCurrentRecording(localSkater->GetPlayerID());

        if (recording != NULL)
        {
            const AIPath::Node *updatedNode = pathRecording->GetUpdatedNode();
            bool newTrajectoryNeedsStoring = pathRecording->HasNewTrajectory();

            if (updatedNode != NULL)
            {
                recording->UpdateLastNode(updatedNode);
            }

            // A trajectory that starts during a trick belongs to the trick's start node.
            if (newTrajectoryNeedsStoring && GetPhysOutVar(physOut, Scoring, CurrentTrickData) != NULL)
            {
                AddTrajectoryIfRequired(physOut, newTrajectoryNeedsStoring, recording->FindLastEventNode(AIPath::eNodeEventTypeStartTrick));
            }

            // The completed trick's data goes to the node where it started.
            const Sk8::Score::Output::TrickData *completedTrickData = GetPhysOutVar(physOut, Scoring, CompletedTrickData);
            if (completedTrickData != NULL)
            {
                AIPath::Node *startTrickNode = recording->FindLastEventNode(AIPath::eNodeEventTypeStartTrick);

                // Without a start node (the trick began before this recording's nodes) only the warning is
                // printed.

                AIPATH_WARNING((startTrickNode != 0), "Trick completed, yet with no previous start trick node!\n");
                if (startTrickNode != 0)
                {
                    startTrickNode->UpdateTrickData(completedTrickData);
                }
            }

            const AIPath::Node *newNode = pathRecording->GetNewNode();
            if (newNode != NULL)
            {
                recording->AddNode(newNode);
            }

            // Otherwise the trajectory goes to the last node.
            AddTrajectoryIfRequired(physOut, newTrajectoryNeedsStoring, recording->GetLastNodeAdded());

            // Every new trajectory must have found a node by now.

            XCORE_ASSERT_MSG(!newTrajectoryNeedsStoring, "Failed to add trajectory to any node...");

            recording->AddPotentialEndNode(pathRecording->GetPotentialEndNode());
        }
    }
}

} // namespace Physics
} // namespace Sk8
