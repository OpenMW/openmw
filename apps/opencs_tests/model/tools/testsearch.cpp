#include <apps/opencs/model/doc/messages.hpp>
#include <apps/opencs/model/tools/reportmodel.hpp>
#include <apps/opencs/model/tools/search.hpp>
#include <apps/opencs/model/world/columnimp.hpp>
#include <apps/opencs/model/world/commandmacro.hpp>
#include <apps/opencs/model/world/idtable.hpp>
#include <apps/opencs/model/world/idtree.hpp>
#include <apps/opencs/model/world/nestedcoladapterimp.hpp>
#include <apps/opencs/model/world/nestedinfocollection.hpp>
#include <apps/opencs/model/world/refidcollection.hpp>

#include <QUndoStack>

#include <components/esm3/loadgmst.hpp>

#include <gtest/gtest.h>

#include <iterator>
#include <sstream>

namespace CSMTools
{
    namespace
    {
        class SearchTest : public ::testing::TestWithParam<Search::Type>
        {
        protected:
            CSMWorld::NestedInfoCollection mInfos;
            CSMWorld::IdTree mModel{ &mInfos, &mInfos };
            const CSMWorld::UniversalId mId{ CSMWorld::UniversalId::Type_TopicInfo, "topic#info" };

            SearchTest()
            {
                using namespace CSMWorld;
                mInfos.addColumn(new StringIdColumn<Info>(true));
                mInfos.addColumn(new RecordStateColumn<Info>);
                mInfos.addColumn(new FixedRecordTypeColumn<Info>(UniversalId::Type_TopicInfo));
                mInfos.addColumn(new ResponseColumn<Info>);
                mInfos.addColumn(new NestedParentColumn<Info>(
                    Columns::ColumnId_InfoList, ColumnBase::Flag_Dialogue | ColumnBase::Flag_Dialogue_List));
                const int column = mInfos.getColumns() - 1;
                mInfos.addAdapter({ &mInfos.getColumn(column), new InfoListAdapter });
                mInfos.getNestableColumn(column)->addColumn(
                    new NestedChildColumn(Columns::ColumnId_ScriptText, ColumnBase::Display_ScriptLines));

                mInfos.addColumn(new NestedParentColumn<Info>(Columns::ColumnId_InfoCondition));
                const int conditions = mInfos.getColumns() - 1;
                mInfos.addAdapter({ &mInfos.getColumn(conditions), new InfoConditionAdapter });
                mInfos.getNestableColumn(conditions)
                    ->addColumn(
                        new NestedChildColumn(Columns::ColumnId_InfoCondFunc, ColumnBase::Display_InfoCondFunc));
                mInfos.getNestableColumn(conditions)
                    ->addColumn(new NestedChildColumn(Columns::ColumnId_InfoCondVar, ColumnBase::Display_InfoCondVar));
                mInfos.getNestableColumn(conditions)
                    ->addColumn(
                        new NestedChildColumn(Columns::ColumnId_InfoCondComp, ColumnBase::Display_InfoCondComp));
                mInfos.getNestableColumn(conditions)
                    ->addColumn(new NestedChildColumn(Columns::ColumnId_Value, ColumnBase::Display_Var));

                Info info;
                info.blank();
                info.mId = ESM::RefId::stringRefId(mId.getId());
                info.mTopicId = ESM::RefId::stringRefId("topic");
                info.mOriginalId = ESM::RefId::stringRefId("info");
                info.mResponse = "A response";
                info.mResultScript = "set SearchTarget to 1\nset SearchTarget to 2";
                mInfos.add(info);
            }

            Search makeSearch(const std::string& text = "SearchTarget", bool caseSensitive = true)
            {
                const auto type = GetParam();
                Search search = type == Search::Type_TextRegEx || type == Search::Type_IdRegEx
                    ? Search(type, caseSensitive, QRegularExpression(QString::fromStdString(text)))
                    : Search(type, caseSensitive, QString::fromStdString(text));
                search.configure(&mModel);
                return search;
            }

