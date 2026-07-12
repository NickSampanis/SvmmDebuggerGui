#include "cpuwidget.h"
#include "ui_cpuwidget.h"
#include <windows.h>
#include <QFile>
#include <QTextStream>
#include <QTextBlock>
#include <QMessageBox>
#include <qelapsedtimer.h>
#include <QRegularExpression>
#include <QRegularExpressionMatch>


extern "C" void SendDebugMessage(DWORD MessageId, PVOID Message);

extern HANDLE hStateChangeEvent, hContinueEvent, hIgnorePacketEvent;
extern DWORD state;

CpuWidget::CpuWidget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::CpuWidget)
{
    ui->setupUi(this);

    breakpointTimer = new QTimer(this);
    //breakpointTimer->setTimerType(PreciseTimer)
    connect(breakpointTimer, &QTimer::timeout, this, [this]() {
        if (WaitForSingleObject(hStateChangeEvent, 0) ==  WAIT_OBJECT_0) {
            //QMessageBox::information(this, "QtTimer", "Checking on you");
            ResetEvent(hStateChangeEvent);
            this->ParseCommand("break");
        }
    });
    breakpointTimer->start(100);

}

void CpuWidget::CheckForBreakpoint()
{
    /*
    SendDebugMessage(GUI_DBG_TYPE_STATE_CHANGE_REQ, (void *)NULL);
    this->ui->CommandInput->setPlaceholderText("Enter Command...\n");
    this->ui->CommandInput->setReadOnly(false);
    breakpointTimer->stop();
    */
    QMessageBox::information(this, "QtTimer", "Checking on you");
}

void CpuWidget::keyPressEvent(QKeyEvent *event)
{

    if (event->key() == Qt::Key_F11) {
        //QMessageBox::information(this, "F11 pressed", "you pressed f11");
        ParseCommand("t");

    }
    else if  (event->key() == Qt::Key_F10) {
        //QMessageBox::information(this, "F10 pressed", "you pressed f10");
        ParseCommand("p");

    }
    /*
    //STEP_IN in source code
    QTextCharFormat defaultFormat;
    QTextCharFormat fmt;

    QTextCursor cursor(this->ui->BrowerSourceCode->document());
    cursor.select(QTextCursor::Document);
    cursor.setCharFormat(defaultFormat);

    fmt.setBackground(Qt::red);
    int blockPos = this->ui->BrowerSourceCode->document()->findBlockByLineNumber(++i).position();
    cursor.setPosition(blockPos);
    cursor.select(QTextCursor::LineUnderCursor);
    cursor.setCharFormat(fmt);
    this->ui->BrowerSourceCode->show();
    */
}

static QString AddLineNumbers(const QString& sourceCode)
{
    QStringList lines = sourceCode.split("\n");
    QString result;

    // Calculate the number of digits in the line count
    int digits = QString::number(lines.size()).length();

    // Format each line with line numbers
    for (int i = 0; i < lines.size(); ++i) {
        QString lineNumber = QString::number(i + 1).rightJustified(digits, ' ');
        result += lineNumber + "| " + lines.at(i) + "\n";
    }

    return result;
}




void CpuWidget::DisplayAssembly(CpuWidget *t, char *text, qulonglong rip)
{
    t->ui->BrowerDisassembler->setText(QString::fromLatin1(text));
    QTextCharFormat fmt;
    fmt.setBackground(Qt::red);
    int blockPos = this->ui->BrowerDisassembler->document()->find(QString::number(rip)).position();
    //int blockPos = this->ui->BrowerDisassembler->document()->findBlockByLineNumber(0).position();
    QTextCursor cursor(this->ui->BrowerDisassembler->document());
    cursor.setPosition(blockPos);
    cursor.select(QTextCursor::LineUnderCursor);
    cursor.setCharFormat(fmt);
    t->ui->BrowerDisassembler->show();
}
char *CurrentFilename;
int prevBlockPos;

void CpuWidget::DisplaySourceCode(char *Filename, qulonglong line)
{
    //STEP_IN in source code
    QTextCharFormat defaultFormat;
    QTextCharFormat fmt;
    int blockPos, pos;
    QFile qFile;
    //QFile qFile(Filename);


    //qFile.fileName
    if (!qstricmp(Filename, CurrentFilename)) {
        QTextCursor cursor(this->ui->BrowerSourceCode->document());
        QTextCursor posCursor(this->ui->BrowerSourceCode->document());
        //cursor.setCharFormat(defaultFormat);
        fmt.setBackground(Qt::black);
        cursor.setPosition(prevBlockPos);
        cursor.select(QTextCursor::LineUnderCursor);
        cursor.setCharFormat(fmt);

        fmt.setBackground(Qt::red);
        blockPos = this->ui->BrowerSourceCode->document()->findBlockByLineNumber(--line).position();
        cursor.setPosition(blockPos);
        cursor.select(QTextCursor::LineUnderCursor);
        cursor.setCharFormat(fmt);
        prevBlockPos = blockPos;

        pos = this->ui->BrowerSourceCode->document()->findBlockByLineNumber(line + 5).position();
        posCursor.setPosition(pos);
        this->ui->BrowerSourceCode->setTextCursor(posCursor);
        this->ui->BrowerSourceCode->show();
    }
    else {
        CurrentFilename = Filename;
        qFile.setFileName(Filename);
        if (!qFile.open(QIODevice::ReadOnly | QIODevice::Text))
            return;
        QTextStream in(&qFile);
        QString con = in.readAll();
        this->ui->BrowerSourceCode->setText(AddLineNumbers(con));


        QTextCursor cursor(this->ui->BrowerSourceCode->document());
        QTextCursor posCursor(this->ui->BrowerSourceCode->document());
        cursor.select(QTextCursor::Document);
        cursor.setCharFormat(defaultFormat);

        fmt.setBackground(Qt::red);
        blockPos = this->ui->BrowerSourceCode->document()->findBlockByLineNumber(--line).position();
        prevBlockPos = blockPos;
        cursor.setPosition(blockPos);
        cursor.select(QTextCursor::LineUnderCursor);
        cursor.setCharFormat(fmt);
        pos = this->ui->BrowerSourceCode->document()->findBlockByLineNumber(line + 5).position();
        posCursor.setPosition(pos);
        this->ui->BrowerSourceCode->setTextCursor(posCursor);
        this->ui->BrowerSourceCode->show();
    }
}
/*
static ULONG64 SvmmGetRip(struct Registers *Registers)
{
    if (!(Registers->context._cr0 & 1))
        return Registers->context._rip | ((ULONG64)Registers->context._cs.selector << 4);
    else
        return Registers->context._rip;
}
*/

#define X86_CR0_PE              (1UL << 0)
#define X86_CR0_MP              (1UL << 1)  /* Monitor Coprocessor */
#define X86_CR0_EM              (1UL << 2)  /* Emulation */
#define X86_CR0_TS              (1UL << 3)  /* Task Switched */
#define X86_CR0_ET              (1UL << 4)  /* Extension Type */
#define X86_CR0_NE              (1UL << 5)  /* Numeric Error */
#define X86_CR0_WP              (1UL << 16)
#define X86_CR0_AM              (1UL << 18) /* Alignment Mask */
#define X86_CR0_NW              (1UL << 29) /* Not Write-through */
#define X86_CR0_CD              (1UL << 30)
#define X86_CR0_PG              (1UL << 31)

