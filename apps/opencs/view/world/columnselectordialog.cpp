#include "columnselectordialog.hpp"

#include "checkableheaderview.hpp"
#include "table.hpp"

#include <QAbstractItemModel>
#include <QAction>
#include <QCheckBox>
#include <QCollator>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLineEdit>
#include <QList>
#include <QMargins>
#include <QMenu>
#include <QPair>
#include <QPalette>
#include <QPushButton>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QString>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <components/misc/scalableicon.hpp>

#include <algorithm>

#include "../../model/world/columnbase.hpp"
#include "../../model/world/columns.hpp"

namespace
{
    void setCheckStateForSelectedItems(QTreeWidget& list, Qt::CheckState state)
    {
        for (QTreeWidgetItem* selectedItem : list.selectedItems())
            selectedItem->setCheckState(0, state);
    }

    class ColumnTreeWidget final : public QTreeWidget
    {
        QWidget* mRowRemainder;

    protected:
        void keyPressEvent(QKeyEvent* event) override
        {
            QTreeWidgetItem* item = currentItem();
            if (item != nullptr && event->key() == Qt::Key_Space && event->modifiers() == Qt::NoModifier)
            {
                const bool checked = item->checkState(0) == Qt::Checked;
                const Qt::CheckState state = checked ? Qt::Unchecked : Qt::Checked;
                const QList<QTreeWidgetItem*> selected = selectedItems();
                if (selected.isEmpty())
                    item->setCheckState(0, state);
                else
                    setCheckStateForSelectedItems(*this, state);

                event->accept();
                return;
            }

            QTreeWidget::keyPressEvent(event);
        }

        void resizeEvent(QResizeEvent* event) override
        {
            QTreeWidget::resizeEvent(event);

            const int rowHeight = sizeHintForRow(0);
            if (rowHeight <= 0)
                return;

            QMargins margins = viewportMargins();
            const int availableHeight = availableViewportHeight();
            const int remainder = availableHeight % rowHeight;
            if (margins.bottom() != remainder)
            {
                margins.setBottom(remainder);
                setViewportMargins(margins);
            }

            // The viewport margin is outside the viewport; cover it with the same background.
            mRowRemainder->setGeometry(
                viewport()->x(), viewport()->geometry().bottom() + 1, viewport()->width(), remainder);
            mRowRemainder->setVisible(remainder > 0);
        }

    public:
        explicit ColumnTreeWidget(QWidget* parent = nullptr)
            : QTreeWidget(parent)
            , mRowRemainder(new QWidget(this))
        {
            mRowRemainder->setBackgroundRole(QPalette::Base);
            mRowRemainder->setAutoFillBackground(true);
        }

        int availableViewportHeight() const { return viewport()->height() + viewportMargins().bottom(); }
    };

    QString columnTypeName(const QAbstractItemModel& model, int column)
    {
        using CSMWorld::ColumnBase;
        using enum ColumnBase::Display;

        const auto display = static_cast<ColumnBase::Display>(
            model.headerData(column, Qt::Horizontal, ColumnBase::Role_Display).toInt());
        const auto columnId = static_cast<CSMWorld::Columns::ColumnId>(
            model.headerData(column, Qt::Horizontal, ColumnBase::Role_ColumnId).toInt());

        if (display != Display_None && CSMWorld::Columns::hasEnums(columnId))
            return QStringLiteral("Enum");

        if (ColumnBase::isText(display))
            return QStringLiteral("String");

        if (ColumnBase::isScript(display))
            return QStringLiteral("Script");

        switch (display)
        {
            case Display_SignedInteger8:
            case Display_SignedInteger16:
            case Display_UnsignedInteger8:
            case Display_UnsignedInteger16:
            case Display_Integer:
                return QStringLiteral("Integer");
            case Display_Float:
                return QStringLiteral("Float");
            case Display_Double:
                return QStringLiteral("Double");
            case Display_Boolean:
                return QStringLiteral("Boolean");
            case Display_Var:
                return QStringLiteral("Variant");
            case Display_Colour:
                return QStringLiteral("Color");
            case Display_NestedHeader:
                return QStringLiteral("Group");
            case Display_None:
                return QStringLiteral("None");
            default:
                return ColumnBase::isId(display) ? QStringLiteral("ID") : QStringLiteral("Custom");
        }
    }
}

