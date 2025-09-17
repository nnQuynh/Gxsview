/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TRAJECTORYPANE_HPP
#define TRAJECTORYPANE_HPP

#include <map>
#include <unordered_map>
#include <vector>
#include <QDialog>
#include <QFileInfo>
#include <QFont>

#include <vtkActor.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "core/io/input/cgview/cgviewdata.hpp"
#include "core/io/input/patricletrackformat.hpp"
#include "core/physics/physconstants.hpp"
#include "gui/geometryviewer/trajectorypane/particleconfig.hpp"


namespace Ui {
class TrajectoryPane;
}

class CustomQVTKWidget;
namespace gconf{
struct GuiConfig;
}

namespace tjp {  // trajectory pane

enum class FORMAT {CGVIEW};

class TrajectoryPane : public QWidget
{
    Q_OBJECT

public:
    explicit TrajectoryPane(QWidget *parent,
                            vtkSmartPointer<vtkRenderer> renderer,
                            CustomQVTKWidget *qvtkWidget,
                            const gconf::GuiConfig *gconf);
    ~TrajectoryPane();
    void retranslate();


public slots:
    void clear();
    void updateFont(const QFont &uiFont, const QFont &edFont);
    void openFile(inp::ptrack::FORMAT format, const std::string &fileName);
    void clearTrajectoryLines();  // 現在描画中の粒子軌道を隠す。


private:
    Ui::TrajectoryPane *ui;
    const gconf::GuiConfig *guiConfig_;
    vtkSmartPointer<vtkRenderer> renderer_;
    CustomQVTKWidget *qvtkWidget_;
    int numColumn_;

    bool hasCameraInitialized_;
    double tStart_;
    double tEnd_;
    double tCurrent_;
    double dt_;

    QFileInfo trajectoryFile_;
    cgv::CgViewData cgviewDataFile_;
    // first:下限、second:上限 とする表示対象粒子範囲(複数可、範囲重複可)
    std::vector<std::pair<long, long>> targetRanges_;
    std::vector<ParticleConfigWidget*> pconfWidgets_;
    std::map<std::string, ParticleSetting> particleSettingMap_;
    // 粒子種類ごとの粒子軌道のactor.keyが粒子名、valueがactorのベクトル
    std::unordered_map<std::string, std::vector<vtkSmartPointer<vtkActor>>> trajectoryActorMap_;

    // 時間設定widgetを集めておく(後で一括で有効化/無効化するため)
    std::vector<QWidget*> timeConfWidgtes_;

    std::vector<QWidget*> uiWidgets_, edWidgets_;  // uiとeditor widgetの集合(フォント適用のため2こに分けている)

    std::string location(size_t l) const {return trajectoryFile_.fileName().toStdString() + std::to_string(l);}
    void updateSettingWidgets();
    void enableConfigWidgets(bool flag);
    void enableTimeWidgets(bool flag);  // 時間設定widgetを有効化/無効化する
    void updateQVTKWidget(bool doResetCamera);
    void draw(const std::string &particle);

private slots:
    void selectAndOpenFile();
    void updatePrevNextButtons();
    void updateStartTime();
    void updateEndTime();
    void updateCurrentTime();
    void updateDt();
    void drawAll();  // 現時刻-⊿tの飛跡を描画. TODO レスポンスを重視するならdraw関数は粒子種類別に呼べた方が良い

    void exportFrames(); // 複数の表示結果をエクスポートする。


};


} // end namespace tjp
#endif // TRAJECTORYDIALOG_HPP