#define X86_CR4_VME             (1UL << 0)  /* enable vm86 extensions */
#define X86_CR4_PVI             (1UL << 1)  /* virtual interrupts flag enable */
#define X86_CR4_TSD             (1UL << 2)  /* disable time stamp at ipl 3 */
#define X86_CR4_DE              (1UL << 3)  /* enable debugging extensions */
#define X86_CR4_PSE             (1UL << 4)
#define X86_CR4_PAE             (1UL << 5)
#define X86_CR4_MCE             (1UL << 6)
#define X86_CR4_PGE             (1UL << 7)  /* enable global pages */
#define X86_CR4_PCE             (1UL << 8)  /* enable performance counters at ipl 3 */
#define X86_CR4_OSFXSR          (1UL << 9)  /* enable fast FPU save and restore */
#define X86_CR4_OSXMMEXCPT      (1UL << 10) /* enable unmasked SSE exceptions */
#define X86_CR4_UMIP            (1UL << 11) /* enable usermode priv instructions prevention */
#define X86_CR4_LA57            (1UL << 12) /* enable 57 bit linear address */
#define X86_CR4_VMXE            (1UL << 13) /* enable VMX virtualization */
#define X86_CR4_SMXE            (1UL << 14) /* enable safer mode (TXT) */
#define X86_CR4_FSGSBASE        (1UL << 16) /* enable RD/WR FS/GS support */
#define X86_CR4_PCIDE           (1UL << 17) /* enable PCID support */
#define X86_CR4_OSXSAVE         (1UL << 18) /* enable OSXSAVE support */
#define X86_CR4_SMEP            (1UL << 20)
#define X86_CR4_SMAP            (1UL << 21)
#define X86_CR4_PKE             (1UL << 22) /* protections keys enable R/W */
#define X86_CR4_CET             (1UL << 23)
#define X86_CR4_PKS             (1UL << 24) /* protection keys interrupt enable R/W */
#define X86_CR4_UINTR           (1UL << 25) /* user level interrupt enable r/w */
#define X86_CR4_LASS            (1UL << 27) /* linear address seperation enable R/W */