namespace CSVWorld
{
    ColumnSelectorDialog::ColumnSelectorDialog(Table& table, QWidget* parent)
        : QDialog(parent)
        , mTable(table)
        , mColumns(new ColumnTreeWidget(this))
    {
        setWindowTitle(tr("Select Columns"));
        resize(400, 480);

        auto* layout = new QVBoxLayout(this);
        auto* search = new QLineEdit(this);
        search->setPlaceholderText(tr("Search columns"));
        layout->addWidget(search);
        mColumns->setColumnCount(2);
        mColumns->setHeaderLabels({ tr("Column"), tr("Type") });
        mColumns->headerItem()->setTextAlignment(0, Qt::AlignLeft | Qt::AlignVCenter);
        mColumns->headerItem()->setTextAlignment(1, Qt::AlignLeft | Qt::AlignVCenter);
        mColumns->setRootIsDecorated(false);
        mColumns->setUniformRowHeights(true);
        mColumns->setSelectionMode(QAbstractItemView::ExtendedSelection);
        mColumns->setSelectionBehavior(QAbstractItemView::SelectRows);

        auto* columnsHeader = new CheckableHeaderView(
            mColumns, QStringLiteral("selectAllColumnsCheckBox"), tr("Select or clear all columns"));
        mColumns->setHeader(columnsHeader);
        mSelectAllCheckBox = columnsHeader->checkBox();
        columnsHeader->setSectionsClickable(false);
        columnsHeader->setStretchLastSection(true);
        layout->addWidget(mColumns);

        QList<QPair<QString, int>> columns;
        columns.reserve(table.model()->columnCount());
        for (int columnIndex = 0; columnIndex < table.model()->columnCount(); ++columnIndex)
        {
            if (!table.isColumnAvailable(columnIndex))
                continue;

            const auto display = static_cast<CSMWorld::ColumnBase::Display>(
                table.model()->headerData(columnIndex, Qt::Horizontal, CSMWorld::ColumnBase::Role_Display).toInt());

            if (display == CSMWorld::ColumnBase::Display_NestedHeader)
                continue;

            QString columnName = table.model()->headerData(columnIndex, Qt::Horizontal).toString();
            columns.emplaceBack(columnName, columnIndex);
        }

        QCollator collator;
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        std::stable_sort(columns.begin(), columns.end(),
            [&collator](const auto& left, const auto& right) { return collator.compare(left.first, right.first) < 0; });

        for (const auto& [columnName, columnIndex] : columns)
        {
            auto* item = new QTreeWidgetItem(mColumns);
            item->setText(0, columnName);
            item->setText(1, columnTypeName(*table.model(), columnIndex));
            item->setData(0, Qt::UserRole, columnIndex);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            item->setCheckState(0, table.isColumnHidden(columnIndex) ? Qt::Unchecked : Qt::Checked);
        }

        mColumns->resizeColumnToContents(0);

        mOkButton = new QPushButton(tr("OK"), this);
        mOkButton->setObjectName(QStringLiteral("okButton"));
        mOkButton->setDefault(true);

        auto* resetButton = new QPushButton(tr("Reset"), this);
        resetButton->setObjectName(QStringLiteral("resetButton"));

        auto* cancelButton = new QPushButton(tr("Cancel"), this);
        cancelButton->setObjectName(QStringLiteral("cancelButton"));

        auto* buttons = new QHBoxLayout;
        buttons->addWidget(mOkButton);
        buttons->addStretch();
        buttons->addWidget(resetButton);
        buttons->addStretch();
        buttons->addWidget(cancelButton);
        layout->addLayout(buttons);

        setMinimumWidth(
            buttons->minimumSize().width() + layout->contentsMargins().left() + layout->contentsMargins().right());

        updateSelection();

        connect(mColumns, &QTreeWidget::itemChanged, this, &ColumnSelectorDialog::columnSelectionChanged);
        connect(search, &QLineEdit::textChanged, this, &ColumnSelectorDialog::filterColumns);
        connect(mSelectAllCheckBox, &QCheckBox::clicked, this, &ColumnSelectorDialog::toggleAllColumns);
        connect(resetButton, &QPushButton::clicked, this, &ColumnSelectorDialog::resetColumnVisibility);
        connect(mOkButton, &QPushButton::clicked, this, &ColumnSelectorDialog::applyColumnVisibility);
        connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

        auto* contextMenu = new QMenu(mColumns);
        auto checkedIcon = Misc::ScalableIcon::load(":checkbox-checked");
        auto uncheckedIcon = Misc::ScalableIcon::load(":checkbox-unchecked");
        QAction* checkSelected = contextMenu->addAction(checkedIcon, tr("Check Selected"));
        QAction* uncheckSelected = contextMenu->addAction(uncheckedIcon, tr("Uncheck Selected"));

        connect(checkSelected, &QAction::triggered, this,
            [this]() { setCheckStateForSelectedItems(*mColumns, Qt::Checked); });
        connect(uncheckSelected, &QAction::triggered, this,
            [this]() { setCheckStateForSelectedItems(*mColumns, Qt::Unchecked); });

        mColumns->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(mColumns, &QWidget::customContextMenuRequested, this, [this, contextMenu](const QPoint& position) {
            contextMenu->exec(mColumns->viewport()->mapToGlobal(position));
        });
    }

