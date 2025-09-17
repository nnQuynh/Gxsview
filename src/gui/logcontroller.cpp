/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "logcontroller.hpp"
#include "ui_logcontroller.h"
#include <QTimer>

LogController::LogController(QWidget *parent, bool initialSlogShown) :
    QWidget(parent),
    ui(new Ui::LogController),
    isLogShown_(initialSlogShown)
{
    ui->setupUi(this);
    ui->pushButtonShowLog->setCheckable(true);
    ui->pushButtonClear->setHidden(!isLogShown_);
    this->updateButtonState();
}

LogController::~LogController() {delete ui;}

void LogController::setStatusHidden(bool flag)
{
    isLogShown_ = !flag;
    updateButtonState();

}

void LogController::updateButtonState()
{
    ui->pushButtonShowLog->setText(isLogShown_ ? tr("Hide log") : tr("Show log"));
    ui->pushButtonClear->setHidden(!isLogShown_);
}

void LogController::showLogButtonPressed()
{
    isLogShown_ = !isLogShown_;
    this->updateButtonState();
    emit requestHideLog(!isLogShown_);

}

void LogController::clearButtonPressed()
{
    emit requestClearLog();
}
