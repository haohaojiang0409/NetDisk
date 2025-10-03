#include "ckernel.h"
QString GB2312ToUtf8( char* gbbuf );
void Utf8ToGB2312( char* gbbuf , int nlen ,QString& utf8);
//6.MD5加密函数
#define MD5_KEY "1234"
static std::string getMD5(QString val){
    QString str = QString("%1_%2").arg(val).arg(MD5_KEY);
    MD5 md(str.toStdString());
    qDebug() << str << "md5 : " << md.toString().c_str();
    return md.toString();
}

//1.单例对象的静态获取方法
CKernel *CKernel::getInstance()
{
    static CKernel kernel;
    return &kernel;
}
//fopen函数的错误检测封装
FILE *CKernel::FOPEN(char *buf, char *Permissions)
{
    FILE* pFile = fopen(buf , Permissions);
    if(!pFile){
        perror("打开文件错误");
        return nullptr;
    }
    return pFile;
}

CKernel::CKernel(QObject *parent) : QObject(parent),m_curDir("/"),m_quit(false)
{
    //0.加载配置文件
    loadIniFile();
    //7.获取绝对路径
    getAbsolutePath();
    m_mainDialog = new MainDialog;
    //1.信号和槽的连接
    //1.关闭信号和窗口回收槽函数的绑定
    connect(m_mainDialog , SIGNAL(sig_closeEvent()) ,
            this , SLOT(slot_destory()));
    //2.加载网络类
    m_tcpClient = new TcpClientMediator;

    if(!m_tcpClient->OpenNet(m_ip.toStdString().c_str() , m_port.toInt())){
        qDebug() << "网络连接不成功";
    }

    connect(m_tcpClient , SIGNAL(SIG_ReadyData(uint,char*,int)),
            this , SLOT(slot_dealClientData(uint,char*,int)));
    //3.加载登陆注册界面
    m_userDialog = new UserDialog;
    m_userDialog->show();
    setProtocol();
    //3.1绑定注册登录信息提交信号和槽
    connect(m_userDialog , SIGNAL(sig_loginCommit(QString,QString)),
            this , SLOT(slot_loginCommit(QString,QString)));

    connect(m_userDialog , SIGNAL(sig_registerCommit(QString,QString,QString)),
            this , SLOT(slot_registerCommit(QString,QString,QString)));
    //4.绑定文件上传等相关操作
    connect(m_mainDialog , SIGNAL(sig_uploadFile(QString,QString)),
            this , SLOT(slot_uploadFile(QString,QString)));

    connect(this , SIGNAL(sig_updateUploadFileProgress(int,int)),
            m_mainDialog , SLOT(slot_updateUploadFileProgress(int , int )));
    //绑定下载文件信号和下载文件槽函数
    connect(m_mainDialog , SIGNAL(sig_downloadFile(int,QString)),
            this , SLOT(slot_downloadFile(int,QString)));
    //绑定下载进度和下载进度处理的槽函数
    connect(this , SIGNAL(sig_updateDownloadFileProgress(int , int)) ,
            m_mainDialog , SLOT(slot_updateDownloadFileProgress(int,int)));
    connect(m_mainDialog , SIGNAL(sig_sendFolderNameToKernel(QString,QString)),
            this , SLOT(slot_sendFolderNameToKernel(QString,QString)));
    //绑定改变目录信号和槽函数
    connect(m_mainDialog , SIGNAL(sig_changeDir(QString)),
            this , SLOT(slot_changeDir(QString)));
    //绑定上传文件夹和上传文件的槽函数
    connect(m_mainDialog , SIGNAL(sig_uploadFolder(QString , QString)) ,
            this , SLOT(slot_uploadFolder(QString ,QString)));

    //绑定文件分享的信号和发送文件分享的
    connect(m_mainDialog , SIGNAL(sig_shareFile(QVector<int> , QString)) ,
            this , SLOT(slot_shareFile(QVector<int> , QString)));

    //绑定获取文件分享的信号和槽函数
    connect(m_mainDialog , SIGNAL(sig_getShareByLink(int,QString)) ,
            this , SLOT(slot_getShareByLink(int,QString)));

    //文件夹下载和文件夹下载槽函数的绑定
    connect(m_mainDialog , SIGNAL(sig_downloadFolder(int,QString)),
            this , SLOT(slot_downloadFolder(int,QString)));

    //删除文件信号和删除文件槽函数的绑定
    connect(m_mainDialog , SIGNAL(sig_deleteFile(QVector<int>,QString)),
            this , SLOT(slot_deleteFile(QVector<int>,QString)));

    connect(m_mainDialog , SIGNAL(sig_setDownloadPause(int,int)),
            this , SLOT(slot_setDownloadPause(int,int)));

    connect(m_mainDialog , SIGNAL(sig_setUploadPause(int,int)),
            this , SLOT(slot_setUploadPause(int,int)));

    ///////////////////////添加好友槽函数的绑定//////////////////////////////////
    connect(m_mainDialog , SIGNAL(sig_addFriend(QString)),
            this , SLOT(slot_addFriend(QString)));

}

//1.关闭窗口的槽函数
void CKernel::slot_destory(){
    qDebug() << __func__ ;
    m_quit = true;
    m_tcpClient->CloseNet();
    delete m_tcpClient;
    delete m_mainDialog;
    delete m_userDialog;
}

//2.配置文件:放在exe同级目录
void CKernel::loadIniFile(){
    //设个默认值
    m_ip = "192.168.232.129";
    m_port = "8004";

    //获取exe目录
    QString path = QCoreApplication::applicationDirPath() + "./config.ini";
    //判断是否存在ini文件
    QFileInfo info(path);
    if(info.exists(path)){
        //有的话直接加载
        QSettings setting(path , QSettings::IniFormat);
        //打开组
        setting.beginGroup("net");
        //设置key-value ： QVariant泛型变量
        QVariant strIp = setting.value("ip" , "");
        QVariant strPort = setting.value("port" , "");

        if(!strIp.toString().isEmpty()) m_ip = strIp.toString();
        if(!strPort.toString().isEmpty()) m_port = strPort.toString();

        //关闭组
        setting.endGroup();
    }else{
        //如果没有就创建并加载
        QSettings setting(path , QSettings::IniFormat);
        //打开组
        setting.beginGroup("net");
        //设置key-value
        setting.setValue("ip" , m_ip);
        setting.setValue("port" , m_port);
        //关闭组
        setting.endGroup();
    }
    qDebug() << "ip : " << m_ip << ", port : " << m_port ;
}


