#include "apps/openmw/mwsound/sound.hpp"

#include <gtest/gtest.h>

namespace MWSound
{
    namespace
    {
        TEST(MWSoundSoundTest, positionsAndVelocityShouldStartAtOrigin)
        {
            const Sound sound;
            EXPECT_EQ(sound.getPosition(), glm::vec3(0.0f));
            EXPECT_EQ(sound.getLastPosition(), glm::vec3(0.0f));
            EXPECT_EQ(sound.getVelocity(), glm::vec3(0.0f));
        }

        TEST(MWSoundSoundTest, initShouldTakePositionsFromParams)
        {
            SoundParams params;
            params.mPos = glm::vec3(1, 2, 3);
            params.mVel = glm::vec3(-4, 5, 0.5f);
            Sound sound;
            sound.init(params);
            EXPECT_EQ(sound.getPosition(), glm::vec3(1, 2, 3));
            EXPECT_EQ(sound.getVelocity(), glm::vec3(-4, 5, 0.5f));
        }

        TEST(MWSoundSoundTest, settersShouldUpdateGetters)
        {
            Stream stream;
            stream.setPosition(glm::vec3(1, 2, 3));
            stream.setLastPosition(glm::vec3(4, 5, 6));
            stream.setVelocity(glm::vec3(7, 8, 9));
            EXPECT_EQ(stream.getPosition(), glm::vec3(1, 2, 3));
            EXPECT_EQ(stream.getLastPosition(), glm::vec3(4, 5, 6));
            EXPECT_EQ(stream.getVelocity(), glm::vec3(7, 8, 9));
        }

        TEST(MWSoundSoundTest, moveToShouldRememberLastPositionAndDeriveVelocity)
        {
            Sound sound;
            sound.setPosition(glm::vec3(10, 20, 30));
            sound.moveTo(glm::vec3(11, 18, 30.5f), 0.5f);
            EXPECT_EQ(sound.getLastPosition(), glm::vec3(10, 20, 30));
            EXPECT_EQ(sound.getPosition(), glm::vec3(11, 18, 30.5f));
            EXPECT_EQ(sound.getVelocity(), glm::vec3(2, -4, 1));
        }

        TEST(MWSoundSoundTest, moveToSamePositionShouldStop)
        {
            Stream stream;
            stream.setPosition(glm::vec3(1, 2, 3));
            stream.setVelocity(glm::vec3(100, 0, 0));
            stream.moveTo(glm::vec3(1, 2, 3), 1.0f / 60.0f);
            EXPECT_EQ(stream.getVelocity(), glm::vec3(0.0f));
        }
    }
}
