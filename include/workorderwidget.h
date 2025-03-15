#ifndef WORKORDERWIDGET_H
#define WORKORDERWIDGET_H

#include <QWidget>

namespace Ui {
class WorkorderWidget;
}

class WorkorderWidget : public QWidget
{
    Q_OBJECT

public:
    explicit WorkorderWidget(QWidget *parent = nullptr);
    ~WorkorderWidget();

private:
    Ui::WorkorderWidget *ui;
};

#endif // WORKORDERWIDGET_H
