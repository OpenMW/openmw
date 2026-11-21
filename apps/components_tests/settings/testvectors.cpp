#include "components/misc/strings/conversion.hpp"
#include "components/settings/parser.hpp"
#include "components/settings/sanitizerimpl.hpp"
#include "components/settings/settings.hpp"
#include "components/settings/values.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

#ifndef OPENMW_PROJECT_SOURCE_DIR
#define OPENMW_PROJECT_SOURCE_DIR "."
#endif

namespace Settings
{
    namespace
    {
        using namespace testing;

        using Vec2 = osg::Vec2f;
        using Vec3 = osg::Vec3f;

        std::array<float, 2> components(const Vec2& value)
        {
            return { value.x(), value.y() };
        }

        std::array<float, 3> components(const Vec3& value)
        {
            return { value.x(), value.y(), value.z() };
        }

        struct SettingsVectorsTest : Test
        {
            SettingsVectorsTest()
            {
                Manager::mDefaultSettings.clear();
                Manager::mUserSettings.clear();
                Manager::mChangedSettings.clear();
            }

            ~SettingsVectorsTest() override
            {
                Manager::mDefaultSettings.clear();
                Manager::mUserSettings.clear();
                Manager::mChangedSettings.clear();
            }

            static void setUser(std::string_view value)
            {
                Manager::mUserSettings[std::make_pair("Category", "setting")] = std::string(value);
            }

            static const std::string& getUser() { return Manager::mUserSettings.at({ "Category", "setting" }); }
        };

        TEST_F(SettingsVectorsTest, getVector2ShouldParseSpaceSeparatedComponents)
        {
            setUser("512 -256.5");
            EXPECT_EQ(components(Manager::getVector2("setting", "Category")), (std::array{ 512.0f, -256.5f }));
            EXPECT_EQ(components(Manager::get<Vec2>("setting", "Category")), (std::array{ 512.0f, -256.5f }));
        }

        TEST_F(SettingsVectorsTest, getVector3ShouldParseSpaceSeparatedComponents)
        {
            setUser("29.27999496459961 28.479997634887695 66.5");
            EXPECT_EQ(components(Manager::getVector3("setting", "Category")),
                (std::array{ 29.27999496459961f, 28.479997634887695f, 66.5f }));
            EXPECT_EQ(components(Manager::get<Vec3>("setting", "Category")),
                (std::array{ 29.27999496459961f, 28.479997634887695f, 66.5f }));
        }

        TEST_F(SettingsVectorsTest, getVectorShouldAcceptScientificNotation)
        {
            setUser("1e3 -2.5e-1 0");
            EXPECT_EQ(components(Manager::getVector3("setting", "Category")), (std::array{ 1000.0f, -0.25f, 0.0f }));
        }

        TEST_F(SettingsVectorsTest, getVector2ShouldThrowOnWrongComponentCount)
        {
            for (const std::string_view value : { "", "1", "1 2 3" })
            {
                setUser(value);
                EXPECT_THROW(Manager::getVector2("setting", "Category"), std::runtime_error) << value;
            }
        }

        TEST_F(SettingsVectorsTest, getVector3ShouldThrowOnWrongComponentCount)
        {
            for (const std::string_view value : { "", "1 2", "1 2 3 4" })
            {
                setUser(value);
                EXPECT_THROW(Manager::getVector3("setting", "Category"), std::runtime_error) << value;
            }
        }

        TEST_F(SettingsVectorsTest, getVectorShouldThrowOnNonNumericComponent)
        {
            setUser("1 x");
            EXPECT_THROW(Manager::getVector2("setting", "Category"), std::runtime_error);
            setUser("1 2 three");
            EXPECT_THROW(Manager::getVector3("setting", "Category"), std::runtime_error);
        }

        // Components are separated by exactly one space: a doubled space yields an empty component.
        TEST_F(SettingsVectorsTest, getVectorShouldThrowOnRepeatedSeparator)
        {
            setUser("1  2");
            EXPECT_THROW(Manager::getVector2("setting", "Category"), std::runtime_error);
        }

        TEST_F(SettingsVectorsTest, setVector2ShouldWriteSpaceSeparatedComponents)
        {
            Manager::setVector2("setting", "Category", Vec2(1.5f, -2.0f));
            EXPECT_EQ(getUser(), "1.5 -2");
            EXPECT_EQ(Manager::mChangedSettings.count({ "Category", "setting" }), 1);
        }

        TEST_F(SettingsVectorsTest, setVector3ShouldWriteSpaceSeparatedComponents)
        {
            Manager::setVector3("setting", "Category", Vec3(0.25f, 0.0f, -100.0f));
            EXPECT_EQ(getUser(), "0.25 0 -100");
        }

        // Writing uses the default stream precision, so values with more than six significant
        // digits don't survive a write and read back exactly.
        TEST_F(SettingsVectorsTest, setVector3ShouldWriteWithDefaultStreamPrecision)
        {
            Manager::setVector3("setting", "Category", Vec3(29.27999496459961f, 28.479997634887695f, 66.5f));
            EXPECT_EQ(getUser(), "29.28 28.48 66.5");
        }

        TEST_F(SettingsVectorsTest, genericSetShouldMatchSetVector)
        {
            Manager::set("setting", "Category", Vec2(3, 4));
            EXPECT_EQ(getUser(), "3 4");
            Manager::set("setting", "Category", Vec3(5, 6, 7));
            EXPECT_EQ(getUser(), "5 6 7");
        }

