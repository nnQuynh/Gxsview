/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef RANDOMDETECTORCONTROLLER_HPP
#define RANDOMDETECTORCONTROLLER_HPP

#include <memory>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include <QDialog>
#include <QThread>
#include "core/math/nvector.hpp"
#include "gui/geometryviewer/buttonbar/overlap/invalidcellsdata.hpp"

namespace Ui {
class RandomDetectorController;
}

namespace geom {
class Cell;
}

class RandomDetectorController : public QDialog
{
    Q_OBJECT

public:
    RandomDetectorController(const std::unordered_map<std::string, std::shared_ptr<const geom::Cell>> &cellMap,
                             const std::array<double, 6> &range, int numThreads, int maxRecordingPoints,QWidget *parent = nullptr);
    ~RandomDetectorController();
    InvalidCellsData getInvalidCellsData() const {return invalidCellsData_;}

signals:
    void requestStop();

private:
    Ui::RandomDetectorController *ui;
    std::vector<QThread*> workerThreads_;
//    QThread workerThread_;
    size_t maxCount_;
    InvalidCellsData invalidCellsData_;
    size_t count1k_; // 検証済みの点数/1000

private slots:
    void ok();
    void addLcdCount1k(size_t n);
    void addUndefItem();
    void addDdefItem(std::pair<std::string, std::string> cp);
    void recordUndefPoint(math::Point pt);
    void recordDdefPoint(std::tuple<std::string, std::string, math::Point> tp);
    void loadFont();
};

#endif // RANDOMDETECTORCONTROLLER_HPP
