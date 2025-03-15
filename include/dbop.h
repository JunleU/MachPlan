#ifndef DBOP_H
#define DBOP_H

/* 这是基于 Qt mysql 引擎的MySQL数据库操作API */

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QVector>
#include <QStringList>
#include <QMessageBox>

class DBOP
{
private:
    static QSqlDatabase db;

public:
    // 连接数据库
    static int connect(QString host, QString dbname, QString user, QString passwd);

    // 断开数据库
    static int disconnect();

    // 获取设备信息, attrs为要获取的属性，cond为条件
    static QVector<QStringList> getMachInfos(QString attrs, QString cond);



};






#endif // DBOP_H