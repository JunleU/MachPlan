#ifndef CHECKMENU_H
#define CHECKMENU_H

#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QDebug>

class CheckMenu:
    public QMenu
{
    Q_OBJECT
public:
    explicit CheckMenu(QWidget *parent = nullptr): QMenu(parent){}
    ~CheckMenu(){}
protected:
    void mouseReleaseEvent(QMouseEvent *e)
    {

        QAction *action = this->actionAt(e->pos());
        if(action)
        {
            action->activate(QAction::Trigger);
            return;
        }
        QMenu::mouseReleaseEvent(e);
    }
};

#endif // CHECKMENU_H
