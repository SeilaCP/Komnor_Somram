#pragma once

#ifdef DISKGUARD_QT_AVAILABLE
#include <QMainWindow>

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
};
#endif
