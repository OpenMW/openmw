#ifndef CSV_WORLD_NESTEDTABLE_H
#define CSV_WORLD_NESTEDTABLE_H

#include "dragrecordtable.hpp"

#include <apps/opencs/model/world/universalid.hpp>

#include <string>
#include <vector>

class QAction;
class QContextMenuEvent;
class QDragMoveEvent;
class QDropEvent;

namespace CSMWorld
{
    class NestedTableProxyModel;
    class CommandDispatcher;
}

namespace CSMDoc
{
    class Document;
}

namespace CSVWorld
{
    class TableEditIdAction;

    class NestedTable : public DragRecordTable
    {
        Q_OBJECT

        QAction* mAddNewRowAction;
        QAction* mRemoveRowAction;
        TableEditIdAction* mEditIdAction;
        CSMWorld::NestedTableProxyModel* mModel;
        CSMWorld::UniversalId::Type mParentType;
        CSMWorld::CommandDispatcher* mDispatcher;

    public:
        NestedTable(CSMDoc::Document& document, const CSMWorld::UniversalId& id, CSMWorld::NestedTableProxyModel* model,
            QWidget* parent = nullptr, bool editable = true, bool fixedRows = false);

        std::vector<CSMWorld::UniversalId> getDraggedRecords() const override;

    private:
        void contextMenuEvent(QContextMenuEvent* event) override;

        void dragMoveEvent(QDragMoveEvent* event) override;

        void dropEvent(QDropEvent* event) override;

        std::vector<CSMWorld::UniversalId> getDropRecords(const QDropEvent& event) const;

    private slots:
        void removeRowActionTriggered();

        void addNewRowActionTriggered();

        void editCell();

    signals:
        void editRequest(const CSMWorld::UniversalId& id, const std::string& hint);
    };
}

#endif
