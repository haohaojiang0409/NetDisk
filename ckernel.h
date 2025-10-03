#ifndef CKERNEL_H
#define CKERNEL_H
//核心处理类是单例
//1.构造，拷贝构造，析构 私有化 2.提供静态的公有的获取单例对象的方法
#include <QObject>
#include <QDebug>
#include <QCoreApplication>
//加载配置文件头文件
#include <QSettings>
#include <QFileInfo>
#include <QMessageBox>
#include <QThread>

#include "INetMediator.h"
#include "TcpClientMediator.h"
#include "TcpServerMediator.h"
#include "packdef.h"
#include "maindialog.h"
#include "userdialog.h"
#include "md5.h"
#include "common.h"
#include "mytablewidgetitem.h"
#include "csqlite.h"

#define NetMap(a) m_protocol[a - _DEF_PACK_BASE]

class CKernel;
typedef void (CKernel::*PFUN)(uint lSendIP , char* buf , int nLen);
class CKernel : public QObject
{
    Q_OBJECT
private:
    MainDialog* m_mainDialog;

    //2.Ip和端口号
    QString m_ip;
    QString m_port;

    //3.网络相关
    INetMediator * m_tcpClient;
    //3.1协议映射表
    PFUN m_protocol[_DEF_PACK_COUNT];

    //4.登录注册界面类
    UserDialog* m_userDialog;

   //5.用户ID和用户名
    int m_userId;
    QString m_userName;

    //6.时间戳和文件信息映射
    std::map<int , FileInfo> m_mapTimeStampToFileInfo;

    //7.当前目录：用于加载文件
    QString m_curDir;

    //8.当前下载的绝对路径
    QString m_absolutePath;

    //9.判断当前程序是否退出
    bool m_quit;

    //10.sqlList对象
    CSqlite * m_sql;
public:
    //1.单例对象获取的静态方法
    static CKernel* getInstance();

    //2.fopen封装
    FILE * FOPEN(char * buf , char * Permissions);

private:
    explicit CKernel(QObject *parent = nullptr);
    explicit CKernel(const CKernel& ckernel) {}
    ~CKernel(){}

    //1.加载配置文件
    void loadIniFile();

    //2.设置绝对路径
    void getAbsolutePath();

    //3.加载sqlLite数据库
    void InitDataBase(int id);

private slots:


    void slot_destory();

    //网络处理槽函数
    void slot_dealClientData(uint lSendIP, char * buf, int nLen);

    //发送函数封装
    void SendData(char * buf , int nLen);

    //设置协议函数
    void setProtocol();

    //协议相关函数
    //登录回复处理
    void dealLoginRs(uint lSendIP, char * buf, int nLen);

    //注册回复处理
    void dealRegisterRs(uint lSendIP, char * buf, int nLen);

    //登录信息提交处理
    void slot_registerCommit(QString tel , QString password , QString name);

    //注册信息提交处理
    void slot_loginCommit(QString tel , QString password);

    //发送文件上传请求
    void slot_uploadFile(QString dir, QString path);

    //上传文件回复
    void slot_dealUploadFileRs(uint lSendIP , char * buf , int nLen);

    //处理文件块回复
    void slot_dealFileContentRs(uint lSendIP , char * buf , int nLen);

    //获取当前目录下的文件信息
    void slot_getCurrentDirFileInfo();

    //处理文件信息回复
    void slot_dealFileInfoRs(uint lSendIP , char * buf , int nLen);

    //下载文件还是下载文件夹槽函数
    void slot_downloadFile(int fileId , QString dir);

    //TODO：处理下载文件夹
    void slot_downloadFolder(int fileId , QString dir);

    //处理下载文件头
    void slot_dealFileHeaderRq(uint lSendIP , char * buf , int nLen);

    //下载文件内容处理
    void slot_dealDownloadFileContentRq(uint lSendIP , char * buf , int nLen);


    ////////////////////文件夹相关//////////////////////////
    /// \brief slot_sendFolderNameToKernel
    /// \param name
    /// \param dir
    //处理主界面发来的路径和文件名，向服务端发送请求
    void slot_sendFolderNameToKernel(QString name , QString dir);

    //处理文件夹添加回复
    void slot_dealAddFolderRs(uint lSendIP , char * buf , int nLen);

    //更新文件列表
    void slot_changeDir(QString dir);

    //上传什么路径的文件夹
    void slot_uploadFolder(QString path , QString dir);

    //处理文件夹头回复
    void slot_dealFolderHeadrq(uint lSendIP , char * buf , int nLen);

    ///////////////////快传相关///////////////////////////////
    //处理快传回复
    void slot_dealQuickUploadRs(uint lSendIP , char * buf , int nLen);
    ////////////////文件分享//////////////////////////
   //文件分享处理函数
    void slot_shareFile(QVector<int> , QString);

    //处理分享文件回复
    void slot_dealShareFileRs(uint lSendIP , char * buf , int nLen);

    //发送我的分享包函数
    void slot_getMyShare();

    //处理我的分享包回复
    void slot_dealMyShareRs(uint lSendIP, char *buf, int nLen);

    //分享请求
    void slot_getShareByLink(int code , QString dir);

    //处理分享回复
    void slot_dealGetShareRs(uint lSendIP, char *buf, int nLen);

    ///////删除文件////////////
    void slot_deleteFile(QVector<int> array , QString dir);

    //处理删除文件的回复
    void slot_dealDeleteFileRs(uint lSendIP, char *buf, int nLen);

    ///////////断点续传///////////////////////////
    void slot_setDownloadPause(int timestamp , int isPause);

    void slot_setUploadPause(int timestamp , int isPause);

    //续传回复的处理
    void dealContinueUploadRs(uint lSendIP, char *buf, int nLen);
    /////////sqlLite本地存储
    //缓存上传的任务
    void slot_writeUploadTask(FileInfo & info);
    //缓存下载的任务
    void slot_writeDownloadTask(FileInfo & info);
    //任务完成，删除上传的任务
    void slot_deleteUploadTask(FileInfo & info);
    //任务完成，删除下载的任务
    void slot_deleteDownloadTask(FileInfo & info);
    //加载上传任务
    void slot_getUploadTask(QList<FileInfo> & infoList);
    //加载下载任务
    void slot_getDownloadTask(QList<FileInfo> & infoList);



    /////////////////////添加好友////////////////////////////////
    void slot_addFriend(QString friendName);
signals:
    //  更新上传进度信号
    void sig_updateUploadFileProgress(int timeStamp , int pos);
    //更新下载进度
    void sig_updateDownloadFileProgress(int timeStamp , int pos);

};

#endif // CKERNEL_H
