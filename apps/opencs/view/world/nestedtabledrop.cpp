#include "nestedtabledrop.hpp"

#include <QAbstractItemModel>
#include <QUndoStack>

#include <apps/opencs/model/world/commandmacro.hpp>
#include <apps/opencs/model/world/commands.hpp>
#include <apps/opencs/model/world/data.hpp>
#include <apps/opencs/model/world/idcollection.hpp>
#include <apps/opencs/model/world/idtable.hpp>
#include <apps/opencs/model/world/idtree.hpp>
#include <apps/opencs/model/world/nestedtableproxymodel.hpp>
#include <apps/opencs/model/world/variantconversion.hpp>

#include <components/esm/attr.hpp>
#include <components/esm3/loadmgef.hpp>
#include <components/esm3/loadskil.hpp>
#include <components/misc/strings/lower.hpp>

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace
{
    bool isInventoryItem(CSMWorld::UniversalId::Type type)
    {
        using Type = CSMWorld::UniversalId::Type;
        switch (type)
        {
            case Type::Type_Potion:
            case Type::Type_Apparatus:
            case Type::Type_Armor:
            case Type::Type_Book:
            case Type::Type_Clothing:
            case Type::Type_Ingredient:
            case Type::Type_Light:
            case Type::Type_Lockpick:
            case Type::Type_Miscellaneous:
            case Type::Type_Probe:
            case Type::Type_Repair:
            case Type::Type_Weapon:
            case Type::Type_ItemLevelledList:
                return true;
            default:
                return false;
        }
    }

    bool isCompatibleType(
        CSMWorld::UniversalId::Type parentType, CSMWorld::Columns::ColumnId column, CSMWorld::UniversalId::Type type)
    {
        using Column = CSMWorld::Columns::ColumnId;
        using Type = CSMWorld::UniversalId::Type;
        switch (column)
        {
            case Column::ColumnId_LevelledItemId:
            case Column::ColumnId_InventoryItemId:
                return isInventoryItem(type);
            case Column::ColumnId_SpellId:
                return type == Type::Type_Spell;
            case Column::ColumnId_EffectId:
                return type == Type::Type_MagicEffect
                    && (parentType == Type::Type_Spell || parentType == Type::Type_Enchantment
                        || parentType == Type::Type_Potion);
            case Column::ColumnId_LevelledCreatureId:
                return type == Type::Type_Creature || type == Type::Type_Npc || type == Type::Type_CreatureLevelledList;
            default:
                return false;
        }
    }

    bool isAllowedRecord(
        CSMWorld::UniversalId::Type parentType, CSMWorld::Columns::ColumnId column, const CSMWorld::UniversalId& record)
    {
        if (!isCompatibleType(parentType, column, record.getType()))
            return false;

        if (column != CSMWorld::Columns::ColumnId_EffectId)
            return true;

        auto refId = ESM::RefId::stringRefId(record.getId());
        return ESM::MagicEffect::refIdToIndex(refId) >= 0;
    }

}

std::optional<CSVWorld::NestedDropColumns> CSVWorld::findNestedDropColumns(const QAbstractItemModel& model)
{
    using namespace CSMWorld::Columns;
    std::optional<NestedDropColumns> result;
    int countIndex = -1;
    int levelIndex = -1;
    int skillIndex = -1;
    int attributeIndex = -1;
    for (int index = 0; index < model.columnCount(); ++index)
    {
        const QVariant value = model.headerData(index, Qt::Horizontal, CSMWorld::ColumnBase::Role_ColumnId);
        if (!value.isValid())
            continue;

        const auto columnId = static_cast<ColumnId>(value.toInt());
        if (columnId == ColumnId_ItemCount)
        {
            countIndex = index;
            continue;
        }
        if (columnId == ColumnId_LevelledItemLevel)
        {
            levelIndex = index;
            continue;
        }
        if (columnId == ColumnId_Skill)
        {
            skillIndex = index;
            continue;
        }
        if (columnId == ColumnId_Attribute)
        {
            attributeIndex = index;
            continue;
        }

        switch (columnId)
        {
            case ColumnId_InventoryItemId:
            case ColumnId_SpellId:
            case ColumnId_EffectId:
            case ColumnId_LevelledItemId:
            case ColumnId_LevelledCreatureId:
                // we can not handle multiple ID columns
                if (result)
                    return std::nullopt;

                result = NestedDropColumns{ columnId, index, -1, -1, -1, -1 };
                break;
            default:
                break;
        }
    }

    if (result && result->mId == ColumnId_InventoryItemId)
    {
        if (countIndex == -1)
            return std::nullopt;

        result->mCountIndex = countIndex;
    }
    if (result && (result->mId == ColumnId_LevelledItemId || result->mId == ColumnId_LevelledCreatureId))
    {
        if (levelIndex == -1)
            return std::nullopt;

        result->mLevelIndex = levelIndex;
    }
    if (result && result->mId == ColumnId_EffectId)
    {
        result->mSkillIndex = skillIndex;
        result->mAttributeIndex = attributeIndex;
    }
    return result;
}

std::vector<CSMWorld::UniversalId> CSVWorld::filterNestedTableDrop(CSMWorld::UniversalId::Type parentType,
    CSMWorld::Columns::ColumnId column, const std::vector<CSMWorld::UniversalId>& records,
    std::set<std::string> existingIds, CSMWorld::Data& data)
{
    std::vector<CSMWorld::UniversalId> result;
    if (records.empty())
        return result;

    for (const auto& record : records)
    {
        if (!isAllowedRecord(parentType, column, record))
            return {};

        const auto sourceType = CSMWorld::UniversalId::getParentType(record.getType());
        const auto& table = data.getTableModel<CSMWorld::IdTable>(sourceType);
        if (!table.getModelIndex(record.getId(), 0).isValid() || table.isDeleted(record.getId()))
            continue;

        if (column == CSMWorld::Columns::ColumnId_SpellId
            && !existingIds.insert(Misc::StringUtils::lowerCase(record.getId())).second)
            continue;

        result.push_back(record);
    }
    return result;
}