            CSMDoc::Messages::Collection searchRow(const Search& search)
            {
                CSMDoc::Messages messages(CSMDoc::Message::Severity_Info);
                search.searchRow(&mModel, 0, messages);
                return { messages.begin(), messages.end() };
            }

            QModelIndex scriptIndex()
            {
                const int column = mModel.findColumnIndex(CSMWorld::Columns::ColumnId_InfoList);
                return mModel.index(0, 0, mModel.index(0, column));
            }
        };

        TEST_P(SearchTest, finds_dialogue_script)
        {
            const auto messages = searchRow(makeSearch());
            ASSERT_EQ(messages.size(), 2);
            EXPECT_EQ(messages[0].mId, mId);
            EXPECT_EQ(messages[1].mId, mId);
            EXPECT_NE(messages[0].mMessage.find("<b>SearchTarget</b>"), std::string::npos);
            EXPECT_NE(messages[0].mHint, messages[1].mHint);
        }

        TEST_P(SearchTest, respects_case_sensitivity)
        {
            EXPECT_TRUE(searchRow(makeSearch("searchtarget")).empty());
            EXPECT_EQ(searchRow(makeSearch("searchtarget", false)).size(), 2);
        }

        TEST_P(SearchTest, handles_empty_script)
        {
            mModel.setData(scriptIndex(), QString());
            EXPECT_TRUE(searchRow(makeSearch()).empty());
        }

        TEST_P(SearchTest, identifies_script_field_and_nested_location)
        {
            const auto messages = searchRow(makeSearch());
            ASSERT_EQ(messages.size(), 2);
            const bool readOnly = GetParam() == Search::Type_Id || GetParam() == Search::Type_IdRegEx;
            const std::string prefix
                = (readOnly ? "r: " : "R: ") + std::to_string(CSMWorld::Columns::ColumnId_ScriptText);
            const std::string suffix = " " + std::to_string(CSMWorld::Columns::ColumnId_InfoList) + " 0 "
                + std::to_string(mModel.findColumnIndex(CSMWorld::Columns::ColumnId_InfoList));
            EXPECT_EQ(messages[0].mHint, prefix + " 4 12" + suffix);
            EXPECT_EQ(messages[1].mHint, prefix + " 26 12" + suffix);

            ReportModel report(true, false);
            report.add(messages[0]);
            EXPECT_EQ(report.data(report.index(0, 3)).toString(), "Script Text");
        }

        TEST_P(SearchTest, replaces_script_and_supports_undo_redo)
        {
            const auto search = makeSearch();
            const auto messages = searchRow(search);
            ASSERT_EQ(messages.size(), 2);
            QUndoStack undoStack;
            const std::string original = mInfos.getRecord(0).get().mResultScript;
            const auto state = mInfos.getRecord(0).mState;
            const bool readOnly = GetParam() == Search::Type_Id || GetParam() == Search::Type_IdRegEx;
            for (auto iter = messages.rbegin(); iter != messages.rend(); ++iter)
            {
                EXPECT_EQ(search.replace(undoStack, &mModel, mId, iter->mHint, "Replacement"), !readOnly);
            }
            EXPECT_EQ(mInfos.getRecord(0).get().mResultScript,
                readOnly ? original : "set Replacement to 1\nset Replacement to 2");
            EXPECT_EQ(mInfos.getRecord(0).get().mResponse, "A response");
            EXPECT_EQ(searchRow(search).size(), readOnly ? 2 : 0);
            EXPECT_EQ(undoStack.count(), readOnly ? 0 : 2);
            undoStack.undo();
            undoStack.undo();
            EXPECT_EQ(mInfos.getRecord(0).get().mResultScript, original);
            EXPECT_EQ(mInfos.getRecord(0).mState, state);
            undoStack.redo();
            undoStack.redo();
            EXPECT_EQ(mInfos.getRecord(0).get().mResultScript,
                readOnly ? original : "set Replacement to 1\nset Replacement to 2");
        }

