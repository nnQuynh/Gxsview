/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "myapplication.hpp"

#include <QFileOpenEvent>
#include <QDebug>
#include <QString>
#include "gui/mainwindow.hpp"

bool MyApplication::event(QEvent *event)
{
    if (mainWindow_ && event->type() == QEvent::FileOpen) {
        QFileOpenEvent *openEvent = static_cast<QFileOpenEvent *>(event);
        QString fileName = openEvent->file();
        mainWindow_->closeFile(mainWindow_->guiConfig_.restoreState);
        if(MainWindow::isStateFile(fileName)) {
            mainWindow_->restoreFromFile(fileName);
        } else {
            mainWindow_->openFile(fileName, mainWindow_->guiConfig_.restoreState);
        }
    }
    return QApplication::event(event);
}

void MyApplication::setMainWindow(MainWindow *window)
{
    mainWindow_ = window;
}
