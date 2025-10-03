#include "maindialog.h"
#include "ui_maindialog.h"

MainDialog::MainDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::MainDialog)
{
    ui->setupUi(this);
    //1.默认进入是文件页
    ui->sw_page->setCurrentIndex(0);
    //传输页面的默认页
    ui->tw_transmit->setCurrentIndex(0);
    this->setWindowTitle("我的网盘");
    //设置 最小最大化
    this->setWindowFlags(Qt::WindowMinimizeButtonHint |
                         Qt::WindowCloseButtonHint);
    //2.定义菜单项
    QAction * action_addFolder = new QAction(QIcon(":/image/images/folder.png") , "新建文件夹");
    QAction * action_uploadFile = new QAction("上传文件");
    QAction * action_uploadFolder = new QAction("上传文件夹");
    //添加文件菜单项
    m_menuAddFile.addAction(action_addFolder);
    //加入分隔符
    m_menuAddFile.addSeparator();
    m_menuAddFile.addAction(action_uploadFile);
    m_menuAddFile.addAction(action_uploadFolder);
    //绑定信号和槽函数
    connect(action_addFolder , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_addFolder(bool)));
    connect(action_uploadFile , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_uploadFile(bool)));
    connect(action_uploadFolder , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_uploadFolder(bool)));

    //3.添加下载文件菜单项
    QAction * action_downloadFile = new QAction("下载文件");
    QAction * action_shareFile = new QAction("分享文件");
    QAction * action_deleteFile = new QAction("删除");
    QAction * action_setting = new QAction("设置");
    QAction * action_getShare = new QAction("获取分享");
    //添加表单项
    m_menuFileInfo.addAction(action_addFolder);
    m_menuFileInfo.addSeparator();
    m_menuFileInfo.addAction(action_downloadFile);
    m_menuFileInfo.addAction(action_shareFile);
    m_menuFileInfo.addAction(action_deleteFile);
    m_menuFileInfo.addSeparator();
    m_menuFileInfo.addAction(action_setting);
    m_menuFileInfo.addSeparator();
    m_menuFileInfo.addAction(action_getShare);
    //绑定信号和槽函数
    connect(action_addFolder , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_addFolderToMain(bool)));
    connect(action_downloadFile , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_downloadFile(bool)));
    connect(action_shareFile , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_shareFolder(bool)));
    connect(action_deleteFile , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_deleteFile(bool)));
    connect(action_setting , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_setting(bool)));
    connect(action_getShare , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_getShare(bool)));

    //下载界面和上传界面的槽函数
    connect(ui->table_download , &QTableWidget::customContextMenuRequested,
            this , [this](QPoint){
        this->m_menuDownloadFile.exec(QCursor::pos());
    });
    connect(ui->table_upload , &QTableWidget::customContextMenuRequested,
            this , [this](QPoint){
        this->m_menuUploadFile.exec(QCursor::pos());
    });
    QAction * action_pauseUpload = new QAction("暂停");
    QAction * action_resumeUpload = new QAction("继续");
    QAction * action_pauseDownload = new QAction("暂停");
    QAction * action_resumeDownload = new QAction("继续");



    m_menuUploadFile.addAction(action_pauseUpload);
    m_menuUploadFile.addAction(action_resumeUpload);
    m_menuUploadFile.addAction("全部暂停");
    m_menuUploadFile.addAction("全部开始");

    m_menuDownloadFile.addAction(action_pauseDownload);
    m_menuDownloadFile.addAction(action_resumeDownload);
    m_menuDownloadFile.addAction("全部暂停");
    m_menuDownloadFile.addAction("全部开始");
    connect(action_pauseUpload , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_pauseUpload(bool)));
    connect(action_resumeUpload , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_resumeUpload(bool)));
    connect(action_pauseDownload , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_pauseDownload(bool)));
    connect(action_resumeDownload , SIGNAL(triggered(bool)) ,
            this , SLOT(slot_resumeDownload(bool)));

    QAction * action_addFriend = new QAction("添加好友");
    m_menuFriends.addAction(action_addFriend);

    connect(action_addFriend , SIGNAL(triggered(bool)),
            this , SLOT(slot_addFriend(bool)));
}

