#include "machinewidget.h"
#include "ui_machinewidget.h"

#include "qdbop.h"
#include <QToolButton>
#include <QDoubleSpinBox>
#include <QMenu>
#include <QCheckBox>
#include <QColorDialog>
#include <QMessageBox>
#include "CheckMenu.h"

MachineWidget::MachineWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MachineWidget)
{
    ui->setupUi(this);

    updateTable();
}

MachineWidget::~MachineWidget()
{
    delete ui;
}


void MachineWidget::updateTable()
{
    QVector<QStringList> info;

    QString attr = "设备编号,设备名称,稼动率,最大负荷,休息制度,标记颜色,特殊属性";
    QString cond = "ORDER  BY 设备编号";
    info = QDBOP::getMachInfos(attr, cond);

    if (info.size() == 0) {
        qDebug() << "没有设备信息";
        return;
    }

    // 清空表格
    ui->tableMach->setRowCount(0);

    // 填充表格
    // 最后一列（标记颜色）不显示，该行前两列背景色为标记颜色
    for (int i = 0; i < info.size(); i++) {
        ui->tableMach->insertRow(i);
        for (int j = 0; j < 5; j++) {
            QTableWidgetItem *item = new QTableWidgetItem(info[i][j]);
            ui->tableMach->setItem(i, j, item); 
            if (j < 2) {
                QColor color = QColor(info[i][5]);
                item->setBackground(QBrush(color));
                
                double testGray = (0.299*color.red() + 0.587*color.green() + 0.114*color.blue()) / 255;
                color = testGray > 0.5 ? Qt::black : Qt::white;
                item->setForeground(QBrush(color));
            }
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        }
        int spa = info[i][6].toInt();
        if (spa & 1) { // 不计算负荷
            QTableWidgetItem *item = new QTableWidgetItem("不计算负荷");
            ui->tableMach->setItem(i, 3, item);
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        }
        spa = spa >> 1;
        if (spa == 0) { // 白班、夜班
            QTableWidgetItem *item = new QTableWidgetItem("白班、夜班");
            ui->tableMach->setItem(i, 5, item);
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        } else if (spa == 1) { // 白班
            QTableWidgetItem *item = new QTableWidgetItem("白班");
            ui->tableMach->setItem(i, 5, item);
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        } else if (spa == 2) { // 夜班
            QTableWidgetItem *item = new QTableWidgetItem("夜班");
            ui->tableMach->setItem(i, 5, item);
            item->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
        }
    }
    // 设置表格列宽
    ui->tableMach->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    // 隐藏取消和编辑颜色按钮
    ui->saveBtn->setVisible(false);
    ui->cancelBtn->setVisible(false);
    ui->colorBtn->setVisible(false);

    // 启用添加、编辑、和删除按钮
    ui->addBtn->setEnabled(true);
    ui->editBtn->setEnabled(true);
    ui->deleteBtn->setEnabled(true);
    ui->printBtn->setEnabled(true);

    // 启用排序
    ui->tableMach->setSortingEnabled(true);

    // 初始化编辑状态
    edit_flag = 0;
    edit_row = -1;
    edit_info.clear();
}

