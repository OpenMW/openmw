#ifndef CSV_WORLD_TABLESUBVIEW_H
#define CSV_WORLD_TABLESUBVIEW_H

#include "tablesubviewbase.hpp"

#include <string>

#include <apps/opencs/model/world/universalid.hpp>

namespace CSMDoc
{
    class Document;
}

namespace CSVWorld
{
    class Table;
    class TableBottomBox;
    class CreatorFactoryBase;

    class TableSubView : public TableSubViewBase
    {
        Q_OBJECT

        Table* mTable;
        TableBottomBox* mBottom;

    protected:
        Table* getCurrentTable() override;

    public:
        TableSubView(const CSMWorld::UniversalId& id, CSMDoc::Document& document,
            const CreatorFactoryBase& creatorFactory, bool sorting);

        void setEditLock(bool locked) override;

        void setStatusBar(bool show) override;

    public slots:

        void requestFocus(const std::string& id) override;
    };
}

#endif