void CpuWidget::DisplayRegisters(CpuWidget *t, struct Registers *Registers)
{
    QString vmcs, cr0Flags, cr4Flags;

    vmcs = "";
    //this->ui->BrowserRegisters->setText(


    cr0Flags = "";
    if (Registers->context._cr0 & X86_CR0_PE)
         cr0Flags += "\t X86_CR0_PE\n";
    if (Registers->context._cr0 & X86_CR0_MP)
         cr0Flags += "\t X86_CR0_MP\n";
    if (Registers->context._cr0 & X86_CR0_EM)
         cr0Flags += "\t X86_CR0_EM\n";
    if (Registers->context._cr0 & X86_CR0_TS)
         cr0Flags += "\t X86_CR0_TS\n";
    if (Registers->context._cr0 & X86_CR0_ET)
         cr0Flags += "\t X86_CR0_ET\n";
    if (Registers->context._cr0 & X86_CR0_NE)
         cr0Flags += "\t X86_CR0_NE\n";
    if (Registers->context._cr0 & X86_CR0_WP)
         cr0Flags += "\t X86_CR0_WP\n";
    if (Registers->context._cr0 & X86_CR0_AM)
         cr0Flags += "\t X86_CR0_AM\n";
    if (Registers->context._cr0 & X86_CR0_NW)
         cr0Flags += "\t X86_CR0_NW\n";
    if (Registers->context._cr0 & X86_CR0_CD)
         cr0Flags += "\t X86_CR0_CD\n";
    if (Registers->context._cr0 & X86_CR0_PG)
         cr0Flags += "\t X86_CR0_PG\n";


    cr4Flags = "";
    if (Registers->context._cr4 & X86_CR4_VME)
         cr4Flags += "\t X86_CR4_VME\n";
    if (Registers->context._cr4 & X86_CR4_PVI)
        cr4Flags += "\t X86_CR4_PVI\n";
    if (Registers->context._cr4 & X86_CR4_TSD)
        cr4Flags += "\t X86_CR4_TSD\n";
    if (Registers->context._cr4 & X86_CR4_DE)
        cr4Flags += "\t X86_CR4_DE\n";
    if (Registers->context._cr4 & X86_CR4_PSE)
        cr4Flags += "\t X86_CR4_PSE\n";
    if (Registers->context._cr4 & X86_CR4_PAE)
        cr4Flags += "\t X86_CR4_PAE\n";
    if (Registers->context._cr4 & X86_CR4_MCE)
        cr4Flags += "\t X86_CR4_MCE\n";
    if (Registers->context._cr4 & X86_CR4_PGE)
        cr4Flags += "\t X86_CR4_PGE\n";
    if (Registers->context._cr4 & X86_CR4_PCE)
        cr4Flags += "\t X86_CR4_PCE\n";
    if (Registers->context._cr4 & X86_CR4_OSFXSR)
        cr4Flags += "\t X86_CR4_OSFXSR\n";
    if (Registers->context._cr4 & X86_CR4_OSXMMEXCPT)
        cr4Flags += "\t X86_CR4_OSXMMEXCPT\n";
    if (Registers->context._cr4 & X86_CR4_LA57)
        cr4Flags += "\t X86_CR4_LA57\n";
    if (Registers->context._cr4 & X86_CR4_UMIP)
        cr4Flags += "\t X86_CR4_UMIP\n";
    if (Registers->context._cr4 & X86_CR4_VMXE)
        cr4Flags += "\t X86_CR4_VMXE\n";
    if (Registers->context._cr4 & X86_CR4_SMXE)
        cr4Flags += "\t X86_CR4_SMXE\n";
    if (Registers->context._cr4 & X86_CR4_FSGSBASE)
        cr4Flags += "\t X86_CR4_FSGSBASE\n";
    if (Registers->context._cr4 & X86_CR4_PCIDE)
        cr4Flags += "\t X86_CR4_PCIDE\n";
    if (Registers->context._cr4 & X86_CR4_OSXSAVE)
        cr4Flags += "\t X86_CR4_OSXSAVE\n";
    if (Registers->context._cr4 & X86_CR4_SMEP)
        cr4Flags += "\t X86_CR4_SMEP\n";
    if (Registers->context._cr4 & X86_CR4_SMAP)
        cr4Flags += "\t X86_CR4_SMAP\n";
    if (Registers->context._cr4 & X86_CR4_PKE)
        cr4Flags += "\t X86_CR4_PKE\n";
    if (Registers->context._cr4 & X86_CR4_CET)
        cr4Flags += "\t X86_CR4_CET\n";
    if (Registers->context._cr4 & X86_CR4_PKS)
        cr4Flags += "\t X86_CR4_PKS\n";
    if (Registers->context._cr4 & X86_CR4_UINTR)
        cr4Flags += "\t X86_CR4_UINTR\n";
    if (Registers->context._cr4 & X86_CR4_LASS)
        cr4Flags += "\t X86_CR4_LASS\n";


    if (Registers->vmx_enabled) {

        vmcs = "HOST_CR0 = 0x" + QString::number(Registers->vmcs_host.host_cr0, 16) + "\n"
        + "HOST_CR3 = 0x" + QString::number(Registers->vmcs_host.host_cr3, 16) + "\n"
        + "HOST_CR4 = 0x" + QString::number(Registers->vmcs_host.host_cr4, 16) + "\n"
        + "HOST_RSP = 0x" + QString::number(Registers->vmcs_host.host_rsp, 16) + "\n"
        + "HOST_RIP = 0x" + QString::number(Registers->vmcs_host.host_rip, 16) + "\n"
        + "HOST_EPT = 0x" + QString::number(Registers->vmcs_host.host_ept, 16) + "\n"
        + "HOST_RAX = 0x" + QString::number(Registers->host_saved_regs._rax, 16) + "\n"
        + "HOST_RCX = 0x" + QString::number(Registers->host_saved_regs._rcx, 16) + "\n"
        + "HOST_RDX = 0x" + QString::number(Registers->host_saved_regs._rdx, 16) + "\n"
        + "HOST_R8 = 0x" + QString::number(Registers->host_saved_regs._r8, 16) + "\n"
        + "HOST_R9 = 0x" + QString::number(Registers->host_saved_regs._r9, 16) + "\n"
        + "HOST_R10 = 0x" + QString::number(Registers->host_saved_regs._r10, 16) + "\n"
        + "HOST_R11 = 0x" + QString::number(Registers->host_saved_regs._r11, 16) + "\n"
        + "HOST_R12 = 0x" + QString::number(Registers->host_saved_regs._r12, 16) + "\n"
        + "HOST_R13 = 0x" + QString::number(Registers->host_saved_regs._r13, 16) + "\n"
        + "HOST_R14 = 0x" + QString::number(Registers->host_saved_regs._r14, 16) + "\n"
        + "HOST_R15 = 0x" + QString::number(Registers->host_saved_regs._r15, 16) + "\n"
        + "HOST_RBX = 0x" + QString::number(Registers->host_saved_regs._rbx, 16) + "\n"
        + "HOST_RDI = 0x" + QString::number(Registers->host_saved_regs._rdi, 16) + "\n"
        + "HOST_RSI = 0x" + QString::number(Registers->host_saved_regs._rsi, 16) + "\n"

        + "GUEST_CR0 = 0x" + QString::number(Registers->vmcs_guest.guest_cr0, 16) + "\n"
        + "GUEST_CR3 = 0x" + QString::number(Registers->vmcs_guest.guest_cr3, 16) + "\n"
        + "GUEST_CR4 = 0x" + QString::number(Registers->vmcs_guest.guest_cr4, 16) + "\n"
        + "GUEST_RSP = 0x" + QString::number(Registers->vmcs_guest.guest_rsp, 16) + "\n"
        + "GUEST_RIP = 0x" + QString::number(Registers->vmcs_guest.guest_rip, 16) + "\n"
        + "GUEST_RAX = 0x" + QString::number(Registers->guest_saved_regs._rax, 16) + "\n"
        + "GUEST_RCX = 0x" + QString::number(Registers->guest_saved_regs._rcx, 16) + "\n"
        + "GUEST_RDX = 0x" + QString::number(Registers->guest_saved_regs._rdx, 16) + "\n"
        + "GUEST_R8 = 0x" + QString::number(Registers->guest_saved_regs._r8, 16) + "\n"
        + "GUEST_R9 = 0x" + QString::number(Registers->guest_saved_regs._r9, 16) + "\n"
        + "GUEST_R10 = 0x" + QString::number(Registers->guest_saved_regs._r10, 16) + "\n"
        + "GUEST_R11 = 0x" + QString::number(Registers->guest_saved_regs._r11, 16) + "\n"
        + "GUEST_R12 = 0x" + QString::number(Registers->guest_saved_regs._r12, 16) + "\n"
        + "GUEST_R13 = 0x" + QString::number(Registers->guest_saved_regs._r13, 16) + "\n"
        + "GUEST_R14 = 0x" + QString::number(Registers->guest_saved_regs._r14, 16) + "\n"
        + "GUEST_R15 = 0x" + QString::number(Registers->guest_saved_regs._r15, 16) + "\n"
        + "GUEST_RBX = 0x" + QString::number(Registers->guest_saved_regs._rbx, 16) + "\n"
        + "GUEST_RDI = 0x" + QString::number(Registers->guest_saved_regs._rdi, 16) + "\n"
        + "GUEST_RSI = 0x" + QString::number(Registers->guest_saved_regs._rsi, 16) + "\n";
    }

    t->ui->BrowserRegisters->setText(
    "CPU NUMBER = 0x" + QString::number(Registers->cpu_number, 16) + "\n"
    + "RAX = 0x" + QString::number(Registers->context._rax, 16) + "\n"
    + "RCX = 0x" + QString::number(Registers->context._rcx, 16) + "\n"
    + "RDX = 0x" + QString::number(Registers->context._rdx, 16) + "\n"
    + "R8 = 0x" + QString::number(Registers->context._r8, 16) + "\n"
    + "R9 = 0x" + QString::number(Registers->context._r9, 16) + "\n"
    + "RDI = 0x" + QString::number(Registers->context._rdi, 16) + "\n"
    + "RSI = 0x" + QString::number(Registers->context._rsi, 16) + "\n"
    + "RDX = 0x" + QString::number(Registers->context._rdx, 16) + "\n"
    + "R8 = 0x" + QString::number(Registers->context._r8, 16) + "\n"
    + "R9 = 0x" + QString::number(Registers->context._r9, 16) + "\n"
    + "R10 = 0x" + QString::number(Registers->context._r10, 16) + "\n"
    + "R11 = 0x" + QString::number(Registers->context._r11, 16) + "\n"
    + "R12 = 0x" + QString::number(Registers->context._r12, 16) + "\n"
    + "R13 = 0x" + QString::number(Registers->context._r13, 16) + "\n"
    + "R14 = 0x" + QString::number(Registers->context._r14, 16) + "\n"
    + "R15 = 0x" + QString::number(Registers->context._r15, 16) + "\n"
    + "RBX = 0x" + QString::number(Registers->context._rbx, 16) + "\n"
    + "RIP = 0x" + QString::number(Registers->context._rip, 16) + "\n"
    + "RSP = 0x" + QString::number(Registers->context._rsp, 16) + "\n"
    + "RBP = 0x" + QString::number(Registers->context._rbp, 16) + "\n"
    + "EFLAGS = 0x" + QString::number(Registers->context._rflags, 16) + "\n"
    + "CR0 = 0x" + QString::number(Registers->context._cr0, 16) + "\n"
    + cr0Flags
    + "CR2 = 0x" + QString::number(Registers->context._cr2, 16) + "\n"
    + "CR3 = 0x" + QString::number(Registers->context._cr3, 16) + "\n"
    + "CR4 = 0x" + QString::number(Registers->context._cr4, 16) + "\n"
    + cr4Flags
    + "VMX_ENABLED = 0x" + QString::number(Registers->vmx_enabled, 16) + "\n"
    + "VMX_IN_GUEST = 0x" + QString::number(Registers->vmx_in_guest, 16) + "\n"
    /*
    + "idtr.base = 0x" + QString::number(Registers->context._idt.base, 16) + "\n"
    + "idtr.limit = 0x" + QString::number(Registers->context._idt.limit, 16) + "\n"
    + "gdtr.base = 0x" + QString::number(Registers->context._gdt.base, 16) + "\n"
    + "gdtr.limit = 0x" + QString::number(Registers->context._gdt.limit, 16) + "\n"
    */

    + vmcs
    /*
    //try with type = 1
    //try with avail = 1
    + "\ncs selector = 0x" + QString::number(Registers->context._cs.selector, 16) + "\n"
    + "cs base = 0x" + QString::number(Registers->context._cs.base, 16) + "\n"
    + "cs limit = 0x" + QString::number(Registers->context._cs.limit, 16) + "\n"
    + "cs type = 0x" + QString::number(Registers->context._cs.type, 16) + "\n"
    + "cs desc = 0x" + QString::number(Registers->context._cs.desc, 16) + "\n"
    + "cs dpl = 0x" + QString::number(Registers->context._cs.dpl, 16) + "\n"
    + "cs present = 0x" + QString::number(Registers->context._cs.present, 16) + "\n"
    + "cs available = 0x" + QString::number(Registers->context._cs.available, 16) + "\n"
    + "cs long_mode = 0x" + QString::number(Registers->context._cs.long_mode, 16) + "\n"
    + "cs granularity = 0x" + QString::number(Registers->context._cs.granularity, 16) + "\n"

    + "\nds selector = 0x" + QString::number(Registers->context._ds.selector, 16) + "\n"
    + "ds base = 0x" + QString::number(Registers->context._ds.base, 16) + "\n"
    + "ds limit = 0x" + QString::number(Registers->context._ds.limit, 16) + "\n"
    + "ds type = 0x" + QString::number(Registers->context._ds.type, 16) + "\n"
    + "ds desc = 0x" + QString::number(Registers->context._ds.desc, 16) + "\n"
    + "ds dpl = 0x" + QString::number(Registers->context._ds.dpl, 16) + "\n"
    + "ds present = 0x" + QString::number(Registers->context._ds.present, 16) + "\n"
    + "ds available = 0x" + QString::number(Registers->context._ds.available, 16) + "\n"
    + "ds long_mode = 0x" + QString::number(Registers->context._ds.long_mode, 16) + "\n"
    + "ds granularity = 0x" + QString::number(Registers->context._ds.granularity, 16) + "\n"
    + "\ngs selector = 0x" + QString::number(Registers->context._gs.selector, 16) + "\n"
    + "gs base = 0x" + QString::number(Registers->context._gs.base, 16) + "\n"
    + "gs limit = 0x" + QString::number(Registers->context._gs.limit, 16) + "\n"
    + "gs type = 0x" + QString::number(Registers->context._gs.type, 16) + "\n"
    + "gs desc = 0x" + QString::number(Registers->context._gs.desc, 16) + "\n"
    + "gs dpl = 0x" + QString::number(Registers->context._gs.dpl, 16) + "\n"
    + "gs present = 0x" + QString::number(Registers->context._gs.present, 16) + "\n"
    + "gs available = 0x" + QString::number(Registers->context._gs.available, 16) + "\n"
    + "gs long_mode = 0x" + QString::number(Registers->context._gs.long_mode, 16) + "\n"
    + "gs granularity = 0x" + QString::number(Registers->context._gs.granularity, 16) + "\n"
    + "\nfs selector = 0x" + QString::number(Registers->context._fs.selector, 16) + "\n"
    + "fs base = 0x" + QString::number(Registers->context._fs.base, 16) + "\n"
    + "fs limit = 0x" + QString::number(Registers->context._fs.limit, 16) + "\n"
    + "fs type = 0x" + QString::number(Registers->context._fs.type, 16) + "\n"
    + "fs desc = 0x" + QString::number(Registers->context._fs.desc, 16) + "\n"
    + "fs dpl = 0x" + QString::number(Registers->context._fs.dpl, 16) + "\n"
    + "fs present = 0x" + QString::number(Registers->context._fs.present, 16) + "\n"
    + "fs available = 0x" + QString::number(Registers->context._fs.available, 16) + "\n"
    + "fs long_mode = 0x" + QString::number(Registers->context._fs.long_mode, 16) + "\n"
    + "fs granularity = 0x" + QString::number(Registers->context._fs.granularity, 16) + "\n"
    + "\nes selector = 0x" + QString::number(Registers->context._es.selector, 16) + "\n"
    + "es base = 0x" + QString::number(Registers->context._es.base, 16) + "\n"
    + "es limit = 0x" + QString::number(Registers->context._es.limit, 16) + "\n"
    + "es type = 0x" + QString::number(Registers->context._es.type, 16) + "\n"
    + "es desc = 0x" + QString::number(Registers->context._es.desc, 16) + "\n"
    + "es dpl = 0x" + QString::number(Registers->context._es.dpl, 16) + "\n"
    + "es present = 0x" + QString::number(Registers->context._es.present, 16) + "\n"
    + "es available = 0x" + QString::number(Registers->context._es.available, 16) + "\n"
    + "es long_mode = 0x" + QString::number(Registers->context._es.long_mode, 16) + "\n"
    + "es granularity = 0x" + QString::number(Registers->context._es.granularity, 16) + "\n"
    */
    );
    t->ui->BrowserRegisters->show();
}