        TEST_P(SearchTest, replaces_all_matches_in_a_single_macro)
        {
            const auto search = makeSearch();
            const auto messages = searchRow(search);
            ASSERT_EQ(messages.size(), 2);
            QUndoStack undoStack;
            const std::string original = mInfos.getRecord(0).get().mResultScript;
            const bool readOnly = GetParam() == Search::Type_Id || GetParam() == Search::Type_IdRegEx;
            {
                CSMWorld::CommandMacro commands(undoStack, "Replace All");
                for (auto iter = messages.rbegin(); iter != messages.rend(); ++iter)
                    search.replace(commands, &mModel, mId, iter->mHint, "Replacement");
            }
            EXPECT_EQ(mInfos.getRecord(0).get().mResultScript,
                readOnly ? original : "set Replacement to 1\nset Replacement to 2");
            EXPECT_EQ(undoStack.count(), readOnly ? 0 : 1);
            EXPECT_EQ(undoStack.undoText(), readOnly ? QString() : QString("Replace All"));
            undoStack.undo();
            EXPECT_EQ(mInfos.getRecord(0).get().mResultScript, original);
            undoStack.redo();
            EXPECT_EQ(mInfos.getRecord(0).get().mResultScript,
                readOnly ? original : "set Replacement to 1\nset Replacement to 2");
        }

        TEST_P(SearchTest, replaces_script_using_utf16_offsets)
        {
            const QModelIndex index = scriptIndex();
            const QString original = QString::fromUtf8("; \xc3\xa9\xf0\x9f\x98\x80\nset SearchTarget to 1");
            mModel.setData(index, original);
            const auto search = makeSearch();
            const auto messages = searchRow(search);
            ASSERT_EQ(messages.size(), 1);
            QUndoStack undoStack;
            search.replace(undoStack, &mModel, mId, messages[0].mHint, "Replaced");
            const bool readOnly = GetParam() == Search::Type_Id || GetParam() == Search::Type_IdRegEx;
            EXPECT_EQ(
                index.data().toString(), readOnly ? original : QString(original).replace("SearchTarget", "Replaced"));
            EXPECT_EQ(undoStack.count(), readOnly ? 0 : 1);

            if (!readOnly)
            {
                EXPECT_TRUE(undoStack.undoText().startsWith("Modify "));
            }

            undoStack.undo();
            EXPECT_EQ(index.data().toString(), original);
        }

        TEST_P(SearchTest, strips_carriage_returns_without_shifting_description)
        {
            mModel.setData(scriptIndex(), QString("set SearchTarget to 1\r\nset SearchTarget to 2"));
            const auto messages = searchRow(makeSearch());
            ASSERT_EQ(messages.size(), 2);
            for (const auto& message : messages)
            {
                EXPECT_EQ(message.mMessage.find('\r'), std::string::npos);
                EXPECT_NE(message.mMessage.find("<b>SearchTarget</b>"), std::string::npos);
            }
        }

        TEST_P(SearchTest, rejects_stale_script_match)
        {
            const auto search = makeSearch();
            const auto messages = searchRow(search);
            ASSERT_EQ(messages.size(), 2);
            const QModelIndex index = scriptIndex();
            const QString updated = "set SomethingElse to 1";
            ASSERT_TRUE(mModel.setData(index, updated));
            QUndoStack undoStack;
            EXPECT_FALSE(search.replace(undoStack, &mModel, mId, messages[0].mHint, "Replacement"));
            EXPECT_EQ(index.data().toString(), updated);
            EXPECT_EQ(undoStack.count(), 0);
        }

        TEST_P(SearchTest, preserves_top_level_search_and_replacement)
        {
            Search search(Search::Type_Text, true, QStringLiteral("response"));
            search.configure(&mModel);
            const auto messages = searchRow(search);
            ASSERT_EQ(messages.size(), 1);
            EXPECT_EQ(messages[0].mHint, "R: " + std::to_string(CSMWorld::Columns::ColumnId_Response) + " 2 8");
            QUndoStack undoStack;
            EXPECT_TRUE(search.replace(undoStack, &mModel, mId, messages[0].mHint, "reply"));
            EXPECT_FALSE(undoStack.undoText().isEmpty());
            EXPECT_EQ(mInfos.getRecord(0).get().mResponse, "A reply");
            undoStack.undo();
            EXPECT_EQ(mInfos.getRecord(0).get().mResponse, "A response");
        }