//3.网络处理槽函数
void CKernel::slot_dealClientData(uint lSendIP, char * buf , int nLen)
{
    int type = *(int*)buf;
    if(type >= _DEF_PACK_BASE && type < _DEF_PACK_BASE + _DEF_PACK_COUNT){
        //类成员函数指针
        PFUN pf = NetMap(type);
        if(pf){
            //需要用this指针调用
            (this->*pf)(lSendIP , buf , nLen);
        }else{
            qDebug() << "type2 : " << type;
        }
    }else{
        qDebug() << "type1 : " << type;
    }
    delete []buf;
}


//4.设置协议映射数组
void CKernel::setProtocol()
{
    memset(m_protocol , 0 , _DEF_PACK_COUNT);
    //通过协议头绑定对应的处理函数
    NetMap(_DEF_PACK_LOGIN_RS) = &CKernel::dealLoginRs;
    NetMap(_DEF_PACK_REGISTER_RS) = &CKernel::dealRegisterRs;
    NetMap(_DEF_PACK_UPLOAD_FILE_RS) = &CKernel::slot_dealUploadFileRs;
    NetMap(_DEF_PACK_FILE_CONTENT_RS) = &CKernel::slot_dealFileContentRs;
    NetMap(_DEF_PACK_GET_FILE_INFO_RS) = &CKernel::slot_dealFileInfoRs;
    NetMap(_DEF_PACK_FILE_HEADER_RQ) = &CKernel::slot_dealFileHeaderRq;
    NetMap(_DEF_PACK_FILE_CONTENT_RQ) = &CKernel::slot_dealDownloadFileContentRq;
    NetMap(_DEF_PACK_ADD_FOLDER_RS) = &CKernel::slot_dealAddFolderRs;
    NetMap(_DEF_PACK_QUICK_UPLOAD_RS) = &CKernel::slot_dealQuickUploadRs;
    NetMap(_DEF_PACK_SHARE_FILE_RS) = &CKernel::slot_dealShareFileRs;
    NetMap(_DEF_PACK_MY_SHARE_RS) = &CKernel::slot_dealMyShareRs;
    NetMap(_DEF_PACK_GET_SHARE_RS) = &CKernel::slot_dealGetShareRs;
    NetMap(_DEF_PACK_FOLDER_HEADER_RQ) = &CKernel::slot_dealFolderHeadrq;
    NetMap(_DEF_PACK_DELETE_FILE_RS) = &CKernel::slot_dealDeleteFileRs;
    NetMap(_DEF_PACK_CONTINUE_UPLOAD_RS) = &CKernel::dealContinueUploadRs;
}

///////////////4.1登录回复处理/////////////////////
/// \brief CKernel::dealLoginRs
/// \param lSendIP
/// \param buf
/// \param nLen
/// 1.根据服务端发过来的包，进行switch判断，显式不同的结果
/// 2.如果是登陆失败的就显式QMessageBox，提示用户什么信息错误
/// 3.如果登陆成功，将userId和userName存储起来，并获取根目录下的所有文件信息，显示在控件上
void CKernel::dealLoginRs(uint lSendIP, char * buf, int nLen)
{
    STRU_LOGIN_RS* rs = (STRU_LOGIN_RS*)buf;
    switch(rs->result){
    case tel_not_exist:
        QMessageBox::about( m_userDialog, "提示" ,"用户不存在，登陆失败");
        break;
    case password_error:
        QMessageBox::about( m_userDialog , "提示" , "用户密码错误，请重试");
        break;
    case login_success:
        m_userDialog->hide();
        m_mainDialog->show();
        //后台
        m_userId = rs->userid;
        InitDataBase(m_userId);
        m_userName = rs->name;
        //获取根目录下所有文件的信息
        m_curDir = "/";
        slot_getCurrentDirFileInfo();
        break;
    default:
        break;
    }
}
//4.2注册回复处理
void CKernel::dealRegisterRs(uint lSendIP, char *buf, int nLen)
{
    STRU_REGISTER_RS* rs = (STRU_REGISTER_RS*)buf;
    switch(rs->result){
    case tel_is_exist:
        QMessageBox::about(m_userDialog , "提示" ,"手机号已经存在，不允许重复注册");
        break;
    case name_is_exist:
        QMessageBox::about(m_userDialog , "提示" ,"昵称已经存在，不允许重复注册");
        break;
    case register_success:
        QMessageBox::about(m_userDialog , "提示" ,"注册成功，请登录");
        break;
    }
}

//5.注册登录信息处理
//发送函数封装
void CKernel::SendData(char *buf, int nLen)
{
    m_tcpClient->SendData(0 , buf , nLen);
}

void CKernel::slot_registerCommit(QString tel, QString password, QString name)
{
    STRU_REGISTER_RQ rq;
//    strcpy(rq.password , password.toStdString().c_str());
    strcpy(rq.password , getMD5(password).c_str());
    strcpy(rq.tel , tel.toStdString().c_str());
    std::string sName = name.toStdString();
    strcpy(rq.name , sName.c_str());
    SendData((char*)&rq , sizeof(rq));
}

void CKernel::slot_loginCommit(QString tel, QString password)
{
    STRU_LOGIN_RQ rq;
//    strcpy(rq.password , password.toStdString().c_str());
    strcpy(rq.password , getMD5(password).c_str());
    strcpy(rq.tel , tel.toStdString().c_str());
    SendData((char*)&rq , sizeof(rq));
}