void CpuWidget::DisplayStack(void)
{

}

void CpuWidget::DisplayDump(char *Text)
{
    //this->ui->BrowserDump->append(Text);
    //QTextCursor textCursor =
    this->ui->BrowserDump->textCursor().setPosition(QTextCursor::End);
    this->ui->BrowserDump->insertPlainText(Text);
    this->ui->BrowserDump->show();
}

void CpuWidget::InitFrames(void)
{
    //QFile file("example.txt");
    /*
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            QString contents = in.readAll();
            file.close();

            // Set the text of the QTextEdit widget with the contents read from the file
            //mCpuWidget->ui

    }
    */
    QString styleSheet = "background-color: #1E1E1E; color: #D4D4D4;"
                             "font-family: Consolas, Courier New, monospace;"
                             "font-size: 10pt;";

    this->ui->BrowerDisassembler->setStyleSheet(styleSheet);
    DisaScrollHandler = new DisassemblyScrollHandler();
    this->ui->BrowerDisassembler->installEventFilter(DisaScrollHandler);
    this->ui->BrowerSourceCode->setStyleSheet(styleSheet);
    /*
    QTextCharFormat fmt;
    fmt.setBackground(Qt::red);
    this->ui->BrowerSourceCode->setText(addLineNumbers(contents));
    int blockPos = this->ui->BrowerSourceCode->document()->findBlockByLineNumber(0).position();
    QTextCursor cursor(this->ui->BrowerSourceCode->document());
    cursor.setPosition(blockPos);
    cursor.select(QTextCursor::LineUnderCursor);
    cursor.setCharFormat(fmt);
    */
    this->ui->BrowserRegisters->setStyleSheet(styleSheet);
    //this->ui->BrowserRegisters->setText(contents);
    this->ui->BrowserStack->setStyleSheet(styleSheet);
    this->ui->BrowserDump->setStyleSheet(styleSheet);
    //DisplaySourceCode();
}

CpuWidget::~CpuWidget()
{
    delete ui;
}