        TEST_P(SearchTest, distinguishes_nested_rows_and_filters_column_types)
        {
            auto info = mInfos.getRecord(0).get();
            ESM::DialogueCondition condition;
            condition.mFunction = ESM::DialogueCondition::Function_Global;
            condition.mComparison = ESM::DialogueCondition::Comp_Eq;
            condition.mVariable = "ConditionTarget";
            info.mSelects = { condition, condition };
            mInfos.add(info);

            Search search(Search::Type_Id, true, QStringLiteral("ConditionTarget"));
            search.configure(&mModel);
            const auto messages = searchRow(search);
            ASSERT_EQ(messages.size(), 2);
            EXPECT_NE(messages[0].mHint, messages[1].mHint);
            QUndoStack undoStack;
            EXPECT_FALSE(search.replace(undoStack, &mModel, mId, messages[1].mHint, "OtherTarget"));
            EXPECT_EQ(mInfos.getRecord(0).get().mSelects[0].mVariable, "ConditionTarget");
            EXPECT_EQ(mInfos.getRecord(0).get().mSelects[1].mVariable, "ConditionTarget");
            EXPECT_EQ(undoStack.count(), 0);
            undoStack.undo();
            EXPECT_EQ(mInfos.getRecord(0).get().mSelects[1].mVariable, "ConditionTarget");

            Search textSearch(Search::Type_Text, true, QStringLiteral("ConditionTarget"));
            textSearch.configure(&mModel);
            EXPECT_TRUE(searchRow(textSearch).empty());
        }

        TEST_P(SearchTest, preserves_record_state_search)
        {
            Search search(Search::Type_RecordState, false, static_cast<int>(mInfos.getRecord(0).mState));
            search.configure(&mModel);
            const auto messages = searchRow(search);
            ASSERT_EQ(messages.size(), 1);
            EXPECT_EQ(messages[0].mHint, "r: " + std::to_string(CSMWorld::Columns::ColumnId_Modification));
        }

        INSTANTIATE_TEST_SUITE_P(SearchModes, SearchTest,
            ::testing::Values(Search::Type_Text, Search::Type_TextRegEx, Search::Type_Id, Search::Type_IdRegEx));

        TEST(Search, does_not_replace_nested_id_field_in_mixed_record_types)
        {
            using namespace CSMWorld;
            IdCollection<ESM::MagicEffect> effects;
            RefIdCollection records(effects);
            records.appendBlankRecord(ESM::RefId::stringRefId("activator"), UniversalId::Type_Activator);
            records.appendBlankRecord(ESM::RefId::stringRefId("container"), UniversalId::Type_Container);
            IdTree model(&records, &records);
            const int column = model.findColumnIndex(Columns::ColumnId_ContainerContent);
            const QModelIndex parent = model.getModelIndex("container", column);
            ASSERT_GT(parent.row(), 0);
            ASSERT_FALSE(model.hasChildren(model.index(0, column)));
            model.addNestedRow(parent, 0);
            const QModelIndex item = model.index(0, 0, parent);
            ASSERT_TRUE(model.setData(item, QString("SearchTarget")));

            Search search(Search::Type_Id, true, QStringLiteral("SearchTarget"));
            search.configure(&model);
            CSMDoc::Messages messages(CSMDoc::Message::Severity_Info);
            search.searchRow(&model, parent.row(), messages);
            ASSERT_EQ(std::distance(messages.begin(), messages.end()), 1);
            const auto message = *messages.begin();
            QUndoStack undoStack;
            search.replace(undoStack, &model, message.mId, message.mHint, "Replacement");
            EXPECT_EQ(message.mHint[0], 'r');
            EXPECT_EQ(item.data().toString(), "SearchTarget");
            EXPECT_EQ(undoStack.count(), 0);
            undoStack.undo();
            EXPECT_EQ(item.data().toString(), "SearchTarget");

            const int blocked = model.findColumnIndex(Columns::ColumnId_Blocked);
            ASSERT_TRUE(model.setData(model.index(parent.row(), blocked), true));
            CSMDoc::Messages blockedMessages(CSMDoc::Message::Severity_Info);
            search.searchRow(&model, parent.row(), blockedMessages);
            ASSERT_EQ(std::distance(blockedMessages.begin(), blockedMessages.end()), 1);
            const auto blockedMessage = *blockedMessages.begin();
            EXPECT_EQ(blockedMessage.mHint[0], 'r');
            EXPECT_EQ(blockedMessage.mHint, message.mHint);
            EXPECT_FALSE(search.replace(undoStack, &model, blockedMessage.mId, blockedMessage.mHint, "Replacement"));
            EXPECT_EQ(item.data().toString(), "SearchTarget");
        }

