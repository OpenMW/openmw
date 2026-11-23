#include "apps/openmw/mwbase/environment.hpp"
#include "apps/openmw/mwclass/static.hpp"
#include "apps/openmw/mwphysics/object.hpp"
#include "apps/openmw/mwphysics/physicssystem.hpp"
#include "apps/openmw/mwworld/livecellref.hpp"
#include "apps/openmw/mwworld/worldimp.hpp"

#include <components/esm3/loadstat.hpp>
#include <components/misc/framestats.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/testing/util.hpp>

#include <LinearMath/btIDebugDraw.h>

#include <gtest/gtest.h>

namespace MWPhysics
{
    namespace
    {
        struct NoFrameStats : Misc::FrameStats
        {
            bool collectStats(const std::string&) const override { return false; }
            void setAttribute(unsigned int, const std::string&, double) override {}
        };

        TEST(MWPhysicsScriptedCollisions, flagsExpireOnZeroStepAndSkippedFrames)
        {
            MWBase::Environment environment;
            MWWorld::World world{ nullptr, -1, {}, {} };
            environment.setWorld(world);
            MWClass::Static::registerSelf();
            ESM::Static base;
            base.blank();
            ESM::CellRef cellRef;
            cellRef.blank();
            MWWorld::LiveCellRef<ESM::Static> ref(cellRef, &base);
            const MWWorld::Ptr ptr(&ref);

            // A collision-only triangle keeps the test independent of rendering and game data.
            constexpr VFS::Path::NormalizedView mesh("wall.osgt");
            TestingOpenMW::VFSTestFile wall(R"(#Ascii Scene
#Version 161
#Generator OpenMW 1.0
osg::Geode {
    UniqueID 1
    Name "Collision"
    NodeMask 0
    Drawables 1 { osg::Geometry {
        UniqueID 2
        PrimitiveSetList 1 { osg::DrawArrays { UniqueID 3 Mode TRIANGLES First 0 Count 3 } }
        VertexArray TRUE { osg::Vec3Array { UniqueID 4 Binding BIND_PER_VERTEX vector 3 { 0 0 0 1 0 0 0 1 0 } } }
    } }
}
)");
            const auto vfs = TestingOpenMW::createTestVFS({ { mesh, &wall } });
            Resource::ResourceSystem resources(vfs.get(), 1.0, nullptr);
            PhysicsSystem physics(&resources, nullptr, {});
            physics.addObject(ptr, mesh, {});
            ASSERT_NE(physics.getObject(ptr), nullptr);
            auto* object = static_cast<Object*>(physics.getObject(ptr)->getCollisionObject()->getUserPointer());
            NoFrameStats stats;

            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Actor));
            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Player));

            object->addCollision(ScriptedCollisionType_Actor);
            EXPECT_TRUE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Actor));
            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Player));

            // A zero-step render frame expires previous hits, and a subsequent hit counts in the new frame.
            physics.stepSimulation(0.f, false, {}, 1, stats);
            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Actor));

            object->addCollision(ScriptedCollisionType_Player);
            EXPECT_TRUE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Player));
            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Actor));

            object->addCollision(ScriptedCollisionType_Actor);
            EXPECT_TRUE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Actor));
            EXPECT_TRUE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Player));

            physics.stepSimulation(0.f, false, {}, 2, stats);
            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Player));
            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Actor));

            // Skipped simulation frames also expire previous hits.
            object->addCollision(ScriptedCollisionType_Player);
            ASSERT_TRUE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Player));
            physics.stepSimulation(0.f, true, {}, 3, stats);
            EXPECT_FALSE(physics.isObjectCollidingWith(ptr, ScriptedCollisionType_Player));
        }
    }
}
