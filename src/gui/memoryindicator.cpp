/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "memoryindicator.hpp"
#include "ui_memoryindicator.h"

#include <QDebug>
#include <QFont>
#include <QFontMetrics>
#include <QResizeEvent>

#include "core/utils/message.hpp"
#include "core/utils/system_memutils.hpp"
#include "gui/settings.hpp"

namespace {
constexpr int UPDATE_PERIOD_mSEC = 1000;
}  // end anonymous namespace


MemDetector::MemDetector()
{
    qRegisterMetaType<long>("long");
}

void MemDetector::handleRequestMemStat()
{
    emit sendMems(utils::getAvailMemMB(), utils::getProcessMemMB());
}


constexpr char procMemBarStyle[] =
"QProgressBar { border-radius: 0px; background-color: rgba(0, 0, 0, 0);}"
"QProgressBar::chunk { margin: 0.6px; background-color: rgba(70, 130, 180, 255);}";

constexpr char totMemBarStyle[] =
"QProgressBar::chunk {margin: 0.6px; background-color: rgba(  175,238,238, 255);}";

// windowsではprogresbarのCSSでborderを設定しないとbackground-colorがセットされないという謎現象があった。
MemoryIndicator::MemoryIndicator(const long totMem) :
    ui(new Ui::MemoryIndicator),
    totalMemMB_(totMem), isReady_(true)
{
    assert(totalMemMB_ != 0);
    ui->setupUi(this);
    ui->progressBarProcessMem->setStyleSheet(procMemBarStyle);
    ui->progressBarTotalMem->setStyleSheet(totMemBarStyle);
    ui->progressBarProcessMem->setValue(0);
    ui->progressBarTotalMem->setValue(0);
    this->setToolTip(tr("Memory usage, (this app)/(system total)"));
	auto fm = QFontMetrics(QFont());
	int wid = fm.horizontalAdvance("99%");
    QString spaces("");
    while(fm.horizontalAdvance(spaces) < wid) spaces += QString(" ");
    ui->progressBarProcessMem->setAlignment(Qt::AlignLeft);
    ui->progressBarProcessMem->setFormat(QString(" %p%") + spaces);
    ui->progressBarTotalMem->setAlignment(Qt::AlignRight);
    ui->progressBarTotalMem->setFormat("%p% ");

    detector_ = new MemDetector();
    detector_->moveToThread(&workerThread_);
    connect(&workerThread_, &QThread::finished, detector_, &QObject::deleteLater);

    connect(&timer_, &QTimer::timeout, this,
            [=](){
                if(isReady_) {
                    isReady_ = false;
                    emit requestMemStat();
                }
            });

    connect(this, &MemoryIndicator::requestMemStat, detector_, &MemDetector::handleRequestMemStat);
    connect(detector_, &MemDetector::sendMems, this, &MemoryIndicator::updateStatus);
}

MemoryIndicator::~MemoryIndicator() {delete ui;}

void MemoryIndicator::startMonitor()
{
    workerThread_.start();
    timer_.start(UPDATE_PERIOD_mSEC);
    isReady_ = true;
}


void MemoryIndicator::resizeEvent(QResizeEvent *event)
{
    auto h = event->size().height();
    int hbar = ui->progressBarTotalMem->height();
    if(h < hbar) return;
    int wbar = ui->progressBarTotalMem->width();
    ui->progressBarTotalMem->setGeometry(0, 0.5*(h-hbar), wbar, hbar);
    ui->progressBarProcessMem->setGeometry(0, 0.5*(h-hbar), wbar, hbar);
    QWidget::resizeEvent(event);
}

void MemoryIndicator::handleFontChanged()
{
    // fontはQApplication::setFontの後になるようにQTimerで遅延実行する。
    QTimer::singleShot(0, [=](){
        auto uiFont = settings::loadUiFont();
        this->setFont(uiFont);
        ui->progressBarProcessMem->setFont(uiFont);
        ui->progressBarTotalMem->setFont(uiFont);
    });
}

void MemoryIndicator::updateStatus(long availMemMB, long procMemMB)
{

    double usedPercent = 100*(1.0 - static_cast<double>(availMemMB)/totalMemMB_);
    double procUsedPercent = 100*static_cast<double>(procMemMB)/totalMemMB_;

//	mDebug() << "total, avail, proc ===" << totalMemMB_ << availMemMB << procMemMB << "(MB)";
// mDebug() << "used, procused%===" << usedPercent << procUsedPercent;
	ui->progressBarTotalMem->setValue(usedPercent);
    ui->progressBarProcessMem->setValue(procUsedPercent);
//    QString formatStr = QString("%p%/   ") + QString::number(static_cast<int>(usedPercent));
//    ui->progressBarProcessMem->setFormat(formatStr);
    isReady_ = true;
}



