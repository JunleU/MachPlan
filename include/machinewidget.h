#ifndef MACHINEWIDGET_H
#define MACHINEWIDGET_H

#include <QWidget>

namespace Ui {
class MachineWidget;
}

class MachineWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MachineWidget(QWidget *parent = nullptr);
    ~MachineWidget();

private:
    Ui::MachineWidget *ui;
};

#endif // MACHINEWIDGET_H
