#include "solver_interface.h"
#include "qdbop.h"
#include <QDate>

ModelManager* DSI::_model_manager = nullptr;
GreedySolver* DSI::_solver = nullptr;

ModelManager::~ModelManager()
{
    clearModels();
}

void ModelManager::clearModels()
{
    for (auto& m : machines) {
        delete m;
    }
    for (auto& s : steps) {
        delete s;
    }
    for (auto& p : processes) {
        delete p;
    }
    for (auto& o : orders) {
        delete o;
    }
    machines.clear();
    steps.clear();
    processes.clear();
    orders.clear();
}


int ModelManager::readMachFromDB()
{
    if (this->machines.size() > 0) {
        for (auto& m : this->machines) {
            delete m;
        }
        this->machines.clear();
    }

    QVector<QStringList> machs = QDBOP::getMachInfos("设备编号,稼动率,最大负荷,休息制度,特殊属性", "");
    for (auto& m : machs) {
        Machine* mach = new Machine();
        mach->mach_id = m[0].toStdWString();       // 设备编号
        mach->urate = m[1].toDouble();            // 稼动率
        mach->capacity = m[2].toDouble();         // 最大负荷(半日产能)
        
        // 解析休息制度字符串为int位图，格式为"周日、周一、周二、周三、周四、周五、周六"
        mach->rest_day = 0;
        QStringList rest_days = m[3].split("、");
        for (int i = 0; i < rest_days.size(); i++) {
            if (rest_days[i] == "周日") {
                mach->rest_day |= 1;
            } else if (rest_days[i] == "周一") {
                mach->rest_day |= 1 << 1;
            } else if (rest_days[i] == "周二") {
                mach->rest_day |= 1 << 2;
            } else if (rest_days[i] == "周三") {
                mach->rest_day |= 1 << 3;
            } else if (rest_days[i] == "周四") {
                mach->rest_day |= 1 << 4;
            } else if (rest_days[i] == "周五") {
                mach->rest_day |= 1 << 5;
            } else if (rest_days[i] == "周六") {
                mach->rest_day |= 1 << 6;
            }
        }
        
        int special_attr = m[4].toInt();          // 特殊属性
        mach->no_load = (special_attr & 1) != 0;  // 第1位：不计算负荷
        mach->work_time = (special_attr >> 1) & 3; // 第2~3位：工作班次(0-白夜，1-白班，2-夜班)
        
        // 初始化负荷向量
        mach->load.clear();
        
        this->machines.push_back(mach);
    }
    return 0;
}


int ModelManager::readStepFromDB()
{
    if (this->machines.size() == 0) {
        return -1;
    }

    if (this->steps.size() > 0) {
        for (auto& s : this->steps) {
            delete s;
        }
        this->steps.clear();
    }

    QVector<QStringList> steps = QDBOP::getStepInfos("工序名称,流转条件,时间单位", "");
    for (auto& s : steps) {
        Step* step = new Step();
        step->step_name = s[0].toStdWString(); // 工序名称
        step->inCond = s[1].toInt() >> 1;          // 流入条件
        step->outCond = s[1].toInt() & 1;         // 流出条件
        step->time_unit = 0;
        if (s[2] == "半天") {
            step->time_unit = 1;
        } else if (s[2] == "天") {
            step->time_unit = 2;
        }
        
        // 获取工序设备
        QVector<QStringList> machs = QDBOP::getStepMachs(QString::fromStdWString(step->step_name), "ORDER BY 设备编号");
        for (auto& m : machs) {
            for (auto& mach : this->machines) {
                if (mach->mach_id == m[0].toStdWString()) {
                    step->machs.push_back(mach);
                    break;
                }
            }
        }
        
        this->steps.push_back(step);
    }
    return 0;
}

