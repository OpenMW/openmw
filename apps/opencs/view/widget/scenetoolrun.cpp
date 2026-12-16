#include "scenetoolrun.hpp"

#include <iterator>

#include <components/misc/scalableicon.hpp>

#include <apps/opencs/model/world/columns.hpp>
#include <apps/opencs/model/world/idtable.hpp>
#include <apps/opencs/model/world/record.hpp>
#include <apps/opencs/model/world/variantconversion.hpp>
#include <apps/opencs/view/widget/pushbutton.hpp>
#include <apps/opencs/view/widget/scenetool.hpp>

#include "scenetoollistpanel.hpp"

class QPoint;

namespace CSVWidget
{
    class SceneToolbar;
}

void CSVWidget::SceneToolRun::adjustToolTips()
{
    QString toolTip = mToolTip;

    if (mSelected == mProfiles.end())
        toolTip += "<p>No debug profile selected (function disabled)";
    else
    {
        toolTip += "<p>Debug profile: " + QString::fromStdString(*mSelected);
        toolTip += "<p>(right click to switch to a different profile)";
    }

    setToolTip(toolTip);
}

void CSVWidget::SceneToolRun::updateIcon()
{
    setDisabled(mSelected == mProfiles.end());
}

void CSVWidget::SceneToolRun::updatePanel()
{
    QList<QStringList> rows;
    rows.reserve(mProfiles.size());
    QStringList toolTips;
    toolTips.reserve(mProfiles.size());
    const int descriptionColumn = mDebugProfiles.findColumnIndex(CSMWorld::Columns::ColumnId_Description);

    for (const std::string& profile : mProfiles)
    {
        rows.push_back(QStringList{ QString::fromStdString(profile) });
        toolTips.push_back(mDebugProfiles.data(mDebugProfiles.getModelIndex(profile, descriptionColumn)).toString());
    }

    mPanel->setRows(rows, toolTips);
}

CSVWidget::SceneToolRun::SceneToolRun(
    SceneToolbar* parent, const QString& toolTip, const QString& icon, CSMWorld::IdTable& debugProfiles)
    : SceneTool(parent, Type_TopAction)
    , mSelected(mProfiles.end())
    , mToolTip(toolTip)
    , mPanel(new SceneToolListPanel(1, this))
    , mDebugProfiles(debugProfiles)
{
    setIcon(Misc::ScalableIcon::load(icon));
    updateProfiles();

    connect(mPanel, &SceneToolListPanel::selectRequest, this, &SceneToolRun::selectRow);
    connect(mPanel, &SceneToolListPanel::removeRequest, this, &SceneToolRun::removeRow);
}

void CSVWidget::SceneToolRun::showPanel(const QPoint& position)
{
    updatePanel();

    mPanel->showAt(position);
}

void CSVWidget::SceneToolRun::activate()
{
    if (mSelected != mProfiles.end())
        emit runRequest(*mSelected);
}

void CSVWidget::SceneToolRun::addProfile(const std::string& profile)
{
    mManualProfiles[profile] = true;
    updateProfiles();
}

void CSVWidget::SceneToolRun::updateProfiles()
{
    const std::string selected = mSelected == mProfiles.end() ? std::string() : *mSelected;
    std::set<std::string> profiles;
    const int idColumn = mDebugProfiles.findColumnIndex(CSMWorld::Columns::ColumnId_Id);
    const int stateColumn = mDebugProfiles.findColumnIndex(CSMWorld::Columns::ColumnId_Modification);
    const int defaultColumn = mDebugProfiles.findColumnIndex(CSMWorld::Columns::ColumnId_DefaultProfile);

    for (int row = 0; row < mDebugProfiles.rowCount(); ++row)
    {
        // Project profiles are removed without getting a Deleted state.
        // Keep this guard for possible content-scoped profiles.
        if (mDebugProfiles.getData(row, stateColumn).toInt() == CSMWorld::RecordBase::State_Deleted)
            continue;

        const std::string id = CSMWorld::getString(mDebugProfiles.getData(row, idColumn));
        const auto manual = mManualProfiles.find(id);
        if (manual == mManualProfiles.end())
        {
            // If automatically added profile has a Default flag, make it available for selection
            if (mDebugProfiles.getData(row, defaultColumn).toBool())
                profiles.insert(id);
        }
        else
        {
            // If manually handled profile is enabled, make it available for selection
            if (manual->second)
                profiles.insert(id);
        }
    }

    mProfiles.swap(profiles);
    mSelected = mProfiles.find(selected);

    // If we removed a currently selected profile, select a closest one
    if (mSelected == mProfiles.end())
    {
        mSelected = mProfiles.lower_bound(selected);
        if (mSelected != mProfiles.begin() && !selected.empty())
            --mSelected;

        if (mSelected == mProfiles.end())
            mSelected = mProfiles.begin();
    }

    updateIcon();
    adjustToolTips();
    if (mPanel->isVisible())
        updatePanel();
}

void CSVWidget::SceneToolRun::selectRow(int row)
{
    mSelected = mProfiles.begin();
    std::advance(mSelected, row);
    adjustToolTips();
}

void CSVWidget::SceneToolRun::removeRow(int row)
{
    std::set<std::string>::iterator iter = mProfiles.begin();
    std::advance(iter, row);
    mManualProfiles[*iter] = false;
    updateProfiles();
    updatePanel();
}
