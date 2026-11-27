// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::CACPosition: positions of the skater and of the board in the Create-a-Skater states.

#ifndef FE_CAC_CACPOSITION_H
#define FE_CAC_CACPOSITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"
#include "fe/fe_thumbnail.h"

namespace rw {
namespace math {
namespace vpu {

class Vector3;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Sk8 {

/// Where the skater and the board are placed in each Create-a-Skater (CaC) state: mPositions has one tPositions per
/// FE::eCaCState, each with a position and rotation for the skater and for the board (ePositionMode; mMode is the one
/// being edited). Init loads them from the cac_position attributes (Refresh does it again), the Move functions nudge the
/// current mode's position of a state, SwitchMode toggles between skater and board, and the Get functions return the
/// position and rotation for a state.
class CACPosition
{
public:
    enum ePositionMode
    {
        ePositionMode_Skater = 0,
        ePositionMode_Board = 1,
        ePositionMode_MAX = 2,
    };

    /// Position and rotation (around x and y) of one thing.
    struct tPositionInfo
    {
        float x;
        float y;
        float z;
        float xrot;
        float yrot;
    };

    /// The skater's and the board's position for one state, indexed by ePositionMode.
    struct tPositions
    {
        CACPosition::tPositionInfo modepos[2];
    };

    typedef eastl::vector<CACPosition::tPositions,eastl::allocator> CACPositionInfo;
private:
    CACPosition::ePositionMode mMode;
    eastl::vector<CACPosition::tPositions,eastl::allocator> mPositions;

public:
    CACPosition();

    ~CACPosition();

    void Init();

    void Refresh();

    void GetBoardPos(rw::math::vpu::Vector3 &pos, FE::eCaCState state) const;

    void GetSkaterPos(rw::math::vpu::Vector3 &pos, FE::eCaCState state) const;

    void GetBoardRotation(float &xrot, float &yrot, FE::eCaCState state) const;

    void GetSkaterRotation(float &rot, FE::eCaCState state) const;

    void SwitchMode();

    void MoveRight(FE::eCaCState state);

    void MoveLeft(FE::eCaCState state);

    void MoveBack(FE::eCaCState state);

    void MoveForward(FE::eCaCState state);

private:
    void GetPosAndRot(rw::math::vpu::Vector3 *pos, float *xrot, float *yrot, FE::eCaCState cacstate, CACPosition::ePositionMode mode) const;
};

} // namespace Sk8

#endif // FE_CAC_CACPOSITION_H