MainDialog::~MainDialog()
{
    delete ui;
}

//1.窗口关闭事件
void MainDialog::closeEvent(QCloseEvent *closeEvent)
{
   if(QMessageBox::question(this , "提示" , "是否要关闭窗口") == QMessageBox::Yes){
       closeEvent->accept();
       Q_EMIT sig_closeEvent();
   }else{
       closeEvent->ignore();
   }
}

//2.点击对应按钮进行翻页
//文件按钮
void MainDialog::on_pb_file_clicked()
{
    ui->sw_page->setCurrentIndex(0);
}

//传输按钮
void MainDialog::on_pb_transport_clicked()
{
    ui->sw_page->setCurrentIndex(2);
}

//文件分享按钮
void MainDialog::on_pb_shared_clicked()
{
    ui->sw_page->setCurrentIndex(3);
}

//显式我的好友页面
void MainDialog::on_pb_recycle_clicked()
{
    ui->sw_page->setCurrentIndex(1);
}


//3.菜单处理相关槽函数
//添加文件夹
void MainDialog::slot_addFolder(bool flag)
{
    qDebug() << __func__ ;
}
//上传文件
void MainDialog::slot_uploadFile(bool flag)
{
    qDebug() << __func__ ;
    //弹出窗口选择文件
    QString path = QFileDialog::getOpenFileName(this , "选择文件" ,"./");

    //取消上传，直接返回
    if(path.isEmpty()) return;
    //目前上传的文件有没有一样的文件 ， 如果是 取消
    QString dir = ui->lb_path->text();

    //上传什么文件到什么目录下
    Q_EMIT sig_uploadFile(dir , path);
}


//上传文件夹
void MainDialog::slot_uploadFolder(bool flag)
{
    qDebug() << __func__ ;
    //点击 弹出选择对话框 选择路径
    QString path = QFileDialog::getExistingDirectory(this , "选择文件夹" , "./");
    //判断非空
    if(path.isEmpty()){
        qDebug() << "路径为空" ;
        return;
    }
    //过滤 是否正在传 TODO

    //发信号，上传什么目录下面的什么名字文件夹
    Q_EMIT sig_uploadFolder(path , ui->lb_path->text());
}

//点击添加文件
void MainDialog::on_pb_addFile_clicked()
{
    //弹出菜单:在鼠标的坐标处，显式该菜单
    m_menuAddFile.exec(QCursor::pos());
}


#include <QProgressBar>
//4.将上传中的文件作为控件插入表格中
void MainDialog::slot_insertUploadFile(FileInfo &info)
{
    //获取当前的行数
    int rows = ui->table_upload->rowCount();
    ui->table_upload->setRowCount( rows + 1 );

    //插入文件名
    MyTableWidgetItem* item0 = new MyTableWidgetItem;
    item0->slot_insertInfoToItem(info);
    ui->table_upload->setItem(rows , 0 , item0);

    //插入大小
    QTableWidgetItem* item1 = new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_upload->setItem(rows , 1 , item1);

    //插入时间
    QTableWidgetItem* item2 = new QTableWidgetItem(info.time);
    ui->table_upload->setItem(rows , 2 , item2);

    //插入速率
    QTableWidgetItem* item3 = new QTableWidgetItem("0KB/s");
    ui->table_upload->setItem(rows , 3 , item3);

    //滚动条
    QProgressBar * progress = new QProgressBar;
    progress->setMaximum(info.size);
    ui->table_upload->setCellWidget(rows , 4 , progress);

    //按钮
    QPushButton * button = new QPushButton;
    if(info.isPause == 0){
        button->setText("暂停");
    }else{
        button->setText("继续");
    }
    ui->table_upload->setCellWidget(rows , 5, button);
}

