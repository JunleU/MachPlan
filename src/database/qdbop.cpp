#include "qdbop.h"
#include <QMessageBox>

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


int QDBOP::addMach(QString mach_id, QString mach_name, double rate, double max_load,
                   QString rest, QString color_name, int special_attr)
{
    // 插入设备信息
    QSqlQuery query(db);
    query.prepare("INSERT INTO machines (设备编号,设备名称,稼动率,最大负荷,休息制度,标记颜色,特殊属性) "
                  "VALUES (:mach_id,:mach_name,:rate,:max_load,:rest,:color_name,:special_attr)");
    query.bindValue(":mach_id", mach_id);
    query.bindValue(":mach_name", mach_name);
    query.bindValue(":rate", rate);
    query.bindValue(":max_load", max_load);
    query.bindValue(":rest", rest);
    query.bindValue(":color_name", color_name);
    query.bindValue(":special_attr", special_attr);
    if (!query.exec()) {
        qDebug() << "Error: Failed to insert machine." << query.lastError();
        return -1;
    }
    return 0;
}


int QDBOP::addWork(QStringList info, QVector<QStringList> step_times, QStringList progress)
{
    // 检查合法性
    if (info.size() != 8 || step_times.size() == 0 || progress.size() == 0) {
        qDebug() << "Error: error size.";
        return -1;
    }
    // 主键不能为空
    if (info[0].isEmpty() || info[1].isEmpty() || info[5].isEmpty()) {
        qDebug() << "Error: primary key is empty.";
        return -1;
    }
    // 工序时间须大于0
    for (int i = 0; i < step_times.size(); i++) {
        if (step_times[i][1].toInt() <= 0) {
            qDebug() << "Error: step time is less than 0.";
            return -1;
        }
    }

    // 开始事务
    startTransaction();

    // 检查进度是否不超过计划数量，且依次递减
    int plan_num = info[6].toInt();
    int last = plan_num;
    for (int i = 0; i < progress.size(); i++) {
        int step_num = progress[i].toInt();
        if (step_num > plan_num) {
            qDebug() << "Error: progress is larger than plan number.";
            rollback();
            return -1;
        }
        if (step_num > last) {
            qDebug() << "Error: progress is not in order.";
            rollback();
            return -1;
        }
        last = step_num;
    }

    // 插入工单信息
    QSqlQuery query(db);
    query.prepare("INSERT INTO works (工单号,存货编号,存货全名,规格,型号,工艺名称,计划数量,交货期限) "
                  "VALUES (:work_id,:stock_id,:stock_name,:spec,:model,:process_name,:plan_num,:due_date)");
    query.bindValue(":work_id", info[0]);
    query.bindValue(":stock_id", info[1]);
    query.bindValue(":stock_name", info[2]);
    query.bindValue(":spec", info[3]);
    query.bindValue(":model", info[4]);
    query.bindValue(":process_name", info[5]);
    query.bindValue(":plan_num", info[6]);
    query.bindValue(":due_date", info[7]);
    if (!query.exec()) {
        qDebug() << "Error: Failed to insert work." << query.lastError();
        rollback();
        return -1;
    }

    // 插入工序时间
    for (int i = 0; i < step_times.size(); i++) {
        query.prepare("INSERT INTO step_time (工单号,存货编号,工艺名称,工序名称,参数值) "
                      "VALUES (:work_id,:stock_id,:process_name,:step_name,:step_time)");
        query.bindValue(":work_id", info[0]);
        query.bindValue(":stock_id", info[1]);
        query.bindValue(":process_name", info[5]);
        query.bindValue(":step_name", step_times[i][0]);
        query.bindValue(":step_time", step_times[i][1]);
        if (!query.exec()) {
            qDebug() << "Error: Failed to insert step time." << query.lastError();
            rollback();
            return -1;
        }
    }

    // 插入工序进度
    for (int i = 0; i < progress.size(); i++) {
        query.prepare("INSERT INTO work_finished (工单号,存货编号,工艺名称,工序次序,完成数量) "
                      "VALUES (:work_id,:stock_id,:process_name,:step_order,:finished_num)");
        query.bindValue(":work_id", info[0]);
        query.bindValue(":stock_id", info[1]);
        query.bindValue(":process_name", info[5]);
        query.bindValue(":step_order", i);
        query.bindValue(":finished_num", progress[i]);
        if (!query.exec()) {
            qDebug() << "Error: Failed to insert work finished." << query.lastError();
            rollback();
            return -1;
        }
    }
    // 提交事务
    if (commit() == -1) {
        qDebug() << "Error: Failed to commit transaction.";
        return -1;
    }
    return 0;
}



