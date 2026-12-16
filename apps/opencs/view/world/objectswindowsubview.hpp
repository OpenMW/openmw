#ifndef CSV_WORLD_OBJECTSWINDOWSUBVIEW_H
#define CSV_WORLD_OBJECTSWINDOWSUBVIEW_H

#include "tablesubviewbase.hpp"

#include <map>
#include <memory>
#include <string>

#include <QString>

#include <apps/opencs/model/world/universalid.hpp>

class QEvent;
class QLineEdit;
class QObject;
class QStackedWidget;
class QStatusBar;
class QSplitter;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;
class QWidget;

namespace CSMDoc
{
    class Document;
}

namespace CSMFilter
{
    class Node;
}

namespace CSMWorld
{
    class IdTableBase;
}

namespace CSVWorld
{
    class CreatorFactoryBase;
    class ElidedLabel;
    class RefIdTypeProxyModel;
    class Table;
    class TableBottomBox;

    /// \brief Object window: a navigation tree of referenceable record types and a table for each type
    class ObjectsWindowSubView : public TableSubViewBase
    {
        Q_OBJECT

        struct Page
        {
            RefIdTypeProxyModel* mProxy = nullptr;
            WholeRowTableContainer* mContainer = nullptr;
            Table* mTable = nullptr;
            TableBottomBox* mBottom = nullptr;
            std::shared_ptr<CSMFilter::Node> mRecordFilter;
            QString mIdFilter;
            QString mStatus;
            bool mBottomShown = false;
        };

        CSMDoc::Document& mDocument;
        CSMWorld::IdTableBase* mModel;
        bool mSorting;
        bool mEditLock;
        bool mShowStatusBar;
        std::shared_ptr<CSMFilter::Node> mRecordFilter;
        QString mIdFilterText;
        std::map<CSMWorld::UniversalId::Type, Page> mPages;
        QLineEdit* mIdFilter;
        QTimer* mIdFilterTimer;
        QTreeWidget* mNavigation;
        QStackedWidget* mPageStack;
        QWidget* mNavigationPanel;
        QSplitter* mSplitter;
        QWidget* mBottomRow;
        QStatusBar* mStatusBar;
        ElidedLabel* mStatus;

        void buildNavigation();

        Page& createPage(CSMWorld::UniversalId::Type type, const CreatorFactoryBase& creatorFactory);

        Page& getPage(CSMWorld::UniversalId::Type type);

        Page* getCurrentPage();

        void showTypeColumns(CSMWorld::UniversalId::Type type, Page& page);

        void selectType(CSMWorld::UniversalId::Type type);

        void updateTableAlignment();

        void updateBottomRow();
        ///< Place the statistics and the record creator of the visible table in the bottom row.

        void syncFilters(Page& page);
        ///< Apply the current filters to  page if they changed since the page was last shown.

    protected:
        Table* getCurrentTable() override;

        bool event(QEvent* event) override;

        bool eventFilter(QObject* object, QEvent* event) override;

    public:
        ObjectsWindowSubView(const CSMWorld::UniversalId& id, CSMDoc::Document& document,
            const CreatorFactoryBase& creatorFactory, bool sorting);

        void setEditLock(bool locked) override;

        void setStatusBar(bool show) override;

    private slots:

        void navigationChanged(QTreeWidgetItem* current, QTreeWidgetItem* previous);

        void recordFilterChanged(std::shared_ptr<CSMFilter::Node> filter);

        void idFilterChanged();

    public slots:

        void requestFocus(const std::string& id) override;
    };
}

#endif