//4.将上传完成的文件信息作为控件插入表格中
void MainDialog::slot_insertUploadCompleteFile(FileInfo &info)
{
    //获取当前的行数
    int rows = ui->table_complete->rowCount();
    ui->table_complete->setRowCount( rows + 1 );

    //插入文件名
    MyTableWidgetItem* item0 = new MyTableWidgetItem;
    item0->slot_insertInfoToItem(info);
    ui->table_complete->setItem(rows , 0 , item0);

    //插入大小
    QTableWidgetItem* item1 = new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_complete->setItem(rows , 1 , item1);

    //插入时间
    QTableWidgetItem* item2 = new QTableWidgetItem(info.time.toStdString().c_str());
    ui->table_complete->setItem(rows , 2 , item2);

    //插入情况
    QTableWidgetItem* item3 = new QTableWidgetItem("已完成");
    ui->table_complete->setItem(rows , 3 , item3);
}

//4.更新进度条进度
void MainDialog::slot_updateUploadFileProgress(int timeStamp, int pos)
{
    //遍历所有项
    int rows = ui->table_upload->rowCount();
    for(int i = 0 ; i < rows ; ++i){
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_upload->item(i , 0));
        if(item0->m_info.timeStamp == timeStamp){
            //一致的话就更新进度
            QProgressBar* item4 = dynamic_cast<QProgressBar*>(ui->table_upload->cellWidget(i , 4));
            item0->m_info.pos = pos;
            item4->setValue(pos);
            //看是否结束
            if(item4->value() >= item4->maximum()){
                //将控件移到已完成中
                slot_insertUploadCompleteFile(item0->m_info);
                //根据i删除对印的控件
                slot_deleteUploadFileByRow( i );
                return;
            }
        }
    }
}



//显示文件界面的控件插入
void MainDialog::slot_insertFileInfo(FileInfo &info)
{
    //获取当前的行数
    int rows = ui->table_file->rowCount();
    ui->table_file->setRowCount(rows + 1);

    //文件名
    MyTableWidgetItem* item0 = new MyTableWidgetItem;
    item0->slot_insertInfoToItem(info);
    ui->table_file->setItem(rows , 0 ,item0);

    //插入时间
    QTableWidgetItem* item1 = new QTableWidgetItem(info.time);
    ui->table_file->setItem(rows , 1 , item1);

    //插入大小
    QString strSize;
    if(info.type == "file"){
        strSize = FileInfo::getSize(info.size);
    }else{
        strSize = "  ";
    }
    QTableWidgetItem* item2 = new QTableWidgetItem(strSize);
    ui->table_file->setItem(rows , 2 , item2);

}

void MainDialog::slot_deleteUploadFileByRow(int row)
{
    qDebug() << __func__ ;
    ui->table_upload->removeRow( row );
}

void MainDialog::slot_deleteDownloadFileByRow(int row)
{
    qDebug() << __func__ ;
    ui->table_download->removeRow( row );
}



////////////////右键主界面文件信息相关槽函数////////////////
//添加文件夹到主界面上
#include <QInputDialog>
void MainDialog::slot_addFolderToMain(bool flag)
{
    qDebug() << __func__ ;
    //1.弹出窗口输入文件夹的名字
    QString folderName = QInputDialog::getText(this ,"新建文件夹","请输入文件夹的名字");
    //1.1检查名字是否合法
    QString tmp = folderName;
    //名字不能为空和全空格
    if(folderName.isEmpty() || tmp.remove(" ").isEmpty()){
        QMessageBox::about(this , "提示" , "名字非法");
        return;
    }
    //1.2名字不能包含非法字符
    if(folderName.contains("\\") || folderName.contains("/") ||folderName.contains(">") ||folderName.contains("*") ||folderName.contains("\"") ||folderName.contains("?") ||folderName.contains("|") ||folderName.contains("!") || folderName.contains("<") ){
        QMessageBox::about(this , "提示" , "不能包含特殊字符");
        return;
    }
    //1.3判断是否已经存在该文件夹TODO：

    //2.将名字打包发给kernel处理，使用信号槽
    QString dir = ui->lb_path->text();
    Q_EMIT sig_sendFolderNameToKernel(folderName , dir);
}


