#include "workorderwidget.h"
#include "ui_workorderwidget.h"

WorkorderWidget::WorkorderWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WorkorderWidget)
{
    ui->setupUi(this);
}

WorkorderWidget::~WorkorderWidget()
{
    delete ui;
}