void MachineWidget::on_addBtn_clicked()
{
    if (edit_flag) {
        return;
    }
    // 禁用排序
    ui->tableMach->setSortingEnabled(false);
    edit_flag = 1;

    // 插入一行
    ui->tableMach->insertRow(0);
    edit_row = 0;

    // 禁用添加、编辑、和删除按钮
    ui->addBtn->setEnabled(false);
    ui->editBtn->setEnabled(false);
    ui->deleteBtn->setEnabled(false);
    ui->printBtn->setEnabled(false);

    // 显示保存、取消按钮
    ui->saveBtn->setVisible(true);
    ui->cancelBtn->setVisible(true);
    ui->colorBtn->setVisible(true);

    QTableWidgetItem *item;
    item = new QTableWidgetItem("");
    ui->tableMach->setItem(edit_row, 0, item);
    item = new QTableWidgetItem("");
    ui->tableMach->setItem(edit_row, 1, item);

    // 设置第三列为double spinbox 稼动率
    QDoubleSpinBox *spinbox = new QDoubleSpinBox(ui->tableMach);
    spinbox->setRange(0, 1);
    spinbox->setSingleStep(0.01);
    spinbox->setDecimals(2);
    spinbox->setValue(0.8);
    ui->tableMach->setCellWidget(edit_row, 2, spinbox);
    
    // 设置第四列为double spinbox 最大负荷 和一个checkbox “不计算负荷”
    spinbox = new QDoubleSpinBox(ui->tableMach);
    spinbox->setRange(0, 12);
    spinbox->setSingleStep(0.5);
    spinbox->setDecimals(1);
    spinbox->setValue(11.0);
    // 设置checkbox 不计算负荷
    QCheckBox *check = new QCheckBox("不计算", ui->tableMach);
    check->setChecked(false);
    check->setTristate(false);
    check->setCheckState(Qt::Unchecked);
    QHBoxLayout *layout0 = new QHBoxLayout();
    layout0->addWidget(spinbox);
    layout0->addWidget(check);
    layout0->setContentsMargins(0, 0, 0, 0);
    layout0->setSpacing(0);
    QWidget *widget0 = new QWidget(ui->tableMach);
    widget0->setLayout(layout0);
    ui->tableMach->setCellWidget(edit_row, 3, widget0);
    // 设置checkbox的状态改变时，设置spinbox的状态
    connect(check, &QCheckBox::stateChanged, [=](int state){
        if (state == Qt::Checked) {
            spinbox->setEnabled(false);
            spinbox->setValue(0.0);
        } else {
            spinbox->setEnabled(true);
            spinbox->setValue(11.0);
        }
    });
    
    // 设置第五列为QToolButton 休息制度
    QToolButton *btn = new QToolButton();
    btn->setText("");
    btn->setPopupMode(QToolButton::InstantPopup);
    CheckMenu *menu = new CheckMenu(btn);
    QStringList days = {"周一", "周二", "周三", "周四", "周五", "周六", "周日"};
    for (int i = 0; i < days.size(); i++) {
        menu->addAction(days[i]);
        // 设置为可勾选
        menu->actions()[i]->setCheckable(true);
    }
    btn->setMenu(menu);
    ui->tableMach->setCellWidget(edit_row, 4, btn);
    // 勾选菜单项后，设置文本
    connect(menu, &QMenu::triggered, [=](QAction *action){
        // 遍历所有菜单项，如果有勾选的，设置文本
        QString text;
        for (int i = 0; i < days.size(); i++) {
            if (menu->actions()[i]->isChecked()) {
                text += days[i] + "、";
            }
        }
        if (!text.isEmpty()) {
            text = text.left(text.size() - 1);
        }
        btn->setText(text);
    });

    // 第六列为两个checkbox，白班 夜班
    QCheckBox *check1 = new QCheckBox("白班", ui->tableMach);
    QCheckBox *check2 = new QCheckBox("夜班", ui->tableMach);
    check1->setChecked(true);
    check2->setChecked(true);
    QHBoxLayout *layout = new QHBoxLayout();
    layout->addWidget(check1);
    layout->addWidget(check2);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->setSpacing(0);
    QWidget *widget = new QWidget(ui->tableMach);
    widget->setLayout(layout);
    ui->tableMach->setCellWidget(edit_row, 5, widget);
}