//6.2获取文件MD5
static std::string getFileMD5(QString path){
    //打开文件，读取文件内容，读到md5类，生成md5
    FILE* pFile;
    char buf[1000] = "";
    Utf8ToGB2312(buf , 1000 , path);
    //fopen如果有中文，支持ANSI，
    pFile = fopen(buf , "rb");
    if(!pFile){
        qDebug() << "file md5 open fail";
        return nullptr;
    }
    int len = 0;
    MD5 md;
    do{
        //缓冲区，一次读多少， 读多少次，文件指针， 返回值读成功次数
        len = fread(buf , 1 , 1000 , pFile);
        md.update(buf , len);//不断拼接文本，不断更新MD5
        //防止读取过程中文件过大，卡住UI线程
        QCoreApplication::processEvents(QEventLoop::AllEvents , 100);
    }while(len > 0);
    //关闭文件指针
    fclose(pFile);
    qDebug() << "file md5 : " << md.toString().c_str();
    return md.toString();
}
#include <QDateTime>
////////////////6.1上传文件/////////////////
/// \brief CKernel::slot_uploadFile
/// \param dir
/// \param path
/// 1.获取到选中的文件的路径和目录
/// 2.将文件信息存储起来
/// 3.在计算时间戳时，如果是多线程情况下，导致执行的特别快，所以文件对应的时间戳可能相同，所以就判断一下map中对应时间戳是否有响应文件信息存在，存在就将时间戳+1
/// 4.将时间戳和文件信息存入map中
/// 5.向服务端发送上传文件请求
void CKernel::slot_uploadFile(QString dir , QString path){

    QFileInfo qFileInfo(path);
    //文件信息存储
    FileInfo info;
    info.absolutePath = path;
    info.dir = dir;
    info.md5 = QString::fromStdString(getFileMD5(path));
    info.name = qFileInfo.fileName();
    info.size = qFileInfo.size();
    info.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    info.type = "file";
    //文件路径：转为GB2312
    char buf[1000] = "";
    Utf8ToGB2312(buf , 1000 , path);
    info.pFile = FOPEN(buf , "rb");

    int timeStamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();
    //由于系统执行的特别快，导致时间戳可能一样
    while(m_mapTimeStampToFileInfo.count(timeStamp) > 0){
        timeStamp++;
    }
    info.timeStamp = timeStamp;
    //存储到map里面，key时间戳，value文件信息
    m_mapTimeStampToFileInfo[timeStamp] = info;

    //发上传文件请求
    STRU_UPLOAD_FILE_RQ rq;
    //路径需要兼容中文：
    std::string strDir = info.dir.toStdString();
    strcpy(rq.dir , strDir.c_str());
    //文件名需要兼容中文
    std::string strName = info.name.toStdString();
    strcpy(rq.fileName , strName.c_str());
    //文件类型
    strcpy(rq.fileType , "file");
    //md5
    strcpy(rq.md5 , info.md5.toStdString().c_str());
    //文件大小
    rq.size = info.size;
    //时间和时间戳
    strcpy(rq.time , info.time.toStdString().c_str());
    rq.timestamp = timeStamp;
    //用户ID
    rq.userid = m_userId;

    SendData((char*)&rq , sizeof(rq));

}

////////////////////6.2上传文件回复处理///////////////////////
/// \brief CKernel::slot_dealUploadFileRs
/// \param lSendIP
/// \param buf
/// \param nLen
/// 1.拆包
/// 2.判断是否发送上传请求成功，不成功返回
/// 3.判断是否时间戳是否存在对应文件，不存在就返回
/// 4.存在就取出时间戳对应的文件信息
/// 5.更新文件的id
/// 6.上传正在下载的任务到sqlLite数据库，方便断点续传
/// 7.发送文件块请求
void CKernel::slot_dealUploadFileRs(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //拆包
    STRU_UPLOAD_FILE_RS* rs = (STRU_UPLOAD_FILE_RS*)buf;
    //判断是否为真
    if(!rs->result){
        qDebug() << "发送失败";
        return;
    }
    //如果对应文件信息为空
    if(m_mapTimeStampToFileInfo.count(rs->timestamp) == 0){
        qDebug() << "not found";
        return;
    }
    //取出文件信息
    FileInfo & info = m_mapTimeStampToFileInfo[rs->timestamp];
    //更新文件id
    info.field = rs->fileid;

    //在控件插入之前，向数据库中写入可能需要进行断点续传的任务
    slot_writeUploadTask(info);
    //将Item插入到主窗体中
    m_mainDialog->slot_insertUploadFile(info);

    //发送文件块内容请求
    STRU_FILE_CONTENT_RQ rq;
    rq.fileid = rs->fileid;
    rq.timestamp = rs->timestamp;
    rq.userid = m_userId;
    rq.len = fread(rq.content , 1 , _DEF_BUFFER , info.pFile);
    SendData((char*)&rq , sizeof(rq));

}


//6.3转码函数
#include<QTextCodec>

// QString -> char* gb2312
void Utf8ToGB2312( char* gbbuf , int nlen ,QString& utf8)
{
    //转码的对象
    QTextCodec * gb2312code = QTextCodec::codecForName( "gb2312");
    //QByteArray char 类型数组的封装类 里面有很多关于转码 和 写IO的操作
    QByteArray ba = gb2312code->fromUnicode( utf8 );// Unicode -> 转码对象的字符集

    strcpy_s ( gbbuf , nlen , ba.data() );
}

// char* gb2312 --> QString utf8
QString GB2312ToUtf8( char* gbbuf )
{
    //转码的对象
    QTextCodec * gb2312code = QTextCodec::codecForName( "gb2312");
    //QByteArray char 类型数组的封装类 里面有很多关于转码 和 写IO的操作
    return gb2312code->toUnicode( gbbuf );// 转码对象的字符集 -> Unicode
}