std::set<std::string> CSVWorld::getNestedTableIds(const CSMWorld::NestedTableProxyModel& model)
{
    const auto columns = findNestedDropColumns(model);
    if (!columns)
        throw std::logic_error("Nested table has no supported ID column");

    std::set<std::string> ids;
    for (int row = 0; row < model.rowCount(QModelIndex()); ++row)
    {
        const QVariant value = model.index(row, columns->mIdIndex).data(Qt::EditRole);
        if (columns->mId == CSMWorld::Columns::ColumnId_EffectId)
        {
            const std::string id = ESM::MagicEffect::indexToRefId(value.toInt()).getRefIdString();
            ids.insert(Misc::StringUtils::lowerCase(id));
        }
        else
        {
            const std::string id = CSMWorld::getString(value);
            ids.insert(Misc::StringUtils::lowerCase(id));
        }
    }
    return ids;
}

void CSVWorld::appendNestedTableDrop(CSMWorld::NestedTableProxyModel& model, QUndoStack& undoStack,
    const std::vector<CSMWorld::UniversalId>& records, const CSMWorld::IdCollection<ESM::MagicEffect>& magicEffects)
{
    const auto columns = findNestedDropColumns(model);
    if (!columns)
        throw std::logic_error("Nested table has no supported ID column");

    const QString title
        = model.model()->headerData(model.getParentColumn(), Qt::Horizontal, Qt::DisplayRole).toString();

    const QString description = QObject::tr("Add %1 records in %2 sub-table of %3")
                                    .arg(static_cast<int>(records.size()))
                                    .arg(title)
                                    .arg(QString::fromStdString(model.getParentId()));
    int level = 1;
    if (columns->mLevelIndex != -1 && model.rowCount(QModelIndex()) > 0)
    {
        level = std::numeric_limits<int>::min();
        for (int row = 0; row < model.rowCount(QModelIndex()); ++row)
            level = std::max(level, model.index(row, columns->mLevelIndex).data(Qt::EditRole).toInt());
    }

    CSMWorld::CommandMacro macro(undoStack, description);
    for (const auto& record : records)
    {
        // For inventory items, just increment a count for exisiting record if present.
        // Restockable items have a negative count, so decrement count instead.
        if (columns->mId == CSMWorld::Columns::ColumnId_InventoryItemId)
        {
            bool found = false;
            for (int row = 0; row < model.rowCount(QModelIndex()); ++row)
            {
                auto rowId = CSMWorld::getString(model.index(row, columns->mIdIndex).data(Qt::EditRole));
                if (!Misc::StringUtils::ciEqual(rowId, record.getId()))
                    continue;

                found = true;
                const QModelIndex countIndex = model.index(row, columns->mCountIndex);
                const int count = countIndex.data(Qt::EditRole).toInt();
                if (count != std::numeric_limits<int>::max() && count != std::numeric_limits<int>::min())
                    macro.push(new CSMWorld::ModifyCommand(model, countIndex, count + (count < 0 ? -1 : 1)));

                break;
            }

            if (found)
                continue;
        }

        // Append a line to the end of target nested table
        const int row = model.rowCount(QModelIndex());
        macro.push(new CSMWorld::AddNestedCommand(*model.model(), model.getParentId(), row, model.getParentColumn()));

        // Write record ID to its column
        if (columns->mId == CSMWorld::Columns::ColumnId_EffectId)
        {
            const QVariant id = QVariant(ESM::MagicEffect::refIdToIndex(ESM::RefId::stringRefId(record.getId())));
            macro.push(new CSMWorld::ModifyCommand(model, model.index(row, columns->mIdIndex), id));

            // For magic effects, set default value for skill and attribute when needed
            const ESM::RefId effectId = ESM::MagicEffect::indexToRefId(id.toInt());
            const int effectIndex = magicEffects.searchId(effectId);
            if (effectIndex != -1 && !magicEffects.getRecord(effectIndex).isDeleted())
            {
                // Set SKill to Acrobatics
                const int flags = magicEffects.getRecord(effectIndex).get().mData.mFlags;
                if (columns->mSkillIndex != -1 && flags & ESM::MagicEffect::TargetSkill)
                {
                    const int skill = ESM::Skill::refIdToIndex(ESM::Skill::Acrobatics);
                    macro.push(new CSMWorld::ModifyCommand(model, model.index(row, columns->mSkillIndex), skill));
                }

                // Set Attribute to Agility
                if (columns->mAttributeIndex != -1 && flags & ESM::MagicEffect::TargetAttribute)
                {
                    const int attribute = ESM::Attribute::refIdToIndex(ESM::Attribute::Agility);
                    macro.push(
                        new CSMWorld::ModifyCommand(model, model.index(row, columns->mAttributeIndex), attribute));
                }
            }
        }
        else
        {
            const QVariant id = QVariant(QString::fromStdString(record.getId()));
            macro.push(new CSMWorld::ModifyCommand(model, model.index(row, columns->mIdIndex), id));
        }

        // Set item count as 1
        if (columns->mId == CSMWorld::Columns::ColumnId_InventoryItemId)
            macro.push(new CSMWorld::ModifyCommand(model, model.index(row, columns->mCountIndex), 1));

        // Use the highest existing level for levelled lists
        else if (columns->mLevelIndex != -1)
            macro.push(new CSMWorld::ModifyCommand(model, model.index(row, columns->mLevelIndex), level));
    }
}
