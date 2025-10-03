#ifndef MYTABLEWIDGETITEM_H
#define MYTABLEWIDGETITEM_H

#include <QTableWidgetItem>
#include "common.h"
class MainDialog;
class MyTableWidgetItem : public QTableWidgetItem
{
public:
    MyTableWidgetItem();
public slots:
    //插入Item
    void slot_insertInfoToItem(FileInfo & info);
private:
    //文件信息
    FileInfo m_info;
    //友元类
    friend class MainDialog;
};

#endif // MYTABLEWIDGETITEM_H
