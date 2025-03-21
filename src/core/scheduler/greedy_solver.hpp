#ifndef GREEDY_SOLVER_HPP
#define GREEDY_SOLVER_HPP

#include "model/greedy_model.hpp" // TODO: 优化路径
#include "scheduler/time_tools.hpp"
#include <algorithm> // std::sort

// 贪心算法求解器
class GreedySolver
{
public:
    GreedySolver() = default;
    ~GreedySolver() = default; // 不释放指针内存

    // 初始化，传入非引用参数，避免外部数据顺序被修改，但是数据为指针，可修改内容
    void init(std::string start_time, std::vector<Machine*> machs, std::vector<Step*> steps, 
        std::vector<Process*> processes, std::vector<Order*> orders, bool sorted = false);

    // 求解（调用拆分优化）
    void solve();

    // 优化
    void optimize(Order*);

    // 获取开始时间
    std::string getStartTime() { return _start_time; }

private:
    // 遍历锁定cell
    void travLockCell()

    std::string _start_time;

    // 设备信息
    std::vector<Machine*> _machs;
    // 工序信息
    std::vector<Step*> _steps;
    // 工艺信息
    std::vector<Process*> _processes;
    // 工单信息 按交货日期排序
    std::vector<Order*> _sorted_orders;
};


void GreedySolver::init(std::string start_time, std::vector<Machine*> machs, std::vector<Step*> steps, 
    std::vector<Process*> processes, std::vector<Order*> orders, bool sorted)
{
    _start_time = start_time;
    _machs = machs;
    _steps = steps;
    _processes = processes;
    _sorted_orders = orders;
    if (!sorted) {
        // 按交货日期排序、工单编号、存货编号、工艺名称排序, 保证相同交货日期的工单按编号排序;
        // 交货日期小的在前，交货日期相同的工单号小的在前
        std::sort(_sorted_orders.begin(), _sorted_orders.end(), 
            [](Order* a, Order* b) 
            { 
                return a->deadline < b->deadline 
                    || (a->deadline == b->deadline && a->order_id < b->order_id)
                    || (a->deadline == b->deadline && a->order_id == b->order_id && a->stock_id < b->stock_id)
                    || (a->deadline == b->deadline && a->order_id == b->order_id && a->stock_id == b->stock_id 
                        && a->process->process_name < b->process->process_name);
            });
        for (Order * order : _sorted_orders) {
            // 对工序排序
            for (int i = 0; i < order->step_args.size(); ++i) {
                std::sort(order->step_args[i].begin(), order->step_args[i].end(), 
                    [](StepArg* a, StepArg* b) { return *a < *b; });
            }   
        }
    }
}


// 遍历锁定cell
void GreedySolver::travLockCell()
{
    // 已经锁定的各工序完成数量直接存到step_args中
    // 先遍历一遍已经锁定的任务
    for (Order *order : _sorted_orders) {
        for (Period *period : order->plan) {
            for (int i = 0; i < period->cells.size(); ++i) {
                for (int j = 0; j < period->cells[i].size(); ++j) {
                    for (int k = 0; k < period->cells[i][j].size(); ++k) {
                        if (period->cells[i][j][k].locked) {
                            // 如果工序时间单位不是秒
                            if (order->process->steps[i]->time_unit != 0) {
                                // 只计算结束单元的数量
                                if (period->cells[i][j][k].time == 1) {
                                    int lnum = period->cells[i][j][k].num;
                                    order->step_args[i][j]->locked_num += lnum;
                                }
                                continue;
                            }
                            int lnum = period->cells[i][j][k].num;
                            order->step_args[i][j]->locked_num += lnum;
                            // 如果mach是不计算负荷的设备，直接跳过
                            if (period->cells[i][j][k].mach->no_load) { // 实际上和时间单位绑定
                                continue;
                            }
                            // 计算设备负荷
                            int ptime = order->process_time[i];
                            double urate = period->cells[i][j][k].mach->urate;
                            // 转换为小时
                            double load = lnum*ptime/3600.0/urate;
                            // 更新这一时间段的设备负荷
                            if (period->cells[i][j][k].mach->load.size() <= j) {
                                period->cells[i][j][k].mach->load.resize(j+1, 0);
                            }
                            period->cells[i][j][k].mach->load[j] += load;
                            // 更新计划时间
                            period->cells[i][j][k].time = load;

                        } else {
                            // 删除未锁定项目
                            period->cells[i][j].erase(period->cells[i][j].begin() + k);
                            k--;
                        }
                    }
                }
            }
        }
    }
}


