#ifndef MAINDIALOG_H
#define MAINDIALOG_H

#include <QDialog>
#include <QCloseEvent>
#include <QMessageBox>
#include <QMenu>
#include <QDebug>
#include <QFileDialog>
#include "common.h"
#include "mytablewidgetitem.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainDialog; }
QT_END_NAMESPACE
class CKernel;
class MainDialog : public QDialog
{
    Q_OBJECT
signals:
    //1.发送信号通知Kernel关闭窗口
    void sig_closeEvent();

    //2.上传文件需要的信号
    void sig_uploadFile(QString dir , QString path);

    //3.下载文件or下载文件夹
    void sig_downloadFile(int fileId , QString dir);

    void sig_downloadFolder(int fileId , QString dir);

    //4.创建文件夹
    void sig_sendFolderNameToKernel(QString name , QString dir);

    //5.改变路径的信号
    void sig_changeDir(QString dir);
    //6.上传文件夹需要的信号
    void sig_uploadFolder(QString path , QString dir);
    //7.分享文件需要的信号
    void sig_shareFile(QVector<int> , QString);

    //8.分享什么路径下的文件
    void sig_getShareByLink( int code , QString dir);

    //9.删除文件信号
    void sig_deleteFile(QVector<int> , QString);
public:
    MainDialog(QWidget *parent = nullptr);
    ~MainDialog();
    //1.窗口关闭事件
    void closeEvent(QCloseEvent * closeEvent);
private slots:
    void on_pb_file_clicked();

    void on_pb_transport_clicked();

    void on_pb_shared_clicked();

    //菜单处理相关槽函数
    void slot_addFolder(bool flag);

    void slot_uploadFile(bool flag);

    void slot_uploadFolder(bool flag);

    void on_pb_addFile_clicked();

    //上传页面文件的Item插入
    void slot_insertUploadFile(FileInfo & info);

    //已完成页面文件的插入
    void slot_insertUploadCompleteFile(FileInfo & info);

    //上传情况页面 更新进度条进度
    void slot_updateUploadFileProgress(int timeStamp , int pos);


    //下载页面 更新进度条进度
    void slot_updateDownloadFileProgress(int timeStamp , int pos);
    //显式文件的界面的空间插入
    void slot_insertFileInfo(FileInfo & info);

    //根据行数删除对应的控件
    void slot_deleteUploadFileByRow(int row);

    //去除下载完成的控件
    void slot_deleteDownloadFileByRow( int row );

    //将控件移到已完成中
    void slot_insertDownloadCompleteFile(FileInfo & info);

    ////////////////右键主界面文件信息相关槽函数////////////////
    //添加文件夹到主界面上
    void slot_addFolderToMain(bool flag);

    //下载文件
    void slot_downloadFile(bool flag);

    //分享文件
    void slot_shareFolder(bool flag);

    //删除文件
    void slot_deleteFile(bool flag);

    //设置
    void slot_setting(bool flag);

    void on_table_file_customContextMenuRequested(const QPoint &pos);

    void on_table_file_cellClicked(int row, int column);

    //下载文件插入控件函数
    void slot_insertDownloadFile(FileInfo & info);

    //分享文件控件插入函数
    void slot_insertShareFileInfo(QString name , int size , QString time , int linkNum);
    //删除所有文件的信息
    void slot_deleteAllFileInfo();

    //删除所有分享的文件信息
    void slot_deleteAllSharedFileInfo();

    void on_table_file_cellDoubleClicked(int row, int column);

    void on_pb_lastPage_clicked();
    /////////////////////分享//////////////////////
    void slot_getShare(bool flag);

    ////////////////断点续传//////////////////////
    //上传文件暂停的槽函数
    void slot_pauseUpload(bool flag);

    void slot_resumeUpload(bool flag);

    void slot_pauseDownload(bool flag);

    void slot_resumeDownload(bool flag);
    void on_table_upload_cellClicked(int row, int column);

    void on_table_download_cellClicked(int row, int column);
    //根据时间戳获取文件信息
    bool slot_getUploadFileByTimestamp(int timestamp, FileInfo &info);
    //获取下载用户的信息
    bool slot_getDownloadFileByTimestamp(int timestamp, FileInfo &info);
    void on_pb_recycle_clicked();

    void on_listWidget_customContextMenuRequested(const QPoint &pos);

    //////////////////////添加好友功能/////////////////////////////////
    void slot_addFriend(bool flag);

signals:
    void sig_setUploadPause( int timestamp , int isPause);

    void sig_setDownloadPause( int timestamp , int isPause);

    //向服务端发送要加的好友的名字
    void sig_addFriend(QString friendName);
private:
    //设置打开路径
    void slot_openPath(bool flag);
    Ui::MainDialog *ui;
    //文件上传菜单类
    QMenu m_menuAddFile;
    //核心类的友元
    friend class CKernel;
    //主界面右键菜单类
    QMenu m_menuFileInfo;

    //下载界面和上传进度界面的右键菜单
    QMenu m_menuDownloadFile;
    QMenu m_menuUploadFile;

    //添加好友菜单栏
    QMenu m_menuFriends;


};
#endif // MAINDIALOG_H
