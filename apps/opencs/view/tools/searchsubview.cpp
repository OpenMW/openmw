#include "searchsubview.hpp"

#include <QScopeGuard>
#include <QSortFilterProxyModel>
#include <QVBoxLayout>

#include <optional>

#include "../../model/doc/document.hpp"
#include "../../model/doc/state.hpp"
#include "../../model/prefs/state.hpp"
#include "../../model/tools/reportmodel.hpp"
#include "../../model/tools/search.hpp"
#include "../../model/world/commandmacro.hpp"
#include "../../model/world/idtablebase.hpp"

#include "../world/creator.hpp"
#include "../world/tablebottombox.hpp"

#include <apps/opencs/model/prefs/category.hpp>
#include <apps/opencs/model/prefs/setting.hpp>
#include <apps/opencs/model/world/data.hpp>
#include <apps/opencs/view/doc/subview.hpp>

#include "reporttable.hpp"
#include "searchbox.hpp"

void CSVTools::SearchSubView::replace(bool selection)
{
    if (!mAllowReplace)
        return;

    std::vector<int> indices = mTable->getReplaceIndices(selection);
    if (indices.empty())
        return;

    std::string replace = mSearchBox.getReplaceText();

    const CSMTools::ReportModel* model = mTable->getReportModel();

    bool autoDelete = CSMPrefs::get()["Search & Replace"]["auto-delete"].isTrue();

    CSMTools::Search search(mSearch);
    CSMWorld::IdTableBase* currentTable = nullptr;

    // Bulk replacement must not re-sort and repaint the report for every single match.
    QSortFilterProxyModel* proxy = qobject_cast<QSortFilterProxyModel*>(mTable->model());
    const bool dynamicSortFilter = !selection && proxy && proxy->dynamicSortFilter();
    const bool updatesEnabled = mTable->updatesEnabled();
    if (!selection)
    {
        if (proxy)
            proxy->setDynamicSortFilter(false);

        mTable->setUpdatesEnabled(false);
    }

    // Still restore old values even if we throw an exception
    const auto restoreViewState = qScopeGuard([this, proxy, dynamicSortFilter, updatesEnabled] {
        mTable->setUpdatesEnabled(updatesEnabled);
        if (dynamicSortFilter)
        {
            proxy->setDynamicSortFilter(true);
            if (proxy->sortColumn() >= 0)
                proxy->sort(proxy->sortColumn(), proxy->sortOrder());
        }
    });

    // Replace All is undone in a single step, replacements of selected rows keep their own undo steps.
    std::optional<CSMWorld::CommandMacro> commands;
    std::vector<int> replacedRows;
    if (!selection)
        commands.emplace(mDocument.getUndoStack(), tr("Replace All"));

    // We are running through the indices in reverse order to avoid messing up multiple results
    // in a single string.
    for (auto iter(indices.crbegin()); iter != indices.rend(); ++iter)
    {
        const CSMWorld::UniversalId& id = model->getUniversalId(*iter);

        CSMWorld::UniversalId::Type type = CSMWorld::UniversalId::getParentType(id.getType());

        CSMWorld::IdTableBase* table = &mDocument.getData().getTableModel<CSMWorld::IdTableBase>(type);

        if (table != currentTable)
        {
            search.configure(table);
            currentTable = table;
        }

        std::string hint = model->getHint(*iter);

        bool replaced;

        if (selection)
            replaced = search.replace(mDocument.getUndoStack(), table, id, hint, replace);
        else
            replaced = search.replace(*commands, table, id, hint, replace);

        if (replaced)
        {
            if (selection || !autoDelete)
                mTable->flagAsReplaced(*iter);

            if (autoDelete)
            {
                if (selection)
                    mTable->model()->removeRows(*iter, 1);
                else
                    replacedRows.push_back(*iter);
            }
        }
    }

    if (!selection)
    {
        // Indices are collected in descending order, so adjacent rows can be removed in a single call
        // instead of updating the proxy mapping for every row.
        std::size_t i = 0;
        while (i < replacedRows.size())
        {
            const int lastRow = replacedRows[i];
            int count = 0;

            while (i < replacedRows.size() && replacedRows[i] == lastRow - count)
            {
                ++i;
                ++count;
            }

            const int firstRow = lastRow - count + 1;
            mTable->model()->removeRows(firstRow, count);
        }
    }
}

void CSVTools::SearchSubView::showEvent(QShowEvent* event)
{
    CSVDoc::SubView::showEvent(event);
    mSearchBox.focus();
}

CSVTools::SearchSubView::SearchSubView(const CSMWorld::UniversalId& id, CSMDoc::Document& document)
    : CSVDoc::SubView(id)
    , mDocument(document)
{
    QVBoxLayout* layout = new QVBoxLayout;

    layout->addWidget(&mSearchBox);

    layout->addWidget(mTable = new ReportTable(document, id, true), 2);

    layout->addWidget(mBottom = new CSVWorld::TableBottomBox(CSVWorld::NullCreatorFactory(), document, id, this), 0);

    QWidget* widget = new QWidget;

    widget->setLayout(layout);

    setWidget(widget);

    stateChanged(document.getState(), &document);

    connect(mTable, &ReportTable::editRequest, this, &SearchSubView::focusId);

    connect(mTable, &ReportTable::replaceRequest, this, &SearchSubView::replaceRequest);

    connect(&document, &CSMDoc::Document::stateChanged, this, &SearchSubView::stateChanged);

    connect(
        &mSearchBox, qOverload<const CSMTools::Search&>(&SearchBox::startSearch), this, &SearchSubView::startSearch);

    connect(&mSearchBox, qOverload<>(&SearchBox::replaceAll), this, &SearchSubView::replaceAllRequest);

    connect(document.getReport(id), &CSMTools::ReportModel::rowsRemoved, this, &SearchSubView::tableSizeUpdate);

    connect(document.getReport(id), &CSMTools::ReportModel::rowsInserted, this, &SearchSubView::tableSizeUpdate);

    connect(&document, &CSMDoc::Document::operationDone, this, &SearchSubView::operationDone);
}

void CSVTools::SearchSubView::setEditLock(bool locked)
{
    mAllowReplace = !locked;
    mSearchBox.setEditLock(locked);
}

void CSVTools::SearchSubView::setStatusBar(bool show)
{
    mBottom->setStatusBar(show);
}

void CSVTools::SearchSubView::stateChanged(int state, CSMDoc::Document* document)
{
    mSearchBox.setSearchMode(!(state & CSMDoc::State_Searching));
}

void CSVTools::SearchSubView::startSearch(const CSMTools::Search& search)
{
    CSMPrefs::Category& settings = CSMPrefs::get()["Search & Replace"];

    mSearch = search;
    mSearch.setPadding(settings["char-before"].toInt(), settings["char-after"].toInt());

    mTable->clear();
    mDocument.runSearch(getUniversalId(), mSearch);
}

void CSVTools::SearchSubView::replaceRequest()
{
    replace(true);
}

void CSVTools::SearchSubView::replaceAllRequest()
{
    replace(false);
}

void CSVTools::SearchSubView::tableSizeUpdate()
{
    int resultCount = mDocument.getReport(getUniversalId())->rowCount();
    mBottom->tableSizeChanged(resultCount, 0, 0);
    mSearchBox.setSearchResultCount(resultCount);
}

void CSVTools::SearchSubView::operationDone(int type, bool failed)
{
    if (type == CSMDoc::State_Searching && !failed && !mDocument.getReport(getUniversalId())->rowCount())
    {
        mBottom->setStatusMessage("No Results");
    }
}
