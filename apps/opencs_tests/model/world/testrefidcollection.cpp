#include "apps/opencs/model/world/columns.hpp"
#include "apps/opencs/model/world/idcollection.hpp"
#include "apps/opencs/model/world/refidcollection.hpp"

#include "components/esm3/loadmgef.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

namespace CSMWorld
{
    namespace
    {
        struct RefIdCollectionColumnsTest : public ::testing::Test
        {
            IdCollection<ESM::MagicEffect> mMagicEffects;
            RefIdCollection mCollection{ mMagicEffects };

            std::vector<UniversalId::Type> getRecordTypes(Columns::ColumnId id) const
            {
                return mCollection.getColumn(mCollection.findColumnIndex(id)).getRecordTypes();
            }

            bool isUsedBy(Columns::ColumnId id, UniversalId::Type type) const
            {
                const std::vector<UniversalId::Type> types = getRecordTypes(id);
                return std::find(types.begin(), types.end(), type) != types.end();
            }
        };

        TEST_F(RefIdCollectionColumnsTest, everyTableColumnShouldBeUsedBySomeRecordType)
        {
            for (int i = 0; i < mCollection.getColumns(); ++i)
            {
                const ColumnBase& column = mCollection.getColumn(i);
                if (column.mFlags & ColumnBase::Flag_Table)
                {
                    EXPECT_FALSE(column.getRecordTypes().empty()) << column.getTitle();
                }
            }
        }

        TEST_F(RefIdCollectionColumnsTest, baseColumnsShouldBeUsedByAllRecordTypes)
        {
            EXPECT_EQ(getRecordTypes(Columns::ColumnId_Id).size(), 20);
            EXPECT_EQ(getRecordTypes(Columns::ColumnId_RecordType).size(), 20);
        }

        TEST_F(RefIdCollectionColumnsTest, typeSpecificColumnsShouldBeUsedOnlyByTheirTypes)
        {
            EXPECT_EQ(getRecordTypes(Columns::ColumnId_WeaponType), std::vector{ UniversalId::Type_Weapon });
            EXPECT_EQ(getRecordTypes(Columns::ColumnId_OpenSound), std::vector{ UniversalId::Type_Door });
            EXPECT_EQ(getRecordTypes(Columns::ColumnId_IsKey), std::vector{ UniversalId::Type_Miscellaneous });
        }

        TEST_F(RefIdCollectionColumnsTest, sharedColumnsShouldBeUsedByEachOfTheirTypes)
        {
            EXPECT_TRUE(isUsedBy(Columns::ColumnId_Quality, UniversalId::Type_Apparatus));
            EXPECT_TRUE(isUsedBy(Columns::ColumnId_Quality, UniversalId::Type_Lockpick));
            EXPECT_FALSE(isUsedBy(Columns::ColumnId_Quality, UniversalId::Type_Weapon));
            EXPECT_TRUE(isUsedBy(Columns::ColumnId_Model, UniversalId::Type_Static));
            EXPECT_FALSE(isUsedBy(Columns::ColumnId_Model, UniversalId::Type_ItemLevelledList));
            EXPECT_TRUE(isUsedBy(Columns::ColumnId_Name, UniversalId::Type_Npc));
            EXPECT_FALSE(isUsedBy(Columns::ColumnId_Name, UniversalId::Type_Static));
        }
    }
}
