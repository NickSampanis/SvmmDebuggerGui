#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "ui_ipportform.h"
#include "SvmmRegisters.h"
#include <windows.h>
#include <QLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QInputDialog>

#pragma comment(lib, "SvmmDebuggerEngine.lib")

extern "C" __declspec(dllimport) void SendDebugMessage(DWORD MessageId, PVOID Message);
extern "C" __declspec(dllimport) int SvmmDbgInit(const char *ip, int port, HANDLE StateChangeEvent, HANDLE ContinueEvent, HANDLE IgnorePacketEvent, DWORD *DebugState);
extern "C" __declspec(dllimport) void SetSourcesDirectory(const wchar_t*Directory);
extern "C" __declspec(dllimport) void SetSymbolsDirectory(const wchar_t*Directory);
extern "C" __declspec(dllimport) void SetStepInSource();
extern "C" __declspec(dllimport) void SetStepInBinary();

CpuWidget* mCpuWidget;
//shared with dbgeng
HANDLE hStateChangeEvent, hContinueEvent, hIgnorePacketEvent;
DWORD state;

//__declspec(dllimport) void SendDebugMessage(void);

extern "C" __declspec(dllexport) void DisplayAssembly(char *Text, qulonglong Rip)
{
    mCpuWidget->DisplayAssembly(mCpuWidget, Text, Rip);
}

extern "C" __declspec(dllexport) void DisplaySourceCode(char *Filename, qulonglong Line)
{
    mCpuWidget->DisplaySourceCode(Filename, Line);
}


extern "C" __declspec(dllexport) void DisplayStack(void)
{
    mCpuWidget->DisplayStack();
}


extern "C" __declspec(dllexport) void DisplayDump(char *Text)
{
    mCpuWidget->DisplayDump(Text);
}

extern "C" __declspec(dllexport) void DisplayRegisters(struct Registers *Registers)
{
    mCpuWidget->DisplayRegisters(mCpuWidget, Registers);
}

extern "C" __declspec(dllexport) void DisplayCommand(char *Text)
{
    mCpuWidget->ParseCommand(QString(Text));
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    mCpuWidget = new CpuWidget();
    mCpuWidget->setWindowTitle(tr("CPU"));
    this->setWindowTitle("Svmm Debugger");
    mIpPortForm = new IpPortForm();

    connect(mIpPortForm, &IpPortForm::connectButtonClicked, this, &MainWindow::connectButtonClicked);

}

MainWindow::~MainWindow()
{
    delete mCpuWidget;
    delete mIpPortForm;
    delete ui;
}

void MainWindow::connectButtonClicked(const QString &ip, int port)
{
    int ret;
    hContinueEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    hStateChangeEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    hIgnorePacketEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    ret = SvmmDbgInit(ip.toStdString().c_str(), port, hStateChangeEvent, hContinueEvent, hIgnorePacketEvent, &state);

    if (!ret) {
        mCpuWidget->InitFrames();
        setCentralWidget(mCpuWidget);
        mCpuWidget->show();
        mCpuWidget->setFocus();
    }
    else {
        QMessageBox::critical(this, "Connection", "Error connecting to " + ip + ":" + QString::number(port));
    }
    mIpPortForm->close();
}

void MainWindow::on_actionConnect_Svmm_triggered()
{

    mIpPortForm->show();
    mIpPortForm->setFocus();

}


//on pause button press, take the current rip and set a break
//that should send a message from stub to SvmmDbgCheckStateChangeThread
//when the break is triggered
void MainWindow::on_actionPause_triggered()
{
    GUI_DBG_PACKET_BREAK_REQUEST pktBreakReq;
    struct Registers Registers;

    SetEvent(hIgnorePacketEvent);
    SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
    memset(&pktBreakReq, 0, sizeof(pktBreakReq));
    pktBreakReq.Addr = Registers.context._rip;
    pktBreakReq.Type = BREAK_TYPE_ASYNC;
    SendDebugMessage(GUI_DBG_TYPE_BREAK, (void *)&pktBreakReq);
    //mCpuWidget->ParseCommand("continue");
    ResetEvent(hIgnorePacketEvent);
}


void MainWindow::on_actionSource_File_Path_triggered()
{
    QString Directory = QFileDialog::getExistingDirectory();
    const wchar_t *wDirectory;

    if (!Directory.isEmpty()) {
        wDirectory = reinterpret_cast<const wchar_t *>(Directory.utf16());
        SetSourcesDirectory(wDirectory);
    }
}


void MainWindow::on_actionstepSourceCode_triggered()
{
    ui->actionstepBinary->setChecked(false);
    SetStepInSource();
}


void MainWindow::on_actionstepBinary_triggered()
{
    ui->actionstepSourceCode->setChecked(false);
    SetStepInBinary();
}


void MainWindow::on_actionaction_take_snapshot_triggered()
{
    /*
    bool ok;

    QString Filename = QInputDialog::getText(this, "Take System Dump - Snapshot", "Snapshot Folder Name: ", QLineEdit::Normal, "", &ok);
    if (ok && !Filename.isEmpty()) {
        QMessageBox::critical(this, "Snapshot", Filename);
    }
    */
    QString Directory = QFileDialog::getExistingDirectory(this, "Select Snapshots Directory");
    if (!Directory.isEmpty()) {
        QDir dir;
        int counter = 1;
        while (dir.exists(Directory + "/snapshot" + QString::number(counter))) {
            counter++;
        }
        dir.mkdir((Directory + "/snapshot" + QString::number(counter)));
        SendDebugMessage(GUI_DBG_TYPE_TAKE_SNAPSHOT, (void *)(Directory + "/snapshot" + QString::number(counter)).toLatin1().data());
        QMessageBox::information(this, "Snapshot", "Snapshot taken!");
    }
}

void MainWindow::on_actionRestore_System_Dump_Snapshot_triggered()
{
    //struct Registers Registers;
    QString folderPath = QFileDialog::getExistingDirectory(this, "Select Snapshots Directory");
    if (!folderPath.isEmpty()) {
        QDir dir(folderPath);
        QStringList snapshotDirs = dir.entryList(QStringList() << "snapshot*", QDir::Dirs | QDir::NoDotAndDotDot);
        if (snapshotDirs.isEmpty()) {
           QMessageBox::warning(this, "No Snapshots", "No subdirectories starting with 'snapshot' found.");
           return;
        }
        // Show a selection box with snapshot directories
        bool ok;
        QString selectedSnapshot = QInputDialog::getItem(this, "Select a Snapshot",
                                                                 "Choose a snapshot folder:",
                                                                 snapshotDirs, 0, false, &ok);
        if (ok && !selectedSnapshot.isEmpty()) {
            SendDebugMessage(GUI_DBG_TYPE_RESTORE_SNAPSHOT, (void *)selectedSnapshot.toLatin1().data());
            //SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
            //DisplayRegisters(&Registers);
            SendDebugMessage(GUI_DBG_TYPE_STATE_CHANGE_REQ, (void *)NULL);
            QMessageBox::information(this, "Snapshot", "Snapshot restored!");
        }
    }
}