//下载文件
void MainDialog::slot_downloadFile(bool flag)
{
    qDebug() << __func__ ;
    //遍历文件列表
    int rows = ui->table_file->rowCount();
    //获取目录
    QString dir = ui->lb_path->text();
        //选中的有多少
    for(int i = 0;i < rows;i++){
        MyTableWidgetItem* item = dynamic_cast<MyTableWidgetItem*>(ui->table_file->item(i , 0));
        if(item->checkState() == Qt::Checked){
            //如果列表中有下载，不能开始

            //获取类型：如果是文件，就发信号下载文件，如果是文件夹就下载文件夹
            //发信号，下载文件或文件夹
            if(item->m_info.type == "file"){
                Q_EMIT sig_downloadFile(item->m_info.field , dir);
            }else{
                Q_EMIT sig_downloadFolder(item->m_info.field , dir);
            }
        }
    }
}
//分享文件
/*
 * 为什么用数组？
 * 如果一条条发，那么可能导致删除删除刷新刷新情况的出现，没有时序
 * 就使用数组来存入当前分享的一项，总体发过去
 * */
void MainDialog::slot_shareFolder(bool flag )
{
    qDebug() << __func__ ;
    //1.申请数组，遍历所有被选中的项
    QVector<int> array;
    int rows = ui->table_file->rowCount();
    for(int i = 0;i < rows;i++){
        //2.存入数组中
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_file->item(i , 0));
        //3.是否被选中
        if(item0->checkState() == Qt::Checked){
            //4.将文件ID添加到数组中
            array.push_back(item0->m_info.field);
        }
    }
    //5.发送信号
    Q_EMIT sig_shareFile(array , ui->lb_path->text());
}

//删除文件
void MainDialog::slot_deleteFile(bool flag)
{
    qDebug() << __func__ ;
    //1.遍历列表
    int rows = ui->table_file->rowCount();
    QVector<int> array;
    //2.获取其中的文件id
    for(int i = 0;i < rows; i++){
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_file->item(i , 0));
        if(item0->checkState() == Qt::Checked){
            array.push_back(item0->m_info.field);
        }
    }
    //3.将信息转发给kernel
    Q_EMIT sig_deleteFile(array , ui->lb_path->text());

}

//设置
void MainDialog::slot_setting(bool flag)
{
    qDebug() << __func__ ;
}

//鼠标右键表格出现表单
void MainDialog::on_table_file_customContextMenuRequested(const QPoint &pos)
{
    //弹出菜单：函数
    m_menuFileInfo.exec(QCursor::pos());
}


void MainDialog::on_table_file_cellClicked(int row, int column)
{
    //将点击一次的元素设置成被选中
    MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_file->item(row , 0 ));
    //判断当前行状态
    if(item0->checkState() == Qt::Unchecked){
        item0->setCheckState(Qt::Checked);
    }else{
        item0->setCheckState(Qt::Unchecked);
    }
}


//向下载页面插入控件信息
void MainDialog::slot_insertDownloadCompleteFile(FileInfo &info)
{
    qDebug() << __func__ ;
    //获取当前的行数
    int rows = ui->table_complete->rowCount();
    ui->table_complete->setRowCount( rows + 1 );

    //插入文件名
    MyTableWidgetItem* item0 = new MyTableWidgetItem;
    item0->slot_insertInfoToItem(info);
    ui->table_complete->setItem(rows , 0 , item0);

    //插入大小
    QTableWidgetItem* item1 = new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_complete->setItem(rows , 1 , item1);

    //插入时间
    QTableWidgetItem* item2 = new QTableWidgetItem(info.time);
    ui->table_complete->setItem(rows , 2 , item2);

    //插入按钮
    QPushButton * button = new QPushButton;
    connect(button , SIGNAL(clicked(bool)),
            this , SLOT());
    button->setIcon(QIcon(":/images/folder.png"));
    button->setFlat(true);
    //tooltip提示
    button->setToolTip(info.absolutePath);
    ui->table_complete->setCellWidget(rows , 3 , button);
}

