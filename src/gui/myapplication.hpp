/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MYAPPLICATION_HPP
#define MYAPPLICATION_HPP

#include <QApplication>


// My appolication to support MacOS fileOpen Event.
class MainWindow;
class MyApplication : public QApplication
{
public:
    MyApplication(int &argc, char **argv)
        : QApplication(argc, argv)
    {}

    bool event(QEvent *event) override final;
    void setMainWindow(MainWindow *window);

private:
    MainWindow *mainWindow_;
};



#endif // MYAPPLICATION_HPP
