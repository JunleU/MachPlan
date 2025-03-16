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


int QDBOP::startTransaction()
{
    // 开启事务
    bool res = db.transaction();
    if (!res) {
        qDebug() << "Error: Failed to start transaction.";
        return -1;
    } else {
        return 0;
    }
}


int QDBOP::commit()
{
    // 提交事务
    bool res = db.commit();
    if (!res) {
        qDebug() << "Error: Failed to commit transaction.";
        return -1;
    } else {
        return 0;
    }
}


int QDBOP::rollback()
{
    // 回滚事务
    bool res = db.rollback();
    if (!res) {
        qDebug() << "Error: Failed to rollback transaction.";
        return -1;
    } else {
        return 0;
    }
}



QVector<QStringList> QDBOP::select(QString attr, QString table, QString cond)
{
    // 执行SELECT语句
    QString sql = QString("SELECT %1 FROM %2 %3").arg(attr).arg(table).arg(cond);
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


QVector<QStringList> QDBOP::getWorkInfos(QString attr, QString cond)
{
    // 获取工单信息
    return select(attr, "works", cond);
}


QVector<QStringList> QDBOP::getMachInfos(QString attr, QString cond)
{
    // 获取设备信息
    return select(attr, "machines", cond);
}


QVector<QStringList> QDBOP::getProcessInfos(QString attr, QString cond)
{
    // 获取工艺信息
    return select(attr, "process", cond);
}


QVector<QStringList> QDBOP::getStepInfos(QString attr, QString cond)
{
    // 获取工序信息
    return select(attr, "steps", cond);
}


QVector<QStringList> QDBOP::getStepMachs(QString step_name, QString order)
{
    // 获取工序设备
    return select("设备编号", "step_mach", QString("WHERE step_id='%1' %2").arg(step_name).arg(order));
}


QVector<QStringList> QDBOP::getStepTimes(QString attr, QString cond)
{
    // 获取工序时间
    return select(attr, "step_time", cond);
}


QVector<QStringList> QDBOP::getOrderProgress(QString attr, QString cond)
{
    // 获取工单进度
    return select(attr, "work_finished", cond);
}


QVector<QStringList> QDBOP::getPlanInfos(QString attr, QString cond)
{
    // 获取计划信息
    return select(attr, "plans", cond);
}