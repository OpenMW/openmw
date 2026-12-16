#include <BulletCollision/CollisionDispatch/btCollisionObject.h>

#include "collisiontype.hpp"
#include "projectile.hpp"
#include "projectileconvexcallback.hpp"

namespace MWPhysics
{
    bool ProjectileConvexCallback::needsCollision(btBroadphaseProxy* proxy) const
    {
        if (proxy->m_clientObject == mCaster || proxy->m_clientObject == mMe)
            return false;
        return btCollisionWorld::ClosestConvexResultCallback::needsCollision(proxy);
    }

    btScalar ProjectileConvexCallback::addSingleResult(
        btCollisionWorld::LocalConvexResult& result, bool normalInWorldSpace)
    {
        const auto* hitObject = result.m_hitCollisionObject;

        switch (hitObject->getBroadphaseHandle()->m_collisionFilterGroup)
        {
            case CollisionType_Actor:
            {
                if (!mProjectile.isValidTarget(hitObject))
                    return 1.f;
                break;
            }
            case CollisionType_Projectile:
            {
                auto* target = static_cast<Projectile*>(hitObject->getUserPointer());
                if (!mProjectile.isValidTarget(target->getCasterCollisionObject()))
                    return 1.f;
                break;
            }
        }

        // hits are reported in arbitrary order, the closest one is registered after the sweep
        return btCollisionWorld::ClosestConvexResultCallback::addSingleResult(result, normalInWorldSpace);
    }

}
