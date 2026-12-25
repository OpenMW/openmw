#include "tabletoolbar.hpp"

#include <QAction>
#include <QHBoxLayout>
#include <QMenu>
#include <QStyleOptionToolButton>
#include <QStylePainter>
#include <QToolButton>

#include <components/misc/scalableicon.hpp>

#include "table.hpp"

namespace
{
    void configureButton(QToolButton& button, int iconSize)
    {
        button.setIconSize(QSize(iconSize, iconSize));
        button.setFixedSize(CSVWorld::TableToolbar::sButtonSize, CSVWorld::TableToolbar::sButtonSize);
        button.setToolButtonStyle(Qt::ToolButtonIconOnly);
    }

    class TableActionButton final : public QToolButton
    {
    public:
        TableActionButton(QAction& action, int iconSize, QWidget* parent)
            : QToolButton(parent)
        {
            setDefaultAction(&action);
            configureButton(*this, iconSize);
            connect(&action, &QAction::changed, this, &TableActionButton::updateVisibility);
            updateVisibility();
        }

    private:
        void updateVisibility()
        {
            auto* action = defaultAction();
            if (action != nullptr)
                setVisible(action->isEnabled() && action->isVisible());
        }
    };

    class TableMenuButton final : public QToolButton
    {
    public:
        explicit TableMenuButton(QWidget* parent = nullptr)
            : QToolButton(parent)
        {
        }

    protected:
        void paintEvent(QPaintEvent* event) override
        {
            QStylePainter painter(this);

            QStyleOptionToolButton option;
            initStyleOption(&option);
            option.features &= ~QStyleOptionToolButton::HasMenu;

            painter.drawComplexControl(QStyle::CC_ToolButton, option);
        }
    };
}

CSVWorld::TableToolbar::TableToolbar(Table& table, const QList<QAction*>& settingsActions, QWidget* parent)
    : QWidget(parent)
{
    auto* toolbar = new QHBoxLayout(this);
    toolbar->setContentsMargins(0, 0, 0, 0);
    toolbar->setSpacing(sButtonSize / 4);
    const int iconSize = style()->pixelMetric(QStyle::PM_SmallIconSize);

    for (QAction* action : table.rowActions())
    {
        if (action)
        {
            toolbar->addWidget(new TableActionButton(*action, iconSize, this));
        }
    }

    toolbar->addStretch();
    toolbar->addWidget(new TableActionButton(*table.helpAction(), iconSize, this));

    auto* settingsButton = new TableMenuButton(this);
    configureButton(*settingsButton, iconSize);
    settingsButton->setIcon(Misc::ScalableIcon::load(":table-settings"));
    settingsButton->setToolTip(tr("Table settings"));
    settingsButton->setAccessibleName(tr("Table settings"));
    settingsButton->setPopupMode(QToolButton::InstantPopup);

    auto* settingsMenu = new QMenu(settingsButton);
    settingsMenu->setToolTipsVisible(true);
    settingsMenu->addActions(settingsActions);

    settingsButton->setMenu(settingsMenu);
    toolbar->addWidget(settingsButton);

    // Include hidden buttons so selecting a row cannot make the toolbar too narrow.
    const int buttonCount = static_cast<int>(findChildren<QToolButton*>(Qt::FindDirectChildrenOnly).size());
    setMinimumWidth(buttonCount * sButtonSize + (buttonCount - 1) * toolbar->spacing());
}
