#include <components/esm3/loadmgef.hpp>

#include <gtest/gtest.h>

#include <array>

namespace ESM
{
    namespace
    {
        using Colour = osg::Vec4f;

        std::array<float, 4> components(const Colour& value)
        {
            return { value.x(), value.y(), value.z(), value.w() };
        }

        MagicEffect makeEffect(int red, int green, int blue, int flags)
        {
            MagicEffect effect;
            effect.blank();
            effect.mData.mRed = red;
            effect.mData.mGreen = green;
            effect.mData.mBlue = blue;
            effect.mData.mFlags = flags;
            return effect;
        }

        TEST(Esm3MagicEffectGetColorTest, shouldScaleBytesToUnitRangeWithOpaqueAlpha)
        {
            EXPECT_EQ(components(makeEffect(255, 51, 0, 0).getColor()), (std::array{ 1.0f, 0.2f, 0.0f, 1.0f }));
        }

        TEST(Esm3MagicEffectGetColorTest, negativeLightShouldInvertColourAndKeepOpaqueAlpha)
        {
            EXPECT_EQ(components(makeEffect(255, 51, 0, MagicEffect::NegativeLight).getColor()),
                (std::array{ 0.0f, 1.0f - 0.2f, 1.0f, 1.0f }));
        }

        TEST(Esm3MagicEffectGetColorTest, otherFlagsShouldNotAffectColour)
        {
            const int flags = MagicEffect::AllowSpellmaking | MagicEffect::AllowEnchanting | MagicEffect::Harmful;
            EXPECT_EQ(components(makeEffect(10, 20, 30, flags).getColor()),
                (std::array{ 10 / 255.0f, 20 / 255.0f, 30 / 255.0f, 1.0f }));
        }
    }
}
