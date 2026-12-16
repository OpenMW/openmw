#include "objectswindowsubview.hpp"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QModelIndex>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

#include <algorithm>
#include <memory>

#include <components/misc/scalableicon.hpp>

#include "../../model/doc/document.hpp"
#include "../../model/prefs/state.hpp"
#include "../../model/world/columnbase.hpp"
#include "../../model/world/columns.hpp"
#include "../../model/world/data.hpp"
#include "../../model/world/idtablebase.hpp"
#include "../../model/world/scope.hpp"

#include "../filter/filterbox.hpp"

#include "creator.hpp"
#include "referenceablecreator.hpp"
#include "refidtypeproxymodel.hpp"
#include "table.hpp"
#include "tablebottombox.hpp"
#include "tabletoolbar.hpp"

namespace
{
    // The same style as the status bar of a table, so the bottom rows of subviews line up
    constexpr const char* sStatusBarStyle = "QStatusBar::item { border: 0px }";

    constexpr int sTypeRole = Qt::UserRole;

    class ObjectsSplitter final : public QSplitter
    {
        const QWidget& mTablePanel;
        int mNavigationWidth = 0;

    public:
        explicit ObjectsSplitter(const QWidget& tablePanel)
            : QSplitter(Qt::Horizontal)
            , mTablePanel(tablePanel)
        {
        }

        void reserveNavigationWidth(int width)
        {
            mNavigationWidth = width;
            updateGeometry();
        }

        QSize minimumSizeHint() const override
        {
            // Reserve room to reopen the tree without limiting the divider's travel.
            QSize size = QSplitter::minimumSizeHint();
            auto tableWidth = mTablePanel.minimumSizeHint().width();
            const int width = mNavigationWidth + handleWidth() + tableWidth + 2 * frameWidth();
            size.setWidth(std::max(size.width(), width));
            return size;
        }
    };

    struct NavigationEntry
    {
        const char* mLabel;
        CSMWorld::UniversalId::Type mType;
    };

    struct NavigationGroup
    {
        const char* mLabel;
        std::vector<NavigationEntry> mEntries;
    };

    const std::vector<NavigationGroup>& getNavigationGroups()
    {
        static const std::vector<NavigationGroup> groups = {
            { "Actors",
                {
                    { "Creature", CSMWorld::UniversalId::Type_Creature },
                    { "Creature Levelled List", CSMWorld::UniversalId::Type_CreatureLevelledList },
                    { "NPC", CSMWorld::UniversalId::Type_Npc },
                } },
            { "Items",
                {
                    { "Apparatus", CSMWorld::UniversalId::Type_Apparatus },
                    { "Armor", CSMWorld::UniversalId::Type_Armor },
                    { "Book", CSMWorld::UniversalId::Type_Book },
                    { "Clothing", CSMWorld::UniversalId::Type_Clothing },
                    { "Ingredient", CSMWorld::UniversalId::Type_Ingredient },
                    { "Item Levelled List", CSMWorld::UniversalId::Type_ItemLevelledList },
                    { "Lockpick", CSMWorld::UniversalId::Type_Lockpick },
                    { "Miscellaneous", CSMWorld::UniversalId::Type_Miscellaneous },
                    { "Potion", CSMWorld::UniversalId::Type_Potion },
                    { "Probe", CSMWorld::UniversalId::Type_Probe },
                    { "Repair", CSMWorld::UniversalId::Type_Repair },
                    { "Weapon", CSMWorld::UniversalId::Type_Weapon },
                } },
            { "World Objects",
                {
                    { "Activator", CSMWorld::UniversalId::Type_Activator },
                    { "Container", CSMWorld::UniversalId::Type_Container },
                    { "Door", CSMWorld::UniversalId::Type_Door },
                    { "Light", CSMWorld::UniversalId::Type_Light },
                    { "Static", CSMWorld::UniversalId::Type_Static },
                } },
        };

        return groups;
    }

    QIcon getTypeIcon(CSMWorld::UniversalId::Type type)
    {
        const CSMWorld::UniversalId id = type == CSMWorld::UniversalId::Type_None
            ? CSMWorld::UniversalId(CSMWorld::UniversalId::Type_Referenceables)
            : CSMWorld::UniversalId(type, "");

        return Misc::ScalableIcon::load(QString::fromStdString(id.getIcon()));
    }