        TEST(Search, identifies_item_in_levelled_lists_with_duplicate_parent_column_ids)
        {
            using namespace CSMWorld;
            IdCollection<ESM::MagicEffect> effects;
            RefIdCollection records(effects);
            records.appendBlankRecord(ESM::RefId::stringRefId("creature_list"), UniversalId::Type_CreatureLevelledList);
            records.appendBlankRecord(ESM::RefId::stringRefId("item_list"), UniversalId::Type_ItemLevelledList);
            IdTree model(&records, &records);

            const int creatureColumn = model.findColumnIndex(Columns::ColumnId_LevelledList);
            const int itemColumn = creatureColumn + 1;
            ASSERT_EQ(model.getColumnId(itemColumn), Columns::ColumnId_LevelledList);
            const QModelIndex creatureParent = model.getModelIndex("creature_list", creatureColumn);
            const QModelIndex itemParent = model.getModelIndex("item_list", itemColumn);
            ASSERT_TRUE(model.hasChildren(creatureParent));
            ASSERT_TRUE(model.hasChildren(itemParent));
            ASSERT_FALSE(model.hasChildren(model.getModelIndex("item_list", creatureColumn)));
            model.addNestedRow(creatureParent, 0);
            model.addNestedRow(itemParent, 0);
            const QModelIndex creature = model.index(0, 0, creatureParent);
            const QModelIndex item = model.index(0, 0, itemParent);
            ASSERT_TRUE(model.setData(creature, QString("SearchTarget")));
            ASSERT_TRUE(model.setData(item, QString("SearchTarget")));

            Search search(Search::Type_Id, true, QStringLiteral("SearchTarget"));
            search.configure(&model);
            CSMDoc::Messages messages(CSMDoc::Message::Severity_Info);
            search.searchRow(&model, itemParent.row(), messages);
            ASSERT_EQ(std::distance(messages.begin(), messages.end()), 1);
            const auto message = *messages.begin();
            EXPECT_EQ(message.mId, UniversalId(UniversalId::Type_ItemLevelledList, "item_list"));
            EXPECT_EQ(message.mHint,
                "r: " + std::to_string(Columns::ColumnId_LevelledItemId) + " 0 12 "
                    + std::to_string(Columns::ColumnId_LevelledList) + " 0 " + std::to_string(itemColumn));

            QUndoStack undoStack;
            EXPECT_FALSE(search.replace(undoStack, &model, message.mId, message.mHint, "Replacement"));
            EXPECT_EQ(item.data().toString(), "SearchTarget");
            EXPECT_EQ(creature.data().toString(), "SearchTarget");
            EXPECT_EQ(undoStack.count(), 0);
            undoStack.undo();
            EXPECT_EQ(item.data().toString(), "SearchTarget");
            undoStack.redo();
            EXPECT_EQ(item.data().toString(), "SearchTarget");
        }

