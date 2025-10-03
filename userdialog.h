#ifndef USERDIALOG_H
#define USERDIALOG_H

#include <QDialog>
#include <QMessageBox>
#include <QRegExp>
namespace Ui {
class UserDialog;
}

class UserDialog : public QDialog
{
    Q_OBJECT

public:
    explicit UserDialog(QWidget *parent = nullptr);
    ~UserDialog();
signals:
    //1.登录信息提交
    void sig_registerCommit(QString tel , QString password , QString name);

    //2.注册信息提交
    void sig_loginCommit(QString tel , QString password);
private slots:
    void on_pb_login_clicked();

    void on_pb_clear_clicked();

    void on_pb_register_clicked();

    void on_pb_registerClear_clicked();

private:
    Ui::UserDialog *ui;
};

#endif // USERDIALOG_H
