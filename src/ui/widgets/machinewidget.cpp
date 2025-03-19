#include "machinewidget.h"
#include "ui_machinewidget.h"

#include "qdbop.h"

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
            QTableWidgetItem *item = new QTableWidgetItem("-");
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

    // 初始化编辑状态
    edit_row = -1;
    edit_info.clear();
}
