#include "workorderwidget.h"
#include "ui_workorderwidget.h"

#include "QDBOP.h"
#include "mach_plan_conf.h"
#include <QVector>
#include <QStringList>
#include <QProgressBar>
#include <QSpinBox>
#include <QDateEdit>
#include <QMessageBox>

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
        layout->setContentsMargins(0, 2, 0, 2);
        layout->setSpacing(2);
        widget->setLayout(layout);
        QProgressBar *tolprog = new QProgressBar();
        tolprog->setRange(0, 100);
        tolprog->setValue(progress);
        tolprog->setFormat("总体: " + QString::number(progress, 'f', 1) + "%");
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

    // 启用排序
    ui->table_work->setSortingEnabled(true);
    // 启用添加、编辑、和删除按钮
    ui->addBtn->setEnabled(true);
    ui->editBtn->setEnabled(true);
    ui->deleteBtn->setEnabled(true);
    ui->printBtn->setEnabled(true);
    // 隐藏保存、取消按钮
    ui->saveBtn->setVisible(false);
    ui->cancelBtn->setVisible(false);
    
    edit_info.clear();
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

    // 禁用添加、编辑、和删除按钮
    ui->addBtn->setEnabled(false);
    ui->editBtn->setEnabled(false);
    ui->deleteBtn->setEnabled(false);
    ui->printBtn->setEnabled(false);

    // 显示保存、取消按钮
    ui->saveBtn->setVisible(true);
    ui->cancelBtn->setVisible(true);

    // 前五列插入空值
    for (int i = 0; i < 5; i++) {
        QTableWidgetItem *item = new QTableWidgetItem("");
        ui->table_work->setItem(edit_row, i, item);
    }

    // 第6列为工艺名称，设置为下拉框
    QComboBox *combo;
    QStringList process_names;
    QVector<QStringList> process_list = QDBOP::select(
        "DISTINCT 工艺名称",
        "process",
        "ORDER BY 工艺名称");
    for (int i = 0; i < process_list.size(); i++) {
        process_names.append(process_list[i][0]);
    }
    combo = new QComboBox(ui->table_work);
    combo->addItems(process_names);
    ui->table_work->setCellWidget(edit_row, 5, combo);

    // 第7列为工序时间

    // 第8列为计划数量，设置为SpinBox
    QSpinBox *spinbox = new QSpinBox(ui->table_work);
    spinbox->setMinimum(0);
    spinbox->setMaximum(MAX_PLAN_NUM);
    ui->table_work->setCellWidget(edit_row, 7, spinbox);

    // 第9列为交货期限，设置为日期选择器
    QDateEdit *dateedit = new QDateEdit(ui->table_work);
    dateedit->setDisplayFormat("yyyy-MM-dd");
    dateedit->setCalendarPopup(true);
    dateedit->setMinimumDate(QDate::currentDate());
    dateedit->setMaximumDate(QDate::currentDate().addYears(3));
    ui->table_work->setCellWidget(edit_row, 8, dateedit);
    
    // 第10列为进度，设置为spinbox
    // 获取工序
    QVector<QStringList> steps = QDBOP::getProcessInfos("工序名称", 
        "WHERE 工艺名称='" + combo->currentText() + "' ORDER BY 工序次序");
    QVBoxLayout *layout = new QVBoxLayout();
    for (int i = 0; i < steps.size(); i++) {
        QSpinBox *spinbox = new QSpinBox(ui->table_work);
        spinbox->setMinimum(0);
        // 最大值为计划数量
        spinbox->setMaximum(MAX_PLAN_NUM);
        spinbox->setPrefix(QString::number(i+1) + "-" + steps[i][0] + ": ");
        layout->addWidget(spinbox);
    }
    layout->setSpacing(0);
    layout->setContentsMargins(0,0,0,0);
    QWidget *widget3 = new QWidget(ui->table_work);
    widget3->setLayout(layout);
    ui->table_work->setCellWidget(edit_row, 9, widget3);
    // 去除重复的工序
    for (int i = 0; i < steps.size(); i++) {
        for (int j = i + 1; j < steps.size(); j++) {
            if (steps[i][0] == steps[j][0]) {
                steps.removeAt(j);
                j--;
            }
        }
    }
    // 第7列的SpinBox
    QVBoxLayout *layout2 = new QVBoxLayout();
    for (int i = 0; i < steps.size(); i++) {
        QSpinBox *spinbox = new QSpinBox(ui->table_work);
        spinbox->setMinimum(0);
        spinbox->setMaximum(MAX_STEP_TIME);
        spinbox->setPrefix(steps[i][0] + ": ");
        layout2->addWidget(spinbox);
    }
    layout2->setSpacing(0);
    layout2->setContentsMargins(0,0,0,0);
    QWidget *widget4 = new QWidget(ui->table_work);
    widget4->setLayout(layout2);
    ui->table_work->setCellWidget(edit_row, 6, widget4);

    // 第6列的选择改变时，第7、10列更新SpinBox的个数
    connect(combo, &QComboBox::currentTextChanged, [=](const QString &text) {
        // 获取工序
        QVector<QStringList> steps = QDBOP::getProcessInfos("工序名称", 
            "WHERE 工艺名称='" + text + "' ORDER BY 工序次序");
        // 第10列的SpinBox
        ui->table_work->removeCellWidget(edit_row, 9);
        QVBoxLayout *layout = new QVBoxLayout();
        for (int i = 0; i < steps.size(); i++) {
            QSpinBox *spinbox = new QSpinBox(ui->table_work);
            spinbox->setMinimum(0);
            // 最大值为计划数量
            spinbox->setMaximum(MAX_PLAN_NUM);
            spinbox->setPrefix(QString::number(i+1) + "-" + steps[i][0] + ": ");
            layout->addWidget(spinbox);
        }
        layout->setSpacing(0);
        layout->setContentsMargins(0,0,0,0);
        QWidget *widget3 = new QWidget(ui->table_work);
        widget3->setLayout(layout);
        ui->table_work->setCellWidget(edit_row, 9, widget3);
        // 去除重复的工序
        for (int i = 0; i < steps.size(); i++) {
            for (int j = i + 1; j < steps.size(); j++) {
                if (steps[i][0] == steps[j][0]) {
                    steps.removeAt(j);
                    j--;
                }
            }
        }
        // 更新第7列的SpinBox个数
        ui->table_work->removeCellWidget(edit_row, 6);
        QVBoxLayout *layout2 = new QVBoxLayout();
        for (int i = 0; i < steps.size(); i++) {
            QSpinBox *spinbox = new QSpinBox(ui->table_work);
            spinbox->setMinimum(0);
            spinbox->setMaximum(MAX_STEP_TIME);
            spinbox->setPrefix(steps[i][0] + ": ");
            layout2->addWidget(spinbox);
        }
        layout2->setSpacing(0);
        layout2->setContentsMargins(0,0,0,0);
        QWidget *widget4 = new QWidget(ui->table_work);
        widget4->setLayout(layout2);
        ui->table_work->setCellWidget(edit_row, 6, widget4);
        // 设置行高适应
        ui->table_work->resizeRowToContents(edit_row);
    });

    // 设置行高适应
    ui->table_work->resizeRowToContents(edit_row);
}


