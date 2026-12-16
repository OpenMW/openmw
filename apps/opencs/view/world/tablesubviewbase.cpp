#include "tablesubviewbase.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QDropEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QStyle>
#include <QVBoxLayout>

#include <components/misc/scalableicon.hpp>

#include "../../model/doc/document.hpp"
#include "../../model/world/tablemimedata.hpp"

#include "../doc/sizehint.hpp"
#include "../doc/view.hpp"
#include "../filter/filterbox.hpp"
#include "../filter/filterdata.hpp"
#include "../filter/recordfilterbox.hpp"
#include "table.hpp"
#include "tablebottombox.hpp"

CSVWorld::WholeRowTableContainer::WholeRowTableContainer(Table* table, QWidget* parent)
    : QWidget(parent)
    , mTable(table)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(table, 1);
    layout->addStretch();
}

void CSVWorld::WholeRowTableContainer::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    mTable->setMaximumHeight(mTable->heightForWholeRows(height()));
    layout()->activate();
}

CSVWorld::TableSubViewBase::TableSubViewBase(const CSMWorld::UniversalId& id, CSMDoc::Document& document)
    : SubView(id)
    , mShowOptions(false)
    , mOptions(0)
{
    // The space above the record filter matches the space between the rows
    int spacing = style()->pixelMetric(QStyle::PM_LayoutVerticalSpacing);
    if (spacing < 0)
        spacing = 6;
    mLayout = new QVBoxLayout;
    mLayout->setSpacing(spacing);
    mLayout->setContentsMargins(style()->pixelMetric(QStyle::PM_LayoutLeftMargin), spacing,
        style()->pixelMetric(QStyle::PM_LayoutRightMargin), style()->pixelMetric(QStyle::PM_LayoutBottomMargin));

    mFilterBox = new CSVFilter::FilterBox(document.getData(), this);

    // Align the record filter with the content below it
    if (CSVFilter::RecordFilterBox* recordFilterBox = mFilterBox->findChild<CSVFilter::RecordFilterBox*>())
    {
        recordFilterBox->layout()->setContentsMargins(QMargins());

        if (QLabel* label = recordFilterBox->findChild<QLabel*>())
            label->setIndent(0);
    }

    QHBoxLayout* hLayout = new QHBoxLayout;
    hLayout->insertWidget(0, mFilterBox);

    mOptions = new QWidget;

    QHBoxLayout* optHLayout = new QHBoxLayout;
    mAutoJump = new QCheckBox("Auto Jump");
    mAutoJump->setToolTip(
        "Whether to jump to the modified record."
        "\nCan be useful in finding the moved or modified"
        "\nobject instance while 3D editing.");
    mAutoJump->setCheckState(Qt::Unchecked);
    optHLayout->insertWidget(0, mAutoJump);
    optHLayout->setContentsMargins(QMargins());
    mOptions->setLayout(optHLayout);
    mOptions->resize(mOptions->width(), mFilterBox->height());
    mOptions->hide();

    QPushButton* opt = new QPushButton();
    opt->setIcon(Misc::ScalableIcon::load(":startup/configure"));
    opt->setSizePolicy(QSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed));
    opt->setToolTip("Open additional options for this subview.");
    connect(opt, &QPushButton::clicked, this, &TableSubViewBase::toggleOptions);

    hLayout->insertWidget(1, mOptions);
    hLayout->insertWidget(2, opt, 0, Qt::AlignVCenter);

    mLayout->insertLayout(0, hLayout);

    mWidget = new CSVDoc::SizeHintWidget;

    mWidget->setLayout(mLayout);

    setWidget(mWidget);

    mFilterBox->installEventFilter(this);

    connect(mFilterBox, &CSVFilter::FilterBox::recordDropped, this, &TableSubViewBase::createFilterRequest);
}

CSVFilter::FilterBox* CSVWorld::TableSubViewBase::getFilterBox()
{
    return mFilterBox;
}

QVBoxLayout* CSVWorld::TableSubViewBase::getLayout()
{
    return mLayout;
}

void CSVWorld::TableSubViewBase::setPreferredWidth(int width)
{
    QScreen* screen = CSVDoc::View::getWidgetScreen(pos());

    // prefer height of the screen and full width of the table
    const QRect rect = screen->geometry();
    int frameHeight = 40; // set a reasonable default
    QWidget* topLevel = QApplication::topLevelAt(pos());
    if (topLevel)
        frameHeight = topLevel->frameGeometry().height() - topLevel->height();
    mWidget->setSizeHint(QSize(width, rect.height() - frameHeight));
}