int QDBOP::updateMach(QString old_mach_id, QString mach_id, QString mach_name, double rate,
                       double max_load, QString rest, QString color_name, int special_attr)
{
    QDBOP::startTransaction();
        
    QVector<QStringList> info;
    QString attr = "稼动率,最大负荷,休息制度,特殊属性";
    QString cond = QString("WHERE 设备编号='%1'").arg(old_mach_id);
    info = QDBOP::select(attr, "machines", cond);
    if (info.size() == 0) {
        QMessageBox::warning(nullptr, "错误", "原设备已经不存在"); // 出现并发修改
        QDBOP::rollback();
        return -2;
    }
    // 检查四个属性是否有修改
    bool is_changed = false;
    if (info[0][0] != QString::number(rate)) {
        is_changed = true;
    }
    if (info[0][1] != QString::number(max_load)) {
        is_changed = true;
    }
    if (info[0][2] != rest) {
        is_changed = true;
    }
    if (info[0][3] != QString::number(special_attr)) {
        is_changed = true;
    }

    if (is_changed) {
        bool ret1 = QDBOP::isMachInPlan(mach_id);
        bool ret2 = QDBOP::isMachInLockedPlan(mach_id);
        if (ret1 || ret2) {
            QString msg = "当前设备重要参数发生变化，且存在以下引用关系：\n";
            if (ret1) {
                msg += "  - 某计划包含该设备\n";
            }
            if (ret2) {
                msg += "  - 某锁定的计划包含该设备\n";
            }
            msg += "\n计划可能发生变化，";
            if (ret2) {
                msg += "请保证锁定的计划中数值合法，以免出现错误，\n";
            }
            msg += "\n是否继续修改？";
            QMessageBox::StandardButton reply = 
                QMessageBox::question(nullptr, "修改设备", msg, QMessageBox::Yes | QMessageBox::No);
            if (reply == QMessageBox::No) {
                QDBOP::rollback();
                return -2; // 用户取消
            }
        }
    }

    // 更新设备信息
    QSqlQuery query(db);
    query.prepare("UPDATE machines SET 设备编号=:mach_id,设备名称=:mach_name,稼动率=:rate,"
                  "最大负荷=:max_load,休息制度=:rest,标记颜色=:color_name,特殊属性=:special_attr "
                  "WHERE 设备编号=:old_mach_id");
    query.bindValue(":mach_id", mach_id);
    query.bindValue(":mach_name", mach_name);
    query.bindValue(":rate", rate);
    query.bindValue(":max_load", max_load);
    query.bindValue(":rest", rest);
    query.bindValue(":color_name", color_name);
    query.bindValue(":special_attr", special_attr);
    query.bindValue(":old_mach_id", old_mach_id);
    if (!query.exec()) {
        qDebug() << "Error: Failed to update machine." << query.lastError();
        QDBOP::rollback();
        return -1;
    }
    // 提交事务
    if (QDBOP::commit() == -1) {
        qDebug() << "Error: Failed to commit transaction.";
        return -1;
    }
    return 0;
}


bool QDBOP::isExist(QString table, QString attr, QString value)
{
    // 检查主键是否存在
    QString sql = QString("SELECT COUNT(*) FROM %1 WHERE %2='%3'").arg(table).arg(attr).arg(value);
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        qDebug() << "Error: Failed to select." << query.lastError();
        return false;
    } else {
        if (query.next()) {
            if (query.value(0).toInt() > 0) {
                return true;
            } else {
                return false;
            }
        } else {
            return false;
        }
    }
}


bool QDBOP::isMachInStep(QString mach_id)
{
    // 检查设备是否在工序中
    QString sql = QString("SELECT COUNT(*) FROM step_machs WHERE 设备编号='%1'").arg(mach_id);
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        qDebug() << "Error: Failed to select." << query.lastError();
        return false;
    } else {
        if (query.next()) {
            if (query.value(0).toInt() > 0) {
                return true;
            } else {
                return false;
            }
        } else {
            return false;
        }
    }
}

bool QDBOP::isMachInPlan(QString mach_id)
{
    // 检查设备是否在计划中
    QString sql = QString("SELECT COUNT(*) FROM plans WHERE 设备编号='%1'").arg(mach_id);
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        qDebug() << "Error: Failed to select." << query.lastError();
        return false;
    } else {
        if (query.next()) {
            if (query.value(0).toInt() > 0) {
                return true;
            } else {
                return false;
            }
        } else {
            return false;
        }
    }
}

bool QDBOP::isMachInLockedPlan(QString mach_id)
{
    // 检查设备是否在锁定的计划中
    QString sql = QString("SELECT COUNT(*) FROM plans WHERE 设备编号='%1' AND 是否锁定=1").arg(mach_id);
    QSqlQuery query(db);
    if (!query.exec(sql)) {
        qDebug() << "Error: Failed to select." << query.lastError();
        return false;
    } else {
        if (query.next()) {
            if (query.value(0).toInt() > 0) {
                return true;
            } else {
                return false;
            }
        } else {
            return false;
        }
    }
}
