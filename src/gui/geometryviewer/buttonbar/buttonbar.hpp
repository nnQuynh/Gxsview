/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef BUTTONBAR_HPP
#define BUTTONBAR_HPP

#include <string>
#include <vector>
#include <unordered_map>

#include <QWidget>
#include <vtkSmartPointer.h>
#include <vtkRenderer.h>


#include <vtkTextActor.h>
#include "component/picojson/picojson.h"
#include "core/math/nvector.hpp"
#include "gui/geometryviewer/buttonbar/marker/marker.hpp"

namespace Ui {
class ButtonBar;
}

class CustomQVTKWidget;
class CameraInfo;
class LightInfo;
namespace gconf{
struct GuiConfig;
}
class QToolButton;

class Simulation;
class CellPane;
class SettingPane;
struct CellObject;
class GeometryViewerSettings;
class CellCutter;

namespace io {namespace json{
class JsonLoader;
}}

class ButtonBar : public QWidget
{
    Q_OBJECT
public:
    struct jkey {
        static constexpr char BUTTONBAR[] = "buttonBar";
        static constexpr char MARKERS[] = "markers";
        static constexpr char ARROWENABLED[] = "arrowEnabled";
        static constexpr char GRIDENABLED[] = "gridEnabled";
        static constexpr char CELLPICKERENABLED[] = "cellPickerEnabled";
        static constexpr char LEGENDENABLED[] = "legendEnabled";
    };

    explicit ButtonBar(vtkSmartPointer<vtkRenderer> renderer,
                       CustomQVTKWidget* qvtkWidget,
                       const gconf::GuiConfig *guiConfig,
                       std::shared_ptr<const Simulation> *simulation,
                       SettingPane *settingPane,
                       CellPane *cellPane,
                       std::unordered_map<std::string, CellObject> *cellObjMap,
                       GeometryViewerSettings *geomSettings,
                       CellCutter *cellCutter,
                       QWidget *parent = nullptr);
    ~ButtonBar();
    void clear();
    bool isPickerEnabled() const;
    bool isArrowsEnabled() const;
    bool isGridEnabled() const;
    bool isLegendEnabled() const;

    void enablePicker(bool flag);
    void enableArrows(bool flag);
    void enableGrid(bool flag);
    void enableLegend(bool flag);

    void setCheckedAutoStateSave(bool flag);
    CameraInfo currentCameraInfo() const;
    void retranslate();

    picojson::value json() const;
    void restoreJson(const picojson::value &val);


signals:
    // このwidgetで処理しきれないイベントについてはsignalを発して他に任せる
    void requestShowArrows(bool);
    void requestShowGrid(bool);
    void requestEnableCellPicker(bool);
    void requestEnableAutoStateSave(bool);
    void requestOpenOverlapDialog();
    void requestUpdateView(bool);
    void requestClearTrajectories();  // 粒子軌道が表示中にShadowをつけるとsegvするのでクリアを要求するsignal

private:
    Ui::ButtonBar *ui;
    // カメラの操作にはvtkRenderer, customQVTKWidgetが必要
    vtkSmartPointer<vtkRenderer> renderer_;
    CustomQVTKWidget *qvtkWidget_;
    const gconf::GuiConfig *guiConfig_;
    std::vector<vtkSmartPointer<vtkTextActor>> legendActors_;
    std::vector<MarkerData> markers_;
    // overlap検出用
    std::shared_ptr<const Simulation> *simulation_;
    SettingPane *settingPane_;
    CellPane *cellPane_;
    std::unordered_map<std::string, CellObject> *cellObjMap_;
    GeometryViewerSettings *geomSettings_;
    std::vector<MarkerData> undefPointMarkers_;
    std::vector<MarkerData> ddefPointMarkers_;
    // セルカット平面用
    CellCutter *cellCutter_;

    void updateQVTKView();
    void rotateCamera(double angle, int numFrames, const math::Vector<3> &rotAxis, QToolButton *button);

#ifdef WORKAROUND_VTKBUG_CUBEAXES_SEGV_WITH_SHADOW
    // バグ回避のため、shadowing有効時にmaterial凡例、cubeaxesが有効化されていたら警告を出して無効化する。
    void warnThenDisableGridAndLegends();
#endif

public slots:
    void setCameraInfo(const CameraInfo &cinfo, bool autoAdjust); // if adjust == true, pos, focal etc. are adjusted.
    void setLightInfo(const LightInfo &linfo);
    void setDefaultCamera();
    void showMaterialLegend(bool checked);
    void showMarkers();
    void showAuxPlanes(const std::array<double, 6> &region);
    void showInvalidPoints();
    void clearInvalidPoints();


private slots:
    void rotateHorizontally();
    void rotateVertically();
    void setCameraXy();
    void setCameraXz();
    void setCameraYx();
    void setCameraYz();
    void setCameraZx();
    void setCameraZy();
    void openCameraDialog();
    void openMarkerDialog();
    void openCutCellDialog();
//    void openTrajectoryDialog();
    void updateMaterialLegendPosition();  // resizeイベント発生時などに凡例の位置を調整する。
    // overlap
    void checkOverlapCells();

};

#endif // BUTTONBAR_HPP
