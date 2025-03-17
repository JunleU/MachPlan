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

private slots:
    void on_addBtn_clicked();

    void on_editBtn_clicked();

    void on_saveBtn_clicked();

    void on_deleteBtn_clicked();

private:
    Ui::WorkorderWidget *ui;

    void updateTable();

    int edit_flag; // 0 未编辑 1 编辑 2 新增
    int edit_row; // 编辑行
};

#endif // WORKORDERWIDGET_H