//插入文件信息
void MainDialog::slot_insertDownloadFile(FileInfo &info)
{
    //获取当前的行数
    int rows = ui->table_download->rowCount();
    ui->table_download->setRowCount( rows + 1 );

    //插入文件名
    MyTableWidgetItem* item0 = new MyTableWidgetItem;
    item0->slot_insertInfoToItem(info);
    ui->table_download->setItem(rows , 0 , item0);

    //插入大小
    QTableWidgetItem* item1 = new QTableWidgetItem(FileInfo::getSize(info.size));
    ui->table_download->setItem(rows , 1 , item1);

    //插入时间
    QTableWidgetItem* item2 = new QTableWidgetItem(info.time);
    ui->table_download->setItem(rows , 2 , item2);

    //插入速率
    QTableWidgetItem* item3 = new QTableWidgetItem("0KB/s");
    ui->table_download->setItem(rows , 3 , item3);

    //滚动条
    QProgressBar * progress = new QProgressBar;
    progress->setMaximum(info.size);
    ui->table_download->setCellWidget(rows , 4 , progress);

    //按钮
    QPushButton * button = new QPushButton;
    if(info.isPause == 0){
        button->setText("暂停");
    }else{
        button->setText("继续");
    }
    ui->table_download->setCellWidget(rows , 5, button);
}

//下载控件插入
void MainDialog::slot_insertShareFileInfo(QString name, int size, QString time, int linkNum)
{
    //获取当前的行数
    int rows = ui->table_shared->rowCount();
    ui->table_shared->setRowCount( rows + 1 );

    //插入文件名
    QTableWidgetItem* item0 = new QTableWidgetItem(name);
    ui->table_shared->setItem(rows , 0 , item0);

    //插入大小
    QTableWidgetItem* item1 = new QTableWidgetItem(FileInfo::getSize(size));
    ui->table_shared->setItem(rows , 1 , item1);

    //插入时间
    QTableWidgetItem* item2 = new QTableWidgetItem(time);
    ui->table_shared->setItem(rows , 2 , item2);

    //分享码
    QTableWidgetItem* item3 = new QTableWidgetItem(QString::number(linkNum));
    ui->table_shared->setItem(rows , 3 , item3);
}

//清空主界面所有文件的信息
void MainDialog::slot_deleteAllFileInfo()
{
    //获取行
    int rows = ui->table_file->rowCount();
    for(int i = rows - 1; i >= 0 ;i--){
        ui->table_file->removeRow(i);
    }
}

//清空分享文件页面的所有控件
void MainDialog::slot_deleteAllSharedFileInfo()
{
    //获取行
    int rows = ui->table_shared->rowCount();
    for(int i = rows - 1; i >= 0 ;i--){
        ui->table_shared->removeRow(i);
    }
}

#include <QProcess>
//点击按钮之后出现的情况
void MainDialog::slot_openPath(bool flag)
{
    QPushButton* button = (QPushButton*)QObject::sender();
    QString path = button->toolTip();
    path.replace('/' , '\\');
    qDebug() << path;
    //QT打开文件夹的方式：explore /select, 目录
    QProcess process;
    QStringList lst;
    lst << QString("/select,") << path;
    process.startDetached("explore" , lst);
}