void MachineWidget::on_editBtn_clicked()
{
    if (edit_flag) {
        return;
    }
    edit_row = ui->tableMach->currentRow();
    if (edit_row < 0) {
        QMessageBox::warning(this, "错误", "请选择要编辑的行");
        return;
    }

    // 禁用排序
    ui->tableMach->setSortingEnabled(false);
    edit_flag = 2;


    // 禁用添加、编辑、和删除按钮
    ui->addBtn->setEnabled(false);
    ui->editBtn->setEnabled(false);
    ui->deleteBtn->setEnabled(false);
    ui->printBtn->setEnabled(false);

    // 显示保存、取消按钮
    ui->saveBtn->setVisible(true);
    ui->cancelBtn->setVisible(true);
    ui->colorBtn->setVisible(true);

    edit_info.clear();
    for (int i = 0; i < 6; i++) {
        QTableWidgetItem *item = ui->tableMach->item(edit_row, i);
        if (item) {
            edit_info.append(item->text());
        }
    }

    // 设置前两列为可编辑
    // 前2列可编辑
    for (int i = 0; i < 2; i++) {
        QTableWidgetItem *item = ui->tableMach->item(edit_row, i);
        item->setFlags(item->flags() ^ Qt::ItemIsEditable); 
    }

    // 设置第三列为double spinbox 稼动率
    QDoubleSpinBox *spinbox = new QDoubleSpinBox(ui->tableMach);
    spinbox->setRange(0, 1);
    spinbox->setSingleStep(0.01);
    spinbox->setDecimals(2);
    spinbox->setValue(ui->tableMach->item(edit_row, 2)->text().toDouble());
    ui->tableMach->setCellWidget(edit_row, 2, spinbox);
    
    // 设置第四列为double spinbox 最大负荷
    spinbox = new QDoubleSpinBox(ui->tableMach);
    spinbox->setRange(0, 12);
    spinbox->setSingleStep(0.5);
    spinbox->setDecimals(1);
    
    QString str = ui->tableMach->item(edit_row, 3)->text();
    if (str == "不计算负荷") {
        spinbox->setValue(0.0);
    } else {
        spinbox->setValue(str.toDouble());
    }
    // 设置checkbox 不计算负荷
    QCheckBox *check = new QCheckBox("不计算", ui->tableMach);
    check->setChecked(false);
    check->setTristate(false);
    check->setCheckState(Qt::Unchecked);
    if (str == "不计算负荷") {
        check->setChecked(true);
        spinbox->setEnabled(false);
    } else {
        check->setChecked(false);
        spinbox->setEnabled(true);
    }
    QHBoxLayout *layout0 = new QHBoxLayout();
    layout0->addWidget(spinbox);
    layout0->addWidget(check);
    layout0->setContentsMargins(0, 0, 0, 0);
    layout0->setSpacing(0);
    QWidget *widget0 = new QWidget(ui->tableMach);
    widget0->setLayout(layout0);
    ui->tableMach->setCellWidget(edit_row, 3, widget0);
    // 设置checkbox的状态改变时，设置spinbox的状态
    connect(check, &QCheckBox::stateChanged, [=](int state){
        if (state == Qt::Checked) {
            spinbox->setEnabled(false);
            spinbox->setValue(0.0);
        } else {
            spinbox->setEnabled(true);
            spinbox->setValue(11.0);
        }
    });

    // 设置第五列为QToolButton 休息制度
    QToolButton *btn = new QToolButton();
    btn->setText(ui->tableMach->item(edit_row, 4)->text());
    btn->setPopupMode(QToolButton::InstantPopup);

    CheckMenu *menu = new CheckMenu(btn);

    QStringList days = {"周一", "周二", "周三", "周四", "周五", "周六", "周日"};
    for (int i = 0; i < days.size(); i++) {
        menu->addAction(days[i]);
        // 设置为可勾选
        menu->actions()[i]->setCheckable(true);
        // 设置为选中状态
        if (btn->text().contains(days[i])) {
            menu->actions()[i]->setChecked(true);
        }
    }
    btn->setMenu(menu);
    ui->tableMach->setCellWidget(edit_row, 4, btn);
    // 勾选菜单项后，设置文本
    connect(menu, &QMenu::triggered, [=](QAction *action){
        // 遍历所有菜单项，如果有勾选的，设置文本
        QString text;
        for (int i = 0; i < days.size(); i++) {
            if (menu->actions()[i]->isChecked()) {
                text += days[i] + "、";
            }
        }
        if (!text.isEmpty()) {
            text = text.left(text.size() - 1);
        }
        btn->setText(text);
    });
    // 设置第六列为两个checkbox，白班 夜班
    QCheckBox *check1 = new QCheckBox("白班", ui->tableMach);
    QCheckBox *check2 = new QCheckBox("夜班", ui->tableMach);
    str = ui->tableMach->item(edit_row, 5)->text();
    if (str.contains("白班")) {
        check1->setChecked(true);
    } else {
        check1->setChecked(false);
    }
    if (str.contains("夜班")) {
        check2->setChecked(true);
    } else {
        check2->setChecked(false);
    }
    QHBoxLayout *layout = new QHBoxLayout();
    layout->addWidget(check1);
    layout->addWidget(check2);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->setSpacing(0);
    QWidget *widget = new QWidget(ui->tableMach);
    widget->setLayout(layout);
    ui->tableMach->setCellWidget(edit_row, 5, widget);
}


