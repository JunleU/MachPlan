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
    for (Order * order : _sorted_orders) {
        // 计算待加工数量
        int total_num = order->plan_num; // 总数量
        for (int i = 0; i < order->step_args.size(); ++i) {
            // 先遍历一遍progress
            for (int j = 0; j < order->step_args[i].size(); ++j) {
                StepArg *step_arg = order->step_args[i][j];
                step_arg->remain_num = step_arg->progress;
                total_num -= step_arg->remain_num;
            }
            for (int j = 0; total_num && j < order->step_args[i].size(); ++j) {
                StepArg *step_arg = order->step_args[i][j];
                step_arg->remain_num += min(step_arg->alloc_num - step_arg->remain_num, total_num);
                total_num -= step_arg->remain_num;
            }
            // total_num 此时一定为0
            for (int j = 0; j < order->step_args[i].size(); ++j) {
                StepArg *step_arg = order->step_args[i][j];
                step_arg->remain_num -= step_arg->progress;
                total_num += step_arg->progress;
            }
        }

        int per = 0; // 时间计数 period
        while (true) {
            if (per >= order->plan.size()) { // 扩容
                order->plan.resize(per+1, Period(order->process));
            }

            for (int i = 0; i < order->step_args.size(); ++i) {
                for (int j = 0; j < order->step_args[i].size(); ++j) {
                    StepArg *step_arg = order->step_args[i][j];
                    Step *step = step_arg->step;

                    bool skip = false; // 是否跳过
                    // 先处理锁定或提前设置的工序
                    for (Cell & cell : order->plan[per].cells[i][j]) {
                        skip = true; // 锁定或提前设置的工序
                        if (cell.num == 0) continue; // 计划数量为0，跳过

                        if (step->time_unit != 0) {
                            // 如果时间单位不是秒，直接跳过
                            if (cell.time == 1) { // 结束单元
                                step_arg->locked_num -= cell.num;
                            }
                        } else {
                            step_arg->locked_num -= cell.num; // 更新锁定数量
                        }
                    }
                    if (skip) continue; // 跳过锁定或提前设置的工序

                    int can_num = step_arg->remain_num - step_arg->locked_num; // 可加工数量
                    if (can_num <= 0) continue; // 可加工数量为0，跳过

                    if (step->time_unit != 0) {
                        // 如果时间单位为天，只在白班开始
                        if (step->time_unit == 2 && per % 2 == 1) {
                            continue; // 跳过夜班
                        }
                        // 这里判断remain_num而不是can_num
                        if (step_arg->remain_num != step_arg->alloc_num - step_arg->progress) {
                            // 未达成流转条件，跳过
                            continue;
                        }

                        if (step_arg->locked_num != 0) {
                            // 锁定数量不为0，检查是否会重叠
                            bool overlap = false;
                            // 不减一的话，可以保证最小相隔1个时间单位
                            for (int tp = per+1; tp < per + step_arg->time * step->time_unit; ++tp) {
                                if (tp >= order->plan.size()) {
                                    order->plan.resize(tp+1, Period(order->process));
                                    break; // 可以终止了
                                }
                                for (Cell c : order->plan[tp].cells[i][j]) {
                                    if (c.locked) {
                                        overlap = true;
                                        break;
                                    }
                                }
                                if (overlap) break;
                            }
                            if (overlap) continue; // 有重叠，跳过
                        }

                        int per_cnt = step_arg->time * step->time_unit;

                        order->plan[per].cells[i][j].push_back(
                            Cell(step->machs[0], can_num, per_cnt, false)); // 开始单元

                        if (per + per_cnt > order->plan.size()) {
                            order->plan.resize(per + per_cnt, Period(order->process));
                        }
                        for (int to = 1; to < per_cnt - 1; ++to) {
                            order->plan[per + to].cells[i][j].push_back(
                                Cell(step->machs[0], 0, per_cnt - to, false)); // 中间单元
                        }
                        if (per_cnt > 1) {
                            order->plan[per + per_cnt - 1].cells[i][j].push_back(
                                Cell(step->machs[0], can_num, 1, false)); // 结束单元
                            // 这里利用锁定机制
                            step_arg->locked_num += can_num; // 锁定数量增加
                            // 会在遍历到未来的结束单元时，当作锁定数量处理
                        }
                        
                        continue; // 跳出，继续下一个工序
                    }
                    
                    // 取消对秒单位工序流转条件的判断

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
                    can_num = std::min(can_num, 
                        static_cast<int>((mach->capacity - min_load) * mach->urate * 3600 / step_arg->time));
                    if (can_num <= 0) {
                        continue; // 无法加工，跳过
                    }
                    // 再算一遍负荷，消除浮点误差
                    double load = can_num * step_arg->time / 3600.0 / mach->urate;
                    if (mach->load.size() <= per) {
                        mach->load.resize(per+1, 0);
                    }
                    mach->load[per] += load;

                    order->plan[per].cells[i][j].push_back(
                        Cell(mach, can_num, load, false));
                    
                }
            }
            // 集中更新remain_num和progress
            for (int i = 0; i < order->plan[per].size(); ++i) {
                int the_num = 0; // 该工序的加工数量
                for (int j = 0; j < order->plan[per].cells[i].size(); ++j) {
                    for (Cell &cell : order->plan[per].cells[i][j]) {
                        if (cell.num == 0) continue; // 跳过
                        StepArg *step_arg = order->step_args[i][j];
                        Step *step = step_arg->step;
                        if (step->time_unit != 0) {
                            // 如果时间单位不是秒
                            if (cell.time == 1) { // 结束单元
                                step_arg->remain_num -= cell.num;
                                step_arg->progress += cell.num;
                                the_num += cell.num;
                            }
                        } else {
                            // 秒单位工序
                            // 这里不需要判断流转条件了
                            step_arg->remain_num -= cell.num;
                            step_arg->progress += cell.num;
                            the_num += cell.num;
                        }
                    }
                }

                // 更新下一工序的remian_num
                for (int j = 0; i+1 < step_args.size() && the_num && j < order->step_args[i+1].size(); ++j) {
                    StepArg *step_arg = order->step_args[i+1][j];
                    step_arg->remain_num += std::min(step_arg->alloc_num - step_arg->remain_num, the_num);
                    the_num -= step_arg->remain_num;
                }
            }

            // 判断是否完成
            bool finished = true;
            for (StepArg *step_arg : order->step_args[order->step_args.size()-1]) {
                if (step_arg->progress < step_arg->alloc_num) {
                    finished = false;
                    break;
                }
            }
            if (finished) {
                // 完成了，跳出循环
                break;
            }
        }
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