void WorkorderWidget::on_editBtn_clicked()
{
    // TODO: 并发编辑问题
    // 此处应先检查数据的时效性，表格是否发生过编辑
    // 同时对表格加锁（乐观锁）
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

    // 禁用添加、编辑、和删除按钮
    ui->addBtn->setEnabled(false);
    ui->editBtn->setEnabled(false);
    ui->deleteBtn->setEnabled(false);
    ui->printBtn->setEnabled(false);

    // 显示保存、取消按钮
    ui->saveBtn->setVisible(true);
    ui->cancelBtn->setVisible(true);

    edit_info.clear();
    // 获取当前行1,2,6列数据
    for (int i = 0; i < 3; i++) {
        QTableWidgetItem *item = ui->table_work->item(edit_row, i == 2 ? 5 : i);
        if (item) {
            edit_info.append(item->text());
        }
    }

    // 前5列设置可编辑
    for (int i = 0; i < 5; i++) {
        QTableWidgetItem *item = ui->table_work->item(edit_row, i);
        if (item)
            item->setFlags(item->flags() ^ Qt::ItemIsEditable);
    }

    // 第6列为工艺名称，设置为下拉框
    QTableWidgetItem *item = ui->table_work->item(edit_row, 5);
    QComboBox *combo;
    if (item) {
        QStringList process_names;
        QVector<QStringList> process_list = QDBOP::select(
            "DISTINCT 工艺名称", 
            "process", 
            "ORDER BY 工艺名称");
        for (int i = 0; i < process_list.size(); i++) {
            process_names.append(process_list[i][0]);
        }
        combo = new QComboBox(ui->table_work);
        combo->addItems(process_names);
        combo->setCurrentText(item->text());
        ui->table_work->setCellWidget(edit_row, 5, combo);
    }

    // 第7列为工序时间
    QVector<QStringList> step_times = QDBOP::getStepTimes(
        "工序名称,参数值",
        "WHERE 工单号='" + edit_info[0] + "' AND 存货编号='" + edit_info[1] + "' AND 工艺名称='" + edit_info[2] + "'");
    // 设置为SpinBox
    QVBoxLayout *layout = new QVBoxLayout();
    for (int i = 0; i < step_times.size(); i++) {
        QSpinBox *spinbox = new QSpinBox();
        spinbox->setMinimum(0); 
        spinbox->setMaximum(MAX_STEP_TIME);
        spinbox->setValue(step_times[i][1].toInt());
        spinbox->setPrefix(step_times[i][0] + ": ");
        layout->addWidget(spinbox);
    }
    layout->setSpacing(0);
    layout->setContentsMargins(0,0,0,0);
    QWidget *widget = new QWidget(ui->table_work);
    widget->setLayout(layout);
    ui->table_work->setCellWidget(edit_row, 6, widget);

    // 第8列为计划数量，设置为SpinBox
    QSpinBox *spinbox = new QSpinBox(ui->table_work);
    spinbox->setMinimum(0);
    spinbox->setMaximum(MAX_PLAN_NUM);
    spinbox->setValue(ui->table_work->item(edit_row, 7)->text().toInt());
    ui->table_work->setCellWidget(edit_row, 7, spinbox);

    // 第9列为交货期限，设置为日期选择器
    QDateEdit *dateedit = new QDateEdit(ui->table_work);
    dateedit->setDisplayFormat("yyyy-MM-dd");
    dateedit->setCalendarPopup(true);
    dateedit->setDate(QDate::fromString(ui->table_work->item(edit_row, 7)->text(), "yyyy-MM-dd"));
    dateedit->setMinimumDate(QDate::currentDate());
    dateedit->setMaximumDate(QDate::currentDate().addYears(3));
    ui->table_work->setCellWidget(edit_row, 8, dateedit);

    
    // 第10列为进度，设置为spinbox
    QVector<QStringList> order_progress = QDBOP::select(
        "work_finished.工序次序,工序名称,完成数量", 
        "work_finished JOIN process ON work_finished.工艺名称=process.工艺名称 AND work_finished.工序次序=process.工序次序 ",
        "WHERE 工单号='" + edit_info[0] + "' AND 存货编号='" + edit_info[1] + "' AND work_finished.工艺名称='" + edit_info[2] + "'"
        " ORDER BY work_finished.工序次序");
    
    layout = new QVBoxLayout();
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);    
    for (int i = 0; i < order_progress.size(); i++) {
        QSpinBox *spinbox = new QSpinBox(ui->table_work);
        spinbox->setMinimum(0);
        spinbox->setMaximum(MAX_PLAN_NUM);
        spinbox->setValue(order_progress[i][2].toInt());
        spinbox->setPrefix(QString::number(order_progress[i][0].toInt()+1) + "-" + order_progress[i][1] + ": ");
        layout->addWidget(spinbox);
    }
    layout->setSpacing(0);
    layout->setContentsMargins(0,0,0,0);
    QWidget *widget2 = new QWidget(ui->table_work);
    widget2->setLayout(layout);
    ui->table_work->setCellWidget(edit_row, 9, widget2);


    // 第6列的选择改变时，第7、10列更新SpinBox的个数
    connect(combo, &QComboBox::currentTextChanged, [=](const QString &text) {
        // 获取工序
        QVector<QStringList> steps = QDBOP::getProcessInfos("工序名称", 
            "WHERE 工艺名称='" + text + "' ORDER BY 工序次序");
        // 第10列的SpinBox
        ui->table_work->removeCellWidget(edit_row, 9);
        QVBoxLayout *layout = new QVBoxLayout();
        for (int i = 0; i < steps.size(); i++) {
            QSpinBox *spinbox = new QSpinBox(ui->table_work);
            spinbox->setMinimum(0);
            // 最大值为计划数量
            spinbox->setMaximum(MAX_PLAN_NUM);
            spinbox->setPrefix(QString::number(i+1) + "-" + steps[i][0] + ": ");
            layout->addWidget(spinbox);
        }
        layout->setSpacing(0);
        layout->setContentsMargins(0,0,0,0);
        QWidget *widget3 = new QWidget(ui->table_work);
        widget3->setLayout(layout);
        ui->table_work->setCellWidget(edit_row, 9, widget3);
        // 去除重复的工序
        for (int i = 0; i < steps.size(); i++) {
            for (int j = i + 1; j < steps.size(); j++) {
                if (steps[i][0] == steps[j][0]) {
                    steps.removeAt(j);
                    j--;
                }
            }
        }
        // 更新第7列的SpinBox个数
        ui->table_work->removeCellWidget(edit_row, 6);
        QVBoxLayout *layout2 = new QVBoxLayout();
        for (int i = 0; i < steps.size(); i++) {
            QSpinBox *spinbox = new QSpinBox(ui->table_work);
            spinbox->setMinimum(0);
            spinbox->setMaximum(MAX_STEP_TIME);
            spinbox->setPrefix(steps[i][0] + ": ");
            layout2->addWidget(spinbox);
        }
        layout2->setSpacing(0);
        layout2->setContentsMargins(0,0,0,0);
        QWidget *widget4 = new QWidget(ui->table_work);
        widget4->setLayout(layout2);
        ui->table_work->setCellWidget(edit_row, 6, widget4);
        // 设置行高适应
        ui->table_work->resizeRowToContents(edit_row);
    });


    // 设置行高适应
    ui->table_work->resizeRowToContents(edit_row);
}


