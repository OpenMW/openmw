#ifndef CSV_WORLD_TABLESUBVIEWBASE_H
#define CSV_WORLD_TABLESUBVIEWBASE_H

#include "../doc/subview.hpp"

#include <string>
#include <utility>
#include <vector>

#include <QVariant>

#include <apps/opencs/model/world/universalid.hpp>

class QCheckBox;
class QEvent;
class QObject;
class QVBoxLayout;

namespace CSMDoc
{
    class Document;
}

namespace CSVDoc
{
    class SizeHintWidget;
}

namespace CSVFilter
{
    class FilterBox;
}

namespace CSVWorld
{
    class Table;

    class WholeRowTableContainer final : public QWidget
    {
        Table* mTable;

    protected:
        void resizeEvent(QResizeEvent* event) override;

    public:
        explicit WholeRowTableContainer(Table* table, QWidget* parent = nullptr);
    };
    class TableBottomBox;

    /// \brief Subview with a record filter and options above its tables
    class TableSubViewBase : public CSVDoc::SubView
    {
        Q_OBJECT

        CSVFilter::FilterBox* mFilterBox;
        bool mShowOptions;
        QWidget* mOptions;
        QCheckBox* mAutoJump;
        CSVDoc::SizeHintWidget* mWidget;
        QVBoxLayout* mLayout;

    protected:
        TableSubViewBase(const CSMWorld::UniversalId& id, CSMDoc::Document& document);

        CSVFilter::FilterBox* getFilterBox();

        QVBoxLayout* getLayout();
        ///< Layout below the record filter for the content of the subview.

        void setPreferredWidth(int width);
        ///< Prefer the given width and the height of the screen.

        void connectTable(Table* table, TableBottomBox* bottom);
        ///< Connect a table to its bottom box and to this subview.

        virtual Table* getCurrentTable() = 0;
        ///< Table which records dropped onto the record filter refer to.

        bool eventFilter(QObject* object, QEvent* event) override;

    public:
        void useHint(const std::string& hint) override;

    private slots:

        void editRequest(const CSMWorld::UniversalId& id, const std::string& hint);
        void createFilterRequest(std::vector<CSMWorld::UniversalId>& types,
            const std::pair<QVariant, std::string>& columnSearchData, Qt::DropAction action);
        void toggleOptions();

    public slots:

        virtual void requestFocus(const std::string& id) = 0;
    };
}

#endif
