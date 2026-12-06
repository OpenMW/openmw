#ifndef OPENMW_APPS_OPENCS_VIEW_WORLD_CHECKABLEHEADERVIEW_HPP
#define OPENMW_APPS_OPENCS_VIEW_WORLD_CHECKABLEHEADERVIEW_HPP

#include <QHeaderView>

class QCheckBox;
class QPainter;

namespace CSVWorld
{
    class CheckableHeaderView final : public QHeaderView
    {
        QCheckBox* mCheckBox;

        int headerMargin() const;

        int sectionLabelOffset(int margin) const;

        void updateCheckBoxGeometry();

    public:
        explicit CheckableHeaderView(QWidget* parent, const QString& checkBoxObjectName, const QString& toolTip);

        QCheckBox* checkBox() const;

    protected:
        void updateGeometries() override;

        QSize sectionSizeFromContents(int logicalIndex) const override;

        void paintSection(QPainter* painter, const QRect& rect, int logicalIndex) const override;
    };
}

#endif