///////////////////////7.处理文件块回复////////////////////////////////////
/// \brief CKernel::slot_dealFileContentRs
/// \param lSendIP
/// \param buf
/// \param nLen
/// 1.解包
/// 2.根据时间戳找到对应的结构体并取出，取不出就返回
/// 3.如果此时上传信息标志位暂停，使线程阻塞，但是设置不阻塞窗口线程
/// 4.如果结果为假，那么就跳回上一次上传的位置
/// 5.如果结果为真，那么就设置pos为下一次要上传的位置
/// 6.在设置pos之后，还要判断当前文件是否结束写入（pos > info.size）
/// 7.如果写入完成，删除sqlLite中的数据，关闭文件指针，移除map节点，刷新界面并返回
/// 8.如果没有写入完成，就继续发送文件块请求，并重复上述过程
void CKernel::slot_dealFileContentRs(uint lSendIP, char *buf, int nLen)
{
    //打印函数
    qDebug() << __func__ ;
    //拆包
    STRU_FILE_CONTENT_RS* rs = (STRU_FILE_CONTENT_RS*)buf;
    //找文件信息结构体

    if(m_mapTimeStampToFileInfo.count(rs->timestamp) == 0){
        qDebug() << "没有找到时间戳对应的文件信息结构体 " ;
        return;
    }
    FileInfo & info = m_mapTimeStampToFileInfo[rs->timestamp];
    while(info.isPause){
        QThread::msleep(100);
        //为了防止阻塞窗口线程，使用下面的处理，将信号取出并执行
        QCoreApplication::processEvents(QEventLoop::AllEvents , 100);
        if(m_quit)
            return;
    }
    if(!rs->result){
        //跳回
        fseek(info.pFile , -1 * (rs->len) ,SEEK_CUR );
    }else{
        //位置偏移
        info.pos += rs->len;
        //通过位置偏移pos更新上传进度
        //方案1：写信号槽
        Q_EMIT sig_updateUploadFileProgress(info.timeStamp,info.pos);

        //判断是否到了文件的末尾
        if(info.pos >= info.size){
            //赶在info被删除之前，将数据库中的task移除
            slot_deleteUploadTask(info);
            fclose(info.pFile);
            m_mapTimeStampToFileInfo.erase(rs->timestamp);
            //TODO:上传完成之后刷新页面
            m_mainDialog->slot_deleteAllFileInfo();
            slot_getCurrentDirFileInfo();
            return;
        }
    }
    STRU_FILE_CONTENT_RQ rq;
    rq.fileid = rs->fileid;
    rq.timestamp = rs->timestamp;
    rq.userid = m_userId;
    rq.len = fread(rq.content , 1 , _DEF_BUFFER , info.pFile);
    SendData((char*)&rq , sizeof(rq));
}

////////////获取文件列表////////////////////
/////////////////////8.获取当前目录下的文件信息//////////////////////
/// 1.向服务端发送获取当前目录下文件信息请求
void CKernel::slot_getCurrentDirFileInfo()
{
    STRU_GET_FILE_INFO_RQ rq;
    rq.userId = m_userId;
    //兼容中文
    std::string curDir = m_curDir.toStdString();
    strcpy(rq.dir , curDir.c_str());
    SendData((char*)&rq , sizeof(rq));
}

////////////////////9.处理文件信息回复///////////////////////
/// \brief CKernel::slot_dealFileInfoRs
/// \param lSendIP
/// \param buf
/// \param nLen
/// 1.解包
/// 2.如果当前目录和发送回来的目录不匹配，就直接返回
/// 3.如果匹配，就先清空当前控件的页面
/// 4.然后依次获取柔性数组中的信息存入FileInfo，显示在控件上
void CKernel::slot_dealFileInfoRs(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__;
    //1.解包
    STRU_GET_FILE_INFO_RS* rs = (STRU_GET_FILE_INFO_RS*)buf;
    if(m_curDir != QString::fromStdString(rs->dir)) return;
    //删除所有信息
    m_mainDialog->slot_deleteAllFileInfo();
    //2.获取信息
    int count = rs->count;
    for(int i = 0 ; i < count ; ++i){
        FileInfo info;
        //拷贝时间，名字，大小
        info.field = rs->fileInfoArr[i].fileId;
        info.name = QString::fromStdString( rs->fileInfoArr[i].name);
        info.time = rs->fileInfoArr[i].time;
        info.size = rs->fileInfoArr[i].size;
        info.type = QString::fromStdString(rs->fileInfoArr[i].fileType);
        //3.显示到控件上
        m_mainDialog->slot_insertFileInfo(info);
    }

}

//////////////////////下载文件相关////////////////////
//下载文件请求
/// \brief CKernel::slot_downloadFile
/// \param fileId
/// \param dir
/// 1.下载文件请求信息：绝对路径、目录、文件id、时间戳、用户ID
/// 2.如果同时请求多个下载任务，执行特别的快的话，时间戳可能一样，所以需要遍历一下map，如果信息存在，就将时间戳++
/// 3.发送请求
void CKernel::slot_downloadFile(int fileId, QString dir)
{
    qDebug() << __func__;
    STRU_DOWNLOAD_FILE_RQ rq;
    //路径
    std::string strPath = dir.toStdString();
    strcpy(rq.dir , strPath.c_str());
    //文件ID
    rq.fileid = fileId;
    //时间戳
     int timeStamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();
    //由于系统执行的特别快，导致时间戳可能一样
    while(m_mapTimeStampToFileInfo.count(timeStamp) > 0){
        timeStamp++;
    }
    rq.timestamp = timeStamp;
    rq.userid = m_userId;
    SendData((char*)&rq , sizeof(rq));
}

//下载文件夹
void CKernel::slot_downloadFolder(int fileId, QString dir)
{
    qDebug() << __func__;
    STRU_DOWNLOAD_FOLDER_RQ rq;
    strcpy(rq.dir , dir.toStdString().c_str());
    rq.fileid = fileId;
    int timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss").toInt();
    while( m_mapTimeStampToFileInfo.count(timestamp) > 0 ){
        timestamp++;
    }
    rq.timestamp = timestamp;
    rq.userid = m_userId;
    SendData((char*)&rq , sizeof(rq));
}

#include <QCoreApplication>
void CKernel::getAbsolutePath()
{
    QString path = QCoreApplication::applicationDirPath() + "/NetDisk";
    QDir dir;
    if(!dir.exists(path)){
        //只能创建一层
        dir.mkdir(path);
    }
    m_absolutePath = path;
}

