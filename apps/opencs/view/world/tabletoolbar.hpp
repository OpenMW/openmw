#ifndef CSV_WORLD_TABLETOOLBAR_H
#define CSV_WORLD_TABLETOOLBAR_H

#include <QList>
#include <QWidget>

class QAction;

namespace CSVWorld
{
    class Table;

    class TableToolbar final : public QWidget
    {
        Q_OBJECT

    public:
        static constexpr int sButtonSize = 26;

        TableToolbar(Table& table, const QList<QAction*>& settingsActions, QWidget* parent = nullptr);
    };
}

#endif
