#include "importer.hpp"

#include <iomanip>
#include <memory>
#include <sstream>

#include <osg/ImageUtils>
#include <osgDB/ReadFile>

#include <components/debug/debuglog.hpp>

#include <components/esm/defs.hpp>
#include <components/esm3/esmwriter.hpp>

#include <components/esm3/player.hpp>

#include <components/esm3/cellid.hpp>
#include <components/esm3/loadalch.hpp>
#include <components/esm3/loadarmo.hpp>
#include <components/esm3/loadclot.hpp>
#include <components/esm3/loadench.hpp>
#include <components/esm3/loadlevlist.hpp>
#include <components/esm3/loadspel.hpp>
#include <components/esm3/loadweap.hpp>

#include <components/misc/constants.hpp>

#include <components/toutf8/toutf8.hpp>

#include "importercontext.hpp"

#include "converter.hpp"

namespace
{
    constexpr size_t fileProgress = 1000;

    void writeScreenshot(const ESM::Header& fileHeader, ESM::SavedGame& out)
    {
        if (fileHeader.mSCRS.size() != 128 * 128 * 4)
        {
            Log(Debug::Error) << "Error: unexpected screenshot size ";
            return;
        }

        osg::ref_ptr<osg::Image> image(new osg::Image);
        image->allocateImage(128, 128, 1, GL_RGB, GL_UNSIGNED_BYTE);

        // need to convert pixel format from BGRA to RGB as the jpg readerwriter doesn't support it otherwise
        auto it = fileHeader.mSCRS.begin();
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
        {
            Log(Debug::Error) << "Error: can't write screenshot: no jpg readerwriter found";
            return;
        }

        osgDB::ReaderWriter::WriteResult result = readerwriter->writeImage(*image, ostream);
        if (!result.success())
        {
            Log(Debug::Error) << "Error: can't write screenshot: " << result.message() << " code " << result.status();
            return;
        }

        std::string data = ostream.str();
        out.mScreenshot = std::vector<char>(data.begin(), data.end());
    }

}

