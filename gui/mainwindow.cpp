#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <log.h>
#include <util.h>
#include <viewer.h>
#include <wizard.h>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#if defined(_WIN32) || defined(_WIN64)
    #include <direct.h>
    #define chdir _chdir
#else
#include <unistd.h>

#ifndef PLATER_VERSION
#define PLATER_VERSION "dev"
#endif
#endif

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    enabled(true),
    errorShown(false),
    worker(),
    wizard(NULL),
    platesViewer(NULL)
{
    workingDirectory = "";
    ui->setupUi(this);
    ui->message->hide();
    ui->message->setWordWrap(true);
    // The text never dictates the width of the window
    ui->message->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    ui->progressBar->hide();
    setWindowTitle("Plater " PLATER_VERSION);

    about = new About;

    connect(&worker, SIGNAL(workerEnd()), this, SLOT(on_worker_end()));
    connect(ui->actionAbout, SIGNAL(triggered()), this, SLOT(on_about()));

    timer = new QTimer(this);
    connect(timer, SIGNAL(timeout()), this, SLOT(timeOutSlot()));
    timer->start(250);
    updatePlateEnable();

    checkFit = new QCheckBox("Warn about parts that don't fit when opening them");
    ui->settings->addWidget(checkFit);

    ui->nbThreads->setText(QString("%1").arg(QThread::idealThreadCount()));

    connect(ui->parts, &QTextEdit::textChanged, this, [this]() { clearError(); });
    foreach (QLineEdit *edit, findChildren<QLineEdit*>()) {
        connect(edit, &QLineEdit::textChanged, this, [this]() { clearError(); });
    }
    foreach (QAbstractButton *button, findChildren<QAbstractButton*>()) {
        if (button->isCheckable()) {
            connect(button, &QAbstractButton::toggled, this, [this]() { clearError(); });
        }
    }

    ui->randomIterations->setEnabled(false);

    // Loading config.json at startup
    on_actionLoad_configuration_triggered();
}

MainWindow::~MainWindow()
{
    if (wizard != NULL) {
        delete wizard;
    }
    if (platesViewer != NULL) {
        delete platesViewer;
    }
    delete about;
    delete ui;
}

// Get the singleton instance of MainWindow
MainWindow *MainWindow::instance()
{
    foreach (QWidget *w, qApp->topLevelWidgets()) {
        if (MainWindow* mw = qobject_cast<MainWindow *>(w)) {
            return mw;
        }
    }
    return nullptr;
}

void MainWindow::updatePlateEnable()
{
    if (ui->circularPlate->isChecked()) {
        ui->plateWidth->setEnabled(false);
        ui->plateHeight->setEnabled(false);
        ui->diameter->setEnabled(true);
    } else {
        ui->plateWidth->setEnabled(true);
        ui->plateHeight->setEnabled(true);
        ui->diameter->setEnabled(false);
    }
}

void MainWindow::enableAll(bool enable)
{
    enabled = enable;
    ui->parts->setEnabled(enable);
    ui->outputDirectory->setEnabled(enable);
    ui->outputDirectoryButton->setEnabled(enable);
    ui->plateHeight->setEnabled(enable);
    ui->plateWidth->setEnabled(enable);
    ui->stlRadio->setEnabled(enable);
    ui->ppmRadio->setEnabled(enable);
    ui->precision->setEnabled(enable);
    ui->spacing->setEnabled(enable);
    ui->bruteForceSpacing->setEnabled(enable);
    ui->bruteForceAngle->setEnabled(enable);
    ui->randomIterations->setEnabled(enable && ui->multipleSort->isChecked());
    ui->circularPlate->setEnabled(enable);
    ui->diameter->setEnabled(enable);
    ui->nbThreads->setEnabled(enable);
    checkFit->setEnabled(enable);

    if (enable) {
        updatePlateEnable();
        ui->runButton->setText("Run");
    } else {
        ui->runButton->setText("Cancel");
    }
}

// The same style on every theme, so that only the color tells the stages apart
static QString progressStyle(const char *color)
{
    return QString("QProgressBar { border: 1px solid #999; border-radius: 2px;"
            " text-align: center; } QProgressBar::chunk { background-color: %1; }").arg(color);
}

// Lets long paths, which have no spaces, wrap after each separator
static QString breakable(QString text)
{
    return text.replace("/", QString("/") + QChar(0x200B))
               .replace("\\", QString("\\") + QChar(0x200B));
}

void MainWindow::showError(string error)
{
    QString text = breakable(QString::fromStdString(error));
    ui->message->setText("<font color=\"red\">" + text + "</font>");
    ui->message->show();
    errorShown = true;
}

