#include <sstream>
#include <QPushButton>
#include "wizard.h"
#include "ui_wizard.h"
#include "viewer.h"
#include <stl/StlFactory.h>

Wizard::Wizard(QString stl_, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Wizard),
    viewer(NULL),
    stl(stl_),
    fitWarning(NULL),
    skipped(false)
{
    ui->setupUi(this);
    setWindowTitle(QString("Importing %1").arg(stl));
    setWindowIcon(QIcon(":/icon/img/plater.png"));
    ui->grid->setColumnStretch(0, 1);

    setOrientation("bottom");
}

Wizard::~Wizard()
{
    if (viewer != NULL) {
        delete viewer;
    }
    delete ui;
}

void Wizard::setOrientation(string orientation_)
{
    orientation = orientation_;

    try {
        model = loadModelFromFile(stl.toUtf8().data());
    } catch (const std::string &message) {
        error = QString::fromStdString(message);
        return;
    }
    model = model.putFaceOnPlate(orientation);
    model = model.center();

    if (viewer == NULL) {
        viewer = new Viewer(15);
        ui->zone->addWidget(viewer);
    }

    viewer->setModel(&model);
    viewer->updateGL();
    viewer->show();
    ui->zone->update();
    ui->grid->update();
    updateFitWarning();
}

QString Wizard::loadError() const
{
    return error;
}

void Wizard::setFitCheck(std::function<bool(const std::string &)> check)
{
    fitCheck = check;
    updateFitWarning();
}

void Wizard::updateFitWarning()
{
    if (!fitCheck) {
        return;
    }
    if (fitWarning == NULL) {
        fitWarning = new QLabel("<font color=\"red\">This part doesn't fit on the plate "
                "this way up. Try another side.</font>");
        fitWarning->setWordWrap(true);
        // Only as tall as its text, so the preview keeps the space
        fitWarning->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
        ui->zone->addWidget(fitWarning);
    }
    skipped = !fitCheck(orientation);
    fitWarning->setVisible(skipped);
    ui->buttonBox->button(QDialogButtonBox::Ok)->setText(skipped ? "Skip" : "OK");
}

bool Wizard::isSkipped() const
{
    return skipped;
}

void Wizard::setPlateDimension(float width, float height)
{
    if (viewer != NULL) {
        viewer->setPlateDimension(width, height);
    }
}

void Wizard::setCircularPlateDiameter(float diameter)
{
    if (viewer != NULL) {
        viewer->setCircularPlateDiameter(diameter);
    }
}

void Wizard::on_front_clicked()
{
    setOrientation("front");
}

void Wizard::on_bottom_clicked()
{
    setOrientation("bottom");
}

void Wizard::on_top_clicked()
{
    setOrientation("top");
}

void Wizard::on_back_clicked()
{
    setOrientation("back");
}

void Wizard::on_left_clicked()
{
    setOrientation("left");
}

void Wizard::on_right_clicked()
{
    setOrientation("right");
}


QString Wizard::getPartFilename()
{
    return stl;
}

int Wizard::getQuantity()
{
    return ui->quantity->text().toInt();
}

QString Wizard::getPartOptions()
{
    std::ostringstream oss;
    oss << ui->quantity->text().toInt();

    if (orientation != "bottom") {
        oss << " ";
        oss << orientation;
    }

    return QString::fromStdString(oss.str());
}
