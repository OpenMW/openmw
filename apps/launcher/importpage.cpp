#include "importpage.hpp"

#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QMessageBox>

#include <components/esm/defs.hpp>
#include <components/esm3/esmreader.hpp>

#include <components/files/configurationmanager.hpp>
#include <components/files/qtconversion.hpp>

#include <components/toutf8/toutf8.hpp>

#include <regex>

namespace
{
    void findConfigFiles(const QDir& dir, QStringList& iniPaths)
    {
        if (dir.exists(QStringLiteral("Morrowind.ini")))
            iniPaths.append(dir.absoluteFilePath(QStringLiteral("Morrowind.ini")));
    }

    void findSaveDirPaths(const QDir& dir, QStringList& saveDirPaths)
    {
        if (!dir.exists())
            return;

        saveDirPaths.append(dir.absolutePath());

        const QDir savesDir(dir.filePath(QStringLiteral("Saves")));
        if (savesDir.exists())
            saveDirPaths.append(savesDir.absolutePath());
    }
}

using namespace Process;

Launcher::ImportPage::ImportPage(const Files::ConfigurationManager& cfg, Config::GameSettings& gameSettings,
    Config::LauncherSettings& launcherSettings, MainDialog* parent)
    : QWidget(parent)
    , mCfgMgr(cfg)
    , mGameSettings(gameSettings)
    , mLauncherSettings(launcherSettings)
    , mMain(parent)
{
    setupUi(this);

    mWizardInvoker = new ProcessInvoker();
    mIniImporterInvoker = new ProcessInvoker();
    mEssImporterInvoker = new ProcessInvoker();
    resetIniImporterProgressBar();

    connect(mWizardInvoker->getProcess(), &QProcess::started, this, &ImportPage::wizardStarted);

    connect(mWizardInvoker->getProcess(), qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
        &ImportPage::wizardFinished);

    connect(mIniImporterInvoker->getProcess(), &QProcess::started, this, &ImportPage::iniImporterStarted);

    connect(mIniImporterInvoker->getProcess(), qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
        &ImportPage::iniImporterFinished);

    connect(mEssImporterInvoker->getProcess(), &QProcess::started, this, &ImportPage::essImporterStarted);

    connect(mEssImporterInvoker->getProcess(), qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
        &ImportPage::essImporterFinished);

    populateFileLists();
    loadSettings();
}

Launcher::ImportPage::~ImportPage()
{
    delete mWizardInvoker;
    delete mIniImporterInvoker;
}

void Launcher::ImportPage::on_wizardButton_clicked()
{
    mMain->writeSettings();

    if (!mWizardInvoker->startProcess(QLatin1String("openmw-wizard"), false))
        return;
}

void Launcher::ImportPage::on_iniImporterButton_clicked()
{
    mMain->writeSettings();

    // Create the file if it doesn't already exist, else the INI Importer will fail
    auto path = mCfgMgr.getUserConfigPath();
    path /= "openmw.cfg";
    QFile file(path);

    if (!file.exists())
    {
        if (!file.open(QIODevice::ReadWrite))
        {
            // File cannot be created
            QMessageBox msgBox;
            msgBox.setWindowTitle(tr("Error writing OpenMW configuration file"));
            msgBox.setIcon(QMessageBox::Critical);
            msgBox.setStandardButtons(QMessageBox::Ok);
            msgBox.setText(
                tr("<html><head/><body><p><b>Could not open or create %1 for writing </b></p>"
                   "<p>Please make sure you have the right permissions "
                   "and try again.</p></body></html>")
                    .arg(file.fileName().toHtmlEscaped()));
            msgBox.exec();
            return;
        }

        file.close();
    }

    // Construct the arguments to run the INI Importer
    QStringList arguments;

    if (addonsCheckBox->isChecked())
        arguments.append(QString("--game-files"));

    if (fontsCheckBox->isChecked())
        arguments.append(QString("--fonts"));

    arguments.append(QString("--encoding"));
    arguments.append(mGameSettings.value(QString("encoding"), { "win1252" }).value);
    arguments.append(QString("--ini"));
    arguments.append(iniImporterSettingsComboBox->currentText());
    arguments.append(QString("--cfg"));
    arguments.append(Files::pathToQString(path));

    qDebug() << "arguments " << arguments;

    // start the progress bar as a "bouncing ball"
    iniImporterProgressBar->setMaximum(0);
    iniImporterProgressBar->setValue(0);
    if (!mIniImporterInvoker->startProcess(QLatin1String("openmw-iniimporter"), arguments, false))
    {
        resetIniImporterProgressBar();
    }
}

