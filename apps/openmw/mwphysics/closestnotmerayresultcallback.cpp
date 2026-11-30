#include "closestnotmerayresultcallback.hpp"

#include <algorithm>

#include <BulletCollision/CollisionDispatch/btCollisionObject.h>

#include "collisiontype.hpp"

namespace MWPhysics
{
    bool ClosestNotMeRayResultCallback::needsCollision(btBroadphaseProxy* proxy) const
    {
        if (!btCollisionWorld::ClosestRayResultCallback::needsCollision(proxy))
            return false;

        const auto* hitObject = static_cast<const btCollisionObject*>(proxy->m_clientObject);
        if (std::ranges::find(mIgnoreList, hitObject) != mIgnoreList.end())
            return false;

        if (proxy->m_collisionFilterGroup == CollisionType_Actor && !mTargets.empty())
        {
            if (std::ranges::find(mTargets, hitObject) == mTargets.end())
                return false;
        }

        return true;
    }
}