    QIcon makeBranchIcon(const QTreeWidget& view, bool open)
    {
        // Rendered by the style, so it looks like the regular expand indicator of a tree
        const int extent = view.style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, &view);
        const qreal ratio = view.devicePixelRatioF();

        QPixmap pixmap(QSize(extent, extent) * ratio);
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);

        QStyleOptionViewItem option;
        option.initFrom(&view);
        option.rect = QRect(0, 0, extent, extent);
        option.state = QStyle::State_Children | QStyle::State_Enabled;
        if (open)
            option.state |= QStyle::State_Open;

        QPainter painter(&pixmap);
        QStyle* style = view.style();
#if defined(WIN32)
        std::unique_ptr<QStyle> vistaStyle(QStyleFactory::create("windowsvista"));
        if (vistaStyle)
            style = vistaStyle.get();
#endif
        style->drawPrimitive(QStyle::PE_IndicatorBranch, &option, &painter, &view);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(option.rect, QApplication::palette().text().color());

        return QIcon(pixmap);
    }

    class NavigationItemDelegate final : public QStyledItemDelegate
    {
    public:
        using QStyledItemDelegate::QStyledItemDelegate;

        QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
        {
            QSize size = QStyledItemDelegate::sizeHint(option, index);
            size.setHeight(CSVWorld::Table::sRowHeight);
            return size;
        }
    };

    class WholeRowNavigationTree final : public QTreeWidget
    {
        QWidget* mRowRemainder;

    protected:
        void resizeEvent(QResizeEvent* event) override
        {
            QTreeWidget::resizeEvent(event);
            QMargins margins = viewportMargins();
            const int availableHeight = viewport()->height() + margins.bottom();
            const int remainder = availableHeight % CSVWorld::Table::sRowHeight;
            if (margins.bottom() != remainder)
            {
                margins.setBottom(remainder);
                setViewportMargins(margins);
            }

            // Match the viewport background in the space below the last complete row.
            mRowRemainder->setGeometry(
                viewport()->x(), viewport()->geometry().bottom() + 1, viewport()->width(), remainder);
            mRowRemainder->setVisible(remainder > 0);
        }

    public:
        WholeRowNavigationTree()
            : mRowRemainder(new QWidget(this))
        {
            mRowRemainder->setBackgroundRole(QPalette::Base);
            mRowRemainder->setAutoFillBackground(true);
        }
    };

    /// \brief Makes creators which only add records of a single referenceable type
    class FixedTypeCreatorFactory : public CSVWorld::CreatorFactoryBase
    {
        CSMWorld::UniversalId::Type mType;

    public:
        explicit FixedTypeCreatorFactory(CSMWorld::UniversalId::Type type)
            : mType(type)
        {
        }

        CSVWorld::Creator* makeCreator(CSMDoc::Document& document, const CSMWorld::UniversalId& id) const override
        {
            auto creator
                = std::make_unique<CSVWorld::ReferenceableCreator>(document.getData(), document.getUndoStack(), id);

            creator->setScope(CSMWorld::Scope_Content);
            creator->setFixedType(mType);

            return creator.release();
        }
    };
}

namespace CSVWorld
{
    /// \brief Label which elides its text when it does not fit
    class ElidedLabel : public QLabel
    {
        QString mFullText;

        void updateText()
        {
            const QString text = fontMetrics().elidedText(mFullText, Qt::ElideRight, contentsRect().width());
            QLabel::setText(text);
            setToolTip(text != mFullText ? mFullText : QString());
        }

    protected:
        void resizeEvent(QResizeEvent* event) override
        {
            QLabel::resizeEvent(event);
            updateText();
        }

    public:
        ElidedLabel()
        {
            setTextFormat(Qt::PlainText);
            setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        }

        void setFullText(const QString& text)
        {
            mFullText = text;
            updateText();
        }
    };
}