void Launcher::ImportPage::on_iniBrowseButton_clicked()
{
    QString iniFile = QFileDialog::getOpenFileName(this, QObject::tr("Select configuration file"), QDir::currentPath(),
        QString(tr("Morrowind configuration file (*.ini)")));

    if (iniFile.isEmpty())
        return;

    QFileInfo info(iniFile);

    if (!info.exists() || !info.isReadable())
        return;

    const QString path(QDir::toNativeSeparators(info.absoluteFilePath()));

    if (iniImporterSettingsComboBox->findText(path) == -1)
    {
        iniImporterSettingsComboBox->addItem(path);
        iniImporterSettingsComboBox->setCurrentIndex(iniImporterSettingsComboBox->findText(path));
        iniImporterButton->setEnabled(true);
    }
}

void Launcher::ImportPage::on_essImporterButton_clicked()
{
    mMain->writeSettings();

    // Read the player name from the save header
    std::string saveSubDirectory;
    try
    {
        ToUTF8::Utf8Encoder encoder(
            ToUTF8::calculateEncoding(mGameSettings.value(QString("encoding"), { "win1252" }).value.toStdString()));
        ESM::ESMReader esm;
        esm.open(essImporterSettingsComboBox->currentText().toStdString());
        esm.setEncoder(&encoder);
        saveSubDirectory = esm.getHeader().mGameData.mPlayerName.toString();

        // Sanitize the name to use it as a subdirectory
        saveSubDirectory = std::regex_replace(saveSubDirectory, std::regex("[^a-zA-Z0-9]"), "_");
    }
    catch (const std::exception& exception)
    {
        saveSubDirectory = "UNKNOWN";
    }

    // Get the filename of the input save
    QFile inputSave(essImporterSettingsComboBox->currentText());
    QFileInfo inputFileInfo(inputSave);
    std::string saveName = inputFileInfo.baseName().toStdString();

    // Create the output subdirectory if it doesn't already exist
    std::filesystem::path outputPath = mCfgMgr.getUserConfigPath();
    outputPath = outputPath / "saves" / saveSubDirectory;
    std::filesystem::create_directories(outputPath);
    outputPath /= (saveName + ".omwsave");

    // Construct the arguments to run the ESS Importer
    QStringList arguments;

    arguments.append(QString("--encoding"));
    arguments.append(mGameSettings.value(QString("encoding"), { "win1252" }).value);
    arguments.append(QString("--essimport-mwsave"));
    arguments.append(essImporterSettingsComboBox->currentText());
    arguments.append(QString("--essimport-output"));
    arguments.append(Files::pathToQString(outputPath));
    arguments.append(QString("--load-savegame"));
    arguments.append(Files::pathToQString(outputPath));

    qDebug() << "arguments " << arguments;

    if (mEssImporterInvoker->startProcess(QLatin1String("openmw"), arguments, true))
        return qApp->quit();
}

void Launcher::ImportPage::on_essBrowseButton_clicked()
{
    QString essFile = QFileDialog::getOpenFileName(
        this, QObject::tr("Select save file"), QDir::currentPath(), QString(tr("Morrowind save file (*.ess)")));

    if (essFile.isEmpty())
        return;

    QFileInfo info(essFile);

    if (!info.exists() || !info.isReadable())
        return;

    const QString path(QDir::toNativeSeparators(info.absoluteFilePath()));

    if (essImporterSettingsComboBox->findText(path) == -1)
    {
        essImporterSettingsComboBox->addItem(path);
        essImporterSettingsComboBox->setCurrentIndex(essImporterSettingsComboBox->findText(path));
        essImporterButton->setEnabled(true);
    }
}

void Launcher::ImportPage::on_essLoadMoreButton_clicked()
{
    loadMoreEssFiles();
}

void Launcher::ImportPage::wizardStarted()
{
    mMain->hide(); // Hide the launcher

    wizardButton->setEnabled(false);
}

void Launcher::ImportPage::wizardFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (exitCode != 0 || exitStatus == QProcess::CrashExit)
        return qApp->quit();

    mMain->reloadSettings();
    wizardButton->setEnabled(true);

    mMain->show(); // Show the launcher again
}

void Launcher::ImportPage::iniImporterStarted()
{
    iniImporterButton->setEnabled(false);
}