void MachineWidget::on_deleteBtn_clicked()
{
    if (edit_flag) {
        return;
    }
    int del_row = ui->tableMach->currentRow();
    if (del_row < 0) {
        QMessageBox::warning(this, "错误", "请先选择要删除的行");
        return;
    }

    QString mach_id = ui->tableMach->item(del_row, 0)->text();

    QDBOP::startTransaction();
    // 检查
    // 是否存在某工序只有这一个设备
    QString attr = "工序名称";
    QString table = "step_machs ";
    QString cond = QString("WHERE 工序名称 IN " 
        "(SELECT 工序名称 FROM step_machs WHERE 设备编号='%1') "
        "GROUP BY 工序名称 HAVING COUNT(*)=1").arg(mach_id);
    QVector<QStringList> steps = QDBOP::select(attr, table, cond);
    if (steps.size() > 0) {
        QString msg = "当前设备在以下工序中是唯一设备：\n";
        for (int i = 0; i < steps.size(); i++) {
            msg += "  · " + steps[i][0] + "\n";
        }
        msg += "\n无法删除";
        QMessageBox::warning(this, "错误", msg);
        QDBOP::rollback();
        return;
    }
    // 引用关系
    bool ret1 = QDBOP::isMachInStep(mach_id);
    bool ret2 = QDBOP::isMachInPlan(mach_id);
    bool ret3 = QDBOP::isMachInLockedPlan(mach_id);
    bool del = true;
    if (ret1 || ret2 || ret3) {
        QString msg = "当前设备存在以下引用关系：\n";
        if (ret1) {
            msg += "  - 某工序包含该设备\n";
        }
        if (ret2) {
            msg += "  - 某计划包含该设备\n";
        }
        if (ret3) {
            msg += "  - 某锁定的计划包含该设备\n";
        }
        msg += "\n是否继续删除？";
        QMessageBox::StandardButton reply = 
            QMessageBox::question(this, "删除设备", msg, QMessageBox::Yes | QMessageBox::No);
        if (reply == QMessageBox::No) {
            del = false;
        }
    }
    if (del) {
        // 删除设备
        QString sql = QString("DELETE FROM machines WHERE 设备编号='%1'").arg(mach_id);
        int ret = QDBOP::exec(sql);
        if (ret < 0) {
            QMessageBox::warning(this, "错误", "删除失败");
            QDBOP::rollback();
            return;
        }
        ret = QDBOP::commit();
        if (ret < 0) {
            QMessageBox::warning(this, "错误", "删除失败");
            return;
        }
        QMessageBox::information(this, "成功", "删除成功");
        updateTable();    
    }
}


void MachineWidget::on_printBtn_clicked()
{

}


