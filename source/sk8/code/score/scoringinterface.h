// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Scoring interface: queries of the trick scoring state a skater's PhysOut carries.

#ifndef SCORE_SCORINGINTERFACE_H
#define SCORE_SCORINGINTERFACE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "trickpattern.h"
#include "physics/output/data/physout_trick.h"

namespace Sk8 {
namespace Physics {

struct PhysOut;

} // namespace Physics

namespace Score {

// Queries of the scoring state (PhysOut_Scoring2) of a PhysOut: the tricks, air, grind, powerslide and manual
// being done or just completed, their metrics, trick sequences (SKATE game) and wipeouts.
bool IsInACurrentTrick(const Sk8::Physics::PhysOut *physOut);

bool IsDoingATrickOfType(const Sk8::Physics::PhysOut *physOut, ETrickType trickType);

bool WasTrickCompleted(const Sk8::Physics::PhysOut *physOut);

ETrickType GetCompletedTrick_TrickType(const Sk8::Physics::PhysOut *physOut);

int GetCompletedTrick_TrickIndex(const Sk8::Physics::PhysOut *physOut);

bool JustFinishedAir(const Sk8::Physics::PhysOut *physOut);

bool IsInAirState(const Sk8::Physics::PhysOut *physOut);

bool GetCurrentAir_Metric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric, float &outValue);

float GetCompletedAirGrabTime(const Sk8::Physics::PhysOut *physOut);

float GetCompletedAirTime(const Sk8::Physics::PhysOut *physOut);

int GetCompletedAirDegreesOfSpin(const Sk8::Physics::PhysOut *physOut);

int GetCompletedAirNumFrontFlips(const Sk8::Physics::PhysOut *physOut);

float GetCompletedAirHeight(const Sk8::Physics::PhysOut *physOut);

float GetCompletedAirHorizontalDistance(const Sk8::Physics::PhysOut *physOut);

float GetCompletedAirHeightGain(const Sk8::Physics::PhysOut *physOut);

float GetCompletedAirMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric);

float GetCompletedGrindDistance(const Sk8::Physics::PhysOut *physOut);

float GetCompletedGrindMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric);

float GetCompletedPowerslideDistance(const Sk8::Physics::PhysOut *physOut);

float GetCompletedPowerslideMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric);

float GetCompletedManualDistance(const Sk8::Physics::PhysOut *physOut);

float GetCompletedManualMetric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric);

bool GetCompletedTrick_Metric(const Sk8::Physics::PhysOut *physOut, ETrickMetricType metric, float &outValue);

float GetCompletedTrick_GrindDistance(const Sk8::Physics::PhysOut *physOut);

ETrickType GetCurrentTrick_TrickType(const Sk8::Physics::PhysOut *physOut);

bool IsSkaterGrinding(const Sk8::Physics::PhysOut *physOut);

bool IsInACurrentSequence(const Sk8::Physics::PhysOut *physOut);

bool HasPatternMatched(const Sk8::Physics::PhysOut *physOut, unsigned int patternIndex);

bool WasSequenceCompleted(const Sk8::Physics::PhysOut *physOut);

unsigned char GetCompletedSequence_TrickTypeCount(const Sk8::Physics::PhysOut *physOut, ETrickType trickType);

bool AddCompletedSkateSequence(const Sk8::Physics::PhysOut *physOut);

bool AddCompletedSkateSequenceType(const Sk8::Physics::PhysOut *physOut);

bool HasJustWipedOut(const Sk8::Physics::PhysOut *physOut);

} // namespace Score
} // namespace Sk8

#endif // SCORE_SCORINGINTERFACE_H
