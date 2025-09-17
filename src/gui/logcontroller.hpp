/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef LOGCONTROLLER_HPP
#define LOGCONTROLLER_HPP

#include <QWidget>

namespace Ui {
class LogController;
}

class LogController : public QWidget
{
    Q_OBJECT

public:
    explicit LogController(QWidget *parent, bool initialSlogShown);
    ~LogController();
    // 現在の状態(logがhiddenかどうか)をセット
    void setStatusHidden(bool flag);

signals:
    void requestHideLog(bool flag);
    void requestClearLog();
private:
    Ui::LogController *ui;
    bool isLogShown_;
    void updateButtonState();

private slots:
    void showLogButtonPressed();
    void clearButtonPressed();

};

#endif // LOGCONTROLLER_HPP