CSVWorld::ObjectsWindowSubView::ObjectsWindowSubView(
    const CSMWorld::UniversalId& id, CSMDoc::Document& document, const CreatorFactoryBase& creatorFactory, bool sorting)
    : TableSubViewBase(id, document)
    , mDocument(document)
    , mModel(&dynamic_cast<CSMWorld::IdTableBase&>(*document.getData().getTableModel(id)))
    , mSorting(sorting)
    , mEditLock(false)
    , mShowStatusBar(false)
    , mStatusBar(nullptr)
{
    const int layoutSpacing = getLayout()->spacing();

    // Navigation panel
    mNavigationPanel = new QWidget;
    QVBoxLayout* navigationLayout = new QVBoxLayout(mNavigationPanel);
    navigationLayout->setContentsMargins(0, 0, 0, 0);
    navigationLayout->setSpacing(0);

    QHBoxLayout* idFilterLayout = new QHBoxLayout;
    QLabel* idFilterLabel = new QLabel(tr("Filter"));
    mIdFilter = new QLineEdit;
    mIdFilter->setPlaceholderText(tr("ID"));
    mIdFilter->setToolTip(tr("Show only records whose ID contains this text (case-insensitive)."));
    mIdFilter->setClearButtonEnabled(true);
    mIdFilter->setFixedHeight(Table::sRowHeight);
    idFilterLabel->setBuddy(mIdFilter);

    // Match the height and spacing of the toolbar opposite the ID filter.
    const int verticalPadding = TableToolbar::sButtonSize - Table::sRowHeight;
    const int topPadding = verticalPadding / 2;
    const int bottomPadding = verticalPadding - topPadding;
    idFilterLayout->addWidget(idFilterLabel);
    idFilterLayout->addWidget(mIdFilter);
    idFilterLayout->setContentsMargins(0, topPadding, 0, layoutSpacing + bottomPadding);
    navigationLayout->addLayout(idFilterLayout);

    mNavigation = new WholeRowNavigationTree;
    mNavigation->setItemDelegate(new NavigationItemDelegate(mNavigation));
    mNavigation->setUniformRowHeights(true);
    mNavigation->setHeaderHidden(true);
    mNavigation->setSelectionMode(QAbstractItemView::SingleSelection);
    mNavigation->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    mNavigation->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    mNavigation->setVerticalScrollMode(QAbstractItemView::ScrollPerItem);
    navigationLayout->addWidget(mNavigation, 1);
    navigationLayout->addStretch();

    mPageStack = new QStackedWidget;

    auto* splitter = new ObjectsSplitter(*mPageStack);
    mSplitter = splitter;
    mSplitter->addWidget(mNavigationPanel);
    mSplitter->addWidget(mPageStack);
    mSplitter->setStretchFactor(0, 0);
    mSplitter->setStretchFactor(1, 1);
    mSplitter->setCollapsible(1, false);
    connect(mSplitter, &QSplitter::splitterMoved, this, &ObjectsWindowSubView::updateBottomRow);

    // Statistics of the visible table under the navigation tree and its record creator under the table
    mBottomRow = new QWidget;
    QHBoxLayout* bottomLayout = new QHBoxLayout(mBottomRow);
    bottomLayout->setContentsMargins(0, 0, 0, 0);
    bottomLayout->setSpacing(0);
    mStatus = new ElidedLabel;
    mStatusBar = new QStatusBar;
    mStatusBar->setFixedHeight(TableBottomBox::sCompactHeight);
    mStatusBar->addWidget(mStatus, 1);
    mStatusBar->setStyleSheet(sStatusBarStyle);
    bottomLayout->addWidget(mStatusBar, 1);

    getLayout()->addWidget(mSplitter, 1);
    getLayout()->addWidget(mBottomRow);
    getLayout()->addWidget(getFilterBox());

    // The page with all records uses the creator of the regular table
    Page& allPage = createPage(CSMWorld::UniversalId::Type_None, creatorFactory);
    const int sectionSide = allPage.mTable->verticalHeader()->defaultSectionSize();
    getFilterBox()->setFixedHeight(sectionSide);

    connect(mNavigation, &QTreeWidget::currentItemChanged, this, &ObjectsWindowSubView::navigationChanged);
    connect(mNavigation, &QTreeWidget::itemClicked, this, [](QTreeWidgetItem* item) {
        if (item->childCount() > 0)
            item->setExpanded(!item->isExpanded());
    });

    buildNavigation();

    // Fit the navigation panel to its content with all groups expanded
    // The column itself is stretched to the viewport, so its content width is used instead
    mNavigation->ensurePolished();
    const QAbstractItemView* navigationView = mNavigation;
    const int treeWidth = navigationView->sizeHintForColumn(0) + 2 * mNavigation->frameWidth()
        + mNavigation->style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, mNavigation);
    const int navigationWidth = std::max(treeWidth, mNavigationPanel->minimumSizeHint().width());
    mNavigationPanel->setMaximumWidth(navigationWidth);
    splitter->reserveNavigationWidth(navigationWidth);
    const int tableWidth = allPage.mTable->horizontalHeader()->length();
    mSplitter->setSizes({ navigationWidth, tableWidth });

    setPreferredWidth(navigationWidth + tableWidth);

    connect(
        getFilterBox(), &CSVFilter::FilterBox::recordFilterChanged, this, &ObjectsWindowSubView::recordFilterChanged);
    mIdFilterTimer = new QTimer(this);
    mIdFilterTimer->setSingleShot(true);
    connect(mIdFilterTimer, &QTimer::timeout, this, &ObjectsWindowSubView::idFilterChanged);
    connect(mIdFilter, &QLineEdit::textChanged, this,
        [this]() { mIdFilterTimer->start(CSMPrefs::get()["ID Tables"]["filter-delay"].toInt()); });

    updateBottomRow();
}

