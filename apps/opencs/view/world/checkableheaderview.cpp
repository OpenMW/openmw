#include "checkableheaderview.hpp"

#include <QCheckBox>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>

namespace
{
    class SelectAllCheckBox final : public QCheckBox
    {
    public:
        using QCheckBox::QCheckBox;

    protected:
        void nextCheckState() override { setCheckState(checkState() == Qt::Checked ? Qt::Unchecked : Qt::Checked); }
    };
}

namespace CSVWorld
{
    int CheckableHeaderView::headerMargin() const
    {
        return style()->pixelMetric(QStyle::PM_HeaderMargin, nullptr, this);
    }

    int CheckableHeaderView::sectionLabelOffset(int margin) const
    {
        return margin + mCheckBox->sizeHint().width()
            + mCheckBox->style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, mCheckBox);
    }

    void CheckableHeaderView::updateCheckBoxGeometry()
    {
        const QSize size = mCheckBox->sizeHint();
        mCheckBox->setGeometry(
            sectionViewportPosition(0) + headerMargin(), (height() - size.height()) / 2, size.width(), size.height());
    }

    CheckableHeaderView::CheckableHeaderView(QWidget* parent, const QString& checkBoxObjectName, const QString& toolTip)
        : QHeaderView(Qt::Horizontal, parent)
        , mCheckBox(new SelectAllCheckBox(viewport()))
    {
        mCheckBox->setObjectName(checkBoxObjectName);
        mCheckBox->setTristate(true);
        mCheckBox->setToolTip(toolTip);
        mCheckBox->show();
    }

    QCheckBox* CheckableHeaderView::checkBox() const
    {
        return mCheckBox;
    }

    void CheckableHeaderView::updateGeometries()
    {
        QHeaderView::updateGeometries();
        updateCheckBoxGeometry();
    }

    QSize CheckableHeaderView::sectionSizeFromContents(int logicalIndex) const
    {
        QSize size = QHeaderView::sectionSizeFromContents(logicalIndex);
        if (logicalIndex == 0)
            size.rwidth() += sectionLabelOffset(headerMargin());

        return size;
    }

    void CheckableHeaderView::paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const
    {
        if (logicalIndex < 0)
            return;

        painter->save();
        painter->setClipRect(rect, Qt::ReplaceClip);
        painter->fillRect(rect, palette().button());

        QStyleOptionHeader option;
        initStyleOptionForIndex(&option, logicalIndex);
        option.rect = rect;
        if (logicalIndex == 0)
        {
            const int margin = headerMargin();
            option.rect.adjust(sectionLabelOffset(margin), 0, -margin, 0);
        }

        option.textAlignment = Qt::AlignLeft | Qt::AlignVCenter;
        option.sortIndicator = QStyleOptionHeader::None;
        style()->drawControl(QStyle::CE_HeaderLabel, &option, painter, this);

        QStyleOptionViewItem gridOption;
        gridOption.initFrom(this);
        auto styleHint = style()->styleHint(QStyle::SH_Table_GridLineColor, &gridOption, this);
        painter->setPen(QColor::fromRgba(static_cast<QRgb>(styleHint)));
        painter->drawLine(rect.bottomLeft(), rect.bottomRight());
        painter->restore();
    }
}