void CpuWidget::SetRegisterValue(QString RegisterName, struct Registers &Registers, ULONG64 Value)
{
    QString matchedText = RegisterName;

    if (matchedText == "rax")
        Registers.context._rax = Value;
    else if (matchedText == "eax")
        Registers.context._eax = Value;
    else if (matchedText == "ax")
        Registers.context._ax = Value;
    else if (matchedText == "ah")
        Registers.context._ah = Value;
    else if (matchedText == "al")
        Registers.context._al = Value;
    else if (matchedText == "rbx")
        Registers.context._rbx = Value;
    else if (matchedText == "ebx")
        Registers.context._ebx = Value;
    else if (matchedText == "bx")
        Registers.context._bx = Value;
    else if (matchedText == "bh")
        Registers.context._bh = Value;
    else if (matchedText == "bl")
        Registers.context._bl = Value;
    else if (matchedText == "rcx")
        Registers.context._rcx = Value;
    else if (matchedText == "ecx")
        Registers.context._ecx = Value;
    else if (matchedText == "cx")
        Registers.context._cx = Value;
    else if (matchedText == "ch")
        Registers.context._ch = Value;
    else if (matchedText == "cl")
        Registers.context._cl = Value;
    else if (matchedText == "rdx")
        Registers.context._rdx = Value;
    else if (matchedText == "edx")
        Registers.context._edx = Value;
    else if (matchedText == "dx")
        Registers.context._dx = Value;
    else if (matchedText == "dh")
        Registers.context._dh = Value;
    else if (matchedText == "dl")
        Registers.context._dl = Value;
    else if (matchedText == "rsi")
        Registers.context._rsi = Value;
    else if (matchedText == "esi")
        Registers.context._esi = Value;
    else if (matchedText == "si")
        Registers.context._si = Value;
    else if (matchedText == "rdi")
        Registers.context._rdi = Value;
    else if (matchedText == "edi")
        Registers.context._edi = Value;
    else if (matchedText == "di")
        Registers.context._di = Value;
    else if (matchedText == "r8")
        Registers.context._r8 = Value;
    else if (matchedText == "r9")
        Registers.context._r9 = Value;
    else if (matchedText == "r10")
        Registers.context._r10 = Value;
    else if (matchedText == "r11")
        Registers.context._r11 = Value;
    else if (matchedText == "r12")
        Registers.context._r12 = Value;
    else if (matchedText == "r13")
        Registers.context._r13 = Value;
    else if (matchedText == "r14")
        Registers.context._r14 = Value;
    else if (matchedText == "r15")
        Registers.context._r15 = Value;
    else if (matchedText == "rsp")
        Registers.context._rsp = Value;
    else if (matchedText == "esp")
        Registers.context._esp = Value;
    else if (matchedText == "sp")
        Registers.context._sp = Value;
    else if (matchedText == "rbp")
        Registers.context._rbp = Value;
    else if (matchedText == "ebp")
        Registers.context._ebp = Value;
    else if (matchedText == "bp")
        Registers.context._bp = Value;
}

ULONG64 CpuWidget::ParseWindbgValue(QString StringValue, struct Registers Registers)
{
    QRegularExpression regex_regs(R"(\b(?:rax|rbx|rcx|rdx|rsi|rdi|rbp|rsp|r8|r9|r10|r11|r12|r13|r14|r15|eax|ebx|ecx|edx|esi|edi|ebp|esp|ax|bx|cx|dx|si|di|bp|sp|al|bl|cl|dl|ah|bh|ch|dh|[(0x)?0-9A-Fa-f]+)\b|\+|\-|\*|\/)");
    QRegularExpressionMatchIterator i  = regex_regs.globalMatch(StringValue);
    ULONG64 Value, PrevValue, Address;
    BYTE Operand;
    bool ok;

    Value = 0;
    Operand = 0;
    Address = 0;
    while (i.hasNext()) {
            PrevValue = Value;
            QRegularExpressionMatch match = i.next();
            QString matchedText = match.captured(0);
            if (matchedText == "rax")
                Value = Registers.context._rax;
            else if (matchedText == "eax")
                Value = Registers.context._eax;
            else if (matchedText == "ax")
                Value = Registers.context._ax;
            else if (matchedText == "ah")
                Value = Registers.context._ah;
            else if (matchedText == "al")
                Value = Registers.context._al;
            else if (matchedText == "rbx")
                Value = Registers.context._rbx;
            else if (matchedText == "ebx")
                Value = Registers.context._ebx;
            else if (matchedText == "bx")
                Value = Registers.context._bx;
            else if (matchedText == "bh")
                Value = Registers.context._bh;
            else if (matchedText == "bl")
                Value = Registers.context._bl;
            else if (matchedText == "rcx")
                Value = Registers.context._rcx;
            else if (matchedText == "ecx")
                Value = Registers.context._ecx;
            else if (matchedText == "cx")
                Value = Registers.context._cx;
            else if (matchedText == "ch")
                Value = Registers.context._ch;
            else if (matchedText == "cl")
                Value = Registers.context._cl;
            else if (matchedText == "rdx")
                Value = Registers.context._rdx;
            else if (matchedText == "edx")
                Value = Registers.context._edx;
            else if (matchedText == "dx")
                Value = Registers.context._dx;
            else if (matchedText == "dh")
                Value = Registers.context._dh;
            else if (matchedText == "dl")
                Value = Registers.context._dl;
            else if (matchedText == "rsi")
                Value = Registers.context._rsi;
            else if (matchedText == "esi")
                Value = Registers.context._esi;
            else if (matchedText == "si")
                Value = Registers.context._si;
            else if (matchedText == "rdi")
                Value = Registers.context._rdi;
            else if (matchedText == "edi")
                Value = Registers.context._edi;
            else if (matchedText == "di")
                Value = Registers.context._di;
            else if (matchedText == "r8")
                Value = Registers.context._r8;
            else if (matchedText == "r9")
                Value = Registers.context._r9;
            else if (matchedText == "r10")
                Value = Registers.context._r10;
            else if (matchedText == "r11")
                Value = Registers.context._r11;
            else if (matchedText == "r12")
                Value = Registers.context._r12;
            else if (matchedText == "r13")
                Value = Registers.context._r13;
            else if (matchedText == "r14")
                Value = Registers.context._r14;
            else if (matchedText == "r15")
                Value = Registers.context._r15;
            else if (matchedText == "rsp")
                Value = Registers.context._rsp;
            else if (matchedText == "esp")
                Value = Registers.context._esp;
            else if (matchedText == "sp")
                Value = Registers.context._sp;
            else if (matchedText == "rbp")
                Value = Registers.context._rbp;
            else if (matchedText == "ebp")
                Value = Registers.context._ebp;
            else if (matchedText == "bp")
                Value = Registers.context._bp;
            else if (matchedText == "+") {
                Operand = '+';
                continue;
            }
            else if (matchedText == "*") {
                Operand = '*';
                continue;
            }
            else if (matchedText == "-") {
                Operand = '-';
                continue;
            }
            else if (matchedText == "/") {
                Operand = '/';
                continue;
            }
            else
                Value = matchedText.toULongLong(&ok, 16);

            switch (Operand) {
                case '+':
                    Address =  PrevValue + Value;
                    Value = Address;
                    break;
                case '-':
                    Address = PrevValue - Value;
                    Value = Address;
                    break;
                case '*':
                    Address = PrevValue * Value;
                    Value = Address;
                    break;
                case '/':
                    if (Value) {
                        Address = PrevValue / Value;
                        Value = Address;
                    }
                    break;
            }
            //QMessageBox::information(this, matchedText, matchedText);
    }
    if (!Operand)
        return Value;
    return Address;
}