void GreedySolver::solve()
{
    travLockCell(); // 遍历锁定cell

    // 计算 _start_time 是星期几 0-6 代表周日到周六
    int week_offset = calculateDayOfWeek(_start_time);

    // 开始贪心算法
    for (int i = 0; i < _sorted_orders.size(); ++i) {
        Order* order = _sorted_orders[i];
        std::vector<int> locked_nums = completing[i];
        int progress_size = order->progress.size();
        
        // 每工序待加工（能够加工）的数量, 具有时间属性
        std::vector<int> remain_nums(progress_size + 1, 0);
        remain_nums[0] = order->plan_num;
        for (int j = 0; j < progress_size; ++j) {
            remain_nums[j] -= order->progress[j];
            remain_nums[j+1] = order->progress[j];
        }

        int per = 0; // 时间计数 period
        while (remain_nums[progress_size] < order->plan_num) {
            if (per >= order->plan.size()) {
                order->plan.resize(per+1, Period(progress_size));
            }

            bool day_unit = false;
            // 
            std::vector<int> temp_num(progress_size + 1, 0); // 用于存储
            for (int step_idx = 0; step_idx < order->process->steps.size(); ++step_idx) {
                Step* step = order->process->steps[step_idx];

                // 先处理已经锁定的工序
                bool have_locked = false;
                for (Cell c : order->plan[per].cells[step_idx]) {
                    have_locked = true;
                    if (c.num == 0) { // 锁定数量为0，跳过
                        continue;
                    }

                    if (step->time_unit != 0) {
                        if (c.time != 1) { // 非结束单元，跳过
                            continue;
                        }
                        // TODO: 应在外部检查合法性: 
                        // 单位非秒时，lnum=plan_num，且只有一个设备，且该peroid只有一个工序，
                        // 且remian_nums[step_idx]=plan_num, remain_nums[step_idx+1]=0
                        day_unit = true;
                        
                        //remain_nums[step_idx] -= c.num;
                        //remain_nums[step_idx+1] += c.num;
                        
                        // 只在结束单元时减少锁定数量
                        locked_nums[step_idx] -= c.num; // 在此减少锁定的数量
                        //per += order->process_time[step_idx] * step->time_unit; // 1为半天，2为天，正好对应
                    } else {
                        locked_nums[step_idx] -= c.num; // 在此减少锁定的数量
                    }
                }
                //if (day_unit) { // 同cell有非秒工序，则只有此工序
                    // break;
                //}
                if (have_locked) {
                    continue;
                }

                // 可以加工的数量
                // int can_num = remain_nums[step_idx] - locked_nums[step_idx];

                int can_num = remain_nums[step_idx] - locked_nums[step_idx];
                if (can_num <= 0) {
                    // 这一判断也包括remain_nums[step_idx] == 0的情况
                    continue; // 未来锁定的数量大于等于待加工数量，跳过
                }

                if (step->time_unit != 0) {
                    // 此时流转条件一定为 inCond = outCond = 1
                    if (remain_nums[step_idx] != order->plan_num) {
                        continue; // 非秒工序，且上一工序未全部完成，跳过
                    }
                    // 如果时间单位为天，只在白班开始
                    if (step->time_unit == 2 && per % 2 == 1) {
                        continue; // 跳过夜班
                    }

                    if (locked_nums[step_idx] != 0) {
                        // 锁定数量不为0，检查是否会重叠
                        bool overlap = false;
                        // 不减一的话，可以保证最小相隔1个时间单位
                        for (int i = per+1; i < per + order->process_time[step_idx] * step->time_unit; ++i) {
                            if (i >= order->plan.size()) {
                                order->plan.resize(i+1, Period(progress_size));
                                break; // 可以终止了
                            }
                            for (Cell c : order->plan[i].cells[step_idx]) {
                                if (c.locked) {
                                    overlap = true;
                                    break;
                                }
                            }
                            if (overlap) {
                                break;
                            }
                        }
                        if (overlap) {
                            continue; // 有重叠，跳过
                        }
                    }

                    // 上一工序全部完成，且当前工序为非秒工序
                    int per_cnt = order->process_time[step_idx] * step->time_unit;

                    order->plan[per].cells[step_idx].push_back(
                        Cell(_machs[step_idx], can_num, per_cnt, false)); // 开始单元

                    if (per + per_cnt > order->plan.size()) {
                        order->plan.resize(per + per_cnt, Period(progress_size));
                    }
                    for (int i = 1; i < per_cnt - 1; ++i) {
                        order->plan[per + i].cells[step_idx].push_back(
                            Cell(_machs[step_idx], 0, per_cnt - i, false)); // 中间单元
                    }
                    if (per_cnt > 1) {
                        order->plan[per + per_cnt - 1].cells[step_idx].push_back(
                            Cell(_machs[step_idx], can_num, 1, false)); // 结束单元
                        // 这里利用锁定机制
                        locked_nums[step_idx] += can_num; // 锁定数量增加
                        // 会在遍历到未来的结束单元时，当作锁定数量处理
                    } 
                    //else { // per_cnt == 1 既是开始单元也是结束单元
                        // 无法利用锁定机制，直接调整remain_nums
                      //  remain_nums[step_idx] -= can_num; // 减少待加工数量
                      //  remain_nums[step_idx+1] += can_num; // 增加待加工数量
                    //}
                    
                    day_unit = true;
                    // break;
                    continue; // 直接跳出，继续下一个工序
                }

                // TODO: 需要设置外部检查机制, 保证初始进度符合流转条件，（或者...只要没有bug就行）
                if (step->inCond && step_idx > 0 && remain_nums[step_idx-1] != 0) {
                    // 流转条件为全部，且上一工序未全部完成，跳过
                    continue;
                }

                if (step_idx > 0 && order->process->steps[step_idx-1]->outCond && remain_nums[step_idx-1] != 0) {
                    // 上一工序流转（出）条件为全部完成，且上一工序未全部完成，跳过
                    continue;
                }

                // 选择负荷最小设备
                Machine* mach = nullptr;
                double min_load = 1e9;
                for (Machine* m : step->machs) {
                    if (m->load.size() <= per) {
                        m->load.resize(per+1, 0);
                    }
                    // 判断是否为休息日
                    if (m->rest_day & (1 << ((week_offset + per/2)) % 7)) {
                        continue;
                    }
                    // 判断是否为工作时间
                    if (m->work_time == 1 && per % 2 == 1) { // 白班, 遇上夜班跳过
                        continue;
                    } else if (m->work_time == 2 && per % 2 == 0) { // 夜班, 遇上白班跳过
                        continue;
                    }
                    double load = m->load[per];
                    if (load < min_load && m->capacity - load > MIN_TIME) {
                        min_load = load;
                        mach = m;
                    }
                }
                if (mach == nullptr) {
                    continue; // 没有可用设备，跳过
                }

                // 计算剩余负荷可加工数量
                can_num = std::min(remain_nums[step_idx] - locked_nums[step_idx], 
                    static_cast<int>((mach->capacity - min_load) * mach->urate * 3600 / order->process_time[step_idx]));
                if (can_num <= 0) {
                    continue; // 无法加工，跳过
                }
                // 再算一遍负荷，消除浮点误差
                double load = can_num * order->process_time[step_idx] / 3600.0 / mach->urate;
                if (mach->load.size() <= per) {
                    mach->load.resize(per+1, 0);
                }
                mach->load[per] += load;

                order->plan[per].cells[step_idx].push_back(
                    Cell(mach, can_num, load, false));
            }
            //if (!day_unit) {
            
            // 集中更新remain_nums
            for (int j = 0; j < progress_size; ++j) {
                for (Cell c : order->plan[per].cells[j]) {
                    if (c.num == 0) { // 数量为0，跳过
                        continue;
                    }
                    if (order->process->steps[j]->time_unit != 0) {
                        if (c.time == 1) { // 结束单元
                            remain_nums[j] -= c.num;
                            remain_nums[j+1] += c.num;
                        }
                        continue;
                    }
                    remain_nums[j] -= c.num;
                    remain_nums[j+1] += c.num;
                }
            }
            per += 1;
            //}/   
        }

        order->actual_pers = per;
        optimize(order);
    }
}


void GreedySolver::optimize(Order* order)
{
    // 判断是否逾期
    int max_per = calculateDaysBetween(_start_time, order->deadline) * 2;
    if (order->actual_pers <= max_per) {
        return; // 未逾期，不需要优化
    }
    // TODO: 拆分设备优化, 分层递增
}

#endif // GREEDY_SOLVER_HPP
