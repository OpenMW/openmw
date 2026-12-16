#include "refidtypeproxymodel.hpp"

#include "../../model/world/columns.hpp"
#include "../../model/world/idtablebase.hpp"

CSVWorld::RefIdTypeProxyModel::RefIdTypeProxyModel(CSMWorld::UniversalId::Type recordType, QObject* parent)
    : IdTableProxyModel(parent)
    , mRecordType(recordType)
    , mTypeColumn(-1)
    , mIdColumn(-1)
{
}

CSMWorld::UniversalId::Type CSVWorld::RefIdTypeProxyModel::getRecordType() const
{
    return mRecordType;
}

void CSVWorld::RefIdTypeProxyModel::setSourceModel(QAbstractItemModel* model)
{
    IdTableProxyModel::setSourceModel(model);

    mTypeColumn = mSourceModel->searchColumnIndex(CSMWorld::Columns::ColumnId_RecordType);
    mIdColumn = mSourceModel->searchColumnIndex(CSMWorld::Columns::ColumnId_Id);
}

void CSVWorld::RefIdTypeProxyModel::setIdFilter(const QString& text)
{
    if (text == mIdFilter)
        return;

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    mIdFilter = text;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    mIdFilter = text;
    invalidateRowsFilter();
#endif
}

bool CSVWorld::RefIdTypeProxyModel::rowMatchesType(int sourceRow) const
{
    if (mRecordType == CSMWorld::UniversalId::Type_None || mTypeColumn == -1)
        return true;

    return mSourceModel->data(mSourceModel->index(sourceRow, mTypeColumn)).toInt() == mRecordType;
}

bool CSVWorld::RefIdTypeProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const
{
    if (!sourceParent.isValid())
    {
        if (!rowMatchesType(sourceRow))
            return false;

        if (!mIdFilter.isEmpty() && mIdColumn != -1)
        {
            const QString id = mSourceModel->data(mSourceModel->index(sourceRow, mIdColumn)).toString();

            if (!id.contains(mIdFilter, Qt::CaseInsensitive))
                return false;
        }
    }

    return IdTableProxyModel::filterAcceptsRow(sourceRow, sourceParent);
}

void CSVWorld::RefIdTypeProxyModel::sourceRowsInserted(const QModelIndex& parent, int start, int end)
{
    // When we add records of types which we do not display, we do not bother to rebuld a table widget
    if (!parent.isValid() && !rowMatchesType(end))
        return;

    IdTableProxyModel::sourceRowsInserted(parent, start, end);
}
