#include "ui/MainWindow.h"

#ifdef DISKGUARD_QT_AVAILABLE
#include <QStatusBar>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("DiskGuard");
    statusBar()->showMessage("Ready");
    resize(1100, 700);
}
#endif
