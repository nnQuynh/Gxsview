/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef OVERLAPDIALOG_HPP
#define OVERLAPDIALOG_HPP

#include <array>
#include <memory>
#include <unordered_map>
#include <QDialog>
#include <QLineEdit>

#include "gui/geometryviewer/buttonbar/overlap/invalidcellsdata.hpp"

// 前方宣言
class ButtonBar;
struct CellObject;
namespace gconf{
struct GuiConfig;
}
class GeometryViewerSettings;
namespace geom{
class Cell;
class SurfaceMap;
}

namespace Ui {
class OverlapDialog;
}

namespace Overlap {

enum class VOLUME {CURRENT_DISPLAYED, WHOLE_SPACE, USER_DEFINED};
enum class METHOD {GRID, RANDOM, BRUTE_FORCE};


struct DialogConfig {
    DialogConfig()
        :volume_(VOLUME::CURRENT_DISPLAYED),
          method_(METHOD::BRUTE_FORCE),
          numPoints_(10*10*10),
          isCheckUndefEnabled_(true)
    {}
    Overlap::VOLUME volume_;
    std::unique_ptr<std::array<double, 6>> range_;
    Overlap::METHOD method_;
    int numPoints_;
    bool isCheckUndefEnabled_;
};


}  // end namespace Overlap


class OverlapDialog : public QDialog
{
    Q_OBJECT


    static Overlap::DialogConfig config;

public:
    struct Result {
        Result(bool isaccepted)
            :accepted(isaccepted ? QDialog::Accepted : QDialog::Rejected)
        {}
        Result(bool isaccepted,
               const std::shared_ptr<CellObject> undefObj,
               const std::vector<std::shared_ptr<CellObject>> ddefObjs,
               const InvalidCellsData &invalidData,
               double sz)
            :accepted(isaccepted ? QDialog::Accepted : QDialog::Rejected),
              undefCellObj(undefObj), ddefCellObjs(ddefObjs), invalidCellsData(invalidData),
              regionSize(sz)
        {}

        int accepted;
        std::shared_ptr<CellObject> undefCellObj;
        std::vector<std::shared_ptr<CellObject>> ddefCellObjs;
        InvalidCellsData invalidCellsData;
        double regionSize;

    };

    static struct Result checkOverlapCells(const std::array<double, 6> &currentDisplayedRange,
                                           const std::unordered_map<std::string, CellObject> *cellObjMap,
                                           const std::unordered_map<std::string, std::shared_ptr<const geom::Cell>> &cells,
                                           const gconf::GuiConfig* gconf,
                                           const std::shared_ptr<geom::SurfaceMap> &smap,
                                           const GeometryViewerSettings &geomSettings,
                                           QWidget* parent);

    explicit OverlapDialog(QWidget *parent, const std::array<double,6> &range);
    ~OverlapDialog();


    Overlap::VOLUME getVolumeType() const;
    Overlap::METHOD getMethodType() const;

    int numberOfSamples() const;
    int maxRecordingPoints() const;
    std::array<double, 6> getGridData() const;

    void setNumberOfSamples(int value);


    bool randomPointsEnabled() const;
    bool bruteForceEnabled() const;

    int exec() override;

signals:
    void requestExecOverlapCheck();
    void requestClearPoints();


private:
    Ui::OverlapDialog *ui;
    std::array<QLineEdit*, 6> rangeLineEdits_;
    void setGridData(const std::array<double, 6> &range);


private slots:
    // user-defined gridが指定されているときは入力値をチェックする。
    // OKならaccept,NGなら警告してreturn
    void checkAndAccept();
    void loadFont();
};

#endif // OVERLAPDIALOG_HPP
