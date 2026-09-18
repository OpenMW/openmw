#include "importpage.hpp"

#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QMessageBox>

#include <components/files/configurationmanager.hpp>
#include <components/files/qtconversion.hpp>
#include <components/misc/constants.hpp>

#include <optional>

namespace
{
    void findConfigurationFiles(const QDir& dir, QStringList& iniPaths)
    {
        if (dir.exists(QStringLiteral("Morrowind.ini")))
            iniPaths.append(QDir::toNativeSeparators(dir.absoluteFilePath(QStringLiteral("Morrowind.ini"))));
    }

    void findSaveFiles(const QDir& dir, QStringList& essPaths)
    {
        const QFileInfoList essFiles = dir.entryInfoList({ QStringLiteral("*.ess") }, QDir::Files);
        for (const QFileInfo& info : essFiles)
            essPaths.append(QDir::toNativeSeparators(info.absoluteFilePath()));
    }

    void processDirectory(const QDir& dir, QStringList& iniPaths, QStringList& essPaths)
    {
        if (!dir.exists())
            return;

        // Find config files in the directory
        findConfigurationFiles(dir, iniPaths);

        // Find save files if there's a Saves subdirectory
        const QDir savesDir(dir.filePath(QStringLiteral("Saves")));
        if (savesDir.exists())
            findSaveFiles(savesDir, essPaths);
    }