void MainWindow::showSuccess(string success)
{
    success = "<font color=\"green\"> " + success + "</font>";
    errorShown = false;
    ui->message->setText(QString::fromStdString(success));
    ui->message->show();
}

void MainWindow::showMessage(string msg)
{
    errorShown = false;
    ui->message->setText(QString::fromStdString(msg));
    ui->message->show();
}

void MainWindow::clearError()
{
    if (errorShown && !worker.working) {
        ui->message->hide();
        errorShown = false;
    }
}

void MainWindow::wizardNext()
{
    if (stls.size() == 0) {
        return;
    }
    QString stl = stls.last();
    stls.pop_back();

    if (stl != "" && QFile::exists(stl)) {
        QByteArray geometry;
        bool hadWizard = false;
        if (wizard != NULL) {
            hadWizard = true;
            geometry = wizard->saveGeometry();
            wizard->close();
            delete wizard;
        }

        wizard = new Wizard(stl);
        if (!wizard->loadError().isEmpty()) {
            QMessageBox::warning(this, "Can't open part", wizard->loadError());
            delete wizard;
            wizard = NULL;
            wizardNext();
            return;
        }
        connect(wizard, SIGNAL(accepted()), this, SLOT(on_wizard_accept()));
        wizard->show();
        wizard->restoreGeometry(geometry);

        if (isCircular()) {
            wizard->setCircularPlateDiameter(getPlateDiameter());
        } else {
            wizard->setPlateDimension(getPlateWidth(), getPlateHeight());
        }

        if (checkFit->isChecked()) {
            std::string file = stl.toStdString();
            wizard->setFitCheck([this, file](const std::string &orientation) {
                return partFits(file, orientation);
            });
        }
    }
}

// Add all parts from the list by invoking wizardNext() for each file.
void MainWindow::addParts(QStringList stls)
{
    clearError();
    this->stls = stls;
    wizardNext();
}

bool MainWindow::isCircular()
{
    return ui->circularPlate->isChecked();
}

float MainWindow::getPlateDiameter()
{
    return ui->diameter->text().toFloat();
}

float MainWindow::getPlateWidth()
{
    return ui->plateWidth->text().toFloat();
}

float MainWindow::getPlateHeight()
{
    return ui->plateHeight->text().toFloat();
}

void MainWindow::applyPlateSettings(Plater::Request &request)
{
    if (isCircular()) {
        request.setPlateSize(getPlateDiameter(), getPlateDiameter());
        request.plateMode = PLATE_MODE_CIRCLE;
    } else {
        request.setPlateSize(getPlateWidth(), getPlateHeight());
        request.plateMode = PLATE_MODE_RECTANGLE;
    }
    request.plateDiameter = getPlateDiameter()*1000;
    request.spacing = ui->spacing->text().toFloat()*1000;
    request.precision = ui->precision->text().toFloat()*1000;
    request.delta = ui->bruteForceSpacing->text().toFloat()*1000;
    request.deltaR = DEG2RAD(ui->bruteForceAngle->text().toFloat());
}

bool MainWindow::partFits(const std::string &filename, const std::string &orientation)
{
    Plater::Request request;
    applyPlateSettings(request);
    // With invalid settings there is nothing meaningful to check
    if (request.precision <= 0 || request.delta <= 0 || request.deltaR <= 0) {
        return true;
    }

    Plater::Part part;
    try {
        return request.loadPart(&part, filename, orientation);
    } catch (const std::string &) {
        return true;
    }
}

void MainWindow::on_outputDirectoryButton_clicked()
{
    ui->outputDirectory->setText(QFileDialog::getExistingDirectory());
}

void MainWindow::on_runButton_clicked()
{
    if (enabled) {
        enableAll(false);
        increaseVerboseLevel();
        applyPlateSettings(worker.request);
        worker.request.pattern = ui->outputDirectory->text().toStdString() + "/plate_%03d";
        worker.request.randomIterations = ui->randomIterations->text().toInt();
        worker.parts = ui->parts->toPlainText().toStdString();
        worker.request.nbThreads = qMax(1, ui->nbThreads->text().toInt());

        if (ui->singleSort->isChecked()) {
            worker.request.sortMode = REQUEST_SINGLE_SORT;
        } else {
            worker.request.sortMode = REQUEST_MULTIPLE_SORTS;
        }

        if (ui->ppmRadio->isChecked()) {
            worker.request.mode = REQUEST_PPM;
        } else {
            worker.request.mode = REQUEST_STL;
        }

        worker.request.platesInfo = ui->outputCsv->isChecked();

        showSuccess("Working...");
        ui->progressBar->setStyleSheet(progressStyle("#4caf50"));
        ui->progressBar->setValue(0);
        worker.start();
    } else {
        worker.request.cancel = true;
    }
}

