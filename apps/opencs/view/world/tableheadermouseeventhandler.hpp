#ifndef OPENMW_APPS_OPENCS_VIEW_WORLD_TABLEHEADERMOUSEEVENTHANDLER_HPP
#define OPENMW_APPS_OPENCS_VIEW_WORLD_TABLEHEADERMOUSEEVENTHANDLER_HPP

#include <QObject>

class QEvent;
class QHeaderView;
class QPoint;

namespace CSVWorld
{
    class Table;

    class TableHeaderMouseEventHandler : public QObject
    {
        Table& mTable;
        QHeaderView& mHeader;

        bool canHideColumn(int column) const;
        bool eventFilter(QObject*, QEvent*) override;

    public:
        explicit TableHeaderMouseEventHandler(Table* parent);

        void showContextMenu(const QPoint& position);
    };
}

#endif