    std::optional<std::filesystem::path> findSaveCopyDestination(
        const std::filesystem::path& source, const std::filesystem::path& outputDir)
    {
        const std::uintmax_t sourceSize = std::filesystem::file_size(source);
        std::filesystem::path destination = outputDir / source.filename();

        for (int suffix = 1; std::filesystem::exists(destination); ++suffix)
        {
            // Skip saves with the same name and size
            if (std::filesystem::file_size(destination) == sourceSize)
                return std::nullopt;

            std::filesystem::path name = source.stem();
            name += Files::pathFromQString(QStringLiteral("_%1").arg(suffix, 3, 10, QLatin1Char('0')));
            name += source.extension();
            destination = outputDir / name;
        }

        return destination;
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

    populateFileLists();
    loadSettings();
}

Launcher::ImportPage::~ImportPage()
{
    delete mWizardInvoker;
    delete mIniImporterInvoker;
    delete mEssImporterInvoker;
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
    QString browsePath = iniImporterSettingsComboBox->currentText();
    if (browsePath.isEmpty())
        browsePath = QDir::currentPath();

    QString iniFile = QFileDialog::getOpenFileName(this, QObject::tr("Select configuration file"), browsePath,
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
    if (essImporterSettingsComboBox->currentText().isEmpty())
        return;

    mMain->writeSettings();

    // Construct the arguments to run the ESS Importer
    QStringList arguments;
    arguments.append(QString("--encoding"));
    arguments.append(mGameSettings.value(QString("encoding"), { "win1252" }).value);
    arguments.append(QString("--load-savegame"));
    arguments.append(essImporterSettingsComboBox->currentText());

    qDebug() << "arguments " << arguments;

    if (mEssImporterInvoker->startProcess(QLatin1String("openmw"), arguments, true))
        return qApp->quit();
}

void Launcher::ImportPage::on_essBrowseButton_clicked()
{
    QString browsePath = essImporterSettingsComboBox->currentText();
    if (browsePath.isEmpty())
        browsePath = QDir::currentPath();

    QString essFile = QFileDialog::getOpenFileName(
        this, QObject::tr("Select save file"), browsePath, QString(tr("Morrowind save file (*.ess)")));

    if (essFile.isEmpty())
        return;

    QFileInfo info(essFile);

    if (!info.exists() || !info.isReadable())
        return;

    const QString path(QDir::toNativeSeparators(info.absoluteFilePath()));

    if (essImporterSettingsComboBox->findText(path) == -1)
    {
        mEssPaths.append(path);
        essImporterSettingsComboBox->addItem(path);
        essImporterSettingsComboBox->setCurrentIndex(essImporterSettingsComboBox->findText(path));
        essImporterButton->setEnabled(true);
        essCopyButton->setEnabled(true);
    }
}

void Launcher::ImportPage::on_essCopyButton_clicked()
{
    const int fileCount = mEssPaths.size();
    if (fileCount == 0)
        return;

    essCopyProgressBar->setMaximum(fileCount);
    essCopyProgressBar->setValue(0);

    // The engine has special handling for this directory in the save dialog box
    const std::filesystem::path outputPath = mCfgMgr.getUserDataPath() / "saves" / Constants::UnimportedSavesDir;

    try
    {
        std::filesystem::create_directories(outputPath);
    }
    catch (const std::exception&)
    {
        QMessageBox msgBox;
        msgBox.setWindowTitle(tr("Save copy failed"));
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setText(
            tr("<html><head/><body><p><b>Could not open or create %1 for writing </b></p>"
               "<p>Please make sure you have the right permissions "
               "and try again.</p></body></html>")
                .arg(Files::pathToQString(outputPath).toHtmlEscaped()));
        msgBox.exec();
        return;
    }

    essImporterGroup->setEnabled(false);

    int copied = 0;
    int skipped = 0;
    QStringList failures;

    for (int i = 0; i < fileCount; ++i)
    {
        const QString& essPath = mEssPaths.at(i);
        try
        {
            const std::filesystem::path source = Files::pathFromQString(essPath);
            if (const std::optional<std::filesystem::path> destination = findSaveCopyDestination(source, outputPath))
            {
                std::filesystem::copy_file(source, *destination);
                copied++;
            }
            else
                skipped++;
        }
        catch (const std::exception&)
        {
            failures.append(essPath.toHtmlEscaped());
        }

        essCopyProgressBar->setValue(i + 1);
        qApp->processEvents();
    }

    QString report = "<html><head/><body>"
        + tr("<p><b>Copied %1 of %2 found saves to %3. </b></p>")
              .arg(copied)
              .arg(fileCount)
              .arg(QDir::toNativeSeparators(Files::pathToQString(outputPath)).toHtmlEscaped());
    if (skipped > 0)
        report += tr("<p>%1 saves were previously copied to the save directory. </p>").arg(skipped);

    if (!failures.isEmpty())
    {
        constexpr int failuresDisplayLimit = 10;
        int failureCount = failures.size();
        if (failureCount > failuresDisplayLimit)
        {
            failures.erase(failures.begin() + failuresDisplayLimit, failures.end());
            failures.append(QStringLiteral("..."));
        }
        report += tr("<p>%1 saves could not be copied:</p><p>%2</p>")
                      .arg(failureCount)
                      .arg(failures.join(QStringLiteral("<br/>")));
    }
    report += "</body></html>";

    QMessageBox msgBox;
    msgBox.setWindowTitle(tr("Save copy finished"));
    msgBox.setStandardButtons(QMessageBox::Ok);
    msgBox.setIcon(failures.isEmpty() ? QMessageBox::Information : QMessageBox::Warning);
    msgBox.setText(report);
    msgBox.exec();

    essImporterGroup->setEnabled(true);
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

void Launcher::ImportPage::populateFileLists()
{
    // Detect Morrowind configuration files and saves in data directories
    QStringList iniPaths;
    mEssPaths.clear();
    for (const auto& dataDirPath : mGameSettings.getDataDirs())
    {
        QDir dir(dataDirPath.value);
        dir.setPath(dir.canonicalPath()); // Resolve symlinks
        processDirectory(dir, iniPaths, mEssPaths);

        // Find files in the parent directory
        if (dir.cdUp())
            processDirectory(dir, iniPaths, mEssPaths);
    }

    // Detect Morrowind configuration files and saves in install directories
    for (const auto& installationPath : mCfgMgr.getInstallPaths())
    {
        QDir dir(installationPath);
        dir.setPath(dir.canonicalPath()); // Resolve symlinks
        processDirectory(dir, iniPaths, mEssPaths);
    }

    iniPaths.removeDuplicates();
    mEssPaths.removeDuplicates();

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

    essImporterSettingsComboBox->clear();
    if (!mEssPaths.isEmpty())
    {
        essImporterSettingsComboBox->addItems(mEssPaths);
        essImporterButton->setEnabled(true);
        essCopyButton->setEnabled(true);
        essCopyProgressBar->setMaximum(mEssPaths.size());
        essCopyProgressBar->setFormat(QStringLiteral("%v / %m"));
    }
    else
    {
        essImporterButton->setEnabled(false);
        essCopyButton->setEnabled(false);
        essCopyProgressBar->setMaximum(1);
        essCopyProgressBar->setFormat(QString());
    }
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
