#ifndef COMMON_H
#define COMMON_H
#include <stdio.h>
#include <QString>
//文件信息结构体
struct FileInfo{
    FileInfo():field(0) , size(0) , pos(0) , isPause(0) , timeStamp(0){

    }
    int field;
    QString name;
    QString dir;
    QString time;
    int size;//int 32位 最大值2G
    QString md5;
    QString type;
    QString absolutePath;
    //上传下载到什么位置
    int pos;
    int isPause;
    //时间戳
    int timeStamp;
    //文件指针
    FILE * pFile;
    //字节单位换算：由于显式的是一串数字，需要换算为单位
    static QString getSize( int size ){
        QString res;
        int count = 0;
        int tmp = size;
        while(tmp != 0){
            tmp /= 1024;
            if(tmp != 0) count++;
        }
        //arg参数：第二个多宽，第三个进制，第四个不够宽度的话，缺省字符填入
        switch( count ){
        case 0 ://KB
            res = QString("0.%1KB").arg((int)(size % 1024 / 1024.0 * 100) , 2 , 10 , QChar('0'));//0.0xKB
            if(size != 0 && res == "0.00"){
                res = "0.01KB";
            }
            break;
        case 1 ://KB
            res = QString("%1.%2KB").arg(size / 1024).arg((int)(size % 1024 / 1024.0 * 100) , 2 , 10 , QChar('0'));
            break;
        case 2 :
        case 3:
            res = QString("%1.%2MB").arg(size / 1024 / 1024).arg((int)(size / 1024 % 1024 / 1024.0 * 100), 2 , 10 , QChar('0'));
            break;
        default:
            break;
        }
        return res;
    }
};

#endif // COMMON_H
