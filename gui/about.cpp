#include <QCoreApplication>
#include <QDesktopServices>
#include <QFile>
#include <QFontDatabase>
#include <QIcon>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>
#include "about.h"
#include "ui_about.h"

// Shows the third-party notices shipped next to the program
static void showLicenses(QWidget *parent, const QString &folder)
{
    QFile file(folder + "/THIRD_PARTY_NOTICES.txt");
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QDialog dialog(parent);
    dialog.setWindowTitle("Third-party licenses");
    dialog.resize(720, 500);

    QPlainTextEdit *text = new QPlainTextEdit;
    text->setReadOnly(true);
    text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    text->setPlainText(QString::fromUtf8(file.readAll()));

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    QPushButton *open = buttons->addButton("Open licenses folder", QDialogButtonBox::ActionRole);
    QObject::connect(open, &QPushButton::clicked, [folder]() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(folder + "/licenses"));
    });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(text);
    layout->addWidget(buttons);
    dialog.exec();
}

About::About(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::About)
{
    ui->setupUi(this);
    setWindowTitle("About Plater");
    setWindowIcon(QIcon(":/icon/img/plater.png"));
    // Open the links in the web browser when clicked
    foreach (QLabel *label, findChildren<QLabel*>()) {
        label->setOpenExternalLinks(true);
    }

    // The dark blue of the links is unreadable on a dark background
    if (palette().color(QPalette::Window).lightness() < 128) {
        foreach (QLabel *label, findChildren<QLabel*>()) {
            QString text = label->text();
            label->setText(text.replace("color:#0000ff", "color:#8ab4f8"));
        }
    }

    // Size to the contents, so that no text is cut off with any system font
    layout()->setSizeConstraint(QLayout::SetFixedSize);
    QImage img(":/icon/img/plater.png");
    ui->imgLabel->setPixmap(QPixmap::fromImage(img));

    // Only packages that ship the notices get the button
    QString folder = QCoreApplication::applicationDirPath();
    if (QFile::exists(folder + "/THIRD_PARTY_NOTICES.txt")) {
        QPushButton *licenses = ui->buttonBox->addButton("Third-party licenses",
                QDialogButtonBox::ActionRole);
        connect(licenses, &QPushButton::clicked, [this, folder]() {
            showLicenses(this, folder);
        });
    }
}

About::~About()
{
    delete ui;
}
