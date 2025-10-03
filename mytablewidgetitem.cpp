#include "mytablewidgetitem.h"

MyTableWidgetItem::MyTableWidgetItem()
{

}

//1.插入info
void MyTableWidgetItem::slot_insertInfoToItem(FileInfo &info)
{
    //存储信息
    m_info = info;
    //把名字设置上
    this->setText(info.name);
    //把对应的图片设置上
    if(m_info.type == "file"){
        this->setIcon(QIcon(":/image/images/file.png"));
    }else{
        this->setIcon(QIcon(":/image/images/folder.png"));
    }
    //设置未选中
    this->setCheckState(Qt::Unchecked);
}
