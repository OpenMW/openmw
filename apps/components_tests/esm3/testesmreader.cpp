#include <components/esm3/esmreader.hpp>
#include <components/esm3/esmwriter.hpp>

#include <gtest/gtest.h>

#include <sstream>
#include <string>

namespace ESM
{
    namespace
    {
        TEST(Esm3ReaderTest, getStringViewShouldReadStringEndingAtEndOfFile)
        {
            const std::string data(200 * 1024, 'a');
            ESMReader reader;
            reader.openRaw(std::make_unique<std::stringstream>(data), "stream");

            EXPECT_EQ(reader.getStringView(data.size()), data);
        }

        TEST(Esm3ReaderTest, getStringViewShouldRaiseOnTooLargeStrings)
        {
            const std::string data(200 * 1024, 'a');
            ESMReader reader;
            reader.openRaw(std::make_unique<std::stringstream>(data), "stream");

            EXPECT_THROW(reader.getStringView(data.size() + 1), std::runtime_error);
        }

        TEST(Esm3ReaderTest, getRecNameShouldBacktrackAfterOverlappingSubrecord)
        {
            /* As stated in https://gitlab.com/OpenMW/openmw/-/work_items/6025:
             * Subrecords that go out of bounds of the record due to an
             * improperly set size effectively cause UB in OpenMW but are
             * handled "correctly" in Morrowind and TESCS, as the full record
             * size is still respected by its ESM reader when it goes to the
             * beginning of the next record. However, both Morrowind and OpenMW
             * use the full subrecord size to determine its contents.
             */
            constexpr std::string_view text = "ABNEXT";
            constexpr std::uint32_t subrecordHeaderSize = sizeof(std::uint32_t);
            constexpr std::uint32_t overlapSize = 4;
            constexpr std::uint32_t recordSize
                = NAME::sCapacity + subrecordHeaderSize + static_cast<std::uint32_t>(text.size()) - overlapSize;
            constexpr std::uint32_t followingRecordSize = 0;
            constexpr std::uint32_t followingRecordUnusedHeader = 0;
            constexpr std::uint32_t followingRecordFlags = 0;

            auto stream = std::make_unique<std::stringstream>();
            ESMWriter writer;
            writer.save(*stream);
            writer.writeName("BOOK");
            writer.writeT(recordSize);
            writer.writeT(followingRecordUnusedHeader);
            writer.writeT(followingRecordFlags);
            writer.writeName("TEXT");
            writer.writeT<uint32_t>(static_cast<std::uint32_t>(text.size()));
            writer.write(text.data(), text.size());
            writer.writeT(followingRecordSize);
            writer.writeT(followingRecordUnusedHeader);
            writer.writeT(followingRecordFlags);

            ESMReader reader;
            reader.openRaw(std::move(stream), "stream");

            EXPECT_EQ(reader.getRecName(), "TES3");
            reader.getRecHeader();
            reader.skipRecord();

            EXPECT_EQ(reader.getRecName(), "BOOK");
            reader.getRecHeader();
            reader.getSubName();
            EXPECT_EQ(reader.retSubName(), "TEXT");
            reader.getSubHeader();
            EXPECT_EQ(reader.getSubSize(), 6);

            EXPECT_EQ(reader.getStringView(reader.getSubSize()), "ABNEXT");
            EXPECT_EQ(reader.getRecName(), "NEXT");
            reader.getRecHeader();
        }

        TEST(Esm3ReaderTest, getRecNameShouldRejectUnreadSubrecordData)
        {
            constexpr std::string_view data = "DATA";
            constexpr std::string_view unreadTail = "TAIL";
            constexpr std::uint32_t recordSize = NAME::sCapacity + sizeof(std::uint32_t)
                + static_cast<std::uint32_t>(data.size()) + static_cast<std::uint32_t>(unreadTail.size());
            constexpr std::uint32_t recordUnusedHeader = 0;
            constexpr std::uint32_t recordFlags = 0;

            auto stream = std::make_unique<std::stringstream>();
            ESMWriter writer;
            writer.save(*stream);
            writer.writeName("BOOK");
            writer.writeT(recordSize);
            writer.writeT(recordUnusedHeader);
            writer.writeT(recordFlags);
            writer.writeName("TEXT");
            writer.writeT<uint32_t>(static_cast<std::uint32_t>(data.size()));
            writer.write(data.data(), data.size());
            writer.write(unreadTail.data(), unreadTail.size());

            ESMReader reader;
            reader.openRaw(std::move(stream), "stream");

            EXPECT_EQ(reader.getRecName(), "TES3");
            reader.getRecHeader();
            reader.skipRecord();

            EXPECT_EQ(reader.getRecName(), "BOOK");
            reader.getRecHeader();
            reader.getSubName();
            reader.getSubHeader();

            EXPECT_THROW(reader.getRecName(), std::runtime_error);
        }

    }
}