void CSVWorld::ObjectsWindowSubView::buildNavigation()
{
    // Root items get no space for an expand indicator, groups show it as their icon instead
    mNavigation->setRootIsDecorated(false);

    const auto updateGroupIcon = [this](QTreeWidgetItem* item) {
        if (item->childCount() > 0)
            item->setIcon(0, makeBranchIcon(*mNavigation, item->isExpanded()));
    };
    connect(mNavigation, &QTreeWidget::itemExpanded, this, updateGroupIcon);
    connect(mNavigation, &QTreeWidget::itemCollapsed, this, updateGroupIcon);

    QTreeWidgetItem* allItem = new QTreeWidgetItem(mNavigation, QStringList(tr("All")));
    allItem->setIcon(0, getTypeIcon(CSMWorld::UniversalId::Type_None));
    allItem->setData(0, sTypeRole, static_cast<int>(CSMWorld::UniversalId::Type_None));
    allItem->setToolTip(0, tr("Records of all types"));

    for (const NavigationGroup& group : getNavigationGroups())
    {
        QTreeWidgetItem* groupItem = new QTreeWidgetItem(mNavigation, QStringList(QString(group.mLabel)));
        groupItem->setFlags(Qt::ItemIsEnabled);

        for (const NavigationEntry& entry : group.mEntries)
        {
            QTreeWidgetItem* item = new QTreeWidgetItem(groupItem, QStringList(QString(entry.mLabel)));
            item->setIcon(0, getTypeIcon(entry.mType));
            item->setData(0, sTypeRole, static_cast<int>(entry.mType));
        }

        groupItem->setExpanded(true);
        updateGroupIcon(groupItem);
    }

    mNavigation->setCurrentItem(allItem);
    mNavigation->installEventFilter(this);
}

CSVWorld::ObjectsWindowSubView::Page& CSVWorld::ObjectsWindowSubView::createPage(
    CSMWorld::UniversalId::Type type, const CreatorFactoryBase& creatorFactory)
{
    Page& page = mPages[type];

    page.mBottom = new TableBottomBox(creatorFactory, mDocument, getUniversalId(), mBottomRow);
    page.mProxy = new RefIdTypeProxyModel(type);
    page.mTable = new Table(getUniversalId(), page.mBottom->canCreateAndDelete(), mSorting, mDocument, page.mProxy);
    page.mWidget = new QWidget(mPageStack);
    QVBoxLayout* pageLayout = new QVBoxLayout(page.mWidget);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(getLayout()->spacing());
    pageLayout->addWidget(new TableToolbar(*page.mTable, getSettingsActions(), page.mWidget));
    pageLayout->addWidget(new WholeRowTableContainer(page.mTable, page.mWidget), 1);

    mBottomRow->layout()->addWidget(page.mBottom);

    Table* table = page.mTable;
    TableBottomBox* bottom = page.mBottom;

    connectTable(table, bottom);

    connect(bottom, &TableBottomBox::statusChanged, this, [this, &page](const QString& status) {
        page.mStatus = status;
        if (mPageStack->currentWidget() == page.mWidget)
            mStatus->setFullText(status);
    });

    // Bring the new page to the state shared by all pages
    table->setEditLock(mEditLock);
    bottom->setEditLock(mEditLock);
    // The box shows only the record creator, the statistics go to the bottom row
    bottom->setStatusBar(false);
    syncFilters(page);

    if (type != CSMWorld::UniversalId::Type_None)
        showTypeColumns(type, page);

    table->tableSizeUpdate();
    table->selectionSizeUpdate();

    mPageStack->addWidget(page.mWidget);
    table->installEventFilter(this);

    return page;
}

