#ifndef CSV_WORLD_DRAGRECORDTABLE_H
#define CSV_WORLD_DRAGRECORDTABLE_H

#include <QTableView>

#include <set>
#include <vector>

#include "../../model/world/columnbase.hpp"

class QDragEnterEvent;
class QDragMoveEvent;
class QDropEvent;
class QModelIndex;
class QObject;
class QWidget;

namespace CSMDoc
{
    class Document;
}

namespace CSMWorld
{
    class UniversalId;
}

namespace CSVWorld
{
    class DragRecordTable : public QTableView
    {
        Q_OBJECT

    protected:
        CSMDoc::Document& mDocument;
        bool mEditLock;

    private:
        std::set<int> mUnavailableColumns;

    public:
        DragRecordTable(CSMDoc::Document& document, QWidget* parent = nullptr);

        virtual std::vector<CSMWorld::UniversalId> getDraggedRecords() const = 0;

        void setEditLock(bool locked);

        void setColumnAvailable(int column, bool available);
        ///< An unavailable column is hidden and can not be shown by the user.

        bool isColumnAvailable(int column) const;

    protected:
        void startDragFromTable(const DragRecordTable& table, const QModelIndex& index);

        void dragEnterEvent(QDragEnterEvent* event) override;

        void dragMoveEvent(QDragMoveEvent* event) override;

        void dropEvent(QDropEvent* event) override;

        int sizeHintForColumn(int column) const override;

    private:
        CSMWorld::ColumnBase::Display getIndexDisplayType(const QModelIndex& index) const;

    signals:
        void moveRecordsFromSameTable(QDropEvent* event);
        void createNewInfoRecord(const std::string& id);
    };
}

#endif