    void ColumnSelectorDialog::columnSelectionChanged(QTreeWidgetItem*, int column)
    {
        if (column == 0)
            updateSelection();
    }

    void ColumnSelectorDialog::updateSelection()
    {
        int checkedCount = 0;
        int visibleItemCount = 0;
        int visibleCheckedCount = 0;
        for (int i = 0; i < mColumns->topLevelItemCount(); ++i)
        {
            const QTreeWidgetItem* item = mColumns->topLevelItem(i);
            const bool checked = item->checkState(0) == Qt::Checked;
            checkedCount += checked;
            if (!item->isHidden())
            {
                ++visibleItemCount;
                visibleCheckedCount += checked;
            }
        }

        const bool hasVisibleColumns = checkedCount > 0;
        if (mOkButton->isEnabled() != hasVisibleColumns)
        {
            mOkButton->setEnabled(hasVisibleColumns);
            mOkButton->setDefault(hasVisibleColumns);
            mOkButton->repaint();
        }

        auto selectAllState = Qt::PartiallyChecked;
        if (visibleCheckedCount == 0)
            selectAllState = Qt::Unchecked;
        else if (visibleCheckedCount == visibleItemCount)
            selectAllState = Qt::Checked;

        mSelectAllCheckBox->setEnabled(visibleItemCount > 0);
        mSelectAllCheckBox->setCheckState(selectAllState);
    }

    void ColumnSelectorDialog::filterColumns(const QString& text)
    {
        for (int i = 0; i < mColumns->topLevelItemCount(); ++i)
        {
            QTreeWidgetItem* item = mColumns->topLevelItem(i);
            const bool hasMatch = item->text(0).contains(text, Qt::CaseInsensitive);
            if (!hasMatch)
                item->setSelected(false);

            item->setHidden(!hasMatch);
        }

        updateSelection();
    }

    void ColumnSelectorDialog::toggleAllColumns()
    {
        const Qt::CheckState state = mSelectAllCheckBox->checkState();
        {
            // Block itemChanged() signal call for every setCheckState()
            const QSignalBlocker blocker(mColumns);
            for (int i = 0; i < mColumns->topLevelItemCount(); ++i)
            {
                QTreeWidgetItem* item = mColumns->topLevelItem(i);
                if (!item->isHidden())
                    item->setCheckState(0, state);
            }
        }

        updateSelection();
    }

    void ColumnSelectorDialog::resetColumnVisibility()
    {
        const QSignalBlocker blocker(mColumns);
        for (int i = 0; i < mColumns->topLevelItemCount(); ++i)
        {
            auto* item = mColumns->topLevelItem(i);
            const int column = item->data(0, Qt::UserRole).toInt();
            const int flags
                = mTable.model()->headerData(column, Qt::Horizontal, CSMWorld::ColumnBase::Role_Flags).toInt();

            const bool visible = flags & CSMWorld::ColumnBase::Flag_Table;
            item->setCheckState(0, visible ? Qt::Checked : Qt::Unchecked);
        }

        updateSelection();
    }

    void ColumnSelectorDialog::applyColumnVisibility()
    {
        for (int i = 0; i < mColumns->topLevelItemCount(); ++i)
        {
            const auto* item = mColumns->topLevelItem(i);
            const int column = item->data(0, Qt::UserRole).toInt();
            const bool hidden = item->checkState(0) != Qt::Checked;
            if (mTable.isColumnHidden(column) != hidden)
                mTable.setColumnHidden(column, hidden);
        }

        accept();
    }

    void ColumnSelectorDialog::fitToWholeRows(int rowCount)
    {
        layout()->activate();
        const int rowHeight = mColumns->sizeHintForRow(0);
        if (rowHeight <= 0)
            return;

        const int viewportHeight = static_cast<ColumnTreeWidget*>(mColumns)->availableViewportHeight();
        if (rowCount <= 0)
            rowCount = std::max(1, (viewportHeight + rowHeight / 2) / rowHeight);

        const int heightAdjustment = rowCount * rowHeight - viewportHeight;
        if (heightAdjustment == 0)
            return;

        resize(width(), height() + heightAdjustment);
        layout()->activate();
    }

    void ColumnSelectorDialog::showEvent(QShowEvent* event)
    {
        QDialog::showEvent(event);
        if (mInitialShow)
        {
            mInitialShow = false;
            fitToWholeRows(20);
        }
    }
}