void CSVWorld::TableSubViewBase::connectTable(Table* table, TableBottomBox* bottom)
{
    connect(table, &Table::editRequest, this, &TableSubViewBase::editRequest);

    table->jumpAfterModChanged(mAutoJump->checkState());
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
    connect(mAutoJump, &QCheckBox::checkStateChanged, table, &Table::jumpAfterModChanged);
#else
    connect(mAutoJump, &QCheckBox::stateChanged, table, &Table::jumpAfterModChanged);
#endif

    connect(table, &Table::selectionSizeChanged, bottom, &TableBottomBox::selectionSizeChanged);
    connect(table, &Table::tableSizeChanged, bottom, &TableBottomBox::tableSizeChanged);

    table->viewport()->installEventFilter(this);
    bottom->installEventFilter(this);

    if (bottom->canCreateAndDelete())
    {
        connect(table, &Table::createRequest, bottom, &TableBottomBox::createRequest);

        connect(table, &Table::cloneRequest, bottom, [bottom](const CSMWorld::UniversalId& toClone) {
            bottom->cloneRequest(toClone.getId(), toClone.getType());
        });

        connect(table, &Table::createRecordsDirectlyRequest, bottom, &TableBottomBox::createRecordsDirectlyRequest);

        connect(table, &Table::touchRequest, bottom, &TableBottomBox::touchRequest);

        connect(table, &Table::extendedDeleteConfigRequest, bottom, &TableBottomBox::extendedDeleteConfigRequest);
        connect(table, &Table::extendedRevertConfigRequest, bottom, &TableBottomBox::extendedRevertConfigRequest);
    }
    connect(bottom, &TableBottomBox::requestFocus, table, &Table::requestFocus);

    connect(table, &Table::closeRequest, this, qOverload<>(&TableSubViewBase::closeRequest));
}

void CSVWorld::TableSubViewBase::editRequest(const CSMWorld::UniversalId& id, const std::string& hint)
{
    focusId(id, hint);
}

void CSVWorld::TableSubViewBase::useHint(const std::string& hint)
{
    if (hint.empty())
        return;

    if (hint[0] == 'f' && hint.size() >= 2)
        mFilterBox->setRecordFilter(hint.substr(2));
}

void CSVWorld::TableSubViewBase::createFilterRequest(std::vector<CSMWorld::UniversalId>& types,
    const std::pair<QVariant, std::string>& columnSearchData, Qt::DropAction action)
{
    Table* table = getCurrentTable();
    if (table == nullptr)
        return;

    std::vector<CSVFilter::FilterData> sourceFilter;
    std::vector<std::string> refIdColumns = table->getColumnsWithDisplay(
        CSMWorld::TableMimeData::convertEnums(CSMWorld::UniversalId::Type_Referenceable));
    bool hasRefIdDisplay = !refIdColumns.empty();

    for (std::vector<CSMWorld::UniversalId>::iterator it(types.begin()); it != types.end(); ++it)
    {
        CSMWorld::UniversalId::Type type = it->getType();
        std::vector<std::string> col = table->getColumnsWithDisplay(CSMWorld::TableMimeData::convertEnums(type));
        if (!col.empty())
        {
            CSVFilter::FilterData filterData;
            filterData.searchData = it->getId();
            filterData.columns = std::move(col);
            sourceFilter.emplace_back(filterData);
        }

        if (hasRefIdDisplay && CSMWorld::TableMimeData::isReferencable(type))
        {
            CSVFilter::FilterData filterData;
            filterData.searchData = it->getId();
            filterData.columns = refIdColumns;
            sourceFilter.emplace_back(filterData);
        }
    }

    if (!sourceFilter.empty())
        mFilterBox->createFilterRequest(sourceFilter, action);
    else
    {
        std::vector<CSVFilter::FilterData> sourceFilterByValue;

        QVariant qData = columnSearchData.first;
        std::string searchColumn = columnSearchData.second;
        std::vector<std::string> searchColumns;
        searchColumns.emplace_back(searchColumn);

        CSVFilter::FilterData filterData;
        filterData.searchData = qData;
        filterData.columns = std::move(searchColumns);

        sourceFilterByValue.emplace_back(filterData);

        mFilterBox->createFilterRequest(sourceFilterByValue, action);
    }
}

bool CSVWorld::TableSubViewBase::eventFilter(QObject* object, QEvent* event)
{
    if (event->type() == QEvent::Drop)
    {
        if (QDropEvent* drop = dynamic_cast<QDropEvent*>(event))
        {
            const CSMWorld::TableMimeData* tableMimeData
                = dynamic_cast<const CSMWorld::TableMimeData*>(drop->mimeData());
            if (!tableMimeData) // May happen when non-records (e.g. plain text) are dragged and dropped
                return false;

            bool handled = tableMimeData->holdsType(CSMWorld::UniversalId::Type_Filter);
            if (handled)
            {
                mFilterBox->setRecordFilter(tableMimeData->returnMatching(CSMWorld::UniversalId::Type_Filter).getId());
            }
            return handled;
        }
    }
    return false;
}

void CSVWorld::TableSubViewBase::toggleOptions()
{
    if (mShowOptions)
    {
        mShowOptions = false;
        mOptions->hide();
    }
    else
    {
        mShowOptions = true;
        mOptions->show();
    }
}
