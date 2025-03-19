#ifndef DB_SOLVER_INTERFACE_H
#define DB_SOLVER_INTERFACE_H

/* DB 与 solver 之间的接口 */
#include "model/greedy_model.hpp"
#include "scheduler/greedy_solver.hpp"

class ModelManager
{
public:
    ModelManager() = default;
    ~ModelManager(); // 需要释放指针

    void clearModels();

    int readMachFromDB();
    int readStepFromDB();
    int readProcessFromDB();
    int readOrderAndPlanFromDB(QString start_time);

    std::vector<Machine*> machines;
    std::vector<Step*> steps;
    std::vector<Process*> processes;
    std::vector<Order*> orders;
};

extern ModelManager* greedy_model_manager;
extern GreedySolver* greedy_solver;

// DB(Qt)-Solver-Interface
class DSI
{
public:
    DSI() = default;

    // 从数据库读取所有数据（只读锁定的计划）
    static int readFromDB(QString start_time);

    // 求解
    static int solve();

    // 将计划写入数据库（包括锁定和未锁定的计划）
    static int writeToDB();

    // 获取模型管理器
    ModelManager* getModelManager() { return _model_manager; }

private:
    static ModelManager* _model_manager;
    static GreedySolver* _solver;
};


#endif // QT_SOLVER_INTERFACE_H