        TEST_F(SettingsVectorsTest, vectorsShouldRoundTripThroughManager)
        {
            const Vec2 vec2(-0.5f, 1024.0f);
            Manager::set("setting", "Category", vec2);
            EXPECT_EQ(components(Manager::get<Vec2>("setting", "Category")), components(vec2));

            const Vec3 vec3(1.25f, -3.0f, 7.5f);
            Manager::set("setting", "Category", vec3);
            EXPECT_EQ(components(Manager::get<Vec3>("setting", "Category")), components(vec3));
        }

        TEST_F(SettingsVectorsTest, settingValueShouldReportVectorTypes)
        {
            setUser("1 2");
            Index index;
            SettingValue<Vec2> vec2{ index, "Category", "setting" };
            EXPECT_EQ(vec2.mType, SettingValueType::Vec2f);
            EXPECT_EQ(getSettingValueTypeName(vec2.mType), "vec2f");

            Manager::mUserSettings[std::make_pair("Category", "other")] = "1 2 3";
            SettingValue<Vec3> vec3{ index, "Category", "other" };
            EXPECT_EQ(vec3.mType, SettingValueType::Vec3f);
            EXPECT_EQ(getSettingValueTypeName(vec3.mType), "vec3f");
        }

        TEST_F(SettingsVectorsTest, settingValueSetShouldWriteThroughManager)
        {
            setUser("1 2 3");
            Index index;
            SettingValue<Vec3> value{ index, "Category", "setting" };
            EXPECT_EQ(components(value.get()), (std::array{ 1.0f, 2.0f, 3.0f }));
            value.set(Vec3(4, 5, 6));
            EXPECT_EQ(components(value.get()), (std::array{ 4.0f, 5.0f, 6.0f }));
            EXPECT_EQ(getUser(), "4 5 6");
        }

        // makeMaxStrictSanitizerVec3f keeps each component strictly above the bound.
        TEST_F(SettingsVectorsTest, maxStrictSanitizerShouldRaiseComponentsNotAboveBound)
        {
            const auto sanitizer = makeMaxStrictSanitizerVec3f(Vec3(0, 1, -2));
            const float above0 = std::nextafter(0.0f, std::numeric_limits<float>::max());
            const float above1 = std::nextafter(1.0f, std::numeric_limits<float>::max());
            const float aboveMinus2 = std::nextafter(-2.0f, std::numeric_limits<float>::max());
            EXPECT_EQ(components(sanitizer->apply(Vec3(-1, 1, -2))), (std::array{ above0, above1, aboveMinus2 }));
            EXPECT_EQ(components(sanitizer->apply(Vec3(5, 10, -1))), (std::array{ 5.0f, 10.0f, -1.0f }));
            EXPECT_EQ(components(sanitizer->apply(Vec3(5, 0, 3))), (std::array{ 5.0f, above1, 3.0f }));
        }

        TEST_F(SettingsVectorsTest, settingValueShouldApplyVectorSanitizer)
        {
            setUser("0 5 -1");
            Index index;
            SettingValue<Vec3> value{ index, "Category", "setting", makeMaxStrictSanitizerVec3f(Vec3(0, 0, 0)) };
            const float above0 = std::nextafter(0.0f, std::numeric_limits<float>::max());
            EXPECT_EQ(components(value.get()), (std::array{ above0, 5.0f, above0 }));
        }

        struct SettingsVectorDefaultsTest : SettingsVectorsTest
        {
            SettingsVectorDefaultsTest()
            {
                SettingsFileParser parser;
                parser.loadSettingsFile(std::filesystem::path{ OPENMW_PROJECT_SOURCE_DIR } / "files"
                        / Misc::StringUtils::stringToU8String("settings-default.cfg"),
                    Manager::mDefaultSettings);
            }
        };

        TEST_F(SettingsVectorDefaultsTest, skyRttResolutionShouldLoadDefault)
        {
            Index index;
            Values values(index);
            EXPECT_EQ(components(values.mFog.mSkyRttResolution.get()), (std::array{ 512.0f, 256.0f }));
        }

        TEST_F(SettingsVectorDefaultsTest, defaultActorPathfindHalfExtentsShouldLoadDefault)
        {
            Index index;
            Values values(index);
            EXPECT_EQ(components(values.mGame.mDefaultActorPathfindHalfExtents.get()),
                (std::array{ 29.27999496459961f, 28.479997634887695f, 66.5f }));
        }

        TEST_F(SettingsVectorDefaultsTest, defaultActorPathfindHalfExtentsShouldBeSanitized)
        {
            Manager::mUserSettings[std::make_pair("Game", "default actor pathfind half extents")] = "-1 10 0";
            Index index;
            Values values(index);
            const float above0 = std::nextafter(0.0f, std::numeric_limits<float>::max());
            EXPECT_EQ(
                components(values.mGame.mDefaultActorPathfindHalfExtents.get()), (std::array{ above0, 10.0f, above0 }));
        }
        // The stereo view fov settings clamp to [-pi, pi] in float.
        TEST_F(SettingsVectorDefaultsTest, stereoViewFovShouldClampToPi)
        {
            Manager::mUserSettings[std::make_pair("Stereo View", "left eye fov left")] = "-4";
            Manager::mUserSettings[std::make_pair("Stereo View", "right eye fov down")] = "10";
            Manager::mUserSettings[std::make_pair("Stereo View", "right eye fov up")] = "3.1";
            Index index;
            Values values(index);
            constexpr float pi = 3.14159265358979323846f;
            EXPECT_EQ(values.mStereoView.mLeftEyeFovLeft.get(), -pi);
            EXPECT_EQ(values.mStereoView.mRightEyeFovDown.get(), pi);
            EXPECT_EQ(values.mStereoView.mRightEyeFovUp.get(), 3.1f);
        }
    }
}
