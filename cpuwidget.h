#ifndef CPUWIDGET_H
#define CPUWIDGET_H

#include <QWidget>
//#include "ui_cpuwidget.h"
#include "disassemblyscrollhandler.h"
#include "SvmmRegisters.h"
#include <Windows.h>
#include <qtimer.h>

#define GUI_DBG_TYPE_READ_REGISTERS			0
#define GUI_DBG_TYPE_WRITE_REGISTERS		1
#define GUI_DBG_TYPE_READ_MEMORY			2
#define GUI_DBG_TYPE_WRITE_MEMORY			3
#define GUI_DBG_TYPE_STEP_IN				4
#define GUI_DBG_TYPE_STEP_OUT				5
#define GUI_DBG_TYPE_INIT_REQ				6
#define GUI_DBG_TYPE_INIT_REP				7
#define GUI_DBG_TYPE_STEP_INTO				8
#define GUI_DBG_TYPE_STEP_OVER				9
#define GUI_DBG_TYPE_RUN					10
#define GUI_DBG_TYPE_BREAK                  11
#define GUI_DBG_TYPE_PRINT					12
#define GUI_DBG_TYPE_READ_MSR_REGISTERS		13
#define GUI_DBG_TYPE_WRITE_MSR_REGISTERS	14
#define GUI_DBG_TYPE_STATE_CHANGE_REQ       15
#define GUI_DBG_TYPE_STATE_CHANGE_REP       16
#define GUI_DBG_TYPE_LOAD_MODULE            17
#define GUI_DBG_TYPE_WRITE_FILE             18
#define GUI_DBG_TYPE_READ_IDT               19
#define GUI_DBG_TYPE_READ_IOAPIC            20
#define GUI_DBG_TYPE_READ_PIC               21
#define GUI_DBG_TYPE_READ_MODULE_LIST       22
#define GUI_DBG_TYPE_READ_STRUCTURE         23
#define GUI_DBG_TYPE_READ_MODULE            24
#define GUI_DBG_TYPE_TAKE_SNAPSHOT			25
#define GUI_DBG_TYPE_RESTORE_SNAPSHOT		26
#define GUI_DBG_TYPE_SHOW_PTE               27
#define GUI_DBG_TYPE_CALL_STACK             28
#define GUI_DBG_TYPE_SHOW_VM                29


#define GUI_DBG_MAX_PACKET_DATA_SIZE		4096

__pragma(pack(push, 1))
#define MEMORY_TYPE_VA          (1 << 0)
#define MEMORY_TYPE_PA          (1 << 1)
#define MEMORY_TYPE_MSR         (1 << 2)
#define MEMORY_TYPE_MODULE      (1 << 3)

#define BREAK_TYPE_SOFT         (1 << 0)
#define BREAK_TYPE_HARD_WRITE   (1 << 1)
#define BREAK_TYPE_HARD_READ    (1 << 2)
#define BREAK_TYPE_HARD_EXECUTE (1 << 3)
#define BREAK_TYPE_REMOVE       (1 << 4)
#define BREAK_TYPE_MODULE       (1 << 5)
#define BREAK_TYPE_SHOW         (1 << 6)
#define BREAK_TYPE_ASYNC        (1 << 7)

#define DISPLAY_FORMAT_HEX       0
#define DISPLAY_FORMAT_ASCII     1
#define DISPLAY_FORMAT_UNICODE   2

#define STATE_RUN       0
#define STATE_STEP_IN   1
#define STATE_STEP_OVER 2
#define STATE_BREAK     3

typedef struct _GUI_DBG_PACKET_READ_REQUEST {
    ULONG64 Addr;
    ULONG64 Size;
    CHAR *ModuleName;
    CHAR *FunctionName;
    BYTE Align;
    BYTE Type;
    BYTE Format;
} GUI_DBG_PACKET_READ_REQUEST, * PGUI_DBG_PACKET_READ_REQUEST;

typedef struct _GUI_DBG_PACKET_WRITE_REQUEST {
    ULONG64 Addr;
    ULONG64 Size;
    ULONG64 Data;
    BYTE Type;
} GUI_DBG_PACKET_WRITE_REQUEST, * PGUI_DBG_PACKET_WRITE_REQUEST;

typedef struct _GUI_DBG_PACKET_BREAK_REQUEST {
    ULONG64 Addr;
    ULONG64 Size;
    CHAR* ModuleName;
    CHAR* FunctionName;
    BYTE Type;
} GUI_DBG_PACKET_BREAK_REQUEST, * PGUI_DBG_PACKET_BREAK_REQUEST;

typedef struct _GUI_DBG_PACKET_LOAD_MODULE {
    ULONG64 Addr;
    CHAR *ModuleName;
} GUI_DBG_PACKET_LOAD_MODULE, *PGUI_DBG_PACKET_LOAD_MODULE;

typedef struct _GUI_DBG_PACKET_WRITE_FILE_REQUEST {
    ULONG64 Addr;
    ULONG64 Size;
    CHAR Module[256];
} GUI_DBG_PACKET_WRITE_FILE_REQUEST, * PGUI_DBG_PACKET_WRITE_FILE_REQUEST;

typedef struct _GUI_DBG_PACKET_READ_STRUCTURE {
    ULONG64 Addr;
    CHAR *ModuleName;
    CHAR *StructureName;
} GUI_DBG_PACKET_READ_STRUCTURE, *PGUI_DBG_PACKET_READ_STRUCTURE;


__pragma(pack(pop))

namespace Ui {
class CpuWidget;
}

class CpuWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CpuWidget(QWidget *parent = nullptr);
    ~CpuWidget();
    void InitFrames(void);
    void keyPressEvent(QKeyEvent *event);
    void DisplayAssembly(CpuWidget *t, char *text, qulonglong rip);
    void DisplaySourceCode(char *Filename, qulonglong line);
    void DisplayRegisters(CpuWidget *t, struct Registers *Registers);
    void DisplayStack(void);
    void DisplayDump(char *text);
    void ParseCommand(QString command);
    ULONG64 ParseWindbgValue(QString StringValue, struct Registers Registers);
    void SetRegisterValue(QString RegisterName, struct Registers &Registers, ULONG64 Value);
public slots:
    void CheckForBreakpoint();

private slots:

    void on_CommandInput_returnPressed();
private:
    Ui::CpuWidget *ui;
    DisassemblyScrollHandler *DisaScrollHandler;
    QTimer *breakpointTimer;
};

#endif // CPUWIDGET_H
