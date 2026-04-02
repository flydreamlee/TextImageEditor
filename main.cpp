#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Text Image Editor");
    app.setOrganizationName("Qt5Demo");

    MainWindow w;
    w.show();

    return app.exec();
}