//下载进度更新
void MainDialog::slot_updateDownloadFileProgress(int timeStamp, int pos)
{
    qDebug() << __func__ ;

    //遍历所有项
    int rows = ui->table_download->rowCount();
    for(int i = 0 ; i < rows ; ++i){
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_download->item(i , 0));
        if(item0->m_info.timeStamp == timeStamp){
            //一致的话就更新进度
            QProgressBar* item4 = dynamic_cast<QProgressBar*>(ui->table_download->cellWidget(i , 4));
            item0->m_info.pos = pos;
            item4->setValue(pos);
            //看是否结束
            if(item4->value() >= item4->maximum()){
                //根据i删除对印的控件
                slot_deleteDownloadFileByRow( i );
                //将控件移到已完成中
                slot_insertDownloadCompleteFile(item0->m_info);
                return;
            }
        }
    }
}

//双击两下文件夹，进入文件夹内部
void MainDialog::on_table_file_cellDoubleClicked(int row, int column)
{
    //拿到双击那行的文字

    MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_file->item(row , 0));
    //判断是不是文件夹，如果是文件夹，可以跳转
    if(item0->m_info.type != "file"){
        //是文件夹，路径拼接
        QString dir = ui->lb_path->text() + item0->m_info.name + "/";
        //设置路径 lb_path->text
        ui->lb_path->setText(dir);

        //发送信号 -> 更新当前的目录 -> 刷新文件列表
        Q_EMIT sig_changeDir(dir);
    }
}

//回到上一层文件夹
void MainDialog::on_pb_lastPage_clicked()
{
    //获取文件路径
    QString path = ui->lb_path->text();
    //判断当前路径是否为 /
    if(path == "/") return;
    //获取最右边的 / 的左边的字符串
    path = path.left(path.lastIndexOf("/"));
    qDebug() << path ;
    //新的路径就是找到的 / 以及左边的所有字符
    path = path.left(path.lastIndexOf("/") + 1);
    qDebug() << path ;
    ui->lb_path->setText(path);
    //刷新页面
    Q_EMIT sig_changeDir(path);
}

//点击菜单中的分享
void MainDialog::slot_getShare(bool flag)
{
    qDebug() << __func__ ;
    //弹窗，输入分享码
    QString shareNode = QInputDialog::getText(this , "分享" ,"请输入分享码");
    //过滤
    int code = shareNode.toInt();
    if(shareNode.length() != 9 || code < 100000000 || code >= 1000000000){
        QMessageBox::about(this , "提示" ,"分享码非法");
        return;
    }
    //发送信号:什么目录下面，添加什么分享码的文件
    Q_EMIT sig_getShareByLink(code , ui->lb_path->text());
}

////////////////////////断点续传相关///////////////////////
//上传暂停
void MainDialog::slot_pauseUpload(bool flag)
{
    qDebug() << __func__ ;
    //遍历表单，看是否打勾
    int rows = ui->table_upload->rowCount();
    for(int i = 0;i < rows;i++){
        //看按钮的状态，切换文字发送信号
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_upload->item(i , 0));
        if(item0->checkState() == Qt::Checked){
            //信号，设置文件信息结构体暂停标志为
            QPushButton* button = dynamic_cast<QPushButton*>(ui->table_upload->cellWidget(i , 5));
            if(button->text() == "暂停"){
                button->setText("继续");
                Q_EMIT sig_setUploadPause(item0->m_info.timeStamp , 1);
            }
        }
    }
}

void MainDialog::slot_resumeUpload(bool flag){
    qDebug() << __func__ ;
    //遍历表单，看是否打勾
    int rows = ui->table_upload->rowCount();
    for(int i = 0;i < rows;i++){
        //看按钮的状态，切换文字发送信号
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_upload->item(i , 0));
        if(item0->checkState() == Qt::Checked){
            //信号，设置文件信息结构体暂停标志为
            QPushButton* button = dynamic_cast<QPushButton*>(ui->table_upload->cellWidget(i , 5));
            if(button->text() == "继续"){
                button->setText("暂停");
                Q_EMIT sig_setUploadPause(item0->m_info.timeStamp , 0);
            }
        }
    }
}

