#include <components/settings/shadermanager.hpp>
#include <components/testing/util.hpp>

#include <filesystem>
#include <fstream>

#include <gtest/gtest.h>

namespace
{
    using namespace testing;
    using namespace Settings;

    struct ShaderSettingsTest : Test
    {
        template <typename F>
        void withSettingsFile(const std::string& content, F&& f)
        {
            auto path = TestingOpenMW::outputFilePath(
                std::string(UnitTest::GetInstance()->current_test_info()->name()) + ".yaml");

            {
                std::ofstream stream;
                stream.open(path);
                stream << content;
                stream.close();
            }

            f(path);
        }
    };

    TEST_F(ShaderSettingsTest, fail_to_fetch_then_set_and_succeed)
    {
        const std::string content =
            R"YAML(
config:
    shader:
        vec3_uniform: [1.0, 2.0]
)YAML";

        withSettingsFile(content, [](const auto& path) {
            EXPECT_TRUE(ShaderManager::get().load(path));
            EXPECT_FALSE(ShaderManager::get().getValue<osg::Vec3f>("shader", "vec3_uniform").has_value());
            EXPECT_TRUE(ShaderManager::get().setValue<osg::Vec3f>("shader", "vec3_uniform", osg::Vec3f(1, 2, 3)));
            EXPECT_TRUE(ShaderManager::get().getValue<osg::Vec3f>("shader", "vec3_uniform").has_value());
            EXPECT_EQ(ShaderManager::get().getValue<osg::Vec3f>("shader", "vec3_uniform").value(), osg::Vec3f(1, 2, 3));
            EXPECT_TRUE(ShaderManager::get().save());
        });
    }

    TEST_F(ShaderSettingsTest, shouldSaveLastAssignedValuesAndKeepTheRest)
    {
        const std::string content =
            R"YAML(
config:
    shader:
        assigned: 1.0
        untouched: 2.0
    another_shader:
        untouched: [1.0, 2.0]
)YAML";

        withSettingsFile(content, [](const auto& path) {
            const std::vector<osg::Vec2f> array{ osg::Vec2f(1, 2), osg::Vec2f(3, 4) };

            ASSERT_TRUE(ShaderManager::get().load(path));
            EXPECT_TRUE(ShaderManager::get().setValue("shader", "assigned", 3.0f));
            EXPECT_TRUE(ShaderManager::get().setValue("shader", "assigned", 4.0f));
            EXPECT_TRUE(ShaderManager::get().setValue("new_shader", "array", array));
            EXPECT_EQ(ShaderManager::get().getValue<float>("shader", "assigned"), 4.0f);
            EXPECT_EQ(ShaderManager::get().getValue<std::vector<osg::Vec2f>>("new_shader", "array"), array);
            ASSERT_TRUE(ShaderManager::get().save());

            ASSERT_TRUE(ShaderManager::get().load(path));
            EXPECT_EQ(ShaderManager::get().getValue<float>("shader", "assigned"), 4.0f);
            EXPECT_EQ(ShaderManager::get().getValue<float>("shader", "untouched"), 2.0f);
            EXPECT_EQ(ShaderManager::get().getValue<osg::Vec2f>("another_shader", "untouched"), osg::Vec2f(1, 2));
            EXPECT_EQ(ShaderManager::get().getValue<std::vector<osg::Vec2f>>("new_shader", "array"), array);
        });
    }

    TEST_F(ShaderSettingsTest, shouldConvertAssignedValuesBetweenIntAndFloat)
    {
        withSettingsFile("", [](const auto& path) {
            ASSERT_TRUE(ShaderManager::get().load(path));
            EXPECT_TRUE(ShaderManager::get().setValue("shader", "int", 7));
            EXPECT_TRUE(ShaderManager::get().setValue("shader", "whole_float", 7.0f));
            EXPECT_TRUE(ShaderManager::get().setValue("shader", "float", 7.5f));
            EXPECT_EQ(ShaderManager::get().getValue<float>("shader", "int"), 7.0f);
            EXPECT_EQ(ShaderManager::get().getValue<int>("shader", "whole_float"), 7);
            EXPECT_EQ(ShaderManager::get().getValue<int>("shader", "float"), std::nullopt);
        });
    }

    TEST_F(ShaderSettingsTest, fail_to_load_file_then_fail_to_set_and_get)
    {
        const std::string content =
            R"YAML(
config:
    shader:
        uniform: 12.0
 >Defeated by a sideways carrot
)YAML";

        withSettingsFile(content, [](const auto& path) {
            EXPECT_FALSE(ShaderManager::get().load(path));
            EXPECT_FALSE(ShaderManager::get().setValue("shader", "uniform", 12.0f));
            EXPECT_FALSE(ShaderManager::get().getValue<float>("shader", "uniform").has_value());
            EXPECT_FALSE(ShaderManager::get().save());
        });
    }
}
