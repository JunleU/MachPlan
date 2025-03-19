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

    int edit_row;
    QStringList edit_info;


    void updateTable();
};

#endif // MACHINEWIDGET_H
