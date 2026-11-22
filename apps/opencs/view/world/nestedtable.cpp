#include "nestedtable.hpp"

#include <QContextMenuEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QHeaderView>
#include <QMenu>

#include "../../model/prefs/shortcut.hpp"
#include "../../model/prefs/state.hpp"

#include "../../model/world/commanddispatcher.hpp"
#include "../../model/world/commandmacro.hpp"
#include "../../model/world/commands.hpp"
#include "../../model/world/nestedtableproxymodel.hpp"
#include "../../model/world/tablemimedata.hpp"
#include "../../model/world/universalid.hpp"

#include <apps/opencs/model/doc/document.hpp>
#include <apps/opencs/model/world/columnbase.hpp>
#include <apps/opencs/view/world/dragrecordtable.hpp>

#include "nestedtabledrop.hpp"
#include "tableeditidaction.hpp"
#include "util.hpp"

CSVWorld::NestedTable::NestedTable(CSMDoc::Document& document, const CSMWorld::UniversalId& id,
    CSMWorld::NestedTableProxyModel* model, QWidget* parent, bool editable, bool fixedRows)
    : DragRecordTable(document, parent)
    , mAddNewRowAction(nullptr)
    , mRemoveRowAction(nullptr)
    , mEditIdAction(nullptr)
    , mModel(model)
    , mParentType(id.getType())
{
    mDispatcher = new CSMWorld::CommandDispatcher(document, id, this);

    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::ExtendedSelection);

    horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    verticalHeader()->hide();

    int columns = model->columnCount(QModelIndex());

    for (int i = 0; i < columns; ++i)
    {
        CSMWorld::ColumnBase::Display display = static_cast<CSMWorld::ColumnBase::Display>(
            model->headerData(i, Qt::Horizontal, CSMWorld::ColumnBase::Role_Display).toInt());

        CommandDelegate* delegate
            = CommandDelegateFactoryCollection::get().makeDelegate(display, mDispatcher, document, this);

        setItemDelegateForColumn(i, delegate);
    }

    setModel(model);

    if (editable)
    {
        if (!fixedRows)
        {
            mAddNewRowAction = new QAction(tr("Add new row"), this);
            connect(mAddNewRowAction, &QAction::triggered, this, &NestedTable::addNewRowActionTriggered);
            CSMPrefs::Shortcut* addRowShortcut = new CSMPrefs::Shortcut("table-add", this);
            addRowShortcut->associateAction(mAddNewRowAction);

            mRemoveRowAction = new QAction(tr("Remove rows"), this);
            connect(mRemoveRowAction, &QAction::triggered, this, &NestedTable::removeRowActionTriggered);
            CSMPrefs::Shortcut* removeRowShortcut = new CSMPrefs::Shortcut("table-remove", this);
            removeRowShortcut->associateAction(mRemoveRowAction);
        }

        mEditIdAction = new TableEditIdAction(*this, mDocument.getData(), this);
        connect(mEditIdAction, &QAction::triggered, this, &NestedTable::editCell);
    }
}

std::vector<CSMWorld::UniversalId> CSVWorld::NestedTable::getDraggedRecords() const
{
    // No drag support for nested tables
    return std::vector<CSMWorld::UniversalId>();
}

std::vector<CSMWorld::UniversalId> CSVWorld::NestedTable::getDropRecords(const QDropEvent& event) const
{
    const auto* tableMimeData = dynamic_cast<const CSMWorld::TableMimeData*>(event.mimeData());
    if (!tableMimeData || !tableMimeData->fromDocument(mDocument))
        return {};

    if (mEditLock || !mAddNewRowAction || mModel->columnCount(QModelIndex()) == 0)
        return {};

    const auto columns = findNestedDropColumns(*mModel);
    if (!columns)
        return {};

    const auto records = tableMimeData->getData();
    if (columns->mId == CSMWorld::Columns::ColumnId_SpellId)
        return filterNestedTableDrop(
            mParentType, columns->mId, records, getNestedTableIds(*mModel), mDocument.getData());

    return filterNestedTableDrop(mParentType, columns->mId, records, std::set<std::string>{}, mDocument.getData());
}

void CSVWorld::NestedTable::dragMoveEvent(QDragMoveEvent* event)
{
    if (getDropRecords(*event).empty())
        event->ignore();
    else
        event->acceptProposedAction();
}

void CSVWorld::NestedTable::dropEvent(QDropEvent* event)
{
    const auto records = getDropRecords(*event);
    if (records.empty())
    {
        event->ignore();
        return;
    }

    appendNestedTableDrop(*mModel, mDocument.getUndoStack(), records, mDocument.getData().getMagicEffects());
    event->acceptProposedAction();
}

void CSVWorld::NestedTable::contextMenuEvent(QContextMenuEvent* event)
{
    if (!mEditIdAction)
        return;

    QModelIndexList selectedRows = selectionModel()->selectedRows();

    QMenu menu(this);

    int currentRow = rowAt(event->y());
    int currentColumn = columnAt(event->x());
    if (mEditIdAction->setCell(currentRow, currentColumn))
    {
        menu.addAction(mEditIdAction);
        menu.addSeparator();
    }

    if (mAddNewRowAction && mRemoveRowAction)
    {
        menu.addAction(mAddNewRowAction);
        menu.addAction(mRemoveRowAction);
    }

    menu.exec(event->globalPos());
}

void CSVWorld::NestedTable::removeRowActionTriggered()
{
    CSMWorld::CommandMacro macro(
        mDocument.getUndoStack(), selectionModel()->selectedRows().size() > 1 ? tr("Remove rows") : "");

    // Remove rows in reverse order
    for (int i = selectionModel()->selectedRows().size() - 1; i >= 0; --i)
    {
        macro.push(new CSMWorld::DeleteNestedCommand(*(mModel->model()), mModel->getParentId(),
            selectionModel()->selectedRows()[i].row(), mModel->getParentColumn()));
    }
}

void CSVWorld::NestedTable::addNewRowActionTriggered()
{
    int row = 0;

    if (!selectionModel()->selectedRows().empty())
        row = selectionModel()->selectedRows().back().row() + 1;

    mDocument.getUndoStack().push(
        new CSMWorld::AddNestedCommand(*(mModel->model()), mModel->getParentId(), row, mModel->getParentColumn()));
}

void CSVWorld::NestedTable::editCell()
{
    emit editRequest(mEditIdAction->getCurrentId(), "");
}
