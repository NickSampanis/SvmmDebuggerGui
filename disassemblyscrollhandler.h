#ifndef DISASSEMBLYSCROLLHANDLER_H
#define DISASSEMBLYSCROLLHANDLER_H

#include <QObject>

class DisassemblyScrollHandler : public QObject
{
    Q_OBJECT
public:
    explicit DisassemblyScrollHandler(QObject *parent = nullptr);
    bool eventFilter(QObject *watched, QEvent *event);
signals:

};

#endif // DISASSEMBLYSCROLLHANDLER_H