int ModelManager::readProcessFromDB()
{
    if (this->steps.size() == 0) {
        return -1;
    }

    if (this->processes.size() > 0) {
        for (auto& p : this->processes) {
            delete p;
        }
        this->processes.clear();
    }

    QVector<QStringList> processes = QDBOP::getProcessInfos("DISTINCT 工艺名称", "");
    for (auto& p : processes) {
        Process* process = new Process();
        process->process_name = p[0].toStdWString(); // 工艺名称
        
        // 获取工艺工序
        QVector<QStringList> steps = QDBOP::getProcessInfos("工序名称", "WHERE 工艺名称='" + 
            QString::fromStdWString(process->process_name) + "' ORDER BY 工序次序");
        for (auto& s : steps) {
            for (auto& step : this->steps) {
                if (step->step_name == s[0].toStdWString()) {
                    process->steps.push_back(step);
                    break;
                }
            }
        }
        
        this->processes.push_back(process);
    }
    return 0;
}


int ModelManager::readOrderAndPlanFromDB(QString start_time)
{
    if (this->processes.size() == 0) {
        return -1;
    }

    if (this->orders.size() > 0) {
        for (auto& o : this->orders) {
            delete o;
        }
        this->orders.clear();
    }

    QVector<QStringList> orders = QDBOP::getWorkInfos(
        "工单号,存货编号,工艺名称,计划数量,交货期限", "");
    for (auto& o : orders) {
        Order* order = new Order();
        order->order_id = o[0].toStdWString();     // 工单号
        order->stock_id = o[1].toStdWString();     // 存货编号
        
        // 查找对应的工艺
        std::wstring process_name = o[2].toStdWString();
        for (auto& p : this->processes) {
            if (p->process_name == process_name) {
                order->process = p;
                break;
            }
        }
        
        if (order->process == nullptr) {
            delete order;
            continue;  // 如果找不到工艺，跳过该订单
        }
        
        order->plan_num = o[3].toInt();           // 计划数量
        order->deadline = o[4].toStdString();     // 交货期限
        
        // 获取工序时间
        int stepCount = order->process->steps.size();
        order->process_time.resize(stepCount, 0);
        QVector<QStringList> stepTimes = QDBOP::getStepTimeInfos(
            "工序名称,参数值", 
            "WHERE 工单号='" + o[0] + "' AND 存货编号='" + o[1] + "' AND 工艺名称='" + o[2] + "'");
        for (auto& st : stepTimes) {
            for (int i = 0; i < stepCount; i++) {
                if (order->process->steps[i]->step_name == st[0].toStdWString()) {
                    order->process_time[i] = st[1].toInt();
                    // break; 不跳过，因为可能有重复的工序
                }
            }
        }
        
        // 获取工序进度
        order->progress.resize(stepCount, 0);
        QVector<QStringList> progresses = QDBOP::getWorkFinishedInfos(
            "工序次序,完成数量", 
            "WHERE 工单号='" + o[0] + "' AND 存货编号='" + o[1] + "' AND 工艺名称='" + o[2] + "'");
        for (auto& p : progresses) {
            int idx = p[0].toInt();
            if (idx >= 0 && idx < stepCount) {
                order->progress[idx] = p[1].toInt();
            }
        }
        
        // 获取计划（只读锁定的计划）
        if (start_time.isEmpty()) {
            start_time = "0000-00-00-0"; // 获取所有计划
        }

        QVector<QStringList> locked_plans = QDBOP::getPlanInfos(
            "时间,工序次序,设备编号,计划数量,计划时间",
            "WHERE 工单号='" + o[0] + "' AND 存货编号='" + o[1] + 
            "' AND 工艺名称='" + o[2] + "' AND 时间>='" + start_time + 
            "' AND 是否锁定<>0 "
            "ORDER BY 时间,工序次序,设备编号");
        
        // 时间格式："yyyy-MM-dd-0/1"，0-白班，1-夜班 
        for (auto& p : locked_plans) {
            int per_idx = calculateDaysBetween(start_time.toStdString(), p[0].toStdString());
            per_idx = per_idx * 2 + p[0].endsWith("1") ? 1 : 0;
            if (per_idx < 0 || per_idx >= order->plans.size()) {
                order->plans.resize(per_idx + 1, Period(stepCount));
            }
            Machine* mach = nullptr;
            for (auto& m : this->machines) {
                if (m->mach_id == p[2].toStdWString()) {
                    mach = m;
                    break;
                }
            }
            if (mach == nullptr) {
                continue;
            }
            order->plans[per_idx].cells[p[1].toInt()].push_back(
                Cell(mach, p[3].toInt(), p[4].toDouble(), true));
        }
    }
    
    return 0;
}


