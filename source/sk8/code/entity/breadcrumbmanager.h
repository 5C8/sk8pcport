// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The skater's bread crumbs: recent safe positions to respawn at after a bail.

#ifndef ENTITY_BREADCRUMBMANAGER_H
#define ENTITY_BREADCRUMBMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "iskatermotiongraph.h"
#include "rw/math/vpu/detail/constants_operation_inline.h"
#include "rw/math/vpu/matrix44affine.h"
#include "rw/math/vpu/vector3.h"
#include "xcore/containers/xring_buffer.h"

namespace Pathogen {

class MeshStore;

} // namespace Pathogen

namespace Sk8 {

class Actor;
namespace LivingWorld {

class Manager;

} // namespace LivingWorld

namespace Physics {

struct PhysOut;
class World;

} // namespace Physics

class SyncLog;

namespace Skater {

/// Remembers where the skater has safely been (the last bread crumbs dropped along the way) and
/// suggests a respawn position after a bail: an override set by SetRespawnPosition or a bread crumb
/// that passes the living world (pedestrians, vehicles), collision, nav mesh and physics tests.
/// Public interface over a pimpl.
class BreadCrumbManager
{
public:
    /// One bread crumb: the skater's transform and stance there.
    struct tBreadCrumb
    {
        rw::math::vpu::Matrix44Affine transform;
        FootForward footforward;

        // 0x82A3B368
        // The PDB lists a default constructor closure: both parameters had default arguments.
        // vector<tBreadCrumb>::resize(n) (0x82A55040) fills new elements with the identity
        // transform and 0 (FOOTFORWARD_RIGHT).
        tBreadCrumb(const rw::math::vpu::Matrix44Affine &t = rw::math::vpu::GetMatrix44Affine_Identity(),
                    FootForward ff = FOOTFORWARD_RIGHT)
            : transform(t)
            , footforward(ff)
        {
        }
    };

    /// The bread crumb manager's state and tests (defined in BreadcrumbManager.cpp: the PDB puts its
    /// inline LWRespawConstraintsContants constructor there, and the units that include this header do
    /// not list skater_breadcrumbs.h).
    class Implementation;

private:
    BreadCrumbManager::Implementation *pImpl;

public:
    BreadCrumbManager(Sk8::Actor *pActor, const rw::math::vpu::Matrix44Affine &pos);

    ~BreadCrumbManager();

    void Update();

    void ClearBreadCrumbs();

    void DropBreadCrumb(const rw::math::vpu::Matrix44Affine &mat);

    void SetRespawnPosition(const rw::math::vpu::Matrix44Affine &mat);

    BreadCrumbManager::tBreadCrumb GetSuggestedBreadCrumb();

    BreadCrumbManager::tBreadCrumb GetSuggestedRespawnPosition() const;

    bool IsPostionOk(const rw::math::vpu::Matrix44Affine &mat) const;

    void GetSyncLog(Sk8::SyncLog &log) const;
};

} // namespace Skater
} // namespace Sk8

#endif // ENTITY_BREADCRUMBMANAGER_H
