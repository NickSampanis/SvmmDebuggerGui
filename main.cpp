#include "mainwindow.h"

#include <QApplication>

extern "C" __declspec(dllexport) int QtMain(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}