CSVWorld::ObjectsWindowSubView::Page& CSVWorld::ObjectsWindowSubView::getPage(CSMWorld::UniversalId::Type type)
{
    auto iter = mPages.find(type);

    if (iter != mPages.end())
        return iter->second;

    return createPage(type, FixedTypeCreatorFactory(type));
}

CSVWorld::ObjectsWindowSubView::Page* CSVWorld::ObjectsWindowSubView::getCurrentPage()
{
    QWidget* current = mPageStack->currentWidget();

    for (auto& [type, page] : mPages)
        if (page.mWidget == current)
            return &page;

    return nullptr;
}

void CSVWorld::ObjectsWindowSubView::showTypeColumns(CSMWorld::UniversalId::Type type, Page& page)
{
    const int columns = mModel->columnCount();
    for (int column = 0; column < columns; ++column)
    {
        const int flags = mModel->headerData(column, Qt::Horizontal, CSMWorld::ColumnBase::Role_Flags).toInt();
        const auto columnId = static_cast<CSMWorld::Columns::ColumnId>(mModel->getColumnId(column));
        const QVariantList types
            = mModel->headerData(column, Qt::Horizontal, CSMWorld::ColumnBase::Role_RecordTypes).toList();

        // All records of a page have the same type, so the type column carries no information
        const bool available = (flags & CSMWorld::ColumnBase::Flag_Table)
            && columnId != CSMWorld::Columns::ColumnId_RecordType
            && (types.isEmpty() || types.contains(static_cast<int>(type)));

        // Columns of other types would stay empty, so the user can not show them either
        page.mTable->setColumnAvailable(column, available);
    }
}

void CSVWorld::ObjectsWindowSubView::selectType(CSMWorld::UniversalId::Type type)
{
    for (QTreeWidgetItemIterator iter(mNavigation); *iter; ++iter)
    {
        const QVariant typeData = (*iter)->data(0, sTypeRole);

        if (typeData.isValid() && typeData.toInt() == type)
        {
            mNavigation->setCurrentItem(*iter);
            return;
        }
    }
}

void CSVWorld::ObjectsWindowSubView::setEditLock(bool locked)
{
    mEditLock = locked;

    for (auto& [type, page] : mPages)
    {
        page.mTable->setEditLock(locked);
        page.mBottom->setEditLock(locked);
    }
}

void CSVWorld::ObjectsWindowSubView::setStatusBar(bool show)
{
    if (mShowStatusBar == show)
        return;

    mShowStatusBar = show;

    // Keep Record Filter below the temporary creator row when there is no status bar.
    QVBoxLayout* layout = getLayout();
    layout->removeWidget(getFilterBox());
    layout->insertWidget(layout->indexOf(mBottomRow) + (show ? 0 : 1), getFilterBox());
    updateBottomRow();
}

bool CSVWorld::ObjectsWindowSubView::event(QEvent* event)
{
    // Apply the style sheet again if the style was changed
    if (event->type() == QEvent::PaletteChange && mStatusBar != nullptr)
        mStatusBar->setStyleSheet(sStatusBarStyle);

    return TableSubViewBase::event(event);
}

bool CSVWorld::ObjectsWindowSubView::eventFilter(QObject* object, QEvent* event)
{
    if (event->type() == QEvent::Resize)
    {
        if (const Page* page = getCurrentPage(); page != nullptr && object == page->mTable)
            updateTableAlignment();
    }

    if (object == mNavigation && (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange))
    {
        for (int i = 0; i < mNavigation->topLevelItemCount(); ++i)
        {
            QTreeWidgetItem* item = mNavigation->topLevelItem(i);
            if (item->childCount() > 0)
                item->setIcon(0, makeBranchIcon(*mNavigation, item->isExpanded()));
        }
    }

    // A record creator opens and closes by itself
    if ((event->type() == QEvent::Show || event->type() == QEvent::Hide || event->type() == QEvent::ShowToParent
            || event->type() == QEvent::HideToParent)
        && dynamic_cast<TableBottomBox*>(object) != nullptr)
    {
        updateBottomRow();
        return false;
    }

    return TableSubViewBase::eventFilter(object, event);
}

