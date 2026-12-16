#ifndef CSV_WORLD_NESTEDTABLEDROP_H
#define CSV_WORLD_NESTEDTABLEDROP_H

#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <apps/opencs/model/world/columns.hpp>
#include <apps/opencs/model/world/universalid.hpp>

class QAbstractItemModel;
class QUndoStack;

namespace ESM
{
    struct MagicEffect;
}

namespace CSMWorld
{
    class Data;
    class NestedTableProxyModel;
    template <typename T>
    class IdCollection;
}

namespace CSVWorld
{
    struct NestedDropColumns
    {
        CSMWorld::Columns::ColumnId mId;
        int mIdIndex;
        int mCountIndex;
        int mLevelIndex;
        int mSkillIndex;
        int mAttributeIndex;
    };

    std::optional<NestedDropColumns> findNestedDropColumns(const QAbstractItemModel& model);

    std::vector<CSMWorld::UniversalId> filterNestedTableDrop(CSMWorld::UniversalId::Type parentType,
        CSMWorld::Columns::ColumnId column, const std::vector<CSMWorld::UniversalId>& records,
        std::set<std::string> existingIds, CSMWorld::Data& data);

    std::set<std::string> getNestedTableIds(const CSMWorld::NestedTableProxyModel& model);

    void appendNestedTableDrop(CSMWorld::NestedTableProxyModel& model, QUndoStack& undoStack,
        const std::vector<CSMWorld::UniversalId>& records,
        const CSMWorld::IdCollection<ESM::MagicEffect>& magicEffects);
}

#endif
