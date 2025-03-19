#ifndef QDBOP_H
#define QDBOP_H

/* 这是基于 Qt mysql 引擎的MySQL数据库操作API */

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QVector>
#include <QStringList>
#include <QMessageBox>
#include <QDebug>

class QDBOP
{
private:
    static QSqlDatabase db;

public:
    // 连接数据库
    static int connect(QString host, QString dbname, QString user, QString passwd);

    // 断开数据库
    static int disconnect();

    // 执行SQL语句
    static int exec(QString sql);

    // 开启事务
    static int startTransaction();

    // 提交事务
    static int commit();

    // 回滚事务
    static int rollback();

    // 执行SELECT语句
    static QVector<QStringList> select(QString attr, QString table, QString cond);

    // 获取工单信息, attrs为要获取的属性，cond为条件
    static QVector<QStringList> getWorkInfos(QString attr, QString cond);

    // 获取设备信息
    static QVector<QStringList> getMachInfos(QString attr, QString cond);

    // 获取工艺信息
    static QVector<QStringList> getProcessInfos(QString attr, QString cond);

    // 获取工序信息
    static QVector<QStringList> getStepInfos(QString attr, QString cond);

    // 获取工序设备
    static QVector<QStringList> getStepMachs(QString step_name, QString order);

    // 获取工序时间
    static QVector<QStringList> getStepTimes(QString attr, QString cond);

    // 获取工单进度
    static QVector<QStringList> getOrderProgress(QString attr, QString cond);

    // 获取计划信息
    static QVector<QStringList> getPlanInfos(QString attr, QString cond);


public: // 插入操作

    static int addMach(QString mach_id, QString mach_name, double rate, double max_load,
                       QString rest, QString color_name, int special_attr);

    static int addWork(QStringList info, QVector<QStringList> step_times, QStringList order_progress);


public: // 更新操作

    static int updateMach(QString old_mach_id, QString mach_id, QString mach_name, double rate,
                          double max_load, QString rest, QString color_name, int special_attr);

    static int updateWork(QString old_work_id, QString old_stock_id, QString old_process_name,
                          QStringList info, QVector<QStringList> step_times, QStringList order_progress);


public: // 检查操作

    static bool isExist(QString table, QString attr, QString value);

    static bool isMachInStep(QString mach_id);

    static bool isMachInPlan(QString mach_id);

    static bool isMachInLockedPlan(QString mach_id);

};


#endif // QDBOP_H