int DSI::readFromDB(QString start_time)
{
    if (_model_manager == nullptr) {
        _model_manager = new ModelManager();
    }
    if (_solver == nullptr) {
        _solver = new GreedySolver();
    }

    int ret = 0;
    // 读取一系列数据库数据, 开启事务, 保证数据一致性
    ret = QDBOP::startTransaction();
    if (ret != 0) {
        return ret;
    }
    
    ret = _model_manager->readMachFromDB();
    if (ret != 0) {
        QDBOP::rollback();
        return ret;
    }
    ret = _model_manager->readStepFromDB();
    if (ret != 0) {
        QDBOP::rollback();
        return ret;
    }
    ret = _model_manager->readProcessFromDB();
    if (ret != 0) {
        QDBOP::rollback();
        return ret;
    }
    ret = _model_manager->readOrderAndPlanFromDB(start_time);
    if (ret != 0) {
        QDBOP::rollback();
        return ret;
    }

    ret = QDBOP::commit();
    if (ret != 0) {
        return ret;
    }

    _solver->init(_model_manager->machines, _model_manager->steps, 
        _model_manager->processes, _model_manager->orders);
}


int DSI::solve()
{
    if (_solver == nullptr) {
        return -1;
    }
    _solver->solve();
    return 0;
}


int DSI::writeToDB()
{
    if (_model_manager == nullptr) {
        return -1;
    }
    if (_model_manager->orders.size() == 0) {
        return -1;
    }

    int res = QDBOP::startTransaction();
    if (res != 0) {
        return res;
    }

    // 先删除所有计划
    // TODO: 可以优化为只删除指定时间后的计划
    res = QDBOP::exec("DELETE FROM plans");
    if (res != 0) {
        QDBOP::rollback();
        return res;
    }

    QString start_time = QString::fromStdString(_solver->getStartTime());
    QDate sdate = QDate::fromString(start_time.left(10), "yyyy-MM-dd");

    // 写入计划, 包括锁定计划和未锁定计划
    for (auto& order : _model_manager->orders) {
        for (size_t i = 0; i < order->plans.size(); ++i) {
            for (size_t j = 0; j < order->plans[i].cells.size(); ++j) {
                for (auto& cell : order->plans[i].cells[j]) {
                    QString time = sdate.addDays(i / 2).toString("yyyy-MM-dd") + "-" + QString::number(i % 2);
                    QString sql = QString("INSERT INTO plans (时间, 工单号, 存货编号, 工艺名称, 工序次序, 工序名称, 设备编号, 计划数量, 计划时长, 是否锁定) "
                                          "VALUES ('%1', '%2', '%3', '%4', %5, '%6', '%7', %8, %9, %10)")
                                      .arg(time)
                                      .arg(QString::fromStdWString(order->order_id))
                                      .arg(QString::fromStdWString(order->stock_id))
                                      .arg(QString::fromStdWString(order->process->process_name))
                                      .arg(j)
                                      .arg(QString::fromStdWString(order->process->steps[j]->step_name))
                                      .arg(QString::fromStdWString(cell.mach->mach_id))
                                      .arg(cell.num)
                                      .arg(cell.time)
                                      .arg(cell.locked ? 1 : 0);
                    res = QDBOP::exec(sql);
                    if (res != 0) {
                        QDBOP::rollback();
                        return res;
                    }
                }
            }
        }
    }

    res = QDBOP::commit();
    if (res != 0) {
        return res;
    }
    return 0;
}