// (c) Electronic Arts. All Rights Reserved.

/// \file
/// PhysOutConditioner_Grinds: classifies the current grind as a chromosome (approach, location, twist, tilt,
/// orientation, grind type), keeps it stable over a few frames, and names it from the grind chromosome map.
#include "grindconditioner.h"

#include <stdio.h>

#include "debug/debugoverlay.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_air.h"
#include "physics/output/data/physout_grinds.h"
#include "physics/output/data/physout_skateboardmotion.h"
#include "physics/output/data/physout_skateboardreckoning.h"
#include "physics/output/data/physout_skeleton.h"
#include "physics/output/data/physout_state.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/profiling/impl/profileimpl.h"
#include "scaffold/util/singletonholder.h"
#include "sim/sim.h"

/// Per chromosome: the scorable id, the grind name and the skating grind type, copied from the grind chromosome map
/// by GrindNameTableInitializer. (The PDB has no record of the skating grind type table; its name is a
/// reconstruction.)
static Sk8::Score::EScorableID ScorableIDNames[2][2][2][2][2][5];
static Sk8::Physics::eSkatingGrindType SkatingGrindTypes[2][2][2][2][2][5];
static const char *GrindNameTable[2][2][2][2][2][5];

namespace Sk8 {
namespace Physics {

/**
  \brief One entry of the grind chromosome map.
  \param skatingGrindType  The skating grind.
  \param skatingGrindName  The skating grind's enumerator name.
  \param grindName         The grind's display name.
  \param scorableID        What the grind scores as.
*/
// 0x82D515B8
#line 30
GrindChromosomeFunction::GrindChromosomeFunction(eSkatingGrindType skatingGrindType, const char *skatingGrindName, const char *grindName, Sk8::Score::EScorableID scorableID)
    : mSkatingGrindType(skatingGrindType), mSkatingGrindName(skatingGrindName), mGrindName(grindName), mScorableID(scorableID)
{
}

/**
  \brief An empty entry: no skating grind, no names, no scorable.
*/
// 0x82D515D8
#line 38
GrindChromosomeFunction::GrindChromosomeFunction()
    : mSkatingGrindType((eSkatingGrindType)-1), mSkatingGrindName(NULL), mGrindName(NULL), mScorableID(Sk8::Score::eScorableID_INVALID)
{
}

#line 55
static GrindChromosomeFunction grindChromosomeFunctionArray[2][2][2][2][2][5];

/// One entry of the grind chromosome map: the chromosome's genes without their enum prefixes.
#define GRIND_CHROMOSOME_FUNCTION(approach, location, twist, tilt, orientation, type, skatingGrindType, grindName, scorableID) \
    grindChromosomeFunctionArray[GRIND_APPROACH_##approach][GRIND_LOCATION_##location][GRIND_TWIST_##twist][GRIND_TILT_##tilt][GRIND_ORIENTATION_##orientation][GRIND_TYPE_##type] = \
        GrindChromosomeFunction(skatingGrindType, #skatingGrindType, grindName, Sk8::Score::eScorableID_##scorableID);

/**
  \brief Fills the grind chromosome map.
*/
// 0x82D51600
#line 58
static void InitGrindChromosomeFunction()
{
#include "chromosomemap.h"
}

#undef GRIND_CHROMOSOME_FUNCTION

#line 133
static Util::FastString<30> SkatingGrindNames[2][2][2][2][2][5];

/**
  \brief Asserts that every gene of a chromosome is in range.
  \param gc  The chromosome.
*/
// 0x82D54D38
#line 143
static void VerifyChromosome(const GrindChromosome &gc)
{





    XCORE_ASSERT(gc.mGrindApproach > -1 && gc.mGrindApproach < GRIND_APPROACH_NUM && gc.mGrindLocation > -1 && gc.mGrindLocation < GRIND_LOCATION_NUM && gc.mGrindTwist > -1 && gc.mGrindTwist < GRIND_TWIST_NUM && gc.mGrindTilt > -1 && gc.mGrindTilt < GRIND_TILT_NUM && gc.mGrindOrientation > -1 && gc.mGrindOrientation < GRIND_ORIENTATION_NUM && gc.mGrindType > -1 && gc.mGrindType < GRIND_TYPE_NUM);
}

/**
  \brief Fills the grind chromosome map, then copies each entry's grind name, skating grind type, skating grind name
         and scorable id into the tables the conditioner looks them up in.
*/
// 0x82D63E18
#line 163
GrindNameTableInitializer::GrindNameTableInitializer()
{


    InitGrindChromosomeFunction();

    // a, l, t, i, o, g: approach, location, twist, tilt, orientation, grind type.
    for (int a = 0; a < GRIND_APPROACH_NUM; ++a)
    {
        for (int l = 0; l < GRIND_LOCATION_NUM; ++l)
        {
            for (int t = 0; t < GRIND_TWIST_NUM; ++t)
            {
                for (int i = 0; i < GRIND_TILT_NUM; ++i)
                {
                    for (int o = 0; o < GRIND_ORIENTATION_NUM; ++o)
                    {
                        for (int g = 0; g < GRIND_TYPE_NUM; ++g)
                        {
                            GrindNameTable[a][l][t][i][o][g] = grindChromosomeFunctionArray[a][l][t][i][o][g].mGrindName;
                            SkatingGrindTypes[a][l][t][i][o][g] = grindChromosomeFunctionArray[a][l][t][i][o][g].mSkatingGrindType;
                            SkatingGrindNames[a][l][t][i][o][g] = grindChromosomeFunctionArray[a][l][t][i][o][g].mSkatingGrindName;
                            ScorableIDNames[a][l][t][i][o][g] = grindChromosomeFunctionArray[a][l][t][i][o][g].mScorableID;
                        }
                    }
                }
            }
        }
    }
}

#line 195
static GrindNameTableInitializer GNTI_just_for_initializing;

#line 207
static cVarIntRef kMinApproachNonGrindFrames("Physics_Conditioners_Grinds", "kMinApproachNonGrindFrames", "Min Approach Non Grind Frames", 30, 0, 60, NULL);

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;
typedef SingletonHolder<Sk8::Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Sk8::Simulation> > > TheSimulation;

/**
  \brief Starts with no grind and an empty approach history.
  \param physOut  The physics output it conditions.
*/
// 0x82D60D60
#line 212
PhysOutConditioner_Grinds::PhysOutConditioner_Grinds(PhysOut *physOut)
    : IPhysOutConditioner(physOut)
{
    Reset();
}

/**
  \brief Forgets the last grind and the approach history; the non-grind frame count starts past the approach limit,
         so the next grind takes its approach from the history.
*/
// 0x82D58F20
#line 220
void PhysOutConditioner_Grinds::Reset()
{


    mLastGrindType = GRIND_TYPE_NONE;
    mGrindName[0] = '\0';
    mLastPhysicsCategory = PHYSICS_CATEGORY_INVALID;
    mGrindApproach = GRIND_APPROACH_FRONTSIDE;
    mGrindLocation = GRIND_LOCATION_NOSE;
    mConsecutiveNonGrindFrames = kMinApproachNonGrindFrames + 1;
    mFramesOfChromosomeEquality = 0;
    mApproachGroundHistory.ResetEmpty();
}

/**
  \brief Updates the grind chromosome; while grinding, names the grind and outputs its skating grind type, skating
         grind name and scorable id (those of the scoring chromosome for the scoring outputs).
*/
// 0x82D6BF38
#line 234
void PhysOutConditioner_Grinds::Update(const PhysOutConditionerExternalInput &)
{
    PROFILE_SCOPE(PhysOutConditioner_Grinds);

    UpdateGrindChromosome();


    if (GetPhysOutVar(GetPhysOut(), Grinds, IsGrinding))
    {
        const GrindChromosome &gc = GetPhysOutVar(GetPhysOut(), Grinds, GrindChromosome);
        const GrindChromosome &gcScoring = GetPhysOutVar(GetPhysOut(), Grinds, GrindChromosome_Scoring);


        NameGrind(gc, mGrindName);
        NameGrind(gcScoring, mGrindName_Scoring);
        DebugDraw();




        GetPhysOut()->GetGrinds()->SetSkatingGrindType(SkatingGrindTypes[gc.mGrindApproach][gc.mGrindLocation][gc.mGrindTwist][gc.mGrindTilt][gc.mGrindOrientation][gc.mGrindType]);
        GetPhysOut()->GetGrinds()->SetSkatingGrindName(SkatingGrindNames[gc.mGrindApproach][gc.mGrindLocation][gc.mGrindTwist][gc.mGrindTilt][gc.mGrindOrientation][gc.mGrindType]);
        GetPhysOut()->GetGrinds()->SetSkatingGrindType_Scoring(SkatingGrindTypes[gcScoring.mGrindApproach][gcScoring.mGrindLocation][gcScoring.mGrindTwist][gcScoring.mGrindTilt][gcScoring.mGrindOrientation][gcScoring.mGrindType]);
        GetPhysOut()->GetGrinds()->SetSkatingGrindName_Scoring(SkatingGrindNames[gcScoring.mGrindApproach][gcScoring.mGrindLocation][gcScoring.mGrindTwist][gcScoring.mGrindTilt][gcScoring.mGrindOrientation][gcScoring.mGrindType]);
        GetPhysOut()->GetGrinds()->SetGrindScorableID(ScorableIDNames[gcScoring.mGrindApproach][gcScoring.mGrindLocation][gcScoring.mGrindTwist][gcScoring.mGrindTilt][gcScoring.mGrindOrientation][gcScoring.mGrindType]);
    }
}

/**
  \brief The grind approach: frontside or backside, from which side of the grind the deck came (along the grind's
         skew) and which way the feet pointed across the deck.
  \param gap  The deck and feet at the approach.
*/
// 0x82D58F70
#line 274
void PhysOutConditioner_Grinds::CalcApproach(const GrindApproachReckoning &gap)
{





    // The skew pointing from the grind towards where the deck came from.
    const rw::math::vpu::Vector3 aGrindSkew = GetPhysOutVar(GetPhysOut(), Grinds, GrindSkew);
    const rw::math::vpu::Vector3 approachSkew = (rw::math::vpu::Dot(aGrindSkew, gap.mPosition - GetPhysOutVar(GetPhysOut(), Grinds, GrindPosition)) > 0.0f) ? aGrindSkew : -aGrindSkew;

    // The deck side the toes point to.
    const rw::math::vpu::Vector3 toeSide = (rw::math::vpu::Dot(gap.mRightFootDir + gap.mLeftFootDir, gap.mDeckSide) > 0.0f) ? gap.mDeckSide : -gap.mDeckSide;

    mGrindApproach = (rw::math::vpu::Dot(toeSide, approachSkew) > 0.0f) ? GRIND_APPROACH_BACKSIDE : GRIND_APPROACH_FRONTSIDE;
}

/**
  \brief The grind location: the tail when a tipslide, 5-0 or backslash grinds behind the deck's centre, the nose
         otherwise.
  \param gap  The deck and feet at the approach (not used).
*/
// 0x82D59108
#line 292
void PhysOutConditioner_Grinds::CalcLocation(const GrindApproachReckoning &)
{









































    const eGrindType grindType = GetPhysOutVar(GetPhysOut(), Grinds, GrindType);

    if (grindType == GRIND_TYPE_5_O || grindType == GRIND_TYPE_TIPSLIDE || grindType == GRIND_TYPE_BACKSLASH)
    {


        const float grindAlongDeck = rw::math::vpu::Dot(GetPhysOutVar(GetPhysOut(), Grinds, GrindPosition) - GetPhysOutVar(GetPhysOut(), SkateboardReckoning, DeckPosition), GetPhysOutVar(GetPhysOut(), SkateboardReckoning, EffectiveTransform).zAxis);
        mGrindLocation = (grindAlongDeck > 0.0f) ? GRIND_LOCATION_NOSE : GRIND_LOCATION_TAIL;
    }
    else
    {

        mGrindLocation = GRIND_LOCATION_NOSE;
    }

}

/**
  \brief Keeps track of the approach: on entering a grind after enough non-grind frames, the approach is taken from
         the oldest ground position in the history (or the ollie) and the grind approach recalculated; a change of
         grind type during a grind only refreshes the approach reckoning. The location is recalculated every frame.
  \param currentPhysicsCategory  The physics state category of this frame.
*/
// 0x82D648A0
#line 353
void PhysOutConditioner_Grinds::WatchForApproach(ePhysicsCategory currentPhysicsCategory)
{











    ManageApproachReckoning();






    const bool isGrinding = currentPhysicsCategory == PHYSICS_CATEGORY_GRIND;
    bool calcApproach = false;
    const eGrindType grindType = GetPhysOutVar(GetPhysOut(), Grinds, GrindType);

    if (isGrinding)
    {
        if (mLastPhysicsCategory != PHYSICS_CATEGORY_GRIND && mConsecutiveNonGrindFrames > kMinApproachNonGrindFrames)
        {
            // A new grind.
            calcApproach = true;
            mLastOllieApproachReckoning = GetGrindApproachReckoning();
        }
        else if (grindType != mLastGrindType)
        {
            mLastOllieApproachReckoning = GetGrindApproachReckoning();
        }
    }

    if (calcApproach)
    {
        CalcApproach(mLastOllieApproachReckoning);
    }
    CalcLocation(mLastOllieApproachReckoning);

    if (currentPhysicsCategory == PHYSICS_CATEGORY_GRIND)
    {
        mConsecutiveNonGrindFrames = 0;
    }
    else
    {
        ++mConsecutiveNonGrindFrames;
    }
    mLastGrindType = grindType;
}

/**
  \brief Takes the deck and feet of the physics output as an approach reckoning.
  \param physOut     The physics output.
  \param gap_outArg  Receives the deck side and position, deck velocity, and the feet positions and directions.
*/
// 0x82D59218
#line 413
static void SetGrindApproachReckoning(PhysOut *physOut, GrindApproachReckoning *gap_outArg)
{



    gap_outArg->mDeckSide = GetPhysOutVar(physOut, SkateboardReckoning, Transform).xAxis;
    gap_outArg->mPosition = GetPhysOutVar(physOut, SkateboardReckoning, Transform).wAxis;
    gap_outArg->mVelocity = GetPhysOutVar(physOut, SkateboardMotion, DeckVelocity);
    gap_outArg->mRightFootPos = GetPhysOutVar(physOut, Skeleton, SkeletonFootRightPos);
    gap_outArg->mLeftFootPos = GetPhysOutVar(physOut, Skeleton, SkeletonFootLeftPos);
    gap_outArg->mRightFootDir = GetPhysOutVar(physOut, Skeleton, SkeletonFootRightLook);
    gap_outArg->mLeftFootDir = GetPhysOutVar(physOut, Skeleton, SkeletonFootLeftLook);
}

/**
  \brief Records the approach: the ollie's deck and feet when preparing to jump (which empties the ground history),
         and every ground frame's deck and feet in the ground history.
*/
// 0x82D60EA0
#line 427
void PhysOutConditioner_Grinds::ManageApproachReckoning()
{






    if (GetPhysOutVar(GetPhysOut(), Air, IsPreparingToJump))
    {

        SetGrindApproachReckoning(GetPhysOut(), &mLastOllieApproachReckoning);
        mApproachGroundHistory.ResetEmpty();
    }

    if (GetPhysOutVar(GetPhysOut(), State, PhysicsStateCategory) == PHYSICS_CATEGORY_GROUND)
    {
        GrindApproachReckoning gap;
        SetGrindApproachReckoning(GetPhysOut(), &gap);
        mApproachGroundHistory.Add(gap, TheSimulation::Get().GetGameTick());
    }
}

/**
  \brief The approach reckoning to use: the oldest ground frame once the history is full, else the ollie's.
  \return  The approach reckoning.
*/
// 0x82D61080
#line 453
GrindApproachReckoning &PhysOutConditioner_Grinds::GetGrindApproachReckoning()
{
    return mApproachGroundHistory.IsFull() ? mApproachGroundHistory.RetrieveOldest().GetEntry() : mLastOllieApproachReckoning;
}

/**
  \brief The grind approach.
*/
// 0x82D54E10
#line 465
eGrindApproach PhysOutConditioner_Grinds::GetGrindApproach() const
{
    return mGrindApproach;
}

/**
  \brief The grind location.
*/
// 0x82D54E20
#line 473
eGrindLocation PhysOutConditioner_Grinds::GetGrindLocation() const
{
    return mGrindLocation;
}

/**
  \brief Whether the deck is twisted on the grind: no when the deck's nose (projected on the grind plane) is nearly
         parallel to the grind (within about 20 degrees, either way) or has no length.
*/
// 0x82D592B8
#line 481
eGrindTwist PhysOutConditioner_Grinds::GetGrindTwist() const
{





    // The nose direction in the plane of the grind normal.
    const rw::math::vpu::Vector3 &noseDir = GetPhysOutVar(GetPhysOut(), SkateboardReckoning, DeckNoseDir);
    const rw::math::vpu::Vector3 &grindNormal = GetPhysOutVar(GetPhysOut(), Grinds, GrindNormal);
    const rw::math::vpu::Vector3 projectedNose = noseDir - grindNormal * rw::math::vpu::Dot(noseDir, grindNormal);
    const float projectedLength = rw::math::vpu::Magnitude(projectedNose);
    if (projectedLength <= 0.01f)
    {
        return GRIND_TWIST_NO;
    }

    eGrindTwist twist = GRIND_TWIST_YES;
    const rw::math::vpu::Vector3 primitiveDir = GetPhysOutVar(GetPhysOut(), Grinds, GrindPrimitiveDir);
    const rw::math::vpu::Vector3 nose = projectedNose / projectedLength;
    float alignment = rw::math::vpu::Dot(nose, primitiveDir);
    if (alignment <= 0.0f)
    {
        alignment = rw::math::vpu::Dot(-nose, primitiveDir);
    }

    // cos(20 degrees).
    if (alignment > 0.9397f)
    {
        twist = GRIND_TWIST_NO;
    }
    return twist;
}

#line 510
static cVarFloatRef kDeckTiltForUp("Physics_Conditioners_Grinds", "kDeckTiltForUp", "Deck Tilt For Up", -0.1f, -1.0, 1.0, NULL);

/**
  \brief Whether the deck is above the grind: the deck's z axis, turned towards the side the deck's centre is on,
         against the grind normal.
*/
// 0x82D59450
#line 513
eGrindTilt PhysOutConditioner_Grinds::GetGrindTilt() const
{



    const rw::math::vpu::Matrix44Affine &deckTransform = GetPhysOutVar(GetPhysOut(), SkateboardReckoning, Transform);
    const rw::math::vpu::Vector3 deckZ = (rw::math::vpu::Dot(deckTransform.wAxis - GetPhysOutVar(GetPhysOut(), Grinds, GrindPosition), deckTransform.zAxis) > 0.0f) ? deckTransform.zAxis : -deckTransform.zAxis;

    const float upness = rw::math::vpu::Dot(GetPhysOutVar(GetPhysOut(), Grinds, GrindNormal), deckZ);
    return (upness > kDeckTiltForUp) ? GRIND_TILT_ABOVE : GRIND_TILT_BELOW;
}

/**
  \brief Whether the skater faces along the grind: the deck's x axis, turned towards where the feet point, against
         the grind primitive's direction.
*/
// 0x82D59560
#line 526
eGrindOrientation PhysOutConditioner_Grinds::GetGrindOrientation() const
{









    const PhysOut *physOut = GetPhysOut();
    const rw::math::vpu::Matrix44Affine &deckTransform = GetPhysOutVar(physOut, SkateboardReckoning, Transform);
    const rw::math::vpu::Vector3 deckX = (rw::math::vpu::Dot(GetPhysOutVar(physOut, Skeleton, SkeletonFootRightLook) + GetPhysOutVar(physOut, Skeleton, SkeletonFootLeftLook), deckTransform.xAxis) > 0.0f) ? deckTransform.xAxis : -deckTransform.xAxis;

    return (rw::math::vpu::Dot(deckX, GetPhysOutVar(physOut, Grinds, GrindPrimitiveDir)) > 0.0f) ? GRIND_ORIENTATION_FORWARDS : GRIND_ORIENTATION_BACKWARDS;
}

/**
  \brief The grind type of the physics output.
*/
// 0x82D54E30
#line 545
eGrindType PhysOutConditioner_Grinds::GetGrindType() const
{
    return GetPhysOutVar(GetPhysOut(), Grinds, GrindType);
}

/**
  \brief Writes a chromosome's genes as tokens ("A-FS NOSE TWST HI FOR 5050") and its grind name into dest.
  \param gc    The chromosome.
  \param dest  The kGrindNameStringLen character buffer.
*/
// 0x82D59660
#line 553
void PhysOutConditioner_Grinds::NameGrind(const GrindChromosome &gc, char *dest)
{



    int writeCursor = sprintf(dest, "%s", "Grind Name : ( ");
    WriteToken(&writeCursor, (gc.mGrindApproach == GRIND_APPROACH_FRONTSIDE) ? "A-FS " : "A-BS ", dest);
    WriteToken(&writeCursor, (gc.mGrindLocation == GRIND_LOCATION_NOSE) ? "NOSE " : "TAIL ", dest);
    WriteToken(&writeCursor, (gc.mGrindTwist == GRIND_TWIST_YES) ? "TWST " : "STRT ", dest);
    WriteToken(&writeCursor, (gc.mGrindTilt == GRIND_TILT_ABOVE) ? "HI " : "LO ", dest);
    WriteToken(&writeCursor, (gc.mGrindOrientation == GRIND_ORIENTATION_FORWARDS) ? "FOR " : "BAK ", dest);
    WriteToken(&writeCursor, (gc.mGrindType == GRIND_TYPE_5050) ? "5050 "
                           : (gc.mGrindType == GRIND_TYPE_BOARDSLIDE) ? "BOARD "
                           : (gc.mGrindType == GRIND_TYPE_TIPSLIDE) ? "TIP "
                           : (gc.mGrindType == GRIND_TYPE_5_O) ? "5_O "
                           : (gc.mGrindType == GRIND_TYPE_BACKSLASH) ? "BACKSLASH "
                           : "NA ", dest);

    WriteToken(&writeCursor, ") ", dest);

    WriteToken(&writeCursor, GrindNameTable[gc.mGrindApproach][gc.mGrindLocation][gc.mGrindTwist][gc.mGrindTilt][gc.mGrindOrientation][gc.mGrindType], dest);
}

/**
  \brief Appends a string at the write cursor and advances the cursor, unless the string's length equals the room
         left (binary behaviour, kept: the test is != rather than a bounds check).
  \param writeCursor_outArg  The write position in dest; advanced by the characters written.
  \param string              The string to append.
  \param dest                The kGrindNameStringLen character buffer.
*/
// 0x82D54E48
#line 581
void PhysOutConditioner_Grinds::WriteToken(int *writeCursor_outArg, const char *string, char *dest)
{
    const size_t length = strlen(string);

    if ((kGrindNameStringLen - 1 - *writeCursor_outArg) - length != 0)
    {
        *writeCursor_outArg += sprintf(&dest[*writeCursor_outArg], "%s", string);
    }
}

/**
  \brief Prints the grind name and the scoring grind name on the debug overlay.
*/
// 0x82D5CE08
#line 592
void PhysOutConditioner_Grinds::DebugDraw()
{

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();
    overlay.DrawText2D(40, 680, xcore::tRGBA::kWhite, true, mGrindName);
    overlay.DrawText2D(40, 695, xcore::tRGBA::kWhite, true, "scoring : %s", mGrindName_Scoring);
}

#line 605
static cVarIntRef kMinChromosomeEqualityFrames("Physics_Conditioners_Grinds", "kMinChromosomeEqualityFrames", "Chromosome Equality Frames", 0, 0, 60, NULL);

static cVarIntRef kMinChromosomeEqualityFrames_Scoring("Physics_Conditioners_Grinds", "kMinChromosomeEqualityFrames_Scoring", "Chromosome Equality Frames (scoring)", 12, 0, 60, NULL);

/**
  \brief While grinding, builds this frame's chromosome; a chromosome that stays the same for more than
         kMinChromosomeEqualityFrames (kMinChromosomeEqualityFrames_Scoring) frames becomes the stable (scoring)
         chromosome. The first grind frame's chromosome is taken as stable at once.
*/
// 0x82D64A90
#line 610
void PhysOutConditioner_Grinds::UpdateGrindChromosome()
{

    const ePhysicsCategory currentPhysicsCategory = GetPhysOutVar(GetPhysOut(), State, PhysicsStateCategory);
    WatchForApproach(currentPhysicsCategory);

    if (GetPhysOutVar(GetPhysOut(), Grinds, IsGrinding))
    {
        GrindChromosome gc;
        gc.mGrindApproach = GetGrindApproach();
        gc.mGrindLocation = GetGrindLocation();
        gc.mGrindOrientation = GetGrindOrientation();
        gc.mGrindTilt = GetGrindTilt();
        gc.mGrindTwist = GetGrindTwist();
        gc.mGrindType = GetGrindType();
        VerifyChromosome(gc);

        if (mLastPhysicsCategory != PHYSICS_CATEGORY_GRIND)
        {
            // A new grind: counts as equal for longer than either limit.
            mCandidateChromosome = gc;
            mFramesOfChromosomeEquality = ((kMinChromosomeEqualityFrames_Scoring > kMinChromosomeEqualityFrames) ? kMinChromosomeEqualityFrames_Scoring : kMinChromosomeEqualityFrames) + 1;
        }
        else if (gc == mCandidateChromosome)
        {
            ++mFramesOfChromosomeEquality;
        }
        else
        {
            mCandidateChromosome = gc;
            mFramesOfChromosomeEquality = 0;
        }

        if (mFramesOfChromosomeEquality > kMinChromosomeEqualityFrames)
        {
            mStableChromosome = mCandidateChromosome;
        }
        if (mFramesOfChromosomeEquality > kMinChromosomeEqualityFrames_Scoring)
        {
            mStableChromosome_Scoring = mCandidateChromosome;
        }

        GetPhysOut()->GetGrinds()->SetVolatileChromosome(mCandidateChromosome);
        GetPhysOut()->GetGrinds()->SetGrindChromosome(mStableChromosome);
        GetPhysOut()->GetGrinds()->SetGrindChromosome_Scoring(mStableChromosome_Scoring);
    }

    mLastPhysicsCategory = currentPhysicsCategory;
}

} // namespace Physics
} // namespace Sk8