void CSVWorld::ObjectsWindowSubView::navigationChanged(QTreeWidgetItem* current, QTreeWidgetItem* /*previous*/)
{
    if (!current)
        return;

    const QVariant typeData = current->data(0, sTypeRole);

    // Group items do not have a table of their own
    if (!typeData.isValid())
        return;

    const auto type = static_cast<CSMWorld::UniversalId::Type>(typeData.toInt());

    // Only the creator of the visible table is shown, an unfinished one is restored with its table
    if (Page* previous = getCurrentPage())
    {
        previous->mBottomShown = previous->mBottom->isVisibleTo(mBottomRow);
        previous->mBottom->hide();
    }

    Page& page = getPage(type);
    syncFilters(page);
    mPageStack->setCurrentWidget(page.mWidget);
    updateTableAlignment();

    if (page.mBottomShown)
        page.mBottom->show();

    mStatus->setFullText(page.mStatus);
    updateBottomRow();
}

void CSVWorld::ObjectsWindowSubView::updateTableAlignment()
{
    const Page* page = getCurrentPage();
    if (page == nullptr)
        return;

    // Follow the table's actual geometry rather than its container's pending resize.
    const int tableHeight = page->mTable->height();
    if (mNavigation->maximumHeight() != tableHeight)
    {
        mNavigation->setMaximumHeight(tableHeight);
        mNavigationPanel->layout()->activate();
    }
}

void CSVWorld::ObjectsWindowSubView::updateBottomRow()
{
    const Page* page = getCurrentPage();
    const bool creating = page != nullptr && page->mBottom->isVisibleTo(mBottomRow);

    mStatusBar->setVisible(mShowStatusBar);
    mStatusBar->setSizeGripEnabled(!creating);

    if (creating)
    {
        // Align the creator with the left edge of the table
        mStatusBar->setFixedWidth(mNavigationPanel->width() + mSplitter->handleWidth());
    }
    else
    {
        mStatusBar->setMinimumWidth(0);
        mStatusBar->setMaximumWidth(QWIDGETSIZE_MAX);
    }

    mBottomRow->setVisible(mShowStatusBar || creating);
}

void CSVWorld::ObjectsWindowSubView::syncFilters(Page& page)
{
    if (page.mRecordFilter != mRecordFilter && mRecordFilter)
    {
        page.mRecordFilter = mRecordFilter;
        page.mTable->recordFilterChanged(mRecordFilter);
    }

    if (page.mIdFilter != mIdFilterText)
    {
        page.mIdFilter = mIdFilterText;
        page.mProxy->setIdFilter(mIdFilterText);
        page.mTable->tableSizeUpdate();
        page.mTable->selectionSizeUpdate();
    }
}

void CSVWorld::ObjectsWindowSubView::recordFilterChanged(std::shared_ptr<CSMFilter::Node> filter)
{
    mRecordFilter = std::move(filter);

    // Hidden pages are updated when they are shown
    if (Page* page = getCurrentPage())
        syncFilters(*page);
}

void CSVWorld::ObjectsWindowSubView::idFilterChanged()
{
    mIdFilterText = mIdFilter->text();

    if (Page* page = getCurrentPage())
        syncFilters(*page);
}

CSVWorld::Table* CSVWorld::ObjectsWindowSubView::getCurrentTable()
{
    Page* page = getCurrentPage();
    return page != nullptr ? page->mTable : nullptr;
}

void CSVWorld::ObjectsWindowSubView::requestFocus(const std::string& id)
{
    const int typeColumn = mModel->findColumnIndex(CSMWorld::Columns::ColumnId_RecordType);
    const QModelIndex index = mModel->getModelIndex(id, typeColumn);

    if (!index.isValid())
        return;

    const Page* current = getCurrentPage();

    // The page with all records can show any record, other pages only their own type
    if (current == nullptr || current->mProxy->getRecordType() != CSMWorld::UniversalId::Type_None)
        selectType(static_cast<CSMWorld::UniversalId::Type>(mModel->data(index).toInt()));

    if (Page* page = getCurrentPage())
        page->mTable->requestFocus(id);
}
