#include "savedgame.hpp"

#include "esmreader.hpp"
#include "esmwriter.hpp"

#include <components/esm3/loadclas.hpp>
#include <components/esm3/loadglob.hpp>
#include <components/esm3/loadnpc.hpp>

#include <components/misc/algorithm.hpp>
#include <components/misc/concepts.hpp>

#include <osgDB/Registry>

namespace ESM
{
    template <Misc::SameAsWithoutCvref<EpochTimeStamp> T>
    void decompose(T&& v, const auto& f)
    {
        f(v.mGameHour, v.mDay, v.mMonth, v.mYear);
    }

    void SavedGame::load(ESMReader& esm)
    {
        mPlayerName = esm.getHNString("PLNA");
        esm.getHNOT(mPlayerLevel, "PLLE");

        mPlayerClassId = esm.getHNORefId("PLCL");
        mPlayerClassName = esm.getHNOString("PLCN");

        if (esm.getFormatVersion() <= ESM::MaxSavedGameCellNameAsRefIdFormatVersion)
            mPlayerCellName = esm.getHNRefId("PLCE").toString();
        else
            mPlayerCellName = esm.getHNString("PLCE");
        esm.getNamedComposite("TSTM", mInGameTime);
        esm.getHNT(mTimePlayed, "TIME");
        mDescription = esm.getHNString("DESC");

        while (esm.isNextSub("DEPE"))
            mContentFiles.push_back(esm.getHString());

        esm.getSubNameIs("SCRN");
        esm.getSubHeader();
        mScreenshot.resize(esm.getSubSize());
        esm.getExact(mScreenshot.data(), mScreenshot.size());

        esm.getHNOT(mCurrentDay, "CDAY");
        esm.getHNOT(mCurrentHealth, "CHLT");
        esm.getHNOT(mMaximumHealth, "MHLT");
    }

    void SavedGame::loadEss(ESMReader& esm)
    {
        const ESM::Header& header = esm.getHeader();
        mPlayerName = header.mGameData.mPlayerName.toString();
        mPlayerLevel = 0;
        mPlayerClassName = "";
        mPlayerCellName = header.mGameData.mCurrentCell.toStringView();
        mTimePlayed = 0;
        mDescription = esm.getDesc();
        for (const auto& master : header.mMaster)
        {
            mContentFiles.push_back(master.name);
        }
        mCurrentDay = 0; // Does this exist somewhere?
        mCurrentHealth = header.mGameData.mCurrentHealth;
        mMaximumHealth = header.mGameData.mMaximumHealth;

        float gameHour = 0.f;
        int day = 0, month = 0, year = 0;

        bool isDeleted = false;

        // Search for missing profile data
        while (esm.hasMoreRecs())
        {
            ESM::NAME n = esm.getRecName();
            esm.getRecHeader();
            if (mPlayerLevel == 0 && n.toInt() == ESM::REC_NPC_)
            {
                ESM::NPC npc;
                npc.load(esm, isDeleted);
                if (npc.mId == "player")
                {
                    mPlayerLevel = npc.mNpdt.mLevel;
                    mPlayerClassId = npc.mClass;
                }
            }
            else if (n.toInt() == ESM::REC_GLOB)
            {
                ESM::Global global;
                global.load(esm, isDeleted);
                if (global.mId == "gamehour")
                    gameHour = global.mValue.getFloat();
                else if (global.mId == "day")
                    day = global.mValue.getInteger();
                else if (global.mId == "month")
                    month = global.mValue.getInteger();
                else if (global.mId == "year")
                    year = global.mValue.getInteger();
            }
            else if (mPlayerClassName.empty() && n.toInt() == ESM::REC_CLAS)
            {
                ESM::Class classRecord;
                classRecord.load(esm, isDeleted);
                if (classRecord.mId == "NEWCLASSID_CHARGEN")
                    mPlayerClassName = classRecord.mName;
            }
            else
                esm.skipRecord();
        }
        mInGameTime = ESM::EpochTimeStamp(gameHour, day, month, year);

        // Load screenshot information
        if (header.mSCRS.size() != 128 * 128 * 4)
            return;

        osg::ref_ptr<osg::Image> image(new osg::Image);
        image->allocateImage(128, 128, 1, GL_RGB, GL_UNSIGNED_BYTE);

        // need to convert pixel format from BGRA to RGB as the jpg readerwriter doesn't support it otherwise
        auto it = header.mSCRS.begin();
        for (int y = 0; y < 128; ++y)
        {
            for (int x = 0; x < 128; ++x)
            {
                assert(image->data(x, y));
                *(image->data(x, y) + 2) = *it++;
                *(image->data(x, y) + 1) = *it++;
                *image->data(x, y) = *it++;
                ++it; // skip alpha
            }
        }

        image->flipVertical();

        std::stringstream ostream;

        osgDB::ReaderWriter* readerwriter = osgDB::Registry::instance()->getReaderWriterForExtension("jpg");
        if (!readerwriter)
            return;

        osgDB::ReaderWriter::WriteResult result = readerwriter->writeImage(*image, ostream);
        if (!result.success())
            return;

        std::string data = ostream.str();
        mScreenshot = std::vector<char>(data.begin(), data.end());
    }

    void SavedGame::save(ESMWriter& esm) const
    {
        esm.writeHNString("PLNA", mPlayerName);
        esm.writeHNT("PLLE", mPlayerLevel);

        if (!mPlayerClassId.empty())
            esm.writeHNRefId("PLCL", mPlayerClassId);
        else
            esm.writeHNString("PLCN", mPlayerClassName);

        esm.writeHNString("PLCE", mPlayerCellName);
        esm.writeNamedComposite("TSTM", mInGameTime);
        esm.writeHNT("TIME", mTimePlayed);
        esm.writeHNString("DESC", mDescription);

        for (const std::string& dependency : mContentFiles)
            esm.writeHNString("DEPE", dependency);

        esm.startSubRecord("SCRN");
        esm.write(mScreenshot.data(), mScreenshot.size());
        esm.endRecord("SCRN");

        esm.writeHNT("CDAY", mCurrentDay);
        esm.writeHNT("CHLT", mCurrentHealth);
        esm.writeHNT("MHLT", mMaximumHealth);
    }

    std::vector<std::string_view> SavedGame::getMissingContentFiles(
        const std::vector<std::string>& allContentFiles) const
    {
        std::vector<std::string_view> missingFiles;
        for (const std::string& contentFile : mContentFiles)
        {
            auto it = std::find_if(allContentFiles.begin(), allContentFiles.end(),
                [&](const std::string& file) { return Misc::StringUtils::ciEqual(file, contentFile); });
            if (it == allContentFiles.end())
            {
                missingFiles.emplace_back(contentFile);
            }
        }

        return missingFiles;
    }
}
