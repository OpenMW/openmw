#ifndef IMPORTSPAGE_HPP
#define IMPORTSPAGE_HPP

#include <QStringList>

#include <components/process/processinvoker.hpp>

#include "ui_importpage.h"

#include "maindialog.hpp"

namespace Files
{
    struct ConfigurationManager;
}
namespace Config
{
    class GameSettings;
    class LauncherSettings;
}

namespace Launcher
{
    class TextInputDialog;

    class ImportPage : public QWidget, private Ui::ImportPage
    {
        Q_OBJECT

    public:
        explicit ImportPage(const Files::ConfigurationManager& cfg, Config::GameSettings& gameSettings,
            Config::LauncherSettings& launcherSettings, MainDialog* parent = nullptr);
        ~ImportPage() override;

        void saveSettings();
        bool loadSettings();

        /// set progress bar on page to 0%
        void resetIniImporterProgressBar();

    private slots:

        void on_wizardButton_clicked();

        void on_iniImporterButton_clicked();
        void on_iniBrowseButton_clicked();

        void on_essImporterButton_clicked();
        void on_essBrowseButton_clicked();
        void on_essCopyButton_clicked();

        void wizardStarted();
        void wizardFinished(int exitCode, QProcess::ExitStatus exitStatus);

        void iniImporterStarted();
        void iniImporterFinished(int exitCode, QProcess::ExitStatus exitStatus);

    private:
        QStringList mEssPaths;

        Process::ProcessInvoker* mWizardInvoker;
        Process::ProcessInvoker* mIniImporterInvoker;
        Process::ProcessInvoker* mEssImporterInvoker;

        const Files::ConfigurationManager& mCfgMgr;

        Config::GameSettings& mGameSettings;
        Config::LauncherSettings& mLauncherSettings;

        MainDialog* mMain;

        void populateFileLists();
    };
}

#endif // IMPORTSPAGE_HPP
