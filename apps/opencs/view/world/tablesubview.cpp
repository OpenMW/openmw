#include "tablesubview.hpp"

#include <QHeaderView>
#include <QVBoxLayout>

#include "../filter/filterbox.hpp"
#include "table.hpp"
#include "tablebottombox.hpp"
#include "tabletoolbar.hpp"

CSVWorld::TableSubView::TableSubView(
    const CSMWorld::UniversalId& id, CSMDoc::Document& document, const CreatorFactoryBase& creatorFactory, bool sorting)
    : TableSubViewBase(id, document)
{
    QVBoxLayout* layout = getLayout();

    mBottom = new TableBottomBox(creatorFactory, document, id, this);
    mTable = new Table(id, mBottom->canCreateAndDelete(), sorting, document);
    layout->addWidget(new TableToolbar(*mTable, getSettingsActions(), this));
    layout->addSpacing(getToolbarSpacing());
    layout->addWidget(new WholeRowTableContainer(mTable, this), 2);
    int sectionSize = mTable->verticalHeader()->defaultSectionSize();
    getFilterBox()->setFixedHeight(sectionSize);
    layout->addWidget(getFilterBox());
    layout->addWidget(mBottom);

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