        TEST(Search, searches_and_replaces_only_string_gmst_values)
        {
            using namespace CSMWorld;
            IdCollection<ESM::GameSetting> settings;
            settings.addColumn(new StringIdColumn<ESM::GameSetting>);
            settings.addColumn(new RecordStateColumn<ESM::GameSetting>);
            settings.addColumn(new FixedRecordTypeColumn<ESM::GameSetting>(UniversalId::Type_Gmst));
            settings.addColumn(new VarTypeColumn<ESM::GameSetting>(ColumnBase::Display_GmstVarType));
            settings.addColumn(new VarValueColumn<ESM::GameSetting>);

            ESM::GameSetting setting;
            setting.blank();
            setting.mId = ESM::RefId::stringRefId("sString");
            setting.mValue.setType(ESM::VT_String);
            setting.mValue.setString("SearchTarget");
            settings.add(setting);
            setting.mId = ESM::RefId::stringRefId("iInteger");
            setting.mValue.setType(ESM::VT_Int);
            setting.mValue.setInteger(42);
            settings.add(setting);
            setting.mId = ESM::RefId::stringRefId("fFloat");
            setting.mValue.setType(ESM::VT_Float);
            setting.mValue.setFloat(42.0f);
            settings.add(setting);

            IdTable model(&settings);
            const auto searchRow = [&model](const Search& search, int row) {
                CSMDoc::Messages messages(CSMDoc::Message::Severity_Info);
                search.searchRow(&model, row, messages);
                return CSMDoc::Messages::Collection(messages.begin(), messages.end());
            };

            for (const Search::Type type : { Search::Type_Text, Search::Type_TextRegEx })
            {
                Search search = type == Search::Type_TextRegEx ? Search(type, true, QRegularExpression("SearchTarget"))
                                                               : Search(type, true, QStringLiteral("SearchTarget"));
                search.configure(&model);
                const auto messages = searchRow(search, 0);
                ASSERT_EQ(messages.size(), 1);
                EXPECT_EQ(messages[0].mId, UniversalId(UniversalId::Type_Gmst, "sString"));
                EXPECT_EQ(messages[0].mHint, "R: " + std::to_string(Columns::ColumnId_Value) + " 0 12");
                EXPECT_TRUE(searchRow(search, 1).empty());
                EXPECT_TRUE(searchRow(search, 2).empty());
            }

            for (const Search::Type type : { Search::Type_Text, Search::Type_TextRegEx })
            {
                Search search = type == Search::Type_TextRegEx ? Search(type, true, QRegularExpression("^42"))
                                                               : Search(type, true, QStringLiteral("42"));
                search.configure(&model);
                EXPECT_TRUE(searchRow(search, 1).empty());
                EXPECT_TRUE(searchRow(search, 2).empty());
            }

            Search search(Search::Type_Text, true, QStringLiteral("SearchTarget"));
            search.configure(&model);
            const auto messages = searchRow(search, 0);
            ASSERT_EQ(messages.size(), 1);
            QUndoStack undoStack;
            search.replace(undoStack, &model, messages[0].mId, messages[0].mHint, "Replacement");
            EXPECT_EQ(settings.getRecord(0).get().mValue.getString(), "Replacement");
            undoStack.undo();
            EXPECT_EQ(settings.getRecord(0).get().mValue.getString(), "SearchTarget");

            Search idSearch(Search::Type_Id, true, QStringLiteral("SearchTarget"));
            idSearch.configure(&model);
            EXPECT_TRUE(searchRow(idSearch, 0).empty());
        }

        TEST(Search, skips_unavailable_nested_tables)
        {
            CSMWorld::IdCollection<ESM::MagicEffect> effects;
            CSMWorld::RefIdCollection records(effects);
            records.appendBlankRecord(ESM::RefId::stringRefId("static"), CSMWorld::UniversalId::Type_Static);
            CSMWorld::IdTree model(&records, &records);
            Search search(Search::Type_TextRegEx, true, QRegularExpression("^"));
            search.configure(&model);
            CSMDoc::Messages messages(CSMDoc::Message::Severity_Info);
            search.searchRow(&model, 0, messages);
            ASSERT_NE(messages.begin(), messages.end());
            for (const auto& message : messages)
            {
                std::istringstream stream(message.mHint);
                char type, separator;
                int columnId;
                ASSERT_TRUE(static_cast<bool>(stream >> type >> separator >> columnId));
                const int column = model.findColumnIndex(static_cast<CSMWorld::Columns::ColumnId>(columnId));
                EXPECT_NE(model.headerData(column, Qt::Horizontal, CSMWorld::ColumnBase::Role_Display).toInt(),
                    CSMWorld::ColumnBase::Display_NestedHeader);
            }
        }
    }
}