namespace MWESSImport
{
    ESM::SavedGame Importer::getProfile(ESM::ESMReader& esm)
    {
        const ESM::Header& header = esm.getHeader();
        ESM::SavedGame profile;
        profile.mPlayerName = header.mGameData.mPlayerName.toString();
        profile.mPlayerLevel = 0;
        profile.mPlayerClassName = "";
        profile.mPlayerCellName = header.mGameData.mCurrentCell.toStringView();
        profile.mTimePlayed = 0;
        profile.mDescription = esm.getDesc();
        for (const auto& master : header.mMaster)
        {
            profile.mContentFiles.push_back(master.name);
        }
        profile.mCurrentDay = 0; // Does this exist somewhere?
        profile.mCurrentHealth = header.mGameData.mCurrentHealth;
        profile.mMaximumHealth = header.mGameData.mMaximumHealth;

        float gameHour = 0.f;
        int day = 0, month = 0, year = 0;

        bool isDeleted = false;

        // Read for remaining profile data
        while (esm.hasMoreRecs())
        {
            ESM::NAME n = esm.getRecName();
            esm.getRecHeader();
            if (profile.mPlayerLevel == 0 && n.toInt() == ESM::REC_NPC_)
            {
                ESM::NPC npc;
                npc.load(esm, isDeleted);
                if (npc.mId == "player")
                {
                    profile.mPlayerLevel = npc.mNpdt.mLevel;
                    profile.mPlayerClassId = npc.mClass;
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
            else if (profile.mPlayerClassName.empty() && n.toInt() == ESM::REC_CLAS)
            {
                ESM::Class classRecord;
                classRecord.load(esm, isDeleted);
                if (classRecord.mId == "NEWCLASSID_CHARGEN")
                    profile.mPlayerClassName = classRecord.mName;
            }
            else
                esm.skipRecord();
        }
        profile.mInGameTime = ESM::EpochTimeStamp(gameHour, day, month, year);
        writeScreenshot(header, profile);

        return profile;
    }

    std::unique_ptr<std::istream> Importer::run(ESM::ESMReader& esm, Loading::Listener& listener)
    {
        listener.setProgressRange(fileProgress);
        listener.setLabel("#{OMWEngine:ImportReadInProgress}");

        Context context;

        const ESM::Header& header = esm.getHeader();
        context.mPlayerCellName = header.mGameData.mCurrentCell.toString();
        context.mLoadingListener = &listener;

        const unsigned int recREFR = ESM::fourCC("REFR");
        const unsigned int recPCDT = ESM::fourCC("PCDT");
        const unsigned int recFMAP = ESM::fourCC("FMAP");
        const unsigned int recKLST = ESM::fourCC("KLST");
        const unsigned int recSTLN = ESM::fourCC("STLN");
        const unsigned int recGAME = ESM::fourCC("GAME");
        const unsigned int recJOUR = ESM::fourCC("JOUR");
        const unsigned int recSPLM = ESM::fourCC("SPLM");

        std::map<unsigned int, std::unique_ptr<Converter>> converters;
        converters[ESM::REC_GLOB] = std::make_unique<ConvertGlobal>();
        converters[ESM::REC_BOOK] = std::make_unique<ConvertBook>();
        converters[ESM::REC_NPC_] = std::make_unique<ConvertNPC>();
        converters[ESM::REC_CREA] = std::make_unique<ConvertCREA>();
        converters[ESM::REC_NPCC] = std::make_unique<ConvertNPCC>();
        converters[ESM::REC_CREC] = std::make_unique<ConvertCREC>();
        converters[recREFR] = std::make_unique<ConvertREFR>();
        converters[recPCDT] = std::make_unique<ConvertPCDT>();
        converters[recFMAP] = std::make_unique<ConvertFMAP>();
        converters[recKLST] = std::make_unique<ConvertKLST>();
        converters[recSTLN] = std::make_unique<ConvertSTLN>();
        converters[recGAME] = std::make_unique<ConvertGAME>();
        converters[ESM::REC_CELL] = std::make_unique<ConvertCell>();
        converters[ESM::REC_ALCH] = std::make_unique<DefaultConverter<ESM::Potion>>();
        converters[ESM::REC_CLAS] = std::make_unique<ConvertClass>();
        converters[ESM::REC_SPEL] = std::make_unique<DefaultConverter<ESM::Spell>>();
        converters[ESM::REC_ARMO] = std::make_unique<DefaultConverter<ESM::Armor>>();
        converters[ESM::REC_WEAP] = std::make_unique<DefaultConverter<ESM::Weapon>>();
        converters[ESM::REC_CLOT] = std::make_unique<DefaultConverter<ESM::Clothing>>();
        converters[ESM::REC_ENCH] = std::make_unique<DefaultConverter<ESM::Enchantment>>();
        converters[ESM::REC_WEAP] = std::make_unique<DefaultConverter<ESM::Weapon>>();
        converters[ESM::REC_LEVC] = std::make_unique<DefaultConverter<ESM::CreatureLevList>>();
        converters[ESM::REC_LEVI] = std::make_unique<DefaultConverter<ESM::ItemLevList>>();
        converters[ESM::REC_CNTC] = std::make_unique<ConvertCNTC>();
        converters[ESM::REC_FACT] = std::make_unique<ConvertFACT>();
        converters[ESM::REC_INFO] = std::make_unique<ConvertINFO>();
        converters[ESM::REC_DIAL] = std::make_unique<ConvertDIAL>();
        converters[ESM::REC_QUES] = std::make_unique<ConvertQUES>();
        converters[recJOUR] = std::make_unique<ConvertJOUR>();
        converters[ESM::REC_SCPT] = std::make_unique<ConvertSCPT>();
        converters[ESM::REC_PROJ] = std::make_unique<ConvertPROJ>();
        converters[recSPLM] = std::make_unique<ConvertSPLM>();

        // TODO:
        // - REGN (weather in certain regions?)
        // - VFXM
        // - SPLM (active spell effects)

        std::set<unsigned int> unknownRecords;

        for (const auto& converter : converters)
        {
            converter.second->setContext(context);
        }

        while (esm.hasMoreRecs())
        {
            ESM::NAME n = esm.getRecName();
            esm.getRecHeader();

            auto it = converters.find(n.toInt());
            if (it != converters.end())
            {
                it->second->read(esm);
            }
            else
            {
                if (unknownRecords.insert(n.toInt()).second)
                {
                    Log(Debug::Error) << "Error: unknown record " << n.toString() << " (0x" << std::hex
                                      << esm.getFileOffset() << std::dec << ")";
                }

                esm.skipRecord();
            }
            listener.setProgress(fileProgress * esm.getFileOffset() / esm.getFileSize());
        }

        ESM::ESMWriter writer;
        listener.setLabel("#{OMWEngine:ImportConvertInProgress}");
        listener.setProgressRange(converters.size() + context.mNumCells + 8);

        writer.setFormatVersion(ESM::CurrentSaveGameFormatVersion);

        auto stream = std::make_unique<std::stringstream>(std::ios::in | std::ios::out | std::ios::binary);
        // all unused
        writer.setVersion(0);
        writer.setType(0);
        writer.setAuthor("");
        writer.setDescription("");
        writer.setRecordCount(0);

        for (const auto& master : header.mMaster)
            writer.addMaster(master.name, 0); // not using the size information anyway -> use value of 0

        writer.save(*stream);
        listener.increaseProgress();

        ESM::SavedGame profile;
        for (const auto& master : header.mMaster)
        {
            profile.mContentFiles.push_back(master.name);
        }
        profile.mDescription = esm.getDesc();
        profile.mInGameTime.mDay = context.mDay;
        profile.mInGameTime.mGameHour = context.mHour;
        profile.mInGameTime.mMonth = context.mMonth;
        profile.mInGameTime.mYear = context.mYear;
        profile.mTimePlayed = 0;
        profile.mPlayerCellName = context.mPlayerCellName;
        if (context.mPlayerBase.mClass == "NEWCLASSID_CHARGEN")
            profile.mPlayerClassName = context.mCustomPlayerClassName;
        else
            profile.mPlayerClassId = context.mPlayerBase.mClass;
        profile.mPlayerLevel = context.mPlayerBase.mNpdt.mLevel;
        profile.mPlayerName = header.mGameData.mPlayerName.toString();

        writeScreenshot(header, profile);
        listener.increaseProgress();

        writer.startRecord(ESM::REC_SAVE);
        profile.save(writer);
        writer.endRecord(ESM::REC_SAVE);
        listener.increaseProgress();

        writer.startRecord(ESM::REC_DIAS);
        context.mDialogueState.save(writer);
        writer.endRecord(ESM::REC_DIAS);
        listener.increaseProgress();

        writer.startRecord(ESM::REC_LUAM);
        writer.writeHNT<double>("LUAW", 0);
        writer.writeFormId(context.mNextRefNum, true);
        writer.endRecord(ESM::REC_LUAM);
        listener.increaseProgress();

        // Writing order should be Dynamic Store -> Cells -> Player,
        // so that references to dynamic records can be recognized when loading
        for (const auto& [_, converter] : converters)
        {
            if (converter->getStage() != 0)
                continue;
            converter->write(writer);
            listener.increaseProgress();
        }

        writer.startRecord(ESM::REC_NPC_);
        context.mPlayerBase.mId = ESM::RefId::stringRefId("Player");
        context.mPlayerBase.save(writer);
        writer.endRecord(ESM::REC_NPC_);
        listener.increaseProgress();

        for (const auto& [_, converter] : converters)
        {
            if (converter->getStage() != 1)
                continue;
            converter->write(writer);
            listener.increaseProgress();
        }

        writer.startRecord(ESM::REC_PLAY);
        ESM::CellId cellId = ESM::CellId::extractFromRefId(context.mPlayer.mCellId);
        int cellX = static_cast<int>(std::floor(context.mPlayer.mObject.mPosition.pos[0] / Constants::CellSizeInUnits));
        int cellY = static_cast<int>(std::floor(context.mPlayer.mObject.mPosition.pos[1] / Constants::CellSizeInUnits));

        context.mPlayer.mCellId = ESM::Cell::generateIdForCell(cellId.mPaged, cellId.mWorldspace, cellX, cellY);
        context.mPlayer.save(writer);
        writer.endRecord(ESM::REC_PLAY);
        listener.increaseProgress();

        // Stage 2 requires cell references to be written / actors IDs assigned
        for (const auto& [_, converter] : converters)
        {
            if (converter->getStage() != 2)
                continue;
            converter->write(writer);
            listener.increaseProgress();
        }

        writer.startRecord(ESM::REC_INPU);
        context.mControlsState.save(writer);
        writer.endRecord(ESM::REC_INPU);
        listener.increaseProgress();

        writer.close();

        stream->seekg(0);
        return stream;
    }

}
