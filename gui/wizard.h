#ifndef WIZARD_H
#define WIZARD_H

#include <QDialog>
#include <QLabel>
#include <functional>
#include <stl/StlFactory.h>
#include "viewer.h"

namespace Ui {
class Wizard;
}

class Wizard : public QDialog
{
    Q_OBJECT
    
public:
    explicit Wizard(QString stl, QWidget *parent = 0);
    ~Wizard();
    void setOrientation(std::string orientation);
    QString getPartFilename();
    QString getPartOptions();

    int getQuantity();
    // True if the part doesn't fit: the OK button then reads "Skip"
    bool isSkipped() const;
    void setPlateDimension(float width, float height);
    void setCircularPlateDiameter(float diameter);

    // Why the file couldn't be loaded, empty if it was
    QString loadError() const;
    // Enables the "doesn't fit" warning; check() takes the orientation
    void setFitCheck(std::function<bool(const std::string &)> check);
    
private slots:
    void on_front_clicked();
    void on_bottom_clicked();
    void on_top_clicked();
    void on_back_clicked();
    void on_left_clicked();
    void on_right_clicked();

private:
    QString stl;
    std::string orientation;
    Ui::Wizard *ui;
    Model model;
    Viewer *viewer;
    QString error;
    std::function<bool(const std::string &)> fitCheck;
    QLabel *fitWarning;
    bool skipped;

    void updateFitWarning();
};

#endif // WIZARD_H