void CpuWidget::ParseCommand(QString command)
{
    GUI_DBG_PACKET_READ_REQUEST pktReadReq;
    GUI_DBG_PACKET_WRITE_REQUEST pktWriteReq;
    GUI_DBG_PACKET_BREAK_REQUEST pktBreakReq;
    GUI_DBG_PACKET_LOAD_MODULE pktLoadModReq;
    GUI_DBG_PACKET_WRITE_FILE_REQUEST pktWriteFileReq;
    GUI_DBG_PACKET_READ_STRUCTURE pktReadStruct;
    QRegularExpression regex_dt(R"(^dt\s+([a-zA-Z_]\w*!?)?([a-zA-Z_]\w*)\s*(0x[0-9A-Fa-f]+|[0-9A-Fa-f]+)?)");
    QRegularExpression regex_ba("ba\\s+([aewr])\\s*([1248])?\\s+(.+?)(\\s+l\\d+)?$"); //("ba\\s+([ewr])\\s*([1248])?\\s+((0x)?[0-9a-fA-F]+)");
    QRegularExpression regex_eq("!?e([wdqb])\\s*((0x)?[0-9a-fA-F]+)\\s+((0x)?[0-9a-fA-F]+)");
    //QRegularExpression regex_dq("!?d([wdqbau])\\s*((0x)?[0-9a-fA-F]+)\\s*(l(\\d+))?");
    QRegularExpression regex_dq(R"(!?(dw|dd|dq|db|da|du)\s+(.+?)(\s+l\d+)?$)");
    QRegularExpression regex_ld(R"(ld\s+(\w+(\.\w+)?)\s*(0x[0-9A-Fa-f]+|[0-9A-Fa-f]+)?)");//("ld\\s+(\\w+(?:\\.\\w+)?)(?:\\.pdb)?\\s+(?:0x)?([0-9a-fA-F]+)?");
    QRegularExpression regex_writefile("!writefile\\s*((0x)?[0-9a-fA-F]+)\\s*((0x)?[0-9a-fA-F]+)\\s+(\\w+(?:\\.\\w+)?)");
    QRegularExpression regex_mod(R"((\w+)(?:!(\w+)|\s*\+\s*\w+))");//(R"(\b(\w+)!(\w+)\b)");
    QRegularExpression regex_reg("^r\\s+(r?(?:[abcd][hl]|[abcd]x|[sd]i|[bs]p|r?\\d{1,2})|e[abcd]x|[er]?(?:ip|sp|bp|si|di)|[er]flags)\\s*=\\s*(-?\\d+|0x[0-9A-Fa-f]+)$");
    QRegularExpressionMatch matchedExp;
    struct Registers Registers;
    bool ok;

    this->ui->CommandInput->clear();
    // Extract numbers and operators
    /*
    QRegularExpressionMatchIterator it = regex_calcs.globalMatch(command);
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        if (match.hasMatch()) {
            QMessageBox::information(this, match.captured(0), match.captured(0));
            //elements.append(match.captured(0));  // Add matched element to list
        }
    }
    //QString str = QString("%1").arg(0,16, 0x10004);
    command.replace(regex_calcs, QString("0x1000"));
    QMessageBox::information(this, command, command);

    if (regex_calcs.match(command).hasMatch()) {
        matchedExp = regex_calcs.match(command);
        for (int i = 0; i <= matchedExp.lastCapturedIndex(); ++i) {
                QString captured = matchedExp.captured(i);
                QMessageBox::information(this, captured, captured);
        }
    }
    */

    if (command.startsWith("bp ")) {
        command.remove("bp ");
        memset(&pktBreakReq, 0, sizeof(pktBreakReq));
        if (regex_mod.match(command).hasMatch()) {
            QRegularExpressionMatch modMatchedExp = regex_mod.match(command);
            pktBreakReq.Type = BREAK_TYPE_MODULE;
            QString Module = modMatchedExp.captured(1);
            QString Function = modMatchedExp.captured(2);
            if (Module.size() >= 255 || Function.size() >= 255)
                return;
            if (Module.size()) {
                pktBreakReq.ModuleName = (CHAR *)calloc(256, sizeof(CHAR));
                memcpy(pktBreakReq.ModuleName, Module.toLatin1().data(),
                       strlen(Module.toLatin1().data()));
                command.remove(modMatchedExp.captured(1));
            }
            if (Function.size()) {
                pktBreakReq.FunctionName = (CHAR *)calloc(256, sizeof(CHAR));
                memcpy(pktBreakReq.FunctionName, Function.toLatin1().data(),
                       strlen(Function.toLatin1().data()));
                command.remove(modMatchedExp.captured(2));
            }

            //QMessageBox::information(this, command, command);
        }
        SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
        pktBreakReq.Addr = ParseWindbgValue(command, Registers);
        pktBreakReq.Type |= BREAK_TYPE_SOFT;
        SendDebugMessage(GUI_DBG_TYPE_BREAK, (void *)&pktBreakReq);
        if (pktBreakReq.ModuleName) {
            free(pktBreakReq.ModuleName);
            free(pktBreakReq.FunctionName);
        }

    }
    else if (command.startsWith("bc ")) {
        command.remove("bc ");
        memset(&pktBreakReq, 0, sizeof(pktBreakReq));
        pktBreakReq.Addr = command.toULongLong(&ok, 16);
        pktBreakReq.Type = BREAK_TYPE_REMOVE;
        SendDebugMessage(GUI_DBG_TYPE_BREAK, (void *)&pktBreakReq);

    }
    else if (command.startsWith("bl")) {
        command.remove("bl");
        memset(&pktBreakReq, 0, sizeof(pktBreakReq));
        //pktBreakReq.Addr = command.toULongLong(&ok, 10);
        pktBreakReq.Type = BREAK_TYPE_SHOW;
        SendDebugMessage(GUI_DBG_TYPE_BREAK, (void *)&pktBreakReq);
    }
    else if (command.startsWith("wrmsr")) {

    }
    else if (command.startsWith("rdmsr")) {

    }
    else if (command.startsWith("g")) {
        SendDebugMessage(GUI_DBG_TYPE_RUN, (void *)NULL);
        //state = STATE_RUN;
    }
    else if (command.startsWith("t")) {
        SendDebugMessage(GUI_DBG_TYPE_STEP_INTO, (void *)NULL);
        //state = STATE_STEP_IN;
    }
    else if (command.startsWith("p")) {
        SendDebugMessage(GUI_DBG_TYPE_STEP_OVER, (void *)NULL);
        //state = STATE_STEP_OVER;
    }
    else if (command.startsWith("!idt")) {
        SendDebugMessage(GUI_DBG_TYPE_READ_IDT, (void *)NULL);
    }
    else if (command.startsWith("!ioapic")) {
        SendDebugMessage(GUI_DBG_TYPE_READ_IOAPIC, (void *)NULL);
    }
    else if (command.startsWith("!pic")) {
        SendDebugMessage(GUI_DBG_TYPE_READ_PIC, (void *)NULL);
    }
    else if (command.startsWith("lm")) {
        SendDebugMessage(GUI_DBG_TYPE_READ_MODULE_LIST, (void *)NULL);
    }
    else if (command.startsWith("!pte")) {
        //!pte address cr3/ept
        QString argsString = command.mid(4).trimmed();
        //command.remove("!pte ");
        memset(&pktReadReq, 0, sizeof(pktReadReq));
        /*
        if (!command.split(" ")[2].isEmpty()) {
            pktReadReq.Size = ParseWindbgValue(command.split(" ")[2], Registers);
            pktReadReq.Addr = ParseWindbgValue(command.split(" ")[1], Registers);
        }
        else
            pktReadReq.Addr = ParseWindbgValue(command, Registers);
        */
        QStringList args =  argsString.split(' ', QString::SkipEmptyParts);
        if (args.size() >= 2) {
            pktReadReq.Size = ParseWindbgValue(args.at(1), Registers);
            pktReadReq.Addr = ParseWindbgValue(args.at(0), Registers);
            //arg1 = args.at(0);
            //arg2 = args.at(1);
        }
        else {
            pktReadReq.Addr = ParseWindbgValue(args.at(0), Registers);
        }
        SendDebugMessage(GUI_DBG_TYPE_SHOW_PTE, (void *)&pktReadReq);
    }

    else if (command.startsWith("clear")) {
        this->ui->BrowserDump->clear();
    }
    else if (command.startsWith("break")) {
        SendDebugMessage(GUI_DBG_TYPE_STATE_CHANGE_REP, (void *)NULL);
        this->ui->CommandInput->setPlaceholderText("Enter Command...\n");
        this->ui->CommandInput->setReadOnly(false);
    }
    else if (command.startsWith("!script")) {
        SendDebugMessage(GUI_DBG_TYPE_STEP_INTO, (void *)NULL);
        SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
        char rip[64];
        memset(rip, 0, sizeof(rip));
        _snprintf(rip, sizeof(rip), "0x%llx\n", Registers.context._rip);
        DisplayDump(rip);
        SendDebugMessage(GUI_DBG_TYPE_RUN, (void *)NULL);
    }
    else if (command.startsWith("kv")) {
        SendDebugMessage(GUI_DBG_TYPE_CALL_STACK, (void *)NULL);
    }
    else if (regex_ld.match(command).hasMatch()) {
        command.remove(".pdb");
        command.remove(".ids");
        matchedExp = regex_ld.match(command);
        QString Module = matchedExp.captured(1);

        if (Module.size() > 255)
            return;
        //command.remove(regex_ld);
        //QString t = command.split(" ")[2];
        //command.replace(regex_ld, "\\2");
        //const char *tmp = command.toLatin1().data();
        //QMessageBox::information(this, t, t);
        //QMessageBox::information(this, command, command);

        memset(&pktLoadModReq, 0, sizeof(pktLoadModReq));
        SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
        if (!command.split(" ")[2].isEmpty())
            pktLoadModReq.Addr = ParseWindbgValue(command, Registers);
        pktLoadModReq.ModuleName = (CHAR *)calloc(256, sizeof(CHAR));
        memcpy(pktLoadModReq.ModuleName, Module.toLatin1().data(),
               strlen(Module.toLatin1().data()));
        SendDebugMessage(GUI_DBG_TYPE_LOAD_MODULE, (void *)&pktLoadModReq);
        if (pktLoadModReq.ModuleName)
            free(pktLoadModReq.ModuleName);
    }
    else if (regex_ba.match(command).hasMatch()) {
        memset(&pktBreakReq, 0, sizeof(pktBreakReq));
        matchedExp = regex_ba.match(command);
        QString eValue = matchedExp.captured(1);
        pktBreakReq.Size  = matchedExp.captured(2).toULongLong(&ok, 10);
        SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
        pktBreakReq.Addr = ParseWindbgValue(matchedExp.captured(3), Registers);
        //matchedExp.captured(3).toULongLong(&ok, 16);
        if (eValue == "e")
            pktBreakReq.Type = BREAK_TYPE_HARD_EXECUTE;
        else if (eValue == "w")
            pktBreakReq.Type = BREAK_TYPE_HARD_WRITE;
        else if (eValue == "r")
            pktBreakReq.Type = BREAK_TYPE_HARD_READ;
        /*
        for (int i = 0; i <= matchedExp.lastCapturedIndex(); ++i) {
                QString captured = matchedExp.captured(i);
                QMessageBox::information(this, captured, captured);
        }
        */
        if (regex_mod.match(matchedExp.captured(3)).hasMatch()) {
            QRegularExpressionMatch modMatchedExp = regex_mod.match(matchedExp.captured(3));
            pktBreakReq.Type |= BREAK_TYPE_MODULE;
            QString Module = modMatchedExp.captured(1);
            QString Function = modMatchedExp.captured(2);
            if (Module.size() >= 255 || Function.size() >= 255)
                return;
            if (Module.size()) {
                pktBreakReq.ModuleName = (CHAR *)calloc(256, sizeof(CHAR));
                memcpy(pktBreakReq.ModuleName, Module.toLatin1().data(),
                       strlen(Module.toLatin1().data()));
                //command.remove(modMatchedExp.captured(1));
            }
            if (Function.size()) {
                pktBreakReq.FunctionName = (CHAR *)calloc(256, sizeof(CHAR));
                memcpy(pktBreakReq.FunctionName, Function.toLatin1().data(),
                       strlen(Function.toLatin1().data()));
                //command.remove(modMatchedExp.captured(2));
            }

        }
        SendDebugMessage(GUI_DBG_TYPE_BREAK, (void *)&pktBreakReq);
        if (pktBreakReq.ModuleName) {
            free(pktBreakReq.ModuleName);
            free(pktBreakReq.FunctionName);
        }
    }
    else if (regex_eq.match(command).hasMatch()) {
        memset(&pktWriteReq, 0, sizeof(pktWriteReq));
        matchedExp = regex_eq.match(command);
        pktWriteReq.Addr = matchedExp.captured(2).toULongLong(&ok, 16);
        pktWriteReq.Data = matchedExp.captured(4).toULongLong(&ok, 16);
        QString eValue = matchedExp.captured(1);

        if (eValue == "b")
            pktWriteReq.Size = 1;
        else if (eValue == "w")
            pktWriteReq.Size = 2;
        else if (eValue == "d")
            pktWriteReq.Size = 4;
        else if (eValue == "q")
            pktWriteReq.Size = 8;

        if (matchedExp.captured(0).startsWith("!"))
            pktWriteReq.Type = MEMORY_TYPE_PA;
        else
            pktWriteReq.Type = MEMORY_TYPE_VA;

        /*
        for (int i = 0; i <= matchedExp.lastCapturedIndex(); ++i) {
            QString captured = matchedExp.captured(i);
            QMessageBox::information(this, captured, captured);
        }
        */
        SendDebugMessage(GUI_DBG_TYPE_WRITE_MEMORY, (void *)&pktWriteReq);

    }
    else if (regex_dq.match(command).hasMatch()) {

        memset(&pktReadReq, 0, sizeof(pktReadReq));
        matchedExp = regex_dq.match(command);
        QString eValue = matchedExp.captured(1);
        pktReadReq.Size = matchedExp.captured(3).remove("l").toULongLong(&ok, 16);
        //remove d* and l*
        command.replace(regex_dq, "\\2");
        //QMessageBox::information(this, command, command);
        //handle module!function
        /*
        if (regex_mod.match(command).hasMatch()) {
            QRegularExpressionMatch modMatchedExp = regex_mod.match(command);
            pktReadReq.Type = MEMORY_TYPE_MODULE;
            QString Module = modMatchedExp.captured(1);
            QString Function = modMatchedExp.captured(2);
            if (Module.size() >= 255 || Function.size() >= 255)
                return;
            if (Module.size()) {
                pktReadReq.ModuleName = (CHAR *)calloc(256, sizeof(CHAR));
                memcpy(pktReadReq.ModuleName, Module.toLatin1().data(),
                       strlen(Module.toLatin1().data()));
                command.remove(modMatchedExp.captured(1));
            }
            if (Function.size()) {
                pktReadReq.FunctionName = (CHAR *)calloc(256, sizeof(CHAR));
                memcpy(pktReadReq.FunctionName, Function.toLatin1().data(),
                       strlen(Function.toLatin1().data()));
                command.remove(modMatchedExp.captured(2));
            }
            //QMessageBox::information(this, command, command);
        }
        */

        //pktReadReq.Addr = matchedExp.captured(2).toULongLong(&ok, 16);
        SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
        pktReadReq.Addr = ParseWindbgValue(command, Registers);
        pktReadReq.Format = DISPLAY_FORMAT_HEX;
        if (eValue == "db")
            pktReadReq.Align = 1;
        else if (eValue == "dw")
            pktReadReq.Align = 2;
        else if (eValue == "dd")
            pktReadReq.Align = 4;
        else if (eValue == "dq")
            pktReadReq.Align = 8;
        else if (eValue == "da") {
             pktReadReq.Align = 1;
             pktReadReq.Format = DISPLAY_FORMAT_ASCII;

        }
        else if (eValue == "du") {
             pktReadReq.Align = 2;
             pktReadReq.Format = DISPLAY_FORMAT_UNICODE;

        }
        if (matchedExp.captured(0).startsWith("!"))
            pktReadReq.Type |= MEMORY_TYPE_PA;

        else
            pktReadReq.Type |= MEMORY_TYPE_VA;

        if (!pktReadReq.Size)
            pktReadReq.Size = pktReadReq.Align;
        else
            pktReadReq.Size *= pktReadReq.Align;
        //pktReadReq.Addr = matchedExp.captured(2).toUInt(&ok, 16);
        //pktReadReq.Align = matchedExp.captured(3).toUInt(&ok, 16);

        SendDebugMessage(GUI_DBG_TYPE_READ_MEMORY, (void *)&pktReadReq);
        if (pktReadReq.ModuleName) {
            free(pktReadReq.ModuleName);
            free(pktReadReq.FunctionName);
        }
    }
    else if (regex_writefile.match(command).hasMatch()) {
        matchedExp = regex_writefile.match(command);
        memset(&pktWriteFileReq, 0, sizeof(pktWriteFileReq));
        pktWriteFileReq.Addr = matchedExp.captured(1).toULongLong(&ok, 16);
        pktWriteFileReq.Size = matchedExp.captured(3).toULongLong(&ok, 16);
        QString module = matchedExp.captured(5);
        memcpy(pktWriteFileReq.Module, module.toLatin1().data(),
               strlen(module.toLatin1().data()));
        SendDebugMessage(GUI_DBG_TYPE_WRITE_FILE, (void *)&pktWriteFileReq);

        for (int i = 0; i <= matchedExp.lastCapturedIndex(); ++i) {
                QString captured = matchedExp.captured(i);
                QMessageBox::information(this, captured, captured);
        }
    }
    else if (regex_dt.match(command).hasMatch()) {
        matchedExp = regex_dt.match(command);
        QString moduleName = matchedExp.captured(1);
        QString structName = matchedExp.captured(2);
        moduleName.remove("!");
        memset(&pktReadStruct, 0, sizeof(pktReadStruct));
        SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
        pktReadStruct.Addr = ParseWindbgValue(command, Registers);
        pktReadStruct.ModuleName = (CHAR*)calloc(sizeof(CHAR), 256);
        pktReadStruct.StructureName = (CHAR*)calloc(sizeof(CHAR), 256);
        memcpy(pktReadStruct.ModuleName, moduleName.toLatin1().data(),
               strlen(moduleName.toLatin1().data()));
        memcpy(pktReadStruct.StructureName, structName.toLatin1().data(),
               strlen(structName.toLatin1().data()));

        //QMessageBox::information(this, moduleName, moduleName);
        //QMessageBox::information(this, structName, structName);
        /*
        for (int i = 0; i <= matchedExp.lastCapturedIndex(); ++i) {
            QString captured = matchedExp.captured(i);
            QMessageBox::information(this, captured, captured);
        }
        */
        SendDebugMessage(GUI_DBG_TYPE_READ_STRUCTURE, (void *)&pktReadStruct);
        if (pktReadStruct.ModuleName) {
            free(pktReadStruct.ModuleName);
            free(pktReadStruct.StructureName);
        }
    }
    else if (regex_reg.match(command).hasMatch()) {
        matchedExp = regex_reg.match(command);
        QString regName = matchedExp.captured(1);
        QString regValue = matchedExp.captured(2);
        SendDebugMessage(GUI_DBG_TYPE_READ_REGISTERS, (void *)&Registers);
        ULONG64 value = ParseWindbgValue(regValue, Registers);
        SetRegisterValue(regName, Registers, value);
        SendDebugMessage(GUI_DBG_TYPE_WRITE_REGISTERS, (void *)&Registers);
        /*
        for (int i = 0; i <= matchedExp.lastCapturedIndex(); ++i) {
            QString captured = matchedExp.captured(i);
            QMessageBox::information(this, captured, captured);
        }
        */
    }
    else if (command.startsWith("mod")) {
        command.remove("mod ");
        SendDebugMessage(GUI_DBG_TYPE_READ_MODULE, (void *)command.toULongLong(&ok, 16));
    }

    //QMessageBox::information(this, command, QString::number(address));
    //state == STATE_RUN ||
    if (state == STATE_RUN || state == STATE_STEP_IN || state == STATE_STEP_OVER) {
        this->ui->CommandInput->setPlaceholderText("Debuggee is running...\n");
        this->ui->CommandInput->setReadOnly(true);
        //breakpointTimer->start(100);
        this->ui->CommandInput->repaint();
        SetEvent(hContinueEvent);
        //pause in GUI_DBG_TYPE_STATE_CHANGE_REQ case waiting for DBG_TYPE_STATE_CHANGE_REP
        //or we can make GUI_DBG_TYPE_STATE_CHANGE_REQ to just send DBG_TYPE_STATE_CHANGE_REQ and
        //have another thread to check if DBG_TYPE_STATE_CHANGE_REP has arrived, when it does we call
        //SendDebugMessage(DBG_TYPE_STATE_CHANGE_REP) which reads, displays asm and waits for commands
        /*
        if (state != STATE_RUN) {
            SendDebugMessage(GUI_DBG_TYPE_STATE_CHANGE_REQ, (void *)NULL);
            state = STATE_BREAK;
            this->ui->CommandInput->setPlaceholderText("Enter Command...\n");
            this->ui->CommandInput->setReadOnly(false);
        }
        */
        /*
        SendDebugMessage(GUI_DBG_TYPE_STATE_CHANGE_REQ, (void *)NULL);

        if (state == STATE_RUN)
            SendDebugMessage(GUI_DBG_TYPE_STATE_CHANGE_REQ, (void *)NULL);
        state = STATE_BREAK;
        this->ui->CommandInput->setPlaceholderText("Enter Command...\n");
        this->ui->CommandInput->setReadOnly(false);
        */
    }

}
void CpuWidget::on_CommandInput_returnPressed()
{
    QString command;

    command = this->ui->CommandInput->text();
    ParseCommand(command);

}
