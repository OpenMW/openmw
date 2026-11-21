#include <components/fallback/fallback.hpp>

#include <gtest/gtest.h>

#include <array>
#include <map>
#include <string>

namespace Fallback
{
    namespace
    {
        using Colour = osg::Vec4f;

        std::array<float, 4> components(const Colour& value)
        {
            return { value.x(), value.y(), value.z(), value.w() };
        }

        // Map::init never overwrites a key and has no reset, so every case uses its own key.
        struct FallbackGetColourTest : testing::Test
        {
            static void SetUpTestSuite()
            {
                Map::init({
                    { "FontColor_color_normal", "255,128,0" },
                    { "FontColor_color_normal_over", "0,0,0" },
                    { "FontColor_color_normal_pressed", "51.5,102,510" },
                    { "FontColor_color_active", "1,2" },
                    { "FontColor_color_active_over", "1,2,3,4" },
                    { "FontColor_color_active_pressed", "red,green,blue" },
                    { "FontColor_color_answer", "1 2 3" },
                    { "FontColor_color_answer_over", "" },
                });
            }
        };

        constexpr std::array<float, 4> middleGray{ 0.5f, 0.5f, 0.5f, 1.0f };

        TEST_F(FallbackGetColourTest, shouldScaleCommaSeparatedBytesToUnitRangeWithOpaqueAlpha)
        {
            EXPECT_EQ(
                components(Map::getColour("FontColor_color_normal")), (std::array{ 1.0f, 128 / 255.0f, 0.0f, 1.0f }));
            EXPECT_EQ(
                components(Map::getColour("FontColor_color_normal_over")), (std::array{ 0.0f, 0.0f, 0.0f, 1.0f }));
        }

        // Components are parsed as floats and not clamped.
        TEST_F(FallbackGetColourTest, shouldNotClampOrRoundComponents)
        {
            EXPECT_EQ(components(Map::getColour("FontColor_color_normal_pressed")),
                (std::array{ 51.5f / 255.0f, 102 / 255.0f, 2.0f, 1.0f }));
        }

        TEST_F(FallbackGetColourTest, shouldFallBackToMiddleGrayOnWrongComponentCount)
        {
            EXPECT_EQ(components(Map::getColour("FontColor_color_active")), middleGray);
            EXPECT_EQ(components(Map::getColour("FontColor_color_active_over")), middleGray);
        }

        TEST_F(FallbackGetColourTest, shouldFallBackToMiddleGrayOnNonNumericComponents)
        {
            EXPECT_EQ(components(Map::getColour("FontColor_color_active_pressed")), middleGray);
        }

        TEST_F(FallbackGetColourTest, shouldFallBackToMiddleGrayOnWrongSeparator)
        {
            EXPECT_EQ(components(Map::getColour("FontColor_color_answer")), middleGray);
        }

        TEST_F(FallbackGetColourTest, shouldFallBackToMiddleGrayWhenEmptyOrMissing)
        {
            EXPECT_EQ(components(Map::getColour("FontColor_color_answer_over")), middleGray);
            EXPECT_EQ(components(Map::getColour("FontColor_color_answer_pressed")), middleGray);
        }

        TEST_F(FallbackGetColourTest, shouldThrowForUnknownKey)
        {
            EXPECT_THROW(Map::getColour("Not_A_Fallback_Key"), std::logic_error);
        }
    }
}
