#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "cpuwidget.h"
#include "ipportform.h"

class CPUWidget;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_actionConnect_Svmm_triggered();
    void MainWindow::connectButtonClicked(const QString &ip, int port);
    void on_actionPause_triggered();

    void on_actionSource_File_Path_triggered();

    void on_actionstepSourceCode_triggered();

    void on_actionstepBinary_triggered();

    void on_actionaction_take_snapshot_triggered();

    void on_actionRestore_System_Dump_Snapshot_triggered();

private:
    Ui::MainWindow *ui;
    IpPortForm *mIpPortForm;
    QLayout *mMainLayout;
};
#endif // MAINWINDOW_H
