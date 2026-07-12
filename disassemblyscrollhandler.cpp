#include "disassemblyscrollhandler.h"
#include "mainwindow.h"
#include <QMessageBox>
#include <QWheelEvent>
#include <QEvent>
#include <QMetaEnum>

DisassemblyScrollHandler::DisassemblyScrollHandler(QObject *parent) : QObject(parent)
{

}

bool DisassemblyScrollHandler::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Type::Wheel) {
        QWheelEvent *qwEvent = static_cast<QWheelEvent *>(event);
        if (qwEvent) {
            if (qwEvent->angleDelta().y() > 0)
                qDebug("wheel up");
            else
                qDebug("wheel down");
        }
    }
    else {
        QMetaEnum qMeta = QMetaEnum::fromType<QEvent::Type>();
        qDebug(qMeta.valueToKey(event->type()));
    }

    return QObject::eventFilter(watched, event);
}
