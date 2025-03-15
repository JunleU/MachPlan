#ifndef PROCESSWIDGET_H
#define PROCESSWIDGET_H

#include <QWidget>

namespace Ui {
class ProcessWidget;
}

class ProcessWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProcessWidget(QWidget *parent = nullptr);
    ~ProcessWidget();

private:
    Ui::ProcessWidget *ui;
};

#endif // PROCESSWIDGET_H