void MainDialog::slot_pauseDownload(bool flag){
    qDebug() << __func__ ;
    //遍历表单，看是否打勾
    int rows = ui->table_download->rowCount();
    for(int i = 0;i < rows;i++){
        //看按钮的状态，切换文字发送信号
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_download->item(i , 0));
        if(item0->checkState() == Qt::Checked){
            //信号，设置文件信息结构体暂停标志为
            QPushButton* button = dynamic_cast<QPushButton*>(ui->table_download->cellWidget(i , 5));
            if(button->text() == "暂停"){
                button->setText("继续");
                Q_EMIT sig_setDownloadPause(item0->m_info.timeStamp , 1);
            }
        }
    }
}

void MainDialog::slot_resumeDownload(bool flag){
    qDebug() << __func__ ;
    //遍历表单，看是否打勾
    int rows = ui->table_download->rowCount();
    for(int i = 0;i < rows;i++){
        //看按钮的状态，切换文字发送信号
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_download->item(i , 0));
        if(item0->checkState() == Qt::Checked){
            //信号，设置文件信息结构体暂停标志为
            QPushButton* button = dynamic_cast<QPushButton*>(ui->table_download->cellWidget(i , 5));
            if(button->text() == "继续"){
                button->setText("暂停");
                Q_EMIT sig_setDownloadPause(item0->m_info.timeStamp , 0);
            }
        }
    }
}


void MainDialog::on_table_upload_cellClicked(int row, int column)
{
    //将点击一次的元素设置成被选中
    MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_upload->item(row , 0 ));
    //判断当前行状态
    if(item0->checkState() == Qt::Unchecked){
        item0->setCheckState(Qt::Checked);
    }else{
        item0->setCheckState(Qt::Unchecked);
    }
}


void MainDialog::on_table_download_cellClicked(int row, int column)
{
    //将点击一次的元素设置成被选中
    MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_download->item(row , 0 ));
    //判断当前行状态
    if(item0->checkState() == Qt::Unchecked){
        item0->setCheckState(Qt::Checked);
    }else{
        item0->setCheckState(Qt::Unchecked);
    }
}

//根据时间戳获取上传用户信息
bool MainDialog::slot_getUploadFileByTimestamp(int timestamp , FileInfo & info)
{
    //遍历所有第0列
    int count = ui->table_upload->rowCount();

    //取到第0列的所有元素，进行判断
    for(int i = 0; i < count; i++){
        //如果时间戳相同
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_upload->item(i , 0));
        if(item0->m_info.timeStamp == timestamp){
            //返回对应的信息
            info = item0->m_info;
            return true;
        }
    }
    return false;
}

bool MainDialog::slot_getDownloadFileByTimestamp(int timestamp, FileInfo &info)
{
    //遍历所有第0列
    int count = ui->table_download->rowCount();

    //取到第0列的所有元素，进行判断
    for(int i = 0; i < count; i++){
        //如果时间戳相同
        MyTableWidgetItem* item0 = dynamic_cast<MyTableWidgetItem*>(ui->table_download->item(i , 0));
        if(item0->m_info.timeStamp == timestamp){
            //返回对应的信息
            info = item0->m_info;
            return true;
        }
    }
    return false;
}


//右键显式菜单栏
void MainDialog::on_listWidget_customContextMenuRequested(const QPoint &pos)
{
    m_menuFriends.exec(QCursor::pos());
}

void MainDialog::slot_addFriend(bool flag)
{
    //输入框中输入好友的姓名
    QString friendName = QInputDialog::getText(this , "请输入好友的名字" , "请输入合法的昵称");
    //差错检测
    QString temp = friendName;
    if(friendName.isEmpty() || temp.remove(" ").isEmpty()){
        QMessageBox::about(this , "提示" , "用户昵称不合法");
        return;
    }
    //根据协议发送到服务端
    Q_EMIT sig_addFriend(friendName);
}