void MainWindow::on_partBrowse_clicked()
{
    stls = QFileDialog::getOpenFileNames(this, "Select a part", workingDirectory, "*.stl *.STL");
    if (!stls.isEmpty()) {
        clearError();
    }
    wizardNext();
}

void MainWindow::on_worker_end()
{
    if (worker.request.hasError) {
        showError(worker.request.error);
    } else {
        if (worker.request.cancel) {
            showSuccess("Generation cancelled");
        } else {
            ostringstream oss;
            oss << "Generation over, generated " << worker.request.plates << " plates.";
            showSuccess(oss.str());

            if (ui->viewAfter->isChecked()) {
                if (platesViewer != NULL) {
                    platesViewer->close();
                    delete platesViewer;
                }
                platesViewer = new PlatesViewer();
                if (isCircular()) {
                    platesViewer->setCircularPlateDiameter(getPlateDiameter());
                } else {
                    platesViewer->setPlateDimension(getPlateWidth(), getPlateHeight());
                }
                platesViewer->setPlates(worker.request.generatedFiles);
                platesViewer->show();
            }
        }
    }
    enableAll(true);
}

void MainWindow::on_about()
{
    about->show();
}

void MainWindow::on_wizard_accept()
{
    QString parts = ui->parts->toPlainText();
    wizard->close();

    if (!wizard->isSkipped() && wizard->getQuantity() > 0) {
        QString part = wizard->getPartFilename();
        QString partOptions = wizard->getPartOptions();
        string directory = getDirectory(part.toStdString());

        if (parts.trimmed() == "") {
            workingDirectory = QString::fromStdString(directory);
            chdir(workingDirectory.toUtf8().data());
        }
        if (directory == workingDirectory.toStdString()) {
            part = QString::fromStdString(getBasename(part.toStdString()));
        }

        parts += part + " " + partOptions + "\n";
        ui->parts->setText(parts);
    }

#if QT_VERSION >= QT_VERSION_CHECK(5, 10, 0)
    QMetaObject::invokeMethod(this, &MainWindow::wizardNext, Qt::QueuedConnection);
#else
    QMetaObject::invokeMethod(this, "wizardNext", Qt::QueuedConnection);
#endif
}

void MainWindow::on_saveButton_clicked()
{
    QString filename = QFileDialog::getSaveFileName(this, "Select where to save plater.conf", workingDirectory + "/plater.conf");
    QString configuration = ui->parts->toPlainText();

    QFile conf(filename);
    conf.open(QIODevice::WriteOnly);
    conf.write(configuration.toStdString().c_str());
    conf.close();
}

void MainWindow::on_openButton_clicked()
{
    QString filename = QFileDialog::getOpenFileName(this, "Select a plater.conf", workingDirectory);

    QFile conf(filename);
    conf.open(QIODevice::ReadOnly);
    ui->parts->setText(conf.readAll());
    conf.close();

    workingDirectory = QString::fromStdString(getDirectory(filename.toStdString()));
    chdir(workingDirectory.toStdString().c_str());
}

void MainWindow::on_clearButton_clicked()
{
    ui->parts->setText("");
}

void MainWindow::timeOutSlot()
{
    if (worker.working && worker.request.saving) {
        ostringstream oss;
        oss << "Current solution: " << worker.request.plates << " plates (saving plates)";
        showMessage(oss.str());
        ui->progressBar->setStyleSheet(progressStyle("#3d8ee8"));
        int total = worker.request.saveTotal;
        ui->progressBar->show();
        ui->progressBar->setValue(total > 0 ? 100*worker.request.saveDone/total : 0);
    } else if (worker.working) {
        ui->progressBar->setStyleSheet(progressStyle("#4caf50"));
        if (worker.request.solution != NULL) {
            ostringstream oss;
            oss << "Current solution: " << worker.request.solution->countPlates() << " plates";
            showMessage(oss.str());
        }
        float value = 100*(worker.request.placerCurrent/(float)worker.request.placersCount);
        ui->progressBar->show();
        ui->progressBar->setValue(value);
    } else {
        ui->progressBar->hide();
    }
}

void MainWindow::on_circularPlate_clicked()
{
    updatePlateEnable();
}

void MainWindow::on_actionQuit_triggered()
{
    close();
}

void MainWindow::on_actionAdd_parts_triggered()
{
    on_partBrowse_clicked();
}

void MainWindow::on_actionOpen_plater_conf_triggered()
{
    on_openButton_clicked();
}

