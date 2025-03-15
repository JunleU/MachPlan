#include "dbop.h"

int DBOP::connect(QString host, QString dbname, QString user, QString passwd)
{
    // 连接MySQL数据库
    db = QSqlDatabase::addDatabase("QMYSQL");
    db.setHostName(host);
    db.setDatabaseName(dbname);
    db.setUserName(user);
    db.setPassword(passwd);
    if (!db.open()) {
        qDebug() << "Error: Failed to connect database." << db.lastError();
        return -1;
    } else {
        qDebug() << "Database: connection ok.";
        return 0;
    }
}
