/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GEOMETRYVIEWER_HPP
#define GEOMETRYVIEWER_HPP

#include <memory>
#include <set>
#include <sstream>
#include <unordered_map>

#include <vtkCamera.h>
#include <QCheckBox>
#include <QProgressBar>
#include <QTableWidgetItem>
#include <QToolBox>
#include <QToolButton>
#include <QWidget>
#include <QVector>

#include <vtkSmartPointer.h>
#include <vtkAxesActor.h>
#include <vtkActor.h>
#include <vtkImplicitFunction.h>
#include <vtkTextActor.h>
#include <vtkScalarBarActor.h>
#include <vtkLookupTable.h>

#include "component/picojson/picojson.h"
#include "core/simulation.hpp"
#include "core/geometry/cell/boundingbox.hpp"
#include "core/io/input/patricletrackformat.hpp"
#include "gui/tabitem.hpp"
#include "gui/io/fileconverter.hpp"
#include "gui/geometryviewer/camerainfo.hpp"
#include "gui/geometryviewer/cellcutter.hpp"
#include "gui/geometryviewer/cellobject.hpp"
#include "gui/geometryviewer/geometryviewersettings.hpp"
#include "gui/geometryviewer/customqvtkwidget.hpp"
#include "gui/geometryviewer/buttonbar/buttonbar.hpp"
#include "gui/geometryviewer/cellpane/cellpane.hpp"
#include "gui/geometryviewer/settingpane/settingpane.hpp"
#include "gui/geometryviewer/trajectorypane/trajectorypane.hpp"

#ifndef DISABLE_PANE_COLOR
    #include "gui/geometryviewer/colorpane/colorpane.hpp"
#endif


namespace geom {
class Cell;
}



namespace io {namespace json {class JsonLoader;}}

namespace Ui {
class GeometryViewer;
}
namespace gconf{
struct GuiConfig;
}
class ButtonBar;

class GeometryViewer : public TabItem
{
	Q_OBJECT
#ifdef ENABLE_TCP
    friend class MainWindow;
    friend class CommandExecutor;
#endif
public:
    struct jkey {
        // セル別の透明度データはここで保存する。
        static constexpr char OPACITIES[] = "opacities";
    };
    static constexpr char OMITTED_TEXT[] = "  ......(text omitted)......";

    GeometryViewer(QWidget *parent = nullptr, const QString &tabText = "", const gconf::GuiConfig* gconf = nullptr);
    virtual ~GeometryViewer() override;
    void closeTab() override final;
	void exportTo(ff::FORMAT3D fformat);
    void activate() override final;
    void applyDefaultSize() override final;
	void retranslate() override final;
	void exportToRasterGraphics() override final;
    GeometryViewerSettings geomSettings() const {return geomSettings_;}

    // Returns current state as JSON value. Caution! not all the member variables are saved to the json value.
    picojson::value json() const override;
    void restoreJson(const picojson::object &obj);
    void updateCellsColor(const std::set<std::string> &targetCellNames);  // ポリゴンは生成せずに表示中セルの色だけを変える。

public slots:
	void updateSimulationDataX(std::shared_ptr<const Simulation> sim);
    void updateDisplayedCellsColor();
    void updateView(bool doNotChangeRegion, bool forceUpdate);
    void handleGuiConfigChanged();
    void handleFontChanged() override;
    void openTrackFile(std::pair<inp::ptrack::FORMAT, std::string> formatAndFile);

signals:
	void updateGeomViewFinished();
    void requestReloadRootFile();
    void requestEnableAutoStateSave(bool);


protected:
	void mouseReleaseEvent(QMouseEvent *ev) override;
	void mousePressEvent(QMouseEvent *ev) override;


private:
    // GUI parts
	Ui::GeometryViewer *ui;
    QToolBox *toolBox;
	CellPane *cellPane_;
	SettingPane *settingPane_;
#ifndef    DISABLE_PANE_COLOR
	ColorPane *colorPane_;
#endif
#ifndef DISABLE_PANE_TRAJECTORY
    tjp::TrajectoryPane *trajectoryPane_;
#endif
    ButtonBar *buttonBar_;
	CustomQVTKWidget *qvtkWidget_;
    vtkSmartPointer<vtkRenderer> renderer_;