////////////////////处理下载文件头///////////////////////////
/// \brief CKernel::slot_dealFileHeaderRq
/// \param lSendIP
/// \param buf
/// \param nLen
/// 1.解包
/// 2.首先取出发来的目录，进行目录分割，如果目录不存在文件夹，就创建文件夹
/// 3.将所有信息存入文件信息中
/// 4.文件信息和时间戳一起存入map中
/// 5.将信息存储在sqlLite数据库中，用于断点续传，并将下载选项设置在控件上
/// 6.回复给服务端文件头回复
void CKernel::slot_dealFileHeaderRq(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //1.拆包
    STRU_FILE_HEADER_RQ* rq = (STRU_FILE_HEADER_RQ*)buf;
    //2.给文件结构体赋值
    FileInfo info;
    //取出路径
    QString dirStr = QString::fromStdString(rq->dir);
    //分割
    QStringList lst = dirStr.split("/");
    QString pathNum = m_curDir;
    for(QString & node : lst){
        if(!node.isEmpty()){
            pathNum += "/";
            pathNum += node;
            QDir dir;
            if(!dir.exists(pathNum)){
                dir.mkdir(pathNum);
            }
        }
    }
    info.dir = QString::fromStdString(rq->dir);
    info.field = rq->fileid;
    info.md5 = QString::fromStdString(rq->md5);
    info.name = QString::fromStdString(rq->fileName);
    info.absolutePath = QString("%1%2%3").arg(m_absolutePath).arg(info.dir).arg(info.name);
    info.size = rq->size;
    info.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    info.timeStamp = rq->timestamp;
    info.type = "type";

    char pathBuf[1000] = "";
    Utf8ToGB2312(pathBuf , 1000 , info.absolutePath);
    info.pFile = fopen(pathBuf , "wb");
    if(!info.pFile){
        qDebug() << "file open fail";
        return;
    }
    //将文件信息保存到map中
    m_mapTimeStampToFileInfo[rq->timestamp] = info;

    //存储信息在sqLite数据库中
    slot_writeDownloadTask(info);
    //将下载选项设置到控件上
    m_mainDialog->slot_insertDownloadFile(info);
    //3.回复RS
    STRU_FILE_HEADER_RS rs;
    rs.fileid = rq->fileid;
    rs.timestamp = rq->timestamp;
    rs.result = 1;
    rs.userid = m_userId;
    SendData((char*)&rs , sizeof(rs));
}

/////////////////处理下载文件内容/////////////////////////////////
/// \brief CKernel::slot_dealDownloadFileContentRq
/// \param lSendIP
/// \param buf
/// \param nLen
/// 1.拆包
/// 2.判断是否存在对应的文件信息，不存在则返回
/// 3.如果此时点击了控件的暂停，那么久阻塞下载线程，但是不阻塞窗口线程
/// 4.向本地文件夹写入内容
/// 5.判断是否写入成功，写入成功就更新下载进度，并判断是否写到了文件的末尾，写到了末尾就移除map节点并关闭文件指针
/// 6.写入失败就跳回上一次写的位置
/// 7.写回复发送给服务端
void CKernel::slot_dealDownloadFileContentRq(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //拆包
    STRU_FILE_CONTENT_RQ* rq = (STRU_FILE_CONTENT_RQ*)buf;
    STRU_FILE_CONTENT_RS rs;
    //拿到文件信息结构
    //判断是否存在信息结构体
    if(m_mapTimeStampToFileInfo.count(rq->timestamp) == 0){
        return;
    }
    FileInfo & info = m_mapTimeStampToFileInfo[rq->timestamp];
    while(info.isPause){
        QThread::msleep(100);
        //为了防止阻塞窗口线程，使用下面的处理，将信号取出并执行
        QCoreApplication::processEvents(QEventLoop::AllEvents , 100);
        if(m_quit)
            return;
    }
    //写文件
    int len = fwrite(rq->content , 1 , rq->len , info.pFile);
    if(len != rq->len){
        //不成功跳回去
        rs.result = 0;
        fseek(info.pFile , -1 * (len) , SEEK_CUR);
    }else{
        //成功 pos += len
        rs.result = 1;
        info.pos += len;
        //更新下载进度
        Q_EMIT sig_updateDownloadFileProgress(rq->timestamp , info.pos);
        //要看 有没有到文件末尾
        if(info.pos >= info.size){
            //回收之前将需要断点续传的任务取出
            slot_deleteDownloadTask(info);
             //结束 关闭文件 回收
            fclose(info.pFile);
            m_mapTimeStampToFileInfo.erase(rq->timestamp);
        }
    }
    //写回复
    rs.fileid = rq->fileid;
    rs.len = rq->len;
    rs.timestamp = rq->timestamp;
    rs.userid = m_userId;
    //发送
    SendData((char*)&rs , sizeof(rs));
}

//向服务端发送新建文件夹请求
void CKernel::slot_sendFolderNameToKernel(QString name, QString dir)
{
    qDebug() << __func__;
    //1.发送创建文件夹请求包
    STRU_ADD_FOLDER_RQ rq;

    std::string folderDir = dir.toStdString();
    strcpy(rq.dir ,folderDir.c_str());

    std::string folderName = name.toStdString();
    strcpy(rq.fileName ,folderName.c_str());

    QString folderTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    strcpy(rq.time , folderTime.toStdString().c_str());

    rq.timestamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();
    rq.userid = m_userId;

    SendData((char*)&rq , sizeof(rq));
}

//处理文件夹添加回复
void CKernel::slot_dealAddFolderRs(uint lSendIP, char *buf, int nLen)
{
    //拆包
    STRU_ADD_FOLDER_RS* rs = (STRU_ADD_FOLDER_RS*)buf;
    //判断是否成功
    if(rs->result != 1) return;

    //更新文件列表
    slot_getCurrentDirFileInfo();
}

//跳转进入文件夹
void CKernel::slot_changeDir(QString dir)
{
    //更新当前的目录
    m_curDir = dir;
    //刷新列表
    m_mainDialog->slot_deleteAllFileInfo();
    slot_getCurrentDirFileInfo();
}