void Launcher::ImportPage::iniImporterFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (exitCode != 0 || exitStatus == QProcess::CrashExit)
    {
        resetIniImporterProgressBar();

        QMessageBox msgBox;
        msgBox.setWindowTitle(tr("Importer finished"));
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setText(tr("Failed to import settings from INI file."));
        msgBox.exec();
    }
    else
    {
        // indicate progress finished
        iniImporterProgressBar->setMaximum(1);
        iniImporterProgressBar->setValue(1);

        // INI Importer may have changed settings, so refresh
        mMain->reloadSettings();
    }

    iniImporterButton->setEnabled(true);
}

void Launcher::ImportPage::resetIniImporterProgressBar()
{
    // set progress bar to 0 %
    iniImporterProgressBar->reset();
}

void Launcher::ImportPage::essImporterStarted()
{
    essImporterButton->setEnabled(false);
}

void Launcher::ImportPage::essImporterFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (exitCode != 0 || exitStatus == QProcess::CrashExit)
    {
        QMessageBox msgBox;
        msgBox.setWindowTitle(tr("Importer finished"));
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setText(tr("Failed to import save from ESS file."));
        msgBox.exec();
    }
    else
    {
        // ESS Importer may have changed settings, so refresh
        mMain->reloadSettings();
    }

    essImporterButton->setEnabled(true);
}

void Launcher::ImportPage::populateFileLists()
{
    QStringList iniPaths;
    mPendingSaveDirPaths.clear();

    // Detect Morrowind configuration files and build list of save folders in data directories
    for (const auto& path : mGameSettings.getDataDirs())
    {
        QDir dir(path.value);
        dir.setPath(dir.canonicalPath()); // Resolve symlinks
        findConfigFiles(dir, iniPaths);
        findSaveDirPaths(dir, mPendingSaveDirPaths);

        // Check the parent directory
        if (dir.cdUp())
        {
            findConfigFiles(dir, iniPaths);
            findSaveDirPaths(dir, mPendingSaveDirPaths);
        }
    }

    // Detect Morrowind configuration files and build list of save folders in install directories
    for (const auto& installationPath : mCfgMgr.getInstallPaths())
    {
        QDir dir(installationPath);
        dir.setPath(dir.canonicalPath()); // Resolve symlinks
        findConfigFiles(dir, iniPaths);
        findSaveDirPaths(dir, mPendingSaveDirPaths);
    }
    iniPaths.removeDuplicates();
    mPendingSaveDirPaths.removeDuplicates();

    iniImporterSettingsComboBox->clear();
    if (!iniPaths.isEmpty())
    {
        iniImporterSettingsComboBox->addItems(iniPaths);
        iniImporterButton->setEnabled(true);
    }
    else
    {
        iniImporterButton->setEnabled(false);
    }

    // Start the initial batch-load of ESS files
    mEssPaths.clear();
    mEssPathIterator.reset();
    essImporterSettingsComboBox->clear();
    loadMoreEssFiles();
}

bool Launcher::ImportPage::continueEssPathIter()
{
    while (true) // Continue until the iterator finds a path with an ESS file or runs out of paths
    {
        if (mEssPathIterator && mEssPathIterator->hasNext())
            return true;

        if (mPendingSaveDirPaths.isEmpty())
        {
            mEssPathIterator.reset();
            return false;
        }

        mEssPathIterator = std::make_unique<QDirIterator>(
            mPendingSaveDirPaths.takeFirst(), QStringList{ QStringLiteral("*.ess") }, QDir::Files);
    }
}

void Launcher::ImportPage::loadMoreEssFiles()
{
    int batchSize = 0;
    while (batchSize < sEssBatchSize && continueEssPathIter())
    {
        const QString newPath = mEssPathIterator->next();
        if (mEssPaths.contains(newPath))
            continue;

        mEssPaths.insert(newPath);
        batchSize++;
    }

    if (batchSize > 0)
    {
        QStringList essPathsList(mEssPaths.begin(), mEssPaths.end());
        essPathsList.sort(Qt::CaseInsensitive);
        essImporterSettingsComboBox->clear();
        essImporterSettingsComboBox->addItems(essPathsList);
    }

    essImporterButton->setEnabled(essImporterSettingsComboBox->count() > 0);
    essLoadMoreButton->setEnabled(continueEssPathIter());
}

void Launcher::ImportPage::saveSettings()
{
    mLauncherSettings.setImportContentSetup(addonsCheckBox->isChecked());
    mLauncherSettings.setImportFontSetup(fontsCheckBox->isChecked());
}

bool Launcher::ImportPage::loadSettings()
{
    addonsCheckBox->setChecked(mLauncherSettings.getImportContentSetup());
    fontsCheckBox->setChecked(mLauncherSettings.getImportFontSetup());
    return true;
}
