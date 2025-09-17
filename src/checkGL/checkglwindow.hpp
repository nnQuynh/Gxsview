/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <memory>
#include <QEvent>
#include <QMainWindow>
#include <QString>
#include <QTranslator>

#include "customopenglwidget.hpp"
#include "checkglmessagecatalogue.hpp"


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void changeEvent(QEvent *ev) override final;

signals:
    void openGLOK();

private:
    Ui::MainWindow *ui;
    QTranslator translator_;
    QString currentLanguageName_; // languageChangedイベントの処理で現在言語が必要。
    MessageCatalogue messageCatalogue_;
    CustomOpenGLWidget *openGLWidget_;
    void initSystemInfo();

private slots:
    void checkGL();
    void displayOK();
    void closeMainWindow(){this->close();}
    void copyToClipboard();
    void showLicense();
    void loadLanguage(const QString &languageName);
};
#endif // MAINWINDOW_HPP
