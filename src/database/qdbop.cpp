#include "qdbop.h"

QSqlDatabase QDBOP::db;

int QDBOP::connect(QString host, QString dbname, QString user, QString passwd)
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


int QDBOP::disconnect()
{
    // 断开数据库
    db.close();
    return 0;
}


int QDBOP::exec(QString sql)
{
    // 执行SQL语句
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        qDebug() << "Error: Failed to exec sql." << query.lastError();
        return -1;
    } else {
        return 0;
    }
}

QVector<QStringList> QDBOP::select(QString attr, QString table, QString cond)
{
    // 执行SELECT语句
    QString sql = QString("SELECT %1 FROM %2 WHERE %3").arg(attr).arg(table).arg(cond);
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        qDebug() << "Error: Failed to select." << query.lastError();
        return QVector<QStringList>();
    } else {
        QVector<QStringList> res;
        while (query.next()) {
            QStringList row;
            for (int i = 0; i < query.record().count(); i++) {
                row.append(query.value(i).toString());
            }
            res.append(row);
        }
        return res;
    }
}