    // others
    std::shared_ptr<const Simulation> simulation_;
    std::vector<vtkSmartPointer<vtkActor>> selectedActors_; 	 // 左クリック押しっぱなしで選択中のセルのアクター
    vtkSmartPointer<vtkTextActor> textActor_;    // セル情報表示テキストアクター

	bool isFirstCall_;  //  QVTKOpenGLWidgetに最初に画像を表示する時の初期化が必要かを管理するフラグ
	std::set<std::string> removingCellNames_;  // 削除対象セル名
	std::set<std::string> addingCellNames_;  // 追加(orサンプリングレート変更)されたセル名
	std::set<std::string> displayedCellNames_;  // 表示中のセル名(ここに記載されているセルがvtkなどへexportされる)
	/*
	 * セル名、陰関数、 vtkActor、refサンプリング点数、 実サンプリング点数 をまとめたクラスを作ればそんなに何個も
	 * map作らなくても良い。
	 */
	// CellObjectのマップへ統合
	// BBと陰関数はsimulationクラスから受け取り次第このマップ内のcellObjectに保存する。
	std::unordered_map<std::string, CellObject> cellObjMap_;

	// 3D GeometryViewerの設定(サンプリングレート、描画領域、補助平面)を集めたクラス(構造体)
    // 最新のgeomConfig_はsettingPane_->getGeomConfig()で取得されるが、
    // このメンバ変数は、settingPane_->getGeomConfig()を比較して、
    // ポリゴンを再構築するかどうか判定するために存在する。
    // (メモリ安全係数やカットしない補助平面の変更のみであればポリゴン再構築しない)
    GeometryViewerSettings geomSettings_;

    // セルカッターはGeometryViewerSettingsから独立させた。
    CellCutter cellCutter_;


// private メソッド
	void clear();
	geom::BoundingBox largestBB() const;
	// レンダラから全てのアクターを削除する。
	void removeAllActors();
    void removeCellActors();
    void remove2DActors();

	// pt可視領域の点かどうかチェックし、不可視領域内であればfalseを返し、次の交点をinterSectionに代入する。
	//bool isInVisibleRegion(const math::Point &pt, const math::Vector<3> &dir, std::unique_ptr<math::Point> &interSection);
	// QVTKWidgetをクリックした点の先にあるセルを返す。
	// 間に未定義領域があって追跡不可能な場合は例外が発生する。
	const geom::Cell *getPickedCell(const QPoint &pos);

    // 左マウスボタンを押したときのイベント処理関数。
    // これらはセルペイントQVTKWidgetの両者で共通して使う部分
    void wireframingSelectedActors(bool on);
    void showText(const std::string &text, const img::Color &color);

    // ビューの左ボタンプレス処理.返り値はクリックされたセル名。交差セルなし、不正セルなら空白が返る。
    std::string  handleLeftButtonPressed(const QPoint &pos);

    // セル情報の文字列を作成する。
    static std::string createCellInformation(const geom::Cell *cellP, int viewWidth);

private slots:
    // vtkのハンドラもtextActorなどは使うのでgeometryviewerに留める。ボタンバーに移せない。
    void handleUpdateView();  // geometryViewerをアップデートする関数this->updateViewを呼ぶ
    void updateQVTKWidget(bool doResetCamera); // QVTKWidgetだけをアップデートする関数を呼ぶ

    // 以下のイベントハンドラの実装は geometriviewer.vekeventhandler.cppへ移す。
	// QVTKWidget関連のイベント（mouseMoven等は）このクラスのハンドラ(のオーバーライド)では処理せず、
	// 手動で以下に宣言するハンドラ関数につなぐ。
	void handleQVTKMouseEvent(QMouseEvent *ev); // QVtkOpenGLWidgetのマウスイベントを処理する。
};



#endif // GEOMETRYVIEWER_HPP