void WorkorderWidget::on_saveBtn_clicked()
{
    if (edit_flag == 0) {
        return;
    }
    if (edit_row < 0) {
        return;
    }
    
    // 获取当前行数据
    // 工单号-存货编号-存货全名-规格-型号-工艺名称-计划数量-交货期限
    QStringList info;
    for (int i = 0; i < 5; i++) {
        QTableWidgetItem *item = ui->table_work->item(edit_row, i);
        if (item) {
            info.append(item->text());
        }
    }
    // 获取工艺名称
    QComboBox *combo = qobject_cast<QComboBox*>(ui->table_work->cellWidget(edit_row, 5));
    if (combo) {
        info.append(combo->currentText());
    }

    QVector<QStringList> step_times;
    // 获取工序时间
    QWidget *widget = ui->table_work->cellWidget(edit_row, 6);
    QVBoxLayout *layout = qobject_cast<QVBoxLayout*>(widget->layout());
    if (layout) {
        for (int i = 0; i < layout->count(); i++) {
            QSpinBox *spinbox = qobject_cast<QSpinBox*>(layout->itemAt(i)->widget());
            if (spinbox) {
                // 获取工序名称
                QString step_name = spinbox->prefix();
                // 去掉": "
                step_name = step_name.left(step_name.length() - 2);
                // 获取工序时间
                QString step_time = QString::number(spinbox->value());
                step_times.append(QStringList() << step_name << step_time);
            }
        }
    }

    // 获取计划数量
    QSpinBox *spinbox = qobject_cast<QSpinBox*>(ui->table_work->cellWidget(edit_row, 7));
    if (spinbox) {
        info.append(QString::number(spinbox->value()));
    }
    // 获取交货期限
    QDateEdit *dateedit = qobject_cast<QDateEdit*>(ui->table_work->cellWidget(edit_row, 8));
    if (dateedit) {
        info.append(dateedit->date().toString("yyyy-MM-dd"));
    }
    
    // 获取进度
    QStringList progress;
    QWidget *widget2 = ui->table_work->cellWidget(edit_row, 9);
    QVBoxLayout *layout2 = qobject_cast<QVBoxLayout*>(widget2->layout());
    if (layout2) {
        for (int i = 0; i < layout2->count(); i++) {
            QSpinBox *spinbox = qobject_cast<QSpinBox*>(layout2->itemAt(i)->widget());
            if (spinbox) {
                progress.append(QString::number(spinbox->value()));
            }
        }
    }

    // 获取工单号、存货编号、工艺名称
    QString work_id = info[0];
    QString stock_id = info[1];
    QString process_name = info[5];

    int ret = 0;
    if (edit_flag == 2) { // 添加
        ret = QDBOP::addWork(info, step_times, progress);
    } else {
        // 更新工单信息
        //ret = QDBOP::updateWork(edit_info[0], edit_info[1], edit_info[2], info, step_times, progress);
    }
    if (ret < 0) {
        // 提交失败
        QMessageBox::warning(this, "错误", "保存失败，请检查数据合法性");
        return;
    }

    updateTable();
}


void WorkorderWidget::on_deleteBtn_clicked()
{

}


void WorkorderWidget::on_cancelBtn_clicked()
{
    updateTable();
}

