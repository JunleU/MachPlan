#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "dashboardwidget.h"
#include "planwidget.h"
#include "workorderwidget.h"
#include "machinewidget.h"
#include "processwidget.h"

#include "qdbop.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    
    QDBOP::connect("localhost", "machplan", "root", "123456");

    ui->maintab->clear();
    DashboardWidget *dashboardWidget = new DashboardWidget();
    ui->maintab->addTab(dashboardWidget, "仪表盘");
    PlanWidget *planWidget = new PlanWidget();
    ui->maintab->addTab(planWidget, "计划");
    WorkorderWidget *workOrderWidget = new WorkorderWidget();
    ui->maintab->addTab(workOrderWidget, "工单");
    MachineWidget *machineWidget = new MachineWidget();
    ui->maintab->addTab(machineWidget, "设备");
    ProcessWidget *processWidget = new ProcessWidget();
    ui->maintab->addTab(processWidget, "工艺");
    
}

MainWindow::~MainWindow()
{
    delete ui;
}
