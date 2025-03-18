#ifndef GREEDY_MODEL_HPP
#define GREEDY_MODEL_HPP

#include <vector>
#include <string>
#include <map>

const double MIN_TIME = 1; // 最小加工时间，单位：小时

// 设备信息
struct Machine
{
    // 设备编号
    std::wstring mach_id;
    // 休息制度（周几）
    int rest_day; // 对应位为1表示休息 0-6 代表周日到周六
    // 工作时间 （白/夜/白夜）
    int work_time; // 0-白夜，1-白班，2-夜班
    // 半日产能(最大负荷)
    double capacity;
    // 稼动率
    double urate;

    // 负荷
    std::vector<double> load;
    // 不计算负荷
    bool no_load;
};


// 工序信息
struct Step
{
    // 工序名称
    std::wstring step_name;
    // 设备
    std::vector<Machine*> machs;
    // 流转条件
    bool inCond, outCond; // 0-无条件，1-全部完成
    // 时间单位
    int time_unit; // 0-秒 1-半天 2-天
};


// 工艺信息
struct Process
{
    // 工艺名称
    std::wstring process_name;
    // 工序
    std::vector<Step*> steps;
};


// 一个任务单元
struct Cell
{
    Cell() : mach(nullptr), num(0), time(0), locked(false) {}
    Cell(Machine* m, int n, double t, bool l = false) : mach(m), num(n), time(t), locked(l) {}
    Machine* mach;
    int num; // 计划数量（对于非秒的时间单位，仅当开始单元和结束单元为非零值）
    double time; // 加工时间（对于时间单位非秒的工序，表示剩余的时间单元，当值为1时，为结束单元）
    bool locked; // 是否锁定（锁定后不允许自动修改）
};


// 单位时间内的生产计划（一般为半天）
struct Period
{
    Period(int step_num) 
    {
        cells.resize(step_num);
    }

    std::vector<std::vector<Cell> > cells;
};

// 工单信息
struct Order
{
    // 工单编号
    std::wstring order_id;
    // 存货编号
    std::wstring stock_id;
    
    // 工艺
    Process* process;

    // 交货日期
    std::string deadline;
    // 计划数量
    int plan_num;

    // 工序时间 按工序次序排列 可能有重复
    std::vector<int> process_time;
    // 当前进度
    std::vector<int> progress; 

    // 计划
    std::vector<Period> plan;
    // 实际用时（单位：半天）
    int actual_pers;
};



#endif // GREEDY_MODEL_HPP