//上传什么路径下的文件夹
void CKernel::slot_uploadFolder(QString path, QString dir)
{
    qDebug() << __func__ ;
    //1.当前文件夹的处理
    QFileInfo file(path);
    QDir dr(path);
    //新建文件夹
    qDebug() << "folder :" <<file.fileName() << " dir : " << dir;
    slot_sendFolderNameToKernel(file.fileName() , dir);
    //2.获取文件夹下面一层，所有文件的路径
    QFileInfoList lst = dr.entryInfoList();
    //3.遍历所有文件
    QString newDir = dir + file.fileName() + "/";
    for(int i = 0;i < lst.size() ; ++i){
        QFileInfo file = lst.at(i);
        //4.如果是.就继续
        if(file.fileName() == ".") continue;
        //如果是 .. 继续
        if(file.fileName() == "..") continue;
        //如果是文件uploadFile
        if(file.isFile()){
            //上传文件
            slot_uploadFile(newDir , file.absoluteFilePath());
        }
        //如果是文件夹
        if(file.isDir()){
            slot_uploadFolder(file.absoluteFilePath() , newDir);
        }
    }
}

//处理文件夹头回复
void CKernel::slot_dealFolderHeadrq(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //1.拆包
    STRU_FOLDER_HEADER_RQ* rq = (STRU_FOLDER_HEADER_RQ*)buf;
    //2.创建文件夹
    //取出路径
    QString dirStr = QString::fromStdString(rq->dir);
    //分割
    QStringList lst = dirStr.split("/");
    QString pathNum = m_curDir;
    for(QString & node : lst){
        if(!node.isEmpty()){
            pathNum += "/";
            pathNum += node;
            QDir dir;
            if(!dir.exists(pathNum)){
                dir.mkdir(pathNum);
            }
        }
    }
    pathNum += "/";
    pathNum += QString::fromStdString(rq->fileName);
    QDir dir;
    if(!dir.exists(pathNum)){
        dir.mkdir(pathNum);
    }
}

//处理快传回复
void CKernel::slot_dealQuickUploadRs(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //1.解包
   STRU_QUICK_UPLOAD_RS* rs = (STRU_QUICK_UPLOAD_RS*)buf;
    //2.获取文件信息
    if(m_mapTimeStampToFileInfo.count(rs->timeStamp) == 0) return;
    FileInfo & info = m_mapTimeStampToFileInfo[rs->timeStamp];
    //3.关闭文件
    if(info.pFile)
        fclose(info.pFile);
    //4.写入上传已完成信息
    m_mainDialog->slot_insertUploadCompleteFile(info);
    //判断当前路径是否一致
    if(info.dir == m_curDir){
        //发送刷新文件列表
        m_mainDialog->slot_deleteAllFileInfo();
        slot_getCurrentDirFileInfo();
    }
    //删除对应的文件信息节点
    m_mapTimeStampToFileInfo.erase(rs->timeStamp);
}

///////////////////////文件分享相关///////////////////////
/// \brief CKernel::slot_shareFile
///

void CKernel::slot_shareFile(QVector<int> array, QString dir)
{
    qDebug() << __func__ ;
    //生成一个分享文件请求的包
    int packLen = sizeof(STRU_SHARE_FILE_RQ) + array.size() * sizeof(int);
    STRU_SHARE_FILE_RQ * rq = (STRU_SHARE_FILE_RQ *)malloc(packLen);
    //因为存在柔性数组，需要用函数初始化
    rq->init();
    //给rq的各个成员赋值
    rq->itemCount = array.size();
    for(int i = 0;i < array.size();i++){
        rq->fileidArray[i] = array[i];
    }
    std::string strDir = dir.toStdString();
    strcpy(rq->dir , strDir.c_str()) ;
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    strcpy(rq->shareTime , time.toStdString().c_str());
    rq->userid = m_userId;

    SendData((char*)rq , packLen);
    free(rq);
}

//处理文件分享回复
void CKernel::slot_dealShareFileRs(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //1.解包
    STRU_SHARE_FILE_RS* rs = (STRU_SHARE_FILE_RS*)buf;
    //2.判断是否成功
    if(!rs->result){
        return;
    }
    //3.刷新页面
    slot_getMyShare();
}

//发送我的分享包的函数封装
void CKernel::slot_getMyShare(){
    qDebug() << __func__ ;
    STRU_MY_SHARE_RQ rq;
    rq.userid = m_userId;
    SendData((char*)&rq , sizeof(rq));
}

void CKernel::slot_dealMyShareRs(uint lSendIP, char *buf, int nLen){
    qDebug() << __func__ ;
    //1.解包
    STRU_MY_SHARE_RS* rs = (STRU_MY_SHARE_RS*)buf;
    //清空所有的分享文件的信息 添加到空间上面
    m_mainDialog->slot_deleteAllSharedFileInfo();
    //2.显示到控件上
    for(int i = 0;i < rs->itemCount;++i){
        m_mainDialog->slot_insertShareFileInfo(rs->items[i].name ,rs->items[i].size , rs->items[i].time , rs->items[i].shareLink );
    }
}

void CKernel::slot_getShareByLink(int code , QString dir)
{
    //1.发包
    STRU_GET_SHARE_RQ rq;
    strcpy(rq.dir, dir.toStdString().c_str());
    rq.shareLink = code;
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    strcpy(rq.time , time.toStdString().c_str());
    rq.userid = m_userId;
    //2.发送给服务端
    SendData((char*)&rq , sizeof(rq));
}

//处理分享回复
void CKernel::slot_dealGetShareRs(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //1.拆包
    STRU_GET_SHARE_RS* rs = (STRU_GET_SHARE_RS*)buf;
    //2.绘制界面
    if(rs->result == 0){
        QMessageBox::about(this->m_mainDialog , "提示" , "获取分享失败");
    }else{
        if(QString::fromStdString(rs->dir) == m_curDir){
            slot_getCurrentDirFileInfo();
        }
    }
}

//删除文件
void CKernel::slot_deleteFile(QVector<int> array, QString dir)
{
    qDebug() << __func__ ;
    //1.创建对应的空间:柔性数组
    int size = array.size();
    int packLen = sizeof(STRU_DELETE_FILE_RQ) + sizeof(int) * size;
    STRU_DELETE_FILE_RQ * rq = (STRU_DELETE_FILE_RQ *)malloc(packLen);
    rq->init();
    //2.柔性数组赋值
    for(int i = 0;i < size ;i++){
        rq->fileidArray[i] = array[i];
    }
    //3.初始化其他变量
    std::string strDir = dir.toStdString();
    strcpy(rq->dir , strDir.c_str());
    rq->fileCount = size;
    rq->userid = m_userId;

    SendData((char*)rq , packLen);
    free(rq);
}

