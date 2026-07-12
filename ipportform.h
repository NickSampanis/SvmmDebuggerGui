#ifndef IPPORTFORM_H
#define IPPORTFORM_H

#include <QWidget>

namespace Ui {
class IpPortForm;
}

class IpPortForm : public QWidget
{
    Q_OBJECT

public:
    explicit IpPortForm(QWidget *parent = nullptr);
    ~IpPortForm();
signals:
    void connectButtonClicked(const QString &ip, int port); // Signal to indicate connect button clicked with IP and port as arguments

private slots:
    void on_pushButton_clicked();

private:
    Ui::IpPortForm *ui;
};

#endif // IPPORTFORM_H
