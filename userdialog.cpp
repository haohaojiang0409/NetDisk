#include "userdialog.h"
#include "ui_userdialog.h"

UserDialog::UserDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::UserDialog)
{
    ui->setupUi(this);

    setWindowTitle("欢迎，请登录");
}

UserDialog::~UserDialog()
{
    delete ui;
}

//1.登录界面实现
//登录按钮实现
void UserDialog::on_pb_login_clicked()
{
    //2.1注册信息采集
    QString tel = ui->le_Account->text();
    QString password = ui->le_Password->text();
    QString t_tel = tel;
    QString t_password = password;

    //2.2过滤
    if(t_tel.isEmpty() || t_password.isEmpty()){
        QMessageBox::about(this , "提示" , "输入信息不能为空");
        return;
    }
    //2.3手机号是否合法
    QRegExp exp("^1[3456789][0-9]\{9\}$");
    bool res = exp.exactMatch(tel);
    if(!res){
        QMessageBox::about(this , "提示" , "手机号格式不合法");
        return;
    }
    //2.4密码是否过长
    if(!t_password.size() > 20){
        QMessageBox::about(this , "提示" , "密码长度不合法");
        return;
    }
    //2.5发信号
    Q_EMIT sig_loginCommit(tel , password );
}

//清空按钮实现
void UserDialog::on_pb_clear_clicked()
{
    ui->le_Account->clear();
    ui->le_Password->clear();
}

//2.注册界面实现
//注册按钮点击
void UserDialog::on_pb_register_clicked()
{
    //2.1注册信息采集
    QString tel = ui->le_registerAccount->text();
    QString password = ui->le_registerPassword->text();
    QString confirm = ui->le_registerPasswordAgain->text();
    QString name = ui->le_registerName->text();
    QString t_tel = tel;
    QString t_password = password;
    QString t_confirm = confirm;
    QString t_name = name;

    //2.2过滤
    if(t_tel.isEmpty() || t_password.isEmpty() || t_confirm.isEmpty() ||
            t_name.isEmpty() || t_name.remove(" ").isEmpty()){
        QMessageBox::about(this , "提示" , "输入信息不能为空");
        return;
    }
    //2.3手机号是否合法
    QRegExp exp("^1[3456789][0-9]\{9\}$");
    bool res = exp.exactMatch(tel);
    if(!res){
        QMessageBox::about(this , "提示" , "手机号格式不合法");
        return;
    }
    //2.4密码是否过长
    if(!t_password.size() > 20){
        QMessageBox::about(this , "提示" , "密码长度不合法");
        return;
    }
    if(!t_confirm.size() > 20){
        QMessageBox::about(this , "提示" , "两次长度不合法");
        return;
    }
    if(t_confirm != t_password){
        QMessageBox::about(this , "提示" , "两次输入密码内容不同");
        return;
    }
    //2.5发信号
    Q_EMIT sig_registerCommit(tel , password , name);

}
//清空按钮点击
void UserDialog::on_pb_registerClear_clicked()
{
    ui->le_registerAccount->clear();
    ui->le_registerPassword->clear();
    ui->le_registerPasswordAgain->clear();
    ui->le_registerName->clear();
}

