#include "tablesubview.hpp"

#include <QHeaderView>
#include <QVBoxLayout>

#include "../filter/filterbox.hpp"
#include "table.hpp"
#include "tablebottombox.hpp"

CSVWorld::TableSubView::TableSubView(
    const CSMWorld::UniversalId& id, CSMDoc::Document& document, const CreatorFactoryBase& creatorFactory, bool sorting)
    : TableSubViewBase(id, document)
{
    QVBoxLayout* layout = getLayout();

    layout->addWidget(mBottom = new TableBottomBox(creatorFactory, document, id, this), 0);

    mTable = new Table(id, mBottom->canCreateAndDelete(), sorting, document);
    layout->insertWidget(layout->indexOf(mBottom), new WholeRowTableContainer(mTable, this), 2);

    setPreferredWidth(mTable->horizontalHeader()->length());

    connectTable(mTable, mBottom);

    mTable->tableSizeUpdate();
    mTable->selectionSizeUpdate();

    connect(getFilterBox(), &CSVFilter::FilterBox::recordFilterChanged, mTable, &Table::recordFilterChanged);
}

CSVWorld::Table* CSVWorld::TableSubView::getCurrentTable()
{
    return mTable;
}

void CSVWorld::TableSubView::setEditLock(bool locked)
{
    mTable->setEditLock(locked);
    mBottom->setEditLock(locked);
}

void CSVWorld::TableSubView::setStatusBar(bool show)
{
    mBottom->setStatusBar(show);
}

void CSVWorld::TableSubView::requestFocus(const std::string& id)
{
    mTable->requestFocus(id);
}