void MainWindow::on_actionSave_triggered()
{
    on_saveButton_clicked();
}

void MainWindow::on_singleSort_clicked()
{
    ui->randomIterations->setEnabled(false);
}

void MainWindow::on_multipleSort_clicked()
{
    ui->randomIterations->setEnabled(true);
}

// config.json in the user's settings folder, which is always writable
static QString configurationFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
        + "/config.json";
}

void MainWindow::on_actionSave_configuration_triggered()
{
    QJsonObject json;

    // Settings
    json["plateWidth"] = ui->plateWidth->text();
    json["plateHeight"] = ui->plateHeight->text();
    json["circular"] = ui->circularPlate->isChecked() ? "yes" : "no";
    json["diameter"] = ui->diameter->text();
    json["outputDirectory"] = ui->outputDirectory->text();

    // Advanced settings
    json["partsSpacing"] = ui->spacing->text();
    json["precision"] = ui->precision->text();
    json["bruteForceSpacing"] = ui->bruteForceSpacing->text();
    json["bruteForceAngle"] = ui->bruteForceAngle->text();
    json["threads"] = ui->nbThreads->text();
    json["sortMode"] = ui->singleSort->isChecked() ? "single" : "multiple";
    json["randomIterations"] = ui->randomIterations->text();
    json["outputType"] = ui->stlRadio->isChecked() ? "stl" : "csv";
    json["checkFitOnOpen"] = checkFit->isChecked() ? "yes" : "no";
    json["outputPlatesCsv"] = ui->outputCsv->isChecked() ? "yes" : "no";

    QJsonDocument doc(json);
    QString filename = configurationFile();
    QDir().mkpath(QFileInfo(filename).absolutePath());
    QByteArray data = doc.toJson(QJsonDocument::Indented);
    QSaveFile file(filename);
    if (file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit()) {
        showSuccess(("Configuration saved to " + breakable(filename)).toStdString());
    } else {
        QMessageBox::warning(this, "Can't save the configuration",
                "Can't write " + filename + ": " + file.errorString());
    }
}

void MainWindow::on_actionLoad_configuration_triggered()
{
    // Older versions saved config.json in the folder the program started in
    QString filename = configurationFile();
    if (!QFile::exists(filename)) {
        filename = "config.json";
    }

    if (QFile::exists(filename)) {
        QFile file(filename);
        file.open(QIODevice::ReadOnly);
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isObject())  {
            QJsonObject json = doc.object();

            // Settings
            if (json.contains("plateWidth"))
                ui->plateWidth->setText(json["plateWidth"].toString());
            if (json.contains("plateHeight"))
                ui->plateHeight->setText(json["plateHeight"].toString());
            if (json.contains("circular")) {
                ui->circularPlate->setChecked(json["circular"].toString() == "yes");
            }
            if (json.contains("diameter")) {
                ui->diameter->setText(json["diameter"].toString());
            }
            if (json.contains("outputDirectory")) {
                ui->outputDirectory->setText(json["outputDirectory"].toString());
            }

            // Advanced settings
            if (json.contains("partsSpacing"))
                ui->spacing->setText(json["partsSpacing"].toString());
            if (json.contains("precision"))
                ui->precision->setText(json["precision"].toString());
            if (json.contains("bruteForceSpacing"))
                ui->bruteForceSpacing->setText(json["bruteForceSpacing"].toString());
            if (json.contains("bruteForceAngle"))
                ui->bruteForceAngle->setText(json["bruteForceAngle"].toString());
            if (json.contains("threads"))
                ui->nbThreads->setText(json["threads"].toString());
            if (json.contains("sortMode")) {
                if (json["sortMode"].toString() == "single") {
                    ui->singleSort->setChecked(true);
                } else {
                    ui->multipleSort->setChecked(true);
                }
            }
            if (json.contains("randomIterations")) {
                ui->randomIterations->setText(json["randomIterations"].toString());
            }
            if (json.contains("outputType")) {
                if (json["outputType"] == "stl") {
                    ui->stlRadio->setChecked(true);
                } else {
                    ui->ppmRadio->setChecked(true);
                }
            }
            if (json.contains("checkFitOnOpen")) {
                checkFit->setChecked(json["checkFitOnOpen"].toString() == "yes");
            }
            if (json.contains("outputPlatesCsv")) {
                ui->outputCsv->setChecked(json["outputPlatesCsv"].toString() == "yes");
            }
        }
    }

    // Updating UI accordingly
    updatePlateEnable();
    ui->randomIterations->setEnabled(ui->multipleSort->isChecked());
}
