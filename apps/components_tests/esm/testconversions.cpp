#include <components/esm/quaternion.hpp>
#include <components/esm/util.hpp>
#include <components/esm/vector3.hpp>
#include <components/esm3/loadcell.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstring>

namespace ESM
{
    namespace
    {
        using Vec2 = glm::vec2;
        using Vec3 = glm::vec3;
        using Quat = glm::quat;

        std::array<float, 2> components(const Vec2& value)
        {
            return { value.x, value.y };
        }

        std::array<float, 3> components(const Vec3& value)
        {
            return { value.x, value.y, value.z };
        }

        // x, y, z, w
        std::array<float, 4> components(const Quat& value)
        {
            return { value.x, value.y, value.z, value.w };
        }

        Quat makeQuat(float x, float y, float z, float w)
        {
            // glm::quat takes w first.
            return Quat(w, x, y, z);
        }

        std::array<float, 3> stored(const Vector3& value)
        {
            return { value.mValues[0], value.mValues[1], value.mValues[2] };
        }

        std::array<float, 4> stored(const Quaternion& value)
        {
            return { value.mValues[0], value.mValues[1], value.mValues[2], value.mValues[3] };
        }

        // The memory layout is what savegames store; it must not change.
        static_assert(sizeof(Vector3) == 3 * sizeof(float));
        static_assert(sizeof(Quaternion) == 4 * sizeof(float));

        TEST(EsmVector3Test, shouldStoreComponentsInXyzOrder)
        {
            const Vector3 value = Vec3(1.5f, -2.25f, 1e6f);
            EXPECT_EQ(stored(value), (std::array{ 1.5f, -2.25f, 1e6f }));
        }

        TEST(EsmVector3Test, shouldConvertBackExactly)
        {
            Vector3 value;
            value.mValues[0] = 0.1f;
            value.mValues[1] = -0.0f;
            value.mValues[2] = 3.4e38f;
            const Vec3 converted = value;
            EXPECT_EQ(components(converted), (std::array{ 0.1f, -0.0f, 3.4e38f }));
            EXPECT_TRUE(std::signbit(components(converted)[1]));
        }

        TEST(EsmVector3Test, shouldRoundTrip)
        {
            const Vec3 original(-7.0f, 0.125f, 42.0f);
            const Vector3 value = original;
            EXPECT_EQ(components(Vec3(value)), components(original));
        }

        // Quaternions are stored w, x, y, z.
        TEST(EsmQuaternionTest, shouldStoreComponentsInWxyzOrder)
        {
            const Quaternion value = makeQuat(0.1f, 0.2f, 0.3f, 0.9f);
            EXPECT_EQ(stored(value), (std::array{ 0.9f, 0.1f, 0.2f, 0.3f }));
        }

        TEST(EsmQuaternionTest, shouldConvertBackFromWxyz)
        {
            Quaternion value;
            value.mValues[0] = 0.5f;
            value.mValues[1] = -0.5f;
            value.mValues[2] = 0.25f;
            value.mValues[3] = 0.75f;
            EXPECT_EQ(components(Quat(value)), (std::array{ -0.5f, 0.25f, 0.75f, 0.5f }));
        }

        TEST(EsmQuaternionTest, shouldRoundTripFloatValues)
        {
            const Quat original = makeQuat(0.25f, -0.5f, 0.125f, 0.8125f);
            const Quaternion value = original;
            EXPECT_EQ(components(Quat(value)), components(original));
        }

        // Until mwworld moves to glm the save types also convert to and from osg; both must store the same.
        TEST(EsmVector3Test, osgAndGlmShouldStoreAndReadTheSame)
        {
            const Vector3 fromOsg = osg::Vec3f(0.1f, -0.0f, 3.4e38f);
            const Vector3 fromGlm = Vec3(0.1f, -0.0f, 3.4e38f);
            EXPECT_EQ(stored(fromOsg), stored(fromGlm));
            const osg::Vec3f asOsg = fromGlm;
            EXPECT_EQ((std::array{ asOsg.x(), asOsg.y(), asOsg.z() }), components(Vec3(fromGlm)));
        }

        TEST(EsmQuaternionTest, osgAndGlmShouldStoreAndReadTheSame)
        {
            const Quaternion fromOsg = osg::Quat(0.25f, -0.5f, 0.125f, 0.8125f);
            const Quaternion fromGlm = makeQuat(0.25f, -0.5f, 0.125f, 0.8125f);
            EXPECT_EQ(stored(fromOsg), stored(fromGlm));
            const osg::Quat asOsg = fromGlm;
            EXPECT_EQ((std::array{ static_cast<float>(asOsg.x()), static_cast<float>(asOsg.y()),
                          static_cast<float>(asOsg.z()), static_cast<float>(asOsg.w()) }),
                components(Quat(fromGlm)));
        }

        TEST(EsmIndexToPositionTest, shouldReturnCellCornerForMorrowindExteriors)
        {
            const ExteriorCellLocation location(2, -3, Cell::sDefaultWorldspaceId);
            EXPECT_EQ(components(indexToPosition(location)), (std::array{ 2 * 8192.0f, -3 * 8192.0f }));
            EXPECT_EQ(components(indexToPosition(location, false)), (std::array{ 2 * 8192.0f, -3 * 8192.0f }));
        }

        TEST(EsmIndexToPositionTest, shouldReturnCellCentreForMorrowindExteriors)
        {
            const ExteriorCellLocation location(-1, 0, Cell::sDefaultWorldspaceId);
            EXPECT_EQ(components(indexToPosition(location, true)), (std::array{ -8192.0f + 4096, 4096.0f }));
        }

        TEST(EsmIndexToPositionTest, shouldUseHalfSizedCellsForOtherWorldspaces)
        {
            const ExteriorCellLocation location(3, -2, RefId::stringRefId("tamriel"));
            EXPECT_EQ(components(indexToPosition(location)), (std::array{ 3 * 4096.0f, -2 * 4096.0f }));
            EXPECT_EQ(
                components(indexToPosition(location, true)), (std::array{ 3 * 4096.0f + 2048, -2 * 4096.0f + 2048 }));
        }

        TEST(EsmIndexToPositionTest, shouldInvertPositionToExteriorCellLocation)
        {
            for (const RefId& worldspace :
                std::array<RefId, 2>{ Cell::sDefaultWorldspaceId, RefId::stringRefId("tamriel") })
            {
                for (const auto& [x, y] : { std::pair{ 0, 0 }, std::pair{ -5, 7 }, std::pair{ 12, -40 } })
                {
                    const ExteriorCellLocation location(x, y, worldspace);
                    const std::array<float, 2> centre = components(indexToPosition(location, true));
                    const ExteriorCellLocation back = positionToExteriorCellLocation(centre[0], centre[1], worldspace);
                    EXPECT_EQ(back.mX, x);
                    EXPECT_EQ(back.mY, y);
                    EXPECT_EQ(back.mWorldspace, worldspace);
                }
            }
        }
    }
}
