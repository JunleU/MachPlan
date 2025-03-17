#include "workorderwidget.h"
#include "ui_workorderwidget.h"

#include "QDBOP.h"
#include <QVector>
#include <QStringList>
#include <QProgressBar>

WorkorderWidget::WorkorderWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WorkorderWidget)
{
    ui->setupUi(this);

    updateTable();
}

WorkorderWidget::~WorkorderWidget()
{
    delete ui;
}

void WorkorderWidget::updateTable()
{
    // 清空表格
    ui->table_work->clearContents();
    ui->table_work->setRowCount(0);

    // 添加数据
    // 1. 查询数据
    // 2. 添加数据
    // 3. 更新表格
    QDBOP::startTransaction();
    QVector<QStringList> info;
    info = QDBOP::getWorkInfos("工单号,存货编号,存货全名,规格,型号,工艺名称,计划数量,交货期限", "ORDER BY 工单号 DESC");
    ui->table_work->setRowCount(info.size());
    for (int i = 0; i < info.size(); i++) {
        QString work_id = info[i][0];
        QString stock_id = info[i][1];
        QString process_name = info[i][5];
        for (int j = 0; j < 6; j++) {
            QTableWidgetItem *item = new QTableWidgetItem(info[i][j]);
            ui->table_work->setItem(i, j, item);
            // 设置不可编辑
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        }
        for (int j = 6; j < 8; j++) {
            QTableWidgetItem *item = new QTableWidgetItem(info[i][j]);
            ui->table_work->setItem(i, j+1, item);
            // 设置不可编辑
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        }

        // 工序时间
        QVector<QStringList> step_times = QDBOP::getStepTimes(
            "工序名称,参数值", 
            "WHERE 工单号='" + work_id + "' AND 存货编号='" + stock_id + "' AND 工艺名称='" + process_name + "'");
        
        QString str;
        for (int j = 0; j < step_times.size(); j++) {
            str += step_times[j][0] + ": " + step_times[j][1] + "\n";
        }
        if (!str.isEmpty()) {
            str.chop(1);
            QTableWidgetItem *item = new QTableWidgetItem(str);
            ui->table_work->setItem(i, 6, item);
            // 设置不可编辑 
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        }

        // 进度
        QVector<QStringList> order_progress = QDBOP::select(
            "work_finished.工序次序,工序名称,完成数量", 
            "work_finished JOIN process ON work_finished.工艺名称=process.工艺名称 AND work_finished.工序次序=process.工序次序 ",
            "WHERE 工单号='" + work_id + "' AND 存货编号='" + stock_id + "' AND work_finished.工艺名称='" + process_name + "'"
            " ORDER BY work_finished.工序次序");

        // 一个总进度条
        int total = 0;
        for (int j = 0; j < order_progress.size(); j++) {
            total += order_progress[j][2].toInt();
        }
        double progress = total * 100.0 / (info[i][6].toInt() * order_progress.size());
        
        QWidget *widget = new QWidget();
        QVBoxLayout *layout = new QVBoxLayout();
        layout->setContentsMargins(0, 3, 0, 3);
        layout->setSpacing(3);
        widget->setLayout(layout);
        QProgressBar *tolprog = new QProgressBar();
        tolprog->setRange(0, 100);
        tolprog->setValue(progress);
        tolprog->setFormat("总进度: " + QString::number(progress, 'f', 1) + "%");
        layout->addWidget(tolprog);

        // 每个工序的进度条
        for (int j = 0; j < order_progress.size(); j++) {
            QProgressBar *prog = new QProgressBar();
            prog->setRange(0, info[i][6].toInt());
            prog->setValue(order_progress[j][2].toInt());
            prog->setFormat(order_progress[j][1] + ": " + order_progress[j][2]);
            layout->addWidget(prog);
        }

        ui->table_work->setCellWidget(i, 9, widget);
    }
    QDBOP::commit();

    // 设置列宽，伸展
    ui->table_work->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    // 调整行高
    ui->table_work->resizeRowsToContents();

    edit_flag = 0;
    edit_row = -1;
}

void WorkorderWidget::on_addBtn_clicked()
{
    if (edit_flag) {
        return;
    }
    // 禁用排序
    ui->table_work->setSortingEnabled(false);
    edit_flag = 2;
    
    // 插入一行
    ui->table_work->insertRow(0);
    edit_row = 0;
}


void WorkorderWidget::on_editBtn_clicked()
{
    if (edit_flag) {
        return;
    }

    edit_row = ui->table_work->currentRow();
    if (edit_row < 0) {
        return;
    }

    // 禁用排序
    ui->table_work->setSortingEnabled(false);
    edit_flag = 1;





}


void WorkorderWidget::on_saveBtn_clicked()
{

}


void WorkorderWidget::on_deleteBtn_clicked()
{

}

