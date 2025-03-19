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

private slots:
    void on_addBtn_clicked();

    void on_editBtn_clicked();

    void on_deleteBtn_clicked();

    void on_printBtn_clicked();

    void on_saveBtn_clicked();

    void on_cancelBtn_clicked();

    void on_colorBtn_clicked();

private:
    Ui::MachineWidget *ui;

    int edit_row;
    int edit_flag; // 0:无编辑，1:添加，2:编辑
    QStringList edit_info;


    void updateTable();
};

#endif // MACHINEWIDGET_H
