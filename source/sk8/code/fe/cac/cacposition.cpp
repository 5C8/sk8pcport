// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::CACPosition: where the skater and the board stand in each Create-a-Skater state (cac_position attributes).

#include "cacposition.h"

#include "fe/fe_thumbnail.h"
#include "generated/attribsys/classes/cac_position.h"
#include "rw/math/vpu/detail/vector3_type_inline.h"
#include "scaffold/attrib/attribsysutils.h"
#include "scaffold/core/confman/consolevar.h"

namespace Sk8 {

static cVarFloatRef kCACMoveStepVal("FE_CAC", "kCACMoveStepVal", "Position movement stepping value", 0.5f, 0.0f, 2.0f, NULL);

/**
  \brief One position per CaC state, all at the origin with no rotation, except the board one unit along x;
         Init loads the real ones.
*/
// 0x83815DF8
CACPosition::CACPosition()
    : mMode(ePositionMode_Skater),
      mPositions()
{
    mPositions.resize(FE::eCaCState_MAX);
    CACPositionInfo::iterator iter = mPositions.begin();
    CACPositionInfo::iterator posend = mPositions.end();
    for (; iter != posend; ++iter)
    {
        iter->modepos[ePositionMode_Skater].x = iter->modepos[ePositionMode_Skater].y = iter->modepos[ePositionMode_Skater].z = 0.0f;
        iter->modepos[ePositionMode_Skater].xrot = iter->modepos[ePositionMode_Skater].yrot = 0.0f;
        iter->modepos[ePositionMode_Board].x = 1.0f;
        iter->modepos[ePositionMode_Board].y = iter->modepos[ePositionMode_Board].z = 0.0f;
        iter->modepos[ePositionMode_Board].xrot = iter->modepos[ePositionMode_Board].yrot = 0.0f;
    }
}

// 0x83815F68
CACPosition::~CACPosition()
{
    mPositions.clear();
}

/**
  \brief Loads the positions from the cac_position collections: the one for eCaCState_None sets every state,
         then each collection sets its own state (cac_screen). The skater turns around y only.
*/
// 0x83815FA0
void CACPosition::Init()
{
    eastl::vector<unsigned __int64,eastl::allocator> keyVector;
    AttribSysUtils::GetCollections(Attrib::Gen::cac_position::ClassKey(), keyVector);

    eastl::vector<unsigned __int64,eastl::allocator>::iterator iter = keyVector.begin();
    eastl::vector<unsigned __int64,eastl::allocator>::iterator enditer = keyVector.end();

    CACPosition::tPositionInfo *posinfo = NULL;
    for (; iter != enditer; ++iter)
    {
        Attrib::Gen::cac_position cacpos(*iter, 0);
        if (cacpos.cac_screen() == FE::eCaCState_None)
        {
            // The generic positions: the default of every state.
            for (int i = 0; i < FE::eCaCState_MAX; ++i)
            {
                posinfo = &mPositions.at(i).modepos[ePositionMode_Skater];

                posinfo->yrot = cacpos.character_rot_y();
                posinfo->xrot = 0.0f;
                posinfo->x = cacpos.character_x();
                posinfo->y = cacpos.character_y();
                posinfo->z = cacpos.character_z();

                posinfo = &mPositions.at(i).modepos[ePositionMode_Board];
                posinfo->xrot = cacpos.board_rot_x();
                posinfo->yrot = cacpos.board_rot_y();
                posinfo->x = cacpos.board_x();
                posinfo->y = cacpos.board_y();
                posinfo->z = cacpos.board_z();
            }

            break;
        }
    }

    posinfo = NULL;
    iter = keyVector.begin();
    enditer = keyVector.end();
    for (; iter != enditer; ++iter)
    {
        Attrib::Gen::cac_position cacpos(*iter, 0);
        FE::eCaCState cacstate = cacpos.cac_screen();

        if (cacstate < FE::eCaCState_MAX)
        {
            posinfo = &mPositions.at(cacstate).modepos[ePositionMode_Skater];
            posinfo->yrot = cacpos.character_rot_y();
            posinfo->xrot = 0.0f;
            posinfo->x = cacpos.character_x();
            posinfo->y = cacpos.character_y();
            posinfo->z = cacpos.character_z();

            posinfo = &mPositions.at(cacstate).modepos[ePositionMode_Board];
            posinfo->xrot = cacpos.board_rot_x();
            posinfo->yrot = cacpos.board_rot_y();
            posinfo->x = cacpos.board_x();
            posinfo->y = cacpos.board_y();
            posinfo->z = cacpos.board_z();
        }
    }
}

/**
  \brief Loads the positions again (after the attributes changed).
*/
// 0x83816308
void CACPosition::Refresh()
{
    Init();
}

/**
  \brief Switches the Move functions between the skater and the board.
*/
// 0x83816330
void CACPosition::SwitchMode()
{
    if (mMode == ePositionMode_Skater)
    {
        mMode = ePositionMode_Board;
    }
    else
    {
        mMode = ePositionMode_Skater;
    }
}

/**
  \brief Moves the current mode's position of a state along +x by kCACMoveStepVal.
  \param state  The state (eCaCState_None and invalid states are ignored).
*/
// 0x83816368
void CACPosition::MoveRight(FE::eCaCState state)
{
    if (state > FE::eCaCState_None && state < FE::eCaCState_MAX)
    {
        mPositions.at(state).modepos[mMode].x += kCACMoveStepVal;
    }
}

/**
  \brief Moves the current mode's position of a state along -x by kCACMoveStepVal.
  \param state  The state (eCaCState_None and invalid states are ignored).
*/
// 0x838163E8
void CACPosition::MoveLeft(FE::eCaCState state)
{
    if (state > FE::eCaCState_None && state < FE::eCaCState_MAX)
    {
        mPositions.at(state).modepos[mMode].x -= kCACMoveStepVal;
    }
}

/**
  \brief Moves the current mode's position of a state along +z by kCACMoveStepVal.
  \param state  The state (eCaCState_None and invalid states are ignored).
*/
// 0x83816468
void CACPosition::MoveBack(FE::eCaCState state)
{
    if (state > FE::eCaCState_None && state < FE::eCaCState_MAX)
    {
        mPositions.at(state).modepos[mMode].z += kCACMoveStepVal;
    }
}

/**
  \brief Moves the current mode's position of a state along -z by kCACMoveStepVal.
  \param state  The state (eCaCState_None and invalid states are ignored).
*/
// 0x838164F0
void CACPosition::MoveForward(FE::eCaCState state)
{
    if (state > FE::eCaCState_None && state < FE::eCaCState_MAX)
    {
        mPositions.at(state).modepos[mMode].z -= kCACMoveStepVal;
    }
}

// 0x83816578
void CACPosition::GetBoardPos(rw::math::vpu::Vector3 &pos, FE::eCaCState state) const
{
    GetPosAndRot(&pos, NULL, NULL, state, ePositionMode_Board);
}

// 0x838165C0
void CACPosition::GetSkaterPos(rw::math::vpu::Vector3 &pos, FE::eCaCState state) const
{
    GetPosAndRot(&pos, NULL, NULL, state, ePositionMode_Skater);
}

// 0x83816608
void CACPosition::GetBoardRotation(float &xrot, float &yrot, FE::eCaCState state) const
{
    GetPosAndRot(NULL, &xrot, &yrot, state, ePositionMode_Board);
}

// 0x83816650
void CACPosition::GetSkaterRotation(float &rot, FE::eCaCState state) const
{
    GetPosAndRot(NULL, NULL, &rot, state, ePositionMode_Skater);
}

/**
  \brief The position and rotation of the skater or the board in a state.
  \param pos       Receives the position (zero for an invalid state); may be NULL.
  \param xrot      Receives the rotation around x; may be NULL.
  \param yrot      Receives the rotation around y; may be NULL.
  \param cacstate  The state; eCaCState_None and invalid states leave the rotations unset.
  \param mode      Skater or board.
*/
// 0x83816698
void CACPosition::GetPosAndRot(rw::math::vpu::Vector3 *pos, float *xrot, float *yrot, FE::eCaCState cacstate, CACPosition::ePositionMode mode) const
{
    if (pos != NULL)
    {
        pos->SetX(0.0f);
        pos->SetY(0.0f);
        pos->SetZ(0.0f);
    }

    if (cacstate > FE::eCaCState_None && cacstate < FE::eCaCState_MAX)
    {
        const CACPosition::tPositionInfo &curpos = mPositions.at(cacstate).modepos[mode];
        if (pos != NULL)
        {
            pos->SetX(curpos.x);
            pos->SetY(curpos.y);
            pos->SetZ(curpos.z);
        }

        if (xrot != NULL)
        {
            *xrot = curpos.xrot;
        }

        if (yrot != NULL)
        {
            *yrot = curpos.yrot;
        }
    }
}

} // namespace Sk8
