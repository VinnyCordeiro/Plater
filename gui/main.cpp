#include <QApplication>
#include <QGLFormat>
#include <QIcon>

#if defined(QT_STATIC)
#include <QtPlugin>
#if defined(_WIN32)
Q_IMPORT_PLUGIN(QWindowsIntegrationPlugin);
Q_IMPORT_PLUGIN(QWindowsVistaStylePlugin);
#endif
#endif

#include "mainwindow.h"

int main(int argc, char *argv[])
{
#ifdef Q_OS_LINUX
    // A Wayland desktop takes a window's icon from an installed .desktop file.
    // Through XWayland the program can set the icon itself, with nothing to
    // install. Some desktops set QT_QPA_PLATFORM to Wayland, so that is
    // replaced too. Run with PLATER_WAYLAND=1 to stay on Wayland.
    QByteArray platform = qgetenv("QT_QPA_PLATFORM");
    if ((platform.isEmpty() || platform.startsWith("wayland"))
            && qEnvironmentVariableIsEmpty("PLATER_WAYLAND")
            && !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
            && !qEnvironmentVariableIsEmpty("DISPLAY")) {
        qputenv("QT_QPA_PLATFORM", "xcb");
    }
#endif

    QApplication a(argc, argv);
    // For every window, including the main one
    a.setWindowIcon(QIcon(":/icon/img/plater.png"));

    QGLFormat glf = QGLFormat::defaultFormat();
    glf.setSampleBuffers(true);
    glf.setSamples(4);
    QGLFormat::setDefaultFormat(glf);

    MainWindow w;
    w.show();
    
    return a.exec();
}
