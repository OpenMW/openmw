#include "globaldebugprofilemenu.hpp"

#include <QAction>
#include <QActionGroup>
#include <QMap>
#include <QMenu>
#include <QModelIndex>

#include <apps/opencs/model/world/columns.hpp>
#include <components/misc/scalableicon.hpp>

#include "../../model/world/idtable.hpp"
#include "../../model/world/record.hpp"

class QWidget;

void CSVDoc::GlobalDebugProfileMenu::rebuild()
{
    clear();

    delete mActions;
    mActions = nullptr;

    int idColumn = mDebugProfiles->findColumnIndex(CSMWorld::Columns::ColumnId_Id);
    int stateColumn = mDebugProfiles->findColumnIndex(CSMWorld::Columns::ColumnId_Modification);
    int globalColumn = mDebugProfiles->findColumnIndex(CSMWorld::Columns::ColumnId_GlobalProfile);
    int descriptionColumn = mDebugProfiles->findColumnIndex(CSMWorld::Columns::ColumnId_Description);

    int size = mDebugProfiles->rowCount();

    QMap<QString, QString> profiles;

    for (int i = 0; i < size; ++i)
    {
        int state = mDebugProfiles->getData(i, stateColumn).toInt();
        bool global = mDebugProfiles->getData(i, globalColumn).toInt();

        if (state != CSMWorld::RecordBase::State_Deleted && global)
        {
            QString profileId = mDebugProfiles->getData(i, idColumn).toString();
            QString profileDescription = mDebugProfiles->getData(i, descriptionColumn).toString();

            profiles.insert(profileId, profileDescription);
        }
    }

    mActions = new QActionGroup(this);
    mActions->setEnabled(!mRunning);
    connect(mActions, &QActionGroup::triggered, this, &GlobalDebugProfileMenu::actionTriggered);

    menuAction()->setEnabled(!profiles.empty());

    for (auto it = profiles.cbegin(); it != profiles.cend(); ++it)
    {
        QAction* action = mActions->addAction(addAction(it.key()));
        action->setToolTip(it.value());
        action->setIcon(Misc::ScalableIcon::load(":debug-profile"));
    }
}

CSVDoc::GlobalDebugProfileMenu::GlobalDebugProfileMenu(CSMWorld::IdTable* debugProfiles, QWidget* parent)
    : QMenu(parent)
    , mDebugProfiles(debugProfiles)
    , mActions(nullptr)
    , mRunning(false)
{
    setToolTipsVisible(true);
    rebuild();

    connect(mDebugProfiles, &CSMWorld::IdTable::rowsRemoved, this, &GlobalDebugProfileMenu::profileRemoved);

    connect(this, &QMenu::aboutToShow, this, &GlobalDebugProfileMenu::rebuild);

    connect(mDebugProfiles, &CSMWorld::IdTable::rowsInserted, this, &GlobalDebugProfileMenu::profileInserted);

    connect(mDebugProfiles, &CSMWorld::IdTable::dataChanged, this, &GlobalDebugProfileMenu::profileChanged);
}

void CSVDoc::GlobalDebugProfileMenu::updateActions(bool running)
{
    mRunning = running;
    if (mActions)
        mActions->setEnabled(!running);
}

void CSVDoc::GlobalDebugProfileMenu::profileRemoved(const QModelIndex& parent, int start, int end)
{
    rebuild();
}

void CSVDoc::GlobalDebugProfileMenu::profileInserted(const QModelIndex& parent, int start, int end)
{
    rebuild();
}

void CSVDoc::GlobalDebugProfileMenu::profileChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight)
{
    rebuild();
}

void CSVDoc::GlobalDebugProfileMenu::actionTriggered(QAction* action)
{
    emit triggered(std::string(action->text().toUtf8().constData()));
}
