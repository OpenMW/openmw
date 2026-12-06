#include "tableheadermouseeventhandler.hpp"

#include "columnselectordialog.hpp"
#include "table.hpp"

#include <QAction>
#include <QEvent>
#include <QHeaderView>
#include <QMenu>
#include <QMouseEvent>

#include <components/misc/scalableicon.hpp>

namespace CSVWorld
{
    TableHeaderMouseEventHandler::TableHeaderMouseEventHandler(Table* parent)
        : QObject(parent)
        , mTable(*parent)
        , mHeader(*mTable.horizontalHeader())
    {
        mHeader.setContextMenuPolicy(Qt::CustomContextMenu);
        connect(
            &mHeader, &QHeaderView::customContextMenuRequested, this, &TableHeaderMouseEventHandler::showContextMenu);
        mHeader.viewport()->installEventFilter(this);
    }

    bool TableHeaderMouseEventHandler::canHideColumn(int column) const
    {
        return column >= 0 && mHeader.count() - mHeader.hiddenSectionCount() > 1;
    }

    bool TableHeaderMouseEventHandler::eventFilter(QObject*, QEvent* event)
    {
        if (event->type() != QEvent::MouseButtonPress)
            return false;

        auto& clickEvent = static_cast<QMouseEvent&>(*event);
        if (clickEvent.button() != Qt::MiddleButton)
            return false;

        const int column = mHeader.logicalIndexAt(clickEvent.position().toPoint());
        if (!canHideColumn(column))
            return false;

        mTable.setColumnHidden(column, true);
        clickEvent.accept();
        return true;
    }

    void TableHeaderMouseEventHandler::showContextMenu(const QPoint& position)
    {
        const int column = mHeader.logicalIndexAt(position);
        if (column < 0)
            return;

        QMenu menu(&mHeader);

        const QAction* hideColumn = nullptr;
        if (canHideColumn(column))
        {
            auto hideColumnIcon = Misc::ScalableIcon::load(":column-hide");
            hideColumn = menu.addAction(hideColumnIcon, tr("Hide Column"));
        }

        auto selectColumnsIcon = Misc::ScalableIcon::load(":menu-preferences");
        const QAction* selectColumns = menu.addAction(selectColumnsIcon, tr("Select Columns..."));

        // Show context menu and wait until user closes it (e.g. by selecting a menu item)
        const QAction* selectedAction = menu.exec(mHeader.viewport()->mapToGlobal(position));
        if (selectedAction == selectColumns)
        {
            ColumnSelectorDialog dialog(mTable, &mTable);
            dialog.exec();
        }
        else if (selectedAction && selectedAction == hideColumn)
            mTable.setColumnHidden(column, true);
    }
}
