#include <components/resource/fgfilemanager.hpp>
#include <components/testing/util.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "../fg/writer.hpp"

namespace
{
    using namespace Resource;

    std::string makeCtl()
    {
        Fg::Writer w;
        w.mData.append("FRCTL001");
        w.write<std::uint32_t>(0);
        w.write<std::uint32_t>(0);
        for (std::uint32_t numModes : { 1, 0, 0, 0 })
            w.write(numModes);
        for (int i = 0; i < 4; ++i)
            w.write<std::uint32_t>(0);
        w.write(2.f);
        w.write(3.f);
        for (int i = 0; i < 5 * 6 - 2; ++i)
            w.write(0.f);
        return w.mData;
    }

    struct ResourceFgFileManagerTest : public ::testing::Test
    {
        TestingOpenMW::VFSTestFile mCtl{ makeCtl() };
        TestingOpenMW::VFSTestFile mBroken{ "FRCTL002" };
        std::unique_ptr<VFS::Manager> mVfs = TestingOpenMW::createTestVFS({
            { VFS::Path::NormalizedView("facegen/si.ctl"), &mCtl },
            { VFS::Path::NormalizedView("facegen/broken.ctl"), &mBroken },
        });
        FgFileManager mManager{ mVfs.get(), 0 };
    };

    TEST_F(ResourceFgFileManagerTest, should_read_the_file_named_after_the_path)
    {
        const std::shared_ptr<const Fg::Ctl> ctl = mManager.getCtl(VFS::Path::NormalizedView("facegen/si.nif"));
        ASSERT_NE(ctl, nullptr);
        const Fg::Ctl::OffsetLinearControl& age = ctl->mRaceGroups[Fg::Ctl::RaceGroup_All].mAgeShape;
        EXPECT_EQ(age.mCoefficients, (std::vector<float>{ 2.f }));
        EXPECT_EQ(age.mOffset, 3.f);
    }

    TEST_F(ResourceFgFileManagerTest, should_return_the_cached_file_while_it_is_held)
    {
        const std::shared_ptr<const Fg::Ctl> first = mManager.getCtl(VFS::Path::NormalizedView("facegen/si.ctl"));
        EXPECT_EQ(mManager.getCtl(VFS::Path::NormalizedView("facegen/si.ctl")), first);
    }

    TEST_F(ResourceFgFileManagerTest, should_return_nullptr_for_a_missing_file)
    {
        EXPECT_EQ(mManager.getCtl(VFS::Path::NormalizedView("facegen/missing.ctl")), nullptr);
        EXPECT_EQ(mManager.getEgm(VFS::Path::NormalizedView("meshes/missing.nif")), nullptr);
    }

    TEST_F(ResourceFgFileManagerTest, should_return_nullptr_for_an_unreadable_file)
    {
        EXPECT_EQ(mManager.getCtl(VFS::Path::NormalizedView("facegen/broken.ctl")), nullptr);
        EXPECT_EQ(mManager.getCtl(VFS::Path::NormalizedView("facegen/broken.ctl")), nullptr);
    }
}
