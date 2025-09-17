/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "randomdetectorcontroller.hpp"
#include "ui_randomdetectorcontroller.h"

#include <QDialog>
#include <QMetaType>
#include <QRawFont>
#include <QString>
#include "core/utils/message.hpp"
#include "core/geometry/cell/cell.hpp"
#include "gui/settings.hpp"
#include "gui/utils/guiutils.hpp"
#include "gui/geometryviewer/buttonbar/overlap/randomoverlapdetector.hpp"

namespace {

constexpr size_t MAX_RECORD_NUMBER = 1000000;

QString ddefName(const std::pair<std::string, std::string> &cp)
{
    return QString::fromStdString(std::string("Double-defind ") + cp.first + "_AND_" + cp.second);
}


}  // end anonymous namespace


RandomDetectorController::RandomDetectorController(
        const std::unordered_map<std::string, std::shared_ptr<const geom::Cell> > &cellMap,
        const std::array<double, 6> &range, int numThreads, int maxRecordingPoints,
        QWidget *parent
        ) : QDialog(parent), ui(new Ui::RandomDetectorController), count1k_(0)
{
    qRegisterMetaType<math::Point>("math::Point");
    qRegisterMetaType<std::pair<std::string, std::string>>("std::pair<std::string, std::string>");
    qRegisterMetaType<std::tuple<std::string, std::string, math::Point>>("std::tuple<std::string, std::string, math::Point>");
    qRegisterMetaType<size_t>("size_t");

    ui->setupUi(this);
    std::string symbol = std::string("\U000000D7");
    if (QRawFont::fromFont(settings::loadUiFont()).boundingRect(0x00d7).width() == 0) symbol = " * ";
    std::string str = symbol + "1000";
    ui->labelTimes->setText(QString::fromStdString(str));
    std::random_device seed_gen;

    int nt = (numThreads <= 1) ? 1: numThreads;
    int maxCountPerThread = static_cast<int>(std::ceil(static_cast<double>(maxRecordingPoints)/nt));
    maxCount_ = static_cast<size_t>(maxRecordingPoints);
    int residualCount = maxCount_;
    for(int i = 0; i < nt; ++i) {
        workerThreads_.emplace_back(new QThread(this));
        // 各スレッドに割り振ったmaxCountPerThreadの合計がmaxCount_に等しくなるように調整
        int maxCount = maxCountPerThread;
        if(residualCount <= maxCountPerThread) {
            maxCount = residualCount;
            residualCount = 0;
        } else {
            residualCount -= maxCountPerThread;
        }

//        mDebug() << std::string("thread i, maxcount===") + std::to_string(i) + ", " +  std::to_string(maxCount);
        auto worker = new RandomOverlapDetector(seed_gen(), cellMap, range, static_cast<size_t>(maxCount));
        worker->moveToThread(workerThreads_.back());
        connect(workerThreads_.back(), &QThread::finished, worker, &QObject::deleteLater);
        connect(workerThreads_.back(), &QThread::started, worker, &RandomOverlapDetector::start);
        connect(this, &RandomDetectorController::requestStop, worker, &RandomOverlapDetector::stop);
        connect(worker, &RandomOverlapDetector::stopped, this, [=](){this->close();});
        connect(worker, &RandomOverlapDetector::requestAddUndefItem, this, &RandomDetectorController::addUndefItem);
        connect(worker, &RandomOverlapDetector::requestAddDdefItem, this, &RandomDetectorController::addDdefItem);
        connect(worker, &RandomOverlapDetector::requestRecordUndefPoint, this, &RandomDetectorController::recordUndefPoint);
        connect(worker, &RandomOverlapDetector::requestRecordDdefPoint, this, &RandomDetectorController::recordDdefPoint);
        connect(worker, &RandomOverlapDetector::requestAddNumberK, this, &RandomDetectorController::addLcdCount1k);
        workerThreads_.back()->start();
    }

    ui->labelUndefinedMaxCount->setText(QString("/") + QString::number(maxCount_));
    ui->labelDoubleDefinedMaxCount->setText(QString("/") + QString::number(maxCount_));
    this->loadFont();
}

RandomDetectorController::~RandomDetectorController()
{
    for(auto &th: workerThreads_) th->quit();
    for(auto &th: workerThreads_) th->wait();
    delete ui;
}

// OKボタンが押されたときのスロット
void RandomDetectorController::ok()
{
    emit requestStop();
    this->accept();
}

void RandomDetectorController::addLcdCount1k(size_t n)
{
        count1k_ += n;
        ui->lcdNumber->display(QString::number(count1k_));
}

void RandomDetectorController::addUndefItem()
{
    if(!invalidCellsData_.hasUndefFound) {
        invalidCellsData_.hasUndefFound = true;
        ui->tableWidget->insertRow(0);
        ui->tableWidget->setItem(0, 0, new QTableWidgetItem("Undefined region"));
    }
}

void RandomDetectorController::addDdefItem(std::pair<std::string, std::string> cp)
{
    auto result = invalidCellsData_.ddefCellPairs.emplace(cp);
    if(result.second == true) {
        ui->tableWidget->insertRow(ui->tableWidget->rowCount());
        auto itemName = ddefName(cp);
        ui->tableWidget->setItem(0, ui->tableWidget->rowCount()-1, new QTableWidgetItem(itemName));
    }
}

void RandomDetectorController::recordUndefPoint(math::Point pt)
{
    if(invalidCellsData_.undefPoints.size() < maxCount_) {
        invalidCellsData_.undefPoints.emplace_back(std::move(pt));
        ui->lcdNumberUndefined->display(QString::number(invalidCellsData_.undefPoints.size()));
    }
}

void RandomDetectorController::recordDdefPoint(std::tuple<std::string, std::string, math::Point> tp)
{
    if(invalidCellsData_.ddefPointoAndCells.size() < maxCount_) {
        invalidCellsData_.ddefPointoAndCells.emplace_back(std::move(tp));
        ui->lcdNumberDoubleDefined->display(QString::number(invalidCellsData_.ddefPointoAndCells.size()));
    }
}

void RandomDetectorController::loadFont()
{
    const QFont &uiFont = settings::loadUiFont();
    const QFont &edFont = settings::loadEditorFont();
    std::vector<QWidget*> uiWidgets {
        ui->labelDdefPoints, ui->labelDoubleDefinedMaxCount, ui->labelNumPoints,
        ui->labelTimes, ui->labelUndefinedMaxCount, ui->labelUndefPoints,
        ui->groupBox
    };
    std::vector<QWidget*> edWidgets {
        ui->tableWidget
    };
    for(auto &wid: uiWidgets) wid->setFont(uiFont);
    for(auto &wid: edWidgets) wid->setFont(edFont);
}