//删除文件的回复
void CKernel::slot_dealDeleteFileRs(uint lSendIP, char *buf, int nLen)
{
    qDebug() << __func__ ;
    //1.解包
    STRU_DELETE_FILE_RS* rs = (STRU_DELETE_FILE_RS*)buf;
    //2.结果是否为真
    if(rs->result == 1){
        if(QString::fromStdString(rs->dir) == m_curDir){
            m_mainDialog->slot_deleteAllFileInfo();
            slot_getCurrentDirFileInfo();
        }
    }

}
///////////断点续传///////////////////////////
//下载暂停处理槽函数
void CKernel::slot_setDownloadPause(int timestamp, int isPause)
{
    qDebug() << __func__ ;
    //1.isPause 1 从上传变为暂停 0 继续上传
    //需要找到文件信息结构体
    if(m_mapTimeStampToFileInfo.count(timestamp) > 0){
         //map里面有 程序未退的情况 直接置位
        m_mapTimeStampToFileInfo[timestamp].isPause = isPause;
    }else{
        if(isPause == 0){
            //map中没有 证明程序退出的 断点续传 需要走协议
            FileInfo info;
            bool res = m_mainDialog->slot_getDownloadFileByTimestamp(timestamp , info);

            //1.打开文件
            char filePath[1000] = "";
            Utf8ToGB2312(filePath , 1000 , info.absolutePath);
            //二进制追加写
            info.pFile = fopen(filePath , "ab");
            if(!info.pFile){
                qDebug() << "打开失败" << info.absolutePath;
                return;
            }
            info.isPause = 0;
            m_mapTimeStampToFileInfo[timestamp] = info;
            //发协议，告诉服务器，文件下载到哪里了，然后服务器转到哪里，从哪里开始修改，然后文件块发送
            STRU_CONTINUE_DOWNLOAD_RQ rq;
            string strDir = info.dir.toStdString();
            strcpy( rq.dir , strDir.c_str()) ;
            rq.fileid = info.field;
            rq.pos = info.pos;
            rq.timestamp = info.timeStamp;
            qDebug() << timestamp;
            rq.userid = m_userId;
            SendData((char*)&rq , sizeof(rq));
            //服务器接收 有两种可能 1.文件信息 2.不在
        }
    }
}

//上传暂停处理槽函数
void CKernel::slot_setUploadPause(int timestamp, int isPause)
{
    qDebug() << __func__ ;
    //1.isPause 1 从上传变为暂停 0 继续上传
    //需要找到文件信息结构体
    if(m_mapTimeStampToFileInfo.count(timestamp) > 0){
         //map里面有 程序未退的情况 直接置位
        m_mapTimeStampToFileInfo[timestamp].isPause = isPause;
    }else{
        //map中没有 证明程序退出的 断点续传 需要走协议
        //创建文件信息
        FileInfo info ;
        bool res = m_mainDialog->slot_getUploadFileByTimestamp(timestamp , info);
        char pathBuf[1000] = "";
        Utf8ToGB2312(pathBuf , 1000 , info.absolutePath);
        //二进制只读
        info.pFile = fopen(pathBuf , "rb");
        //打开文件无法打开
        if(!info.pFile){
            qDebug() << "打开文件失败 " ;
            return;
        }
        //放入map中
        info.isPause = 0;
        m_mapTimeStampToFileInfo[timestamp] = info;


        //发送上传续传请求
        STRU_CONTINUE_UPLOAD_RQ rq;
        string strDir = info.dir.toStdString();
        strcpy(rq.dir , strDir.c_str());
        rq.fileid = info.field;
        rq.timestamp = info.timeStamp;
        rq.userid = m_userId;
        SendData((char*)&rq , sizeof(rq));
               qDebug() << "isPause :" << info.isPause << " timestamp :" << timestamp;
    }
}

void CKernel::dealContinueUploadRs(uint lSendIP, char *buf, int nLen)
{
    //拆包
    STRU_CONTINUE_UPLOAD_RS* rs = (STRU_CONTINUE_UPLOAD_RS*)buf;
    //通过id拿到文件信息
    if(m_mapTimeStampToFileInfo.count(rs->timestamp) == 0) return;
    FileInfo & info = m_mapTimeStampToFileInfo[rs->timestamp];
        qDebug() << "isPause :" << info.isPause << " timestamp :" << rs->timestamp;
    //文件位置跳转 pos更新 界面显示 百分比更新
    info.pos = rs->pos;
    fseek(info.pFile , rs->pos , SEEK_SET);
    m_mainDialog->slot_updateUploadFileProgress(info.timeStamp , info.pos);
    //发送文件快请求
    STRU_FILE_CONTENT_RQ rq;
    rq.fileid = rs->fileid;
    int len = fread( rq.content , 1 , _DEF_BUFFER , info.pFile);
    rq.len = len;
    rq.timestamp = rs->timestamp;
    rq.userid = m_userId;
    SendData((char*)&rq , sizeof(rq));
    qDebug() << "isPause :" << info.isPause;
}

/////////////////////////断点续传代码/////////////////////////////

