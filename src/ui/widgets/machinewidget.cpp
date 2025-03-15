#include "machinewidget.h"
#include "ui_machinewidget.h"

MachineWidget::MachineWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MachineWidget)
{
    ui->setupUi(this);
}

MachineWidget::~MachineWidget()
{
    delete ui;
}
