#include "ipportform.h"
#include "ui_ipportform.h"

IpPortForm::IpPortForm(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::IpPortForm)
{
    ui->setupUi(this);
}

IpPortForm::~IpPortForm()
{
    delete ui;
}

void IpPortForm::on_pushButton_clicked()
{
    QString ip = ui->lineEditIp->text();
    int port = ui->lineEditPort->text().toInt();
    emit connectButtonClicked(ip, port);
}