void CKernel::InitDataBase(int id)
{

    qDebug() << __func__ ;
    m_sql = new CSqlite;
    //首先，找到exe同级的目录，创建/database/id.db
    QString path = QCoreApplication::applicationDirPath() + "/database/" ;
    QDir dir;
    if(!dir.exists(path)){
        dir.mkdir(path);
    }
    path = path + QString("%1.db").arg(id);
    QFileInfo file(path);
    if(file.exists()){
        //有这个文件就直接加载
        m_sql->ConnectSql(path);
        QList<FileInfo> fileUploadLst;
        QList<FileInfo> fileDownloadLst;
        slot_getDownloadTask(fileDownloadLst);
        slot_getUploadTask(fileUploadLst);

        //TODO：进行断点续传
        //加载上传和下载的任务到控件上
        for(FileInfo & info : fileUploadLst){
            //如果上传对应的文件不存在了
            QFile file(info.absolutePath);
            if(!file.exists()){
                continue;
            }
            //暂停将标志位置1
            info.isPause = 1;
            //插入到上传控件中
            m_mainDialog->slot_insertUploadFile(info);
            qDebug() << "info.timestamp: " << info.timeStamp << " info.pos: " << info.pos ;
            //TODO：同步上传的进度
            m_mainDialog->slot_updateUploadFileProgress(info.timeStamp , info.pos);
        }
        //同步下载任务
        for(FileInfo & info : fileDownloadLst){
            QFile file(info.absolutePath);
            if(!file.exists()){
                continue;
            }
            info.isPause = 1;
            //加载下载任务
            info.pos = file.size();
            m_mainDialog->slot_insertDownloadFile(info);
            qDebug() << "info.timestamp: " << info.timeStamp << " info.pos: " << info.pos ;
            //同步下载进度
            m_mainDialog->slot_updateDownloadFileProgress(info.timeStamp , info.pos);
        }
    }else{
        //不存在这个文件，创建表
        QFile file(path);
        if(!file.open(QIODevice::WriteOnly)) return;
        file.close();
        //连接数据库
        m_sql->ConnectSql(path);
        //输入表的语句
        QString sqlbuf = "create table t_upload(timestamp int , f_id int , f_name varchar(260), f_dir varchar(260) , f_time varchar(60) , f_size int , f_md5 varchar(60) , f_type varchar(60) , f_absolutePath varchar(260));";
        m_sql->UpdateSql(sqlbuf);
        //输入表的语句
        sqlbuf = "create table t_download(timestamp int , f_id int , f_name varchar(260), f_dir varchar(260) , f_time varchar(60) , f_size int , f_md5 varchar(60) , f_type varchar(60) , f_absolutePath varchar(260));";
        m_sql->UpdateSql(sqlbuf);
    }
}

void CKernel::slot_writeUploadTask(FileInfo &info)
{
    qDebug() << __func__ ;
    QString sql = QString("insert into t_upload values(%1 , %2 , '%3' , '%4' , '%5' , %6 , '%7' , '%8' , '%9');").arg(info.timeStamp).arg(info.field).arg(info.name).arg(info.dir).arg(info.time).arg(info.size).arg(info.md5).arg(info.type).arg(info.absolutePath);
    m_sql->UpdateSql(sql);
}

void CKernel::slot_writeDownloadTask(FileInfo &info)
{
    qDebug() << __func__ ;
    QString sql = QString("insert into t_download values(%1 , %2 , '%3' , '%4' , '%5' , %6 , '%7' , '%8' , '%9');").arg(info.timeStamp).arg(info.field).arg(info.name).arg(info.dir).arg(info.time).arg(info.size).arg(info.md5).arg(info.type).arg(info.absolutePath);
    m_sql->UpdateSql(sql);
}

void CKernel::slot_deleteUploadTask(FileInfo &info)
{
    qDebug() << __func__ ;
    QString sql = QString("delete from t_upload where timestamp = %1;").arg(info.timeStamp);
    m_sql->UpdateSql(sql);
}

void CKernel::slot_deleteDownloadTask(FileInfo &info)
{
    qDebug() << __func__ ;
    QString sql = QString("delete from t_download where timestamp = %1 and f_absolutePath = '%2';").arg(info.timeStamp).arg(info.absolutePath);
    m_sql->UpdateSql(sql);
}

void CKernel::slot_getUploadTask(QList<FileInfo> &infoList)
{
    qDebug() << __func__ ;
    QString sql=  "select * from t_upload;";
    QStringList lst;
    m_sql->SelectSql(sql , 9 , lst);

    while(lst.size() != 0){
        //create table t_upload(timestamp int , f_id int , f_name varchar(260), f_dir varchar(260) , f_time varchar(60) , f_size int , f_md5 varchar(60) , f_type varchar(60) , f_absolutePath varchar(260));
        FileInfo info;
        info.timeStamp = QString(lst.front()).toInt(); lst.pop_front();
        info.field = QString(lst.front()).toInt(); lst.pop_front();
        info.name = lst.front(); lst.pop_front();
        info.dir = lst.front(); lst.pop_front();
        info.time = lst.front(); lst.pop_front();
        info.size = QString(lst.front()).toInt(); lst.pop_front();
        info.md5 = lst.front(); lst.pop_front();
        info.type = lst.front(); lst.pop_front();
        info.absolutePath = lst.front(); lst.pop_front();
        infoList.push_back(info);
    }
}
/////////获取下载文件信息（SQLLite数据库中）///////////////
/// \brief CKernel::slot_getDownloadTask
/// \param infoList
/// 1.查询sqlLite所有数据
/// 2.存入文件链表中
void CKernel::slot_getDownloadTask(QList<FileInfo> &infoList)
{
    qDebug() << __func__ ;
    QString sql=  "select * from t_download;";
    QStringList lst;
    m_sql->SelectSql(sql , 9 , lst);

    while(lst.size() != 0){
        //create table t_upload(timestamp int , f_id int , f_name varchar(260), f_dir varchar(260) , f_time varchar(60) , f_size int , f_md5 varchar(60) , f_type varchar(60) , f_absolutePath varchar(260));
        FileInfo info;
        info.timeStamp = QString(lst.front()).toInt(); lst.pop_front();
        info.field = QString(lst.front()).toInt(); lst.pop_front();
        info.name = lst.front(); lst.pop_front();
        info.dir = lst.front(); lst.pop_front();
        info.time = lst.front(); lst.pop_front();
        info.size = QString(lst.front()).toInt(); lst.pop_front();
        info.md5 = lst.front(); lst.pop_front();
        info.type = lst.front(); lst.pop_front();
        info.absolutePath = lst.front(); lst.pop_front();
        infoList.push_back(info);
    }
}
///////////////////////////////添加好友功能实现///////////////////////////////////////////
//添加好友请求发送
void CKernel::slot_addFriend(QString friendName)
{
    qDebug() << __func__ ;
    //将信息存入包中
    _STRU_ADD_FRIEND_RQ rq;
    rq.userId = m_userId;
    std::string userName = m_userName.toStdString();
    strcpy(rq.userName  , userName.c_str());
    std::string fname = friendName.toStdString();
    strcpy(rq.friendName , fname.c_str());
    SendData((char*)&rq , sizeof(rq));
}