void MachineWidget::on_saveBtn_clicked()
{
    if (edit_flag == 0) {
        return;
    }
    if (edit_row < 0) {
        return;
    }

    // 获取数据
    QString mach_id = ui->tableMach->item(edit_row, 0)->text();
    QString mach_name = ui->tableMach->item(edit_row, 1)->text();
    double rate = ((QDoubleSpinBox *)ui->tableMach->cellWidget(edit_row, 2))->value();
    QString rest = ((QToolButton *)ui->tableMach->cellWidget(edit_row, 4))->text();
    int spa = 0;
    QCheckBox *check1 = (QCheckBox *)((QWidget *)ui->tableMach->cellWidget(edit_row, 5))->layout()->itemAt(0)->widget();
    QCheckBox *check2 = (QCheckBox *)((QWidget *)ui->tableMach->cellWidget(edit_row, 5))->layout()->itemAt(1)->widget();
    if (check1->isChecked() && !check2->isChecked()) {
        spa = 1;
    } else if (!check1->isChecked() && check2->isChecked()) {
        spa = 2;
    } else if (check1->isChecked() && check2->isChecked()) {
        spa = 0;
    } else {
        // 非法
        QMessageBox::warning(this, "错误", "至少选择一个班次");
        return;
    }

    spa <<= 1; // 左移一位
    double max_load = 0;
    // 获取checkbox 不计算负荷
    QCheckBox *check = (QCheckBox *)((QWidget *)ui->tableMach->cellWidget(edit_row, 3))->layout()->itemAt(1)->widget();
    if (check && !check->isChecked()) {
        QDoubleSpinBox *dspb = (QDoubleSpinBox *)(QWidget *)ui->tableMach->cellWidget(edit_row, 3)->layout()->itemAt(0)->widget();
        if (dspb) {
            // 获取最大负荷
            max_load = dspb->value();
        }
        if (max_load <= 0) {
            QMessageBox::warning(this, "错误", "最大负荷必须大于0");
            return;
        }
    }
    else {
        spa |= 1; // 不计算负荷
    }
    QColor color = ui->tableMach->item(edit_row, 0)->background().color();
    // 如果是透明，则设置为白色
    //int alpha = color.alpha();
    //if (alpha == 0) {
       // color = QColor(255, 255, 255);
    //}
    QString color_name = color.name();

    // 检查合法性
    if (mach_id.isEmpty() || mach_name.isEmpty()) {
        QMessageBox::warning(this, "错误", "设备编号和设备名称不能为空");
        return;
    }
    if (rate == 0) {
        QMessageBox::warning(this, "错误", "稼动率不能为0");
        return;
    }

    if (edit_flag == 1) {
        // 添加
        // 检查是否存在相同的设备编号
        QString attr = "设备编号";
        QString table = "machines";
        if (QDBOP::isExist(table, attr, mach_id)) {
            QMessageBox::warning(this, "错误", "设备编号已存在");
            return;
        }
        // 添加设备
        int ret = QDBOP::addMach(mach_id, mach_name, rate, max_load, rest, color_name, spa);
        if (ret < 0) {
            QMessageBox::warning(this, "错误", "添加失败");
            return;
        }
        QMessageBox::information(this, "成功", "添加成功");
        updateTable();
        return;

    } else { // 修改
        // 修改设备
        int ret = 0;
        ret = QDBOP::updateMach(edit_info[0], mach_id, mach_name, rate, max_load, rest, color_name, spa);
        if (ret == -2) {
            // 用户取消
            return;
        } else if (ret != 0) {
            QMessageBox::warning(this, "错误", "修改失败");
            return;
        }
        QMessageBox::information(this, "成功", "修改成功");
        // 更新表格
        updateTable();
    }
}


void MachineWidget::on_cancelBtn_clicked()
{
    updateTable();
}


void MachineWidget::on_colorBtn_clicked()
{
    if (edit_row == -1) {
        return;
    }

    // 获取当前行的第1列的背景色
    QTableWidgetItem *item = ui->tableMach->item(edit_row, 0);
    QColor color;
    if (!item) {
        color = QColor(255, 255, 255); // 默认白色
    } else {
        color = item->background().color();
        // 如果是透明，则设置为白色
        if (color.alpha() == 0) {
            color = QColor(255, 255, 255);
        }
    }

    // 弹出颜色对话框
    QColor new_color = QColorDialog::getColor(color, this, "选择颜色");

    // 如果用户点击了取消按钮，返回
    if (!new_color.isValid()) {
        return; 
    }

    if (!item) {
        item = new QTableWidgetItem("");
        ui->tableMach->setItem(edit_row, 0, item);
        item = new QTableWidgetItem("");
        ui->tableMach->setItem(edit_row, 1, item);
    }

    // 设置第1、2列的背景色
    ui->tableMach->item(edit_row, 0)->setBackground(QBrush(new_color));
    ui->tableMach->item(edit_row, 1)->setBackground(QBrush(new_color));

    // 计算灰度值
    double testGray = (0.299*new_color.red() + 0.587*new_color.green() + 0.114*new_color.blue()) / 255;
    // 根据灰度值设置前景色
    new_color = testGray > 0.5? Qt::black : Qt::white;
    ui->tableMach->item(edit_row, 0)->setForeground(QBrush(new_color));
    ui->tableMach->item(edit_row, 1)->setForeground(QBrush(new_color));
}

