/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef SETTINGPANE_HPP
#define SETTINGPANE_HPP

#include <array>
#include <unordered_map>
#include <QFont>
#include <QWidget>
#include <vtkAxesActor.h>
#include <vtkCubeAxesActor.h>
#include <vtkRenderer.h>
#include <vtkSmartPointer.h>

#include "gui/geometryviewer/geometryviewersettings.hpp"


class CellPane;


namespace geom{
class BoundingBox;
}

namespace Ui {
class SettingPane;
}


/* GeometryViewerの左側に表示するSettingペイン
 * ・描画領域の取得、推定結果の反映
 * ・補助平面の管理
 * ・AxesArrowの管理
 * ・AxesCubeの管理
 *
 */

class SettingPane : public QWidget
{
	Q_OBJECT
#ifdef ENABLE_TCP
    friend class MainWindow;
    friend class CommandExecutor;
#endif
	friend class GeometryViewer;
public:
	static const int DEFAULT_BB_SIZE;
	SettingPane(QWidget *parent, vtkSmartPointer<vtkRenderer> renderer);
	~SettingPane();
	void retranslate();

    // maxbbを描画領域としてセットし、自動的に解像度を設定する。setRegionByBB, updateAxes,
	void updatePane(const geom::BoundingBox &maxbb);

    //! @brief 描画領域データを第二引数に代入する。取得失敗の場合はfalseを返す。第一引数がtrueならダイアログで失敗時警告する
	bool getRenderingRangeInput(bool warn, std::array<double, 6> *rangeArray) const;

	//! @brief 現在の(widgetに入力されている領域)設定でcubeAxes表示(非表示)する。矢印とグリッドは分離させた。
	void showCubeAxes(bool on);
    //! @brief cubeAxesの色をセット
    void setCubeAxesColor(double rf, double gf, double bf);


    // TODO これはbuttonbarへ移すべし
	//! @brief 現在の設定でarrowを表示(非表示)する
	void showArrows(bool on);




	//! @brief 描画領域をlineEdit群にセット
	void setRenderingRegion(const std::array<double, 6> &arr);
	//! @brief BB領域をこのペインのRegion設定lineEditにセットする。
	void setRegionByBB(const geom::BoundingBox &maxbb);
	//! @brief 現在settingペインに入力されている設定を返す
	GeometryViewerSettings getGeomConfig();
    //! @brief seting geomConfig parameters to this widget.
    void setGeomConfig(const GeometryViewerSettings &geomConfig);

	//! @brief スクロールバーが不要な最小サイズを返す
	int minimumNoScrollWidth() const;





	void clear();
	vtkSmartPointer<vtkAxesActor> getArrowActor(){return arrowAxesActor_;}  //DEBUG

    void updateFont(const QFont &uiFont, const QFont &edFont);

signals:
	void axesConfigChanged();
	void requestAutoCalcRegion();
	void requestDisableAutoResolution();
	void requestDisableAutoRegion();
	void requestUpdateQVTKWidget(); // GeometryViewerにQVTKWidgetをアップデートしてもうらうためのシグナル。

private:
    std::array<double, 6> renderingRange() const;
    //! @brief 現在入力されているセルあたりのサンプリング点数を返す。
    size_t numberOfPoints();

	Ui::SettingPane *ui;
	vtkSmartPointer<vtkRenderer> renderer_;
	// 座標軸矢印のactor
	vtkSmartPointer<vtkAxesActor> arrowAxesActor_;
	// 座標ボックスのactor
	vtkSmartPointer<vtkCubeAxesActor> cubeAxesActor_;

    std::vector<QWidget*> uiWidgets_;      // font変更の伝播のため全widgetへのポインタをまとめておく
    std::vector<QWidget*> editorWidgets_;  // edit用widgetは別フォントなので分ける




private slots:
	void setEnableArrowConfig(bool state);  // arrow非表示の時はarrow設定widtgetは隠す
	void emitDisableAutoResolution(); // designerでsignal-signal接続できないのでprivate slotを噛ませる
	void emitDisableAutoRegion();
};

#endif // SETTINGPANE_HPP
