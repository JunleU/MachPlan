QT       += core gui
QT       += sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    src/database/qdbop.cpp \
    src/ui/widgets/processwidget.cpp \
    src/ui/widgets/machinewidget.cpp \
    src/ui/widgets/workorderwidget.cpp \
    src/ui/widgets/planwidget.cpp \
    src/ui/widgets/dashboardwidget.cpp \
    src/main.cpp \
    src/ui/mainwindow.cpp \

HEADERS += \
    include/CheckMenu.h \
    include/dashboardwidget.h \
    include/mach_plan_conf.h \
    include/qdbop.h \
    include/mainwindow.h \
    include/planwidget.h \
    include/workorderwidget.h \
    include/machinewidget.h \
    include/processwidget.h \
    src/core/model/greedy_model.hpp \
    src/core/scheduler/greedy_solver.hpp \
    src/core/scheduler/time_tools.hpp

FORMS += \
    src/ui/forms/machinewidget.ui \
    src/ui/forms/processwidget.ui \
    src/ui/forms/workorderwidget.ui \
    src/ui/forms/planwidget.ui \
    src/ui/forms/dashboardwidget.ui \
    src/ui/forms/mainwindow.ui

INCLUDEPATH += \
    include \
    src/core


# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES +=

RESOURCES += \
    resources.qrc
