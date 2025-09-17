/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "geometryviewer.hpp"
#include "ui_geometryviewer.h"

#include <bitset>
#include <chrono>
#include <cmath>
#include <future>
#include <list>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include <QCheckBox>
#include <QDir>
#include <QFileInfo>
#include <QFileDialog>
#include <QInputDialog>
#include <QMouseEvent>
#include <QProgressDialog>
#include <QScreen>
#include <QTimer>


#include "core/fielddata/fieldcolordata.hpp"
#include "core/geometry/geometry.hpp"
#include "core/geometry/cell/cell.hpp"
#include "core/material/material.hpp"
#include "core/math/nvector.hpp"
#include "core/math/nmatrix.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/system_memutils.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/time_utils.hpp"
#include "core/utils/progress_utils.hpp"
#include "gui/geometryviewer/vtkinclude.hpp"
#include "gui/geometryviewer/bbcalculator.hpp"
#include "gui/geometryviewer/cell3dexporter.hpp"
#include "gui/geometryviewer/cellexportdialog/cellexportdialog.hpp"
#include "gui/geometryviewer/namecomparefunc.hpp"
#include "gui/geometryviewer/polypainter.hpp"
#include "gui/geometryviewer/polyconstructor.hpp"
#include "gui/geometryviewer/customqvtkwidget.hpp"
#include "gui/guiglobals.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/settings.hpp"
#include "gui/subdialog/messagebox.hpp"
#include "gui/utils/font_utils.hpp"
#include "gui/utils/guiutils.hpp"


namespace {
// exportする時の倍率の最大最小
constexpr double MAX_FACTOR = 99999;

geom::BoundingBox DEFAULT_BB(-50, 50, -50, 50, -50, 50);
constexpr int CELL_PANE_INDEX = 0;
constexpr int SETTING_PANE_INDEX = 1;
constexpr int COLOR_PANE_INDEX = 2;
#ifndef    DISABLE_PANE_COLOR
constexpr int TRAJECTORY_PANE_INDEX = 3;
#else
constexpr int TRAJECTORY_PANE_INDEX = 2;
#endif

}  // end anonymous namespace


GeometryViewer::GeometryViewer(QWidget *parent, const QString &tabText, const gconf::GuiConfig *gconf)
    : TabItem(parent, tabText, gconf), ui(new Ui::GeometryViewer), toolBox(new QToolBox(this)),
      cellPane_(nullptr), settingPane_(nullptr),
  #ifndef    DISABLE_PANE_COLOR
      colorPane_(nullptr),
  #endif
  #ifndef DISABLE_PANE_TRAJECTORY
      trajectoryPane_(nullptr),
  #endif
      buttonBar_(nullptr), qvtkWidget_(nullptr), renderer_(nullptr), simulation_(nullptr),
      textActor_(nullptr), isFirstCall_(true)
{
	// 1．このクラス自体の初期化
    ui->setupUi(this);
#ifndef CREATE_PHITSVIEW
    // These widgets are not needed in gxsview
    ui->pushButtonReload->hide();
#endif
    ui->sideVerticalLayout->insertWidget(0, toolBox);
    toolBox ->setStyleSheet("QScrollBar:horizontal {height: 0px;width: 0px;}");
	// サンプリング密度に関するwidgetは隠す。そして将来的には削除
	ui->checkBoxAutoResolution->setHidden(true);

	qvtkWidget_ = new CustomQVTKWidget(this);
	qvtkWidget_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	ui->verticalLayoutForView->insertWidget(0, qvtkWidget_);

	ui->splitter->setOpaqueResize(false);
    qvtkWidget_->customSetRenderWindow(vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New());
	renderer_ = vtkSmartPointer<vtkRenderer>::New();
    qvtkWidget_->customGetRenderWindow()->AddRenderer(renderer_);
//    renderer_->SetActiveCamera(renderer_->MakeCamera()); 不要。メモリリークする。
    qvtkWidget_->enableHiDPI();
    // RenderWindow's DPI is changed by various event. So set every time the new simulation instance are received.
    // VTK_DPI = QtLogical_DPI * 0.75. VTK default is 75 and most of OS default may be 96.
    renderer_->GetRenderWindow()->SetDPI(qRound(QGuiApplication::primaryScreen()->logicalDotsPerInch()*0.75));
    qvtkWidget_->show();
    connect(qvtkWidget_, &CustomQVTKWidget::customMouseEvent, this, &GeometryViewer::handleQVTKMouseEvent);
    connect(ui->pushButtonReload, &QPushButton::pressed, this, [=](){
        ui->pushButtonReload->setEnabled(false);
        emit requestReloadRootFile();
    });

	// 2．セルペインの初期化 Toolbox page1セルペイン
    cellPane_ = new CellPane(this, &cellObjMap_);
    toolBox->addItem(cellPane_, tr("Cell"));
	// Toolbox page 1 Cell選択ペイン
	// チェックオンオフでremovingCellNames_に追加
    connect(cellPane_, &CellPane::checkedStateChanged, this, [=](const std::string &cellName, bool isChecked){
        if(isChecked) {
            removingCellNames_.erase(cellName);
            addingCellNames_.insert(cellName);
        } else {
            removingCellNames_.insert(cellName);
            addingCellNames_.erase(cellName);
        }
    });

    connect(cellPane_, &CellPane::requestSelectCells, this, [=](const std::vector<QString> &cellNames){
        if(!buttonBar_->isPickerEnabled()) return;
        std::string text = "";
        this->wireframingSelectedActors(false);

        selectedActors_.clear();
        for(const auto &cellName: cellNames) {
            // 不可視状態のセルの情報は表示しない
            if(displayedCellNames_.find(cellName.toStdString()) == displayedCellNames_.end()) continue;
            auto it = cellObjMap_.find(cellName.toStdString());
            if(it == cellObjMap_.end()) return ;
            selectedActors_.emplace_back(it->second.actor_);
            const geom::Cell *cellP = it->second.cell_.get();
            text += this->createCellInformation(cellP, qvtkWidget_->size().width()) + "\n";
        }
        text = text.substr(0, text.size()-1);
        // numMaxLines 行以上は省略する。
        text = utils::trimTextToMaxNewlines(text, guiConfig_->maxInfoLines , OMITTED_TEXT);
        this->showText(text, img::Color::complementWB(guiConfig_->bgColor3D));
        this->wireframingSelectedActors(true);
        qvtkWidget_->customRender();
    });
    connect(cellPane_, &CellPane::requestChangeOpacity, this, [=](int a, const std::vector<std::string> &cellNames){
        mDebug() << "Enter GeometryViewer::handleRequestChangeOpacity  cells ===" << cellNames;
        for(const auto &cellName: cellNames) {
            CellObject &cobj = cellObjMap_.at(cellName);
            // cobj.opacity_ != static_cast<float>(a)/255 という比較をしても無駄なので全セル色変更する。
            cobj.opacity_ = static_cast<float>(a)/255;
        }
        updateCellsColor(std::set<std::string>(std::make_move_iterator(cellNames.begin()),
                                               std::make_move_iterator(cellNames.end())));
    });



	// 3. セッティングペインの初期化 Toolbox page2 Settingペイン
    settingPane_ = new SettingPane(this, renderer_);
    toolBox->addItem(settingPane_, tr("Setting"));
    geomSettings_ = settingPane_->getGeomConfig();
	connect(settingPane_, &SettingPane::requestAutoCalcRegion,
			this, [=](){settingPane_->updatePane(largestBB());});
	connect(settingPane_, &SettingPane::requestDisableAutoResolution,
			this, [=](){ui->checkBoxAutoResolution->setChecked(false);});
	connect(settingPane_, &SettingPane::requestDisableAutoRegion,
			this, [=](){ui->checkBoxAutoDrawingVolume->setChecked(false);});
	connect(settingPane_, &SettingPane::requestUpdateQVTKWidget,
			this, [=](){this->updateQVTKWidget(false);});

    // 4. 色ペインの初期化
#ifndef    DISABLE_PANE_COLOR
	colorPane_ = new ColorPane(this);
    toolBox->addItem(colorPane_, tr("Color"));
#endif

    // 5.粒子軌道ペイン はbuttonBarとconnectする
#ifndef DISABLE_PANE_TRAJECTORY
    trajectoryPane_ = new tjp::TrajectoryPane(this, renderer_, qvtkWidget_, gconf);

    toolBox->addItem(trajectoryPane_, tr("Trajectories"));
#endif



    // 2.ボタンバーの設定
//    buttonBar_ = new ButtonBar(renderer_, qvtkWidget_, guiConfig_, this);
    buttonBar_ = new ButtonBar(renderer_, qvtkWidget_, guiConfig_, &simulation_, settingPane_, cellPane_,
                               &cellObjMap_, &geomSettings_, &cellCutter_, this);
    buttonBar_->setCheckedAutoStateSave(guiConfig_->restoreState);
    ui->verticalLayoutForView->insertWidget(1, buttonBar_);
    connect(buttonBar_, &ButtonBar::requestUpdateView, this, [=](bool flag){this->updateView(true, flag);});
    connect(buttonBar_, &ButtonBar::requestEnableAutoStateSave, this, &GeometryViewer::requestEnableAutoStateSave);
    connect(buttonBar_, &ButtonBar::requestShowArrows, this, [=](bool flag) {settingPane_->showArrows(flag);});
    connect(buttonBar_, &ButtonBar::requestShowGrid, this, [=](bool flag) {settingPane_->showCubeAxes(flag);});
    connect(buttonBar_, &ButtonBar::requestEnableCellPicker, this,
            [=](bool flag) {
                if(flag) return;
                renderer_->RemoveActor2D(textActor_);
                this->updateQVTKWidget(false);
            });
    if(trajectoryPane_) {
        connect(buttonBar_, &ButtonBar::requestClearTrajectories, trajectoryPane_, &tjp::TrajectoryPane::clearTrajectoryLines);
    }

	// その他
    toolBox->setCurrentIndex(0);
    qvtkWidget_->show();
}

GeometryViewer::~GeometryViewer() {delete ui;}

void GeometryViewer::closeTab()
{
    this->clear();
}


void GeometryViewer::applyDefaultSize()
{
    if(cellPane_ && settingPane_) {
        int paneWidth = std::max(cellPane_->minimumNoScrollWidth(), settingPane_->minimumNoScrollWidth());
        ui->splitter->setSizes(QList<int>{paneWidth, this->size().width() - paneWidth});
    }
    if(buttonBar_) buttonBar_->setDefaultCamera();

}

void GeometryViewer::retranslate()
{
    ui->retranslateUi(this);
    if(buttonBar_)buttonBar_->retranslate();
    if(cellPane_)cellPane_->retranslate();
    if(settingPane_)settingPane_->retranslate();
#ifndef    DISABLE_PANE_COLOR
    if(colorPane_)colorPane_->retranslate();
#endif
#ifndef DISABLE_PANE_TRAJECTORY
    if(trajectoryPane_)trajectoryPane_->retranslate();
#endif
}

void GeometryViewer::exportToRasterGraphics()
{
    if(qvtkWidget_) {
        try {
            ff::exportRenderWindowToRasterGraphics(qvtkWidget_->customGetRenderWindow());
        } catch (std::exception &e) {
            mWarning() << e.what();
        }
    } else {
        mWarning() << "QVTKWidget is null.";
    }
}


void GeometryViewer::exportTo(ff::FORMAT3D fformat)
{
	// まずダイアログでscaling factorを取得する。
	bool ok;
	auto resultPair = CellExportDialog::getExportingInfo(this, &ok);
//	factor = QInputDialog::getDouble(this, "", tr("Scaling factor:"), 1,
//									 MIN_FACTOR, MAX_FACTOR, DEC_FACTOR, &ok, Qt::WindowFlags());
	if(!ok) return;
	double factor = resultPair.first;
	bool unify = resultPair.second;

	QString dirName = QFileDialog::getExistingDirectory(this, tr("Select exporting directory"));

    if(dirName.isNull()) {
		return;
	} else if (dirName.isEmpty()) {
		dirName = ".";
	}
	// ここでFileDialogの消えるのが遅い。ネットではnativeを使うなとかあるけど不明
	QDir dir(dirName);

    std::vector<std::string> results;
	OperationInfo opInfo = Cell3DExporter::info();
	opInfo.numTargets = unify ? 1 : displayedCellNames_.size();
	opInfo.numThreads = guiConfig_->cuiConfig.numThread;
    opInfo.quiet = guiConfig_->cuiConfig.quiet;
	//セルを一体化させてエクスポートする場合、並列処理は出来ない。
	// が、progress表示などを利用するためProceedOperationは利用する。
	// 第二以降の引数はファンクタのコンストラクタ引数
    results = ProceedOperation<Cell3DExporter>(opInfo, fformat, dir, cellObjMap_, simulation_->palette(),
											   std::vector<std::string>(displayedCellNames_.cbegin(), displayedCellNames_.cend()),
											   factor, unify);
    if(results.size() != opInfo.numTargets) mWarning() << "Some cells were not exported.";
}

void GeometryViewer::activate()
{

//     GeometryViewerは入力ファイルを読み込み成功時にサイズ調整するからここではなにもしない
    static bool isNeverActivated = true;
    if(isNeverActivated) applyDefaultSize();
    isNeverActivated = false;
}


geom::BoundingBox GeometryViewer::largestBB() const
{
	std::unique_ptr<geom::BoundingBox> maxbb;
    for(const auto &cellObjPair: cellObjMap_) {
        const std::string & cellName = cellObjPair.second.cell()->cellName();
        const geom::BoundingBox &bb = cellObjPair.second.bb();
		if(cellPane_->isChecked(cellName)) {
			if(bb.isUniversal(false)) {
				mWarning() << "Bounding box has infinit extent, cell name ===" << cellName << bb.range();
			}
			//mDebug() << "bbMapのBB, name=" <<  bbPair.first << "range=" << bbPair.second.toInputString();
			if(!maxbb) {
				maxbb.reset(new geom::BoundingBox());
				*maxbb.get() = bb;
			} else {
				*maxbb = geom::BoundingBox::OR(*maxbb.get(), bb);
			}
		}
	}
	if(maxbb) {
		return *maxbb.get();
	} else {
		mWarning() << "Calculation of the largest bounding box failed, default =" << DEFAULT_BB.toInputString()  << " used.";
		return DEFAULT_BB;
	}
}


void GeometryViewer::removeAllActors()
{
    removeCellActors();
    remove2DActors();
}

void GeometryViewer::removeCellActors()
{

    if(renderer_) {
        for(const auto &objPair: cellObjMap_) {
            if(objPair.second.actor_) renderer_->RemoveActor(objPair.second.actor_);
        }
    }
//    if(renderer_) {
//        auto actors = renderer_->GetActors();// vtkRenderer
//        actors->InitTraversal();
//        while(actors->GetNumberOfItems() != 0) {
//            renderer_->RemoveActor(actors->GetNextActor());
//        }
//    }
}

void GeometryViewer::remove2DActors()
{
    if(renderer_) {
        auto actors2D = renderer_->GetActors2D();
        actors2D->InitTraversal();
        while(actors2D->GetNumberOfItems() != 0) {
            renderer_->RemoveActor2D(actors2D->GetNextActor2D());
        }
    }
}





// 外部からジオメトリデータを受け取った時の処理スロット
void GeometryViewer::updateSimulationDataX(std::shared_ptr<const Simulation> sim)
{
    namespace stc = std::chrono;
    if(!sim) return;
    this->clear();
    simulation_ = sim;
    std::vector<std::string> cellNameList;  // セル一覧チェックボックスを作るためのセル名リスト
    //	std::vector<geom::BoundingBox> bbVec;

	// ### BoundingBox計算開始
	utils::SimpleTimer timer;
	timer.start();

	/*
	 * future版ではprogressが仕事をしないのと、
	 * メモリの開放が遅いために足りなくなる問題があるため、
	 * thread並列化にする。
	 */

	/*
	 * やること。
	 * cellNameListにセル名を追加
	 * functionMap_に陰関数を追加
	 * bbMap_にBBを追加
	 * する。
	 */

	// ここからBB計算
	OperationInfo operationInfo = BBCalculator::info();
	operationInfo.numTargets = simulation_->getGeometry()->cells().size();
    operationInfo.numThreads = static_cast<size_t>(guiConfig_->cuiConfig.numThread);
	operationInfo.sleepMsec = 50;
    operationInfo.quiet = guiConfig_->cuiConfig.quiet;
	assert(guiConfig_ != nullptr);
	// result_type は std::unordered_map<std::string, geom::BoundingBox>
	BBCalculator::result_type boundingBoxes
			= ProceedOperation<BBCalculator>(operationInfo, simulation_->getGeometry()->cells(), guiConfig_->cuiConfig);

	// ### BoundingBox計算終わり。

	if(boundingBoxes.empty()) {
		std::string message
				= tr("Boundingbox calculation was canceled. If you want to continue, reload the input file").toStdString();
		throw std::runtime_error(message);
	}

	// cellPair.firstはセル名、cellPair.secondはセルクラスへのshared_ptr
	for(auto const &cellPair: simulation_->getGeometry()->cells()) {
		// 陰関数とboundingboxは不変なのでデータ受信時に生成しておく。
		const geom::BoundingBox &bb = boundingBoxes.at(cellPair.first);
		// 陰関数を計算するセルはBBが非emptyなセルだけ。
//        mDebug() << "cell name ===" << cellPair.first << "bb===" << bb.toInputString();
		if(!bb.empty()) {
			// 陰関数の生成コストはしれているので並列化しない
            cellObjMap_.emplace(cellPair.first, CellObject(cellPair.second, bb, cellPair.second->createImplicitFunction(), nullptr, 0, 0));
			cellNameList.emplace_back(cellPair.first);
		}
	}
	timer.stop();


	mDebug() << "Calculating BBs done in" << timer.msec() << "(ms)";
//	auto spTimes = timer.splitIntervalsMSec();
//	for(size_t i = 0; i < cellNameList.size(); ++i) {
//		mDebug() << "cell===" << cellNameList.at(i) << " bbcalc time(ms)===" << spTimes.at(i);
//	}


	// cellNameLessはセル名の数値/文字列/階層構造を考慮した比較関数
	timer.clear();
	timer.start();
	// コレひょっとしたら超絶時間掛かっているかも C++11ではO(NlogN) → そんなことなかった。
	std::sort(cellNameList.begin(), cellNameList.end(), &cellNameLess);

	timer.stop();
	mDebug() << "Sorting cell name list done in " << timer.msec() << "(ms)";

	// Pane, axisのアップデート
	mDebug() << "START updating cellPane.";
	timer.start();
    if(simulation_ && cellPane_ && guiConfig_) {
        cellPane_->updateCellPane(simulation_->getGeometry()->cells(), cellNameList, guiConfig_->cuiConfig.numThread);
    }
	timer.stop();
	mDebug() << "END updating cell Pane in " << timer.msec() << "(ms)";

    if(settingPane_)  {
        settingPane_->updatePane(largestBB());
        geomSettings_ = settingPane_->getGeomConfig();
    }
	// サイズ調整を再度試行

//    this->applyDefaultSize();
    this->activate();

	// データ受取が完全に終わったらアップデートボタンをenableする。
	ui->pushButtonUpdateView->setEnabled(true);
    ui->pushButtonReload->setEnabled(true);
	// すごく重い体系かもしれないので直ちに自動的に描画することは避けるが、
	// CubeAxeはボタンの状態に応じて更新する
    if(settingPane_ && buttonBar_ &&  buttonBar_->isGridEnabled()) settingPane_->showCubeAxes(true);

	mDebug() << "update simulation data in geometryviewer done.";
    updateDisplayedCellsColor();
}

void GeometryViewer::updateDisplayedCellsColor()
{
    this->updateCellsColor(displayedCellNames_);
}

void GeometryViewer::mouseReleaseEvent(QMouseEvent *ev)
{
	TabItem::mouseReleaseEvent(ev);
}

void GeometryViewer::mousePressEvent(QMouseEvent *ev)
{
    TabItem::mousePressEvent(ev);
}


void GeometryViewer::clear()
{
    removeAllActors();
	simulation_.reset();
    if(cellPane_) cellPane_->clear();
    if(settingPane_) settingPane_->clear();
    if(buttonBar_) {
        buttonBar_->clear();
        buttonBar_->setDefaultCamera();
    }
    cellCutter_.clear();
#ifndef    DISABLE_PANE_COLOR
    if(colorPane_) colorPane_->clear();
#endif
#ifndef DISABLE_PANE_TRAJECTORY
    if(trajectoryPane_) trajectoryPane_->clear();
#endif
//	selectedActor_ = nullptr;
    selectedActors_.clear();
	textActor_ = nullptr;
	isFirstCall_ = true;

	removingCellNames_.clear();
	addingCellNames_.clear();
	displayedCellNames_.clear();
	cellObjMap_.clear();


    geomSettings_.clear();
    if(renderer_) {
        renderer_->SetBackground(static_cast<double>(guiConfig_->bgColor3D.r)/255,
                                 static_cast<double>(guiConfig_->bgColor3D.g)/255,
                                 static_cast<double>(guiConfig_->bgColor3D.b)/255);
    }
    if(qvtkWidget_) {
//        qvtkWidget_->update();
        qvtkWidget_->customRender();
    }
	ui->pushButtonUpdateView->setEnabled(false);
    ui->pushButtonReload->setEnabled(false);
}


// 描画ボタンを押すと呼び出されるスロット
void GeometryViewer::handleUpdateView()
{
    updateView(false, false);
}


/*
 * 最初にupdateViewを実行する時は既にactiveカメラは生成済みではあるが、
 * デフォルトのpos=1,0,0とかそんな値が入っている。
 * よて最初は自動調整データをつかい、
 * あとはupdateButtonを押した時に保存したcameraInfoを設定する。
 *
 * doNotChangeRegion が trueなら描画領域を変更せず、ポリゴン生成もしない。
 */
#include <bitset>
void GeometryViewer::updateView(bool doNotChangeRegion, bool forceUpdate)
{
	namespace stc = std::chrono;
	// セルリストが空の状態でここに来ることがあってバグるの防止。
	if(!simulation_) return;

    // autofit設定の場合（と初回呼び出し時）は領域更新
    if((!doNotChangeRegion && ui->checkBoxAutoDrawingVolume->isChecked())) {
		// ここで重要なのは描画領域自動設定を有効にしている場合、
		// 領域推定に失敗したらどうするか。
		// 1．チェックボックスは外す
		// 2．推定に失敗している方向をMessageBoxで表示し、
		// 3．描画はする。
		// 4．SettingPaneにフォーカスを移す
		auto maxbb = largestBB();
		std::array<double, 6> range = maxbb.range();
		std::bitset<6> estimationFailed("000000"); // 0:成功、1:失敗に対応で-x,+x,-y,+y,-z,+zの6方向

		static const std::vector<QString> dirStrs{"-x", "+x", "-y", "+y", "-z", "+z"};
		QString message = tr("Automatic estimation of drawing volume failed"
							  " for some reasons(ex. infinit cells or too complicated cells).\n");
		QString dirMessage = tr("Direction: ");
		QString bbMessage = tr("Applied default drawing volume = \n{");
		// BBに無限大(計算不能)な部分があった場合は規定の最大値に丸める
		for(size_t i = 0; i < 6; ++i) {
			if(std::abs(range.at(i)) >= 0.1*geom::BoundingBox::MAX_EXTENT) {
				estimationFailed.set(i);
				dirMessage += dirStrs.at(i) + ", ";
				range.at(i) = std::pow(-1, (i+1)%2)*SettingPane::DEFAULT_BB_SIZE;
			}
		}
		dirMessage = dirMessage.mid(0, dirMessage.size()-2) + "\n";  // 末尾の", "を消す。

		if(estimationFailed.any()) {
			ui->checkBoxAutoDrawingVolume->setChecked(false);
			// 適用するBBの文字列を作成する。
			std::stringstream ss;
			for(size_t i = 0; i < range.size(); ++i) {
				ss << range.at(i);
				if(i != range.size()-1) ss << ", ";
			}
			bbMessage += QString::fromStdString(ss.str() + "}\n");
			QString order = tr("Use manual setting in the setting pane.");
            GMessageBox::warning(Q_NULLPTR, message + dirMessage + bbMessage + order, true);
			// セッティングペインにフォーカスを移す
            toolBox->setCurrentIndex(SETTING_PANE_INDEX);
		}
		// SettingPaneで描画領域を変更したら、ui->checkBoxAutoDrawingVolumeのチェックを外れるように
		// signalが繋がれているので前後でブロックする。
		settingPane_->setRegionByBB(maxbb);
	}
	// ここまで領域自動チェックが入っている時の処理

	ui->pushButtonUpdateView->setEnabled(false); // 連打できないように描画中はdisableする。
	/*
	 * ジオメトリ情報の変化は
	 * 1．可視セルの追加 (addingCellNames_ にセル名が格納されている)
	 * 2．可視セルの削除 (removingCellNAmes_にセル名が格納されている)
	 * 3．サンプリングレートの変更
	 * 4．レンダリング領域の変更
	 * で発生する。
	 * 1．2．については追加があった場合は名前がaddingCellNames_に、削除があった場合にはremovingCellNamesに
	 * セル名が格納されている。
	 * 3．4についてはui中の設定値を取得し、現在保持している設定値との比較により検知する。
	 */

	/*
	 * TODO 領域カットを伴わない補助平面追加時はポリゴン生成しないようにしたい。
	 * 問題は補助平面追加と補助平面カットで処理がことなること。
	 * (前者は平面actor追加なのに対し、後者は既存セルの再構築)
	 *
	 * isConfigChanged判定は
	 * 前回設定(geomConrig_)とcurrentConfigが補助平面以外の部分で差があればtrue
	 * カット付き補助平面の変更があればtrue
	 * カットなし補助平面は判定に使わない。
	 */

	auto currentConfig = settingPane_->getGeomConfig();
    bool isConfigChanged = geomSettings_.hasChangedExceptAuxPlanes(currentConfig);

    geomSettings_ = currentConfig;  // 設定はとりあえず上書きする。

    if(isFirstCall_ || isConfigChanged || forceUpdate) {  // colorペインの変更はポリゴン構築に関係ない。
		// 初回あるいは設定変更の場合全セル更新する
		removingCellNames_.clear();
		addingCellNames_ = cellPane_->getCheckedCellNames();

		// 全アクター削除
		displayedCellNames_.clear();
        removeAllActors();
		for(auto &cellObjPair: cellObjMap_) {
			cellObjPair.second.actor_ = nullptr;
			cellObjPair.second.numRefPoints_ = 0;
			cellObjPair.second.numRealPoints_ = 0;
            cellObjPair.second.polyDataSizeMB_ = 0;
		}


	} else {
	// 部分更新の場合
		// adding, removing セルどちらもアクター更新するのでrendererからアクターを削除する。そしてremovingはその後追加しない。
		// また、ここではレンダラからは削除するが、actor自体は削除しない。(サンプルレート不変で再追加された時再利用するため)
		// displayedCellNames_は3Dへエクスポートするセルを選択するために使っている。
		for(auto &cellName: addingCellNames_) {
			auto it0 = cellObjMap_.find(cellName);
			if(it0 != cellObjMap_.end() && it0->second.actor_ != nullptr){
				renderer_->RemoveActor(it0->second.actor_);
                if(displayedCellNames_.find(cellName) != displayedCellNames_.end()) {
					displayedCellNames_.erase(displayedCellNames_.find(cellName));
                }
			}
		}
		for(auto &cellName: removingCellNames_) {
			auto it0 = cellObjMap_.find(cellName);
			if(it0 != cellObjMap_.end() && it0->second.actor_ != nullptr){
				renderer_->RemoveActor(it0->second.actor_);
                if(displayedCellNames_.find(cellName) != displayedCellNames_.end()) {
					displayedCellNames_.erase(displayedCellNames_.find(cellName));
                }
			}
		}
	}


	// Grid, 補助平面、スカラバーは必ずコストが低いので毎回更新関数を呼ぶ
    if(buttonBar_->isLegendEnabled()) buttonBar_->showMaterialLegend(true);
    buttonBar_->showMarkers();
    buttonBar_->showAuxPlanes(geomSettings_.region());
    buttonBar_->showInvalidPoints();

	// showGridButtonのチェック状態に応じてcubeAxesを描画。
	// この時showCubeAxesはqvtkwidgetのアップデートを要求するため
	// 結局二回qvtkwidgetがアップデートされて気持ち悪いが仕方ない。
    if(buttonBar_->isGridEnabled()) settingPane_->showCubeAxes(true);


#ifndef    DISABLE_PANE_COLOR
	// スカラバーは必ず更新関数を呼ぶ。更新するかはcolorPane次第。どうせ更新コストは安い。
	colorPane_->updateScalarBar(renderer_);
	// ############ fieldDataの取得とチェック
	std::shared_ptr<const fd::FieldColorData> fcData;
	try {
		fcData = colorPane_->fieldColorData();
	} catch (std::exception &e) {
		mWarning() << e.what();
		ui->pushButtonUpdateView->setEnabled(true);
		return;
    }
#endif

	// 補助平面、スカラバー、grid,矢印は個別にレンダラをアップデートしないので
	// そのままだとguiイベント発生までは描画されない。ゆえにここで更新をかける
	updateQVTKWidget(isFirstCall_);


	// 更新するセルが無い場合はリターン
	if(addingCellNames_.empty() && removingCellNames_.empty()) {
#ifndef    DISABLE_PANE_COLOR
        if(colorPane_->isChanged()) updateDisplayedCellsColor();
#endif
		ui->pushButtonUpdateView->setEnabled(true);
        isFirstCall_ = false;
		return;
	}
	// ここから先でaddingCellNames_, removingCellNames_は使わないので消去
	removingCellNames_.clear();

	// ここまでで更新項目確定
    utils::SimpleTimer timer;
    timer.start();

	// ここからポリゴン生成
    OperationInfo operationInfo = PolyConstructor::defaultInfo();
	operationInfo.numTargets = addingCellNames_.size();
    // vtkSmartPointerはサブスレッドで使うとメモリリークを起こすのでスレッド数には0をセットする。
//    operationInfo.numThreads = 0;
    operationInfo.numThreads = static_cast<size_t>(guiConfig_->cuiConfig.numThread);
	operationInfo.sleepMsec = 50;
    operationInfo.quiet = guiConfig_->cuiConfig.quiet;
    // addingCellNames_はstd::setでindex番号でランダムアクセスできず並列処理向きではないためvector化して処理する。
	// ポリゴンの生成
	// resultの型はstd::vector<std::tuple<std::string, vtkSmartPointer<vtkPolyData>, int>>
	// vector<tuple<セル名、polyData, refサンプル点数, 実サンプル点数>>
    // ※この時点ではまだactorは作らない(actorは色設定のところで作成する)
    std::atomic_long reservedMem(0);
    std::vector< std::tuple<std::string, vtkSmartPointer<vtkPolyData>, int, int, long> >
            polyDataTuples = ProceedOperation<PolyConstructor>(operationInfo,
                                                               guiConfig_->cuiConfig.numThread,
                                                               std::vector<std::string>(addingCellNames_.cbegin(), addingCellNames_.cend()),
                                                               cellObjMap_, geomSettings_, &cellCutter_, &reservedMem);
//    ui->pushButtonUpdateView->setEnabled(true);
//    return;

	// polyDataTuplesサイズが更新セル数と異なる場合、プログレスダイアログでキャンセルされているので、
	// その場合は何もせず、ボタンの状態だけ戻してリターン
	if(polyDataTuples.size() != addingCellNames_.size()){
		ui->pushButtonUpdateView->setEnabled(true);
		return;
	}

	// ポリゴン生成終了後直ちにdisplayedCellNames_は更新する。
	for(const auto& tup: polyDataTuples) {
		if(std::get<1>(tup) != nullptr) displayedCellNames_.insert(std::get<0>(tup));
	}

	// ポリゴンに(fielddataベース、あるいはパレットベースの)色をつける。
	// というか実際にはvtkActorのプロパティに色をつける。
	// 返り値はvectorで要素は アクタースマポとサンプル点数のペア
    auto painterInfo = PolyPainter::info();
    painterInfo.numTargets = operationInfo.numTargets;
    painterInfo.numThreads = operationInfo.numThreads;
    painterInfo.sleepMsec = operationInfo.sleepMsec;
    painterInfo.quiet = guiConfig_->cuiConfig.quiet;
    auto actorTuples = ProceedOperation<PolyPainter>(painterInfo, polyDataTuples,
                                                     &cellObjMap_,
                                                     *simulation_->palette().get(),
#ifndef DISABLE_PANE_COLOR
                                                     fcData, colorPane_->lookupTable(),
#else
                                                     nullptr, vtkSmartPointer<vtkLookupTable>::New(),
#endif
                                                     guiConfig_);
	// アクター更新がキャンセルされた場合もやはりボタンだけ直して何もせずリターン。
	if(actorTuples.size() != polyDataTuples.size()) {
		ui->pushButtonUpdateView->setEnabled(true);
		return;
	}

    long incrementalDataKB = 0;  // 今回polyDataで増加したデータ量
	// レンダラへのセットとマップ更新
    for(const auto& actorTuple: actorTuples) {
        if(std::get<1>(actorTuple) != nullptr) {
            // targetActor->GetProperty()->SetRepresentationToWireframe(); //これでワイアフレーム化できる
            // NOTE 三角形ポリゴンのエッジを表示する場合。
            //	targetActor->GetProperty()->EdgeVisibilityOn();
            //	targetActor->GetProperty()->SetEdgeColor(1,0,1);
            const std::string &cname = std::get<0>(actorTuple);
            auto tmpActor = std::get<1>(actorTuple);
            renderer_->AddActor(tmpActor);
            auto objIt = cellObjMap_.find(cname);
            if(objIt != cellObjMap_.cend()) {
                objIt->second.actor_ = tmpActor;
                objIt->second.numRefPoints_ = std::get<2>(actorTuple);
                objIt->second.numRealPoints_ = std::get<3>(actorTuple);
                auto newDataSize = std::get<4>(actorTuple);
                incrementalDataKB += (newDataSize - objIt->second.polyDataSizeMB_*1000);
                objIt->second.polyDataSizeMB_ = newDataSize;
            } else {
                std::stringstream ess;
                ess << "No cell entry found in the cached map. Cell name =" << cname;
                throw std::runtime_error(ess.str());
            }
        }
    }

    timer.stop();
    mDebug() << "Polygon generation ended in." << timer.msec() << "msec";
	timer.clear();
	timer.start();


    // Widgetのアップデート関数を呼ぶ
    // ここまでで生成したpolydataの5〜9割に相当するメモリが＊さらに追加で＊消費される。
    // (多分GPUに転送する前に一旦コピーするのだと思われる)
    if(utils::getAvailMemMB() > incrementalDataKB*0.001) {
        updateQVTKWidget(isFirstCall_);
    } else {
        std::stringstream ss;
        ss << tr("Memory shotage in rendering cells").toStdString();
        ss << "\n(required = " << static_cast<long>(incrementalDataKB*0.001)
           << "MB, available = " << utils::getAvailMemMB() << "MB).\n\n";
        ss << tr("If you continue this process as is, swap-out will likely occur and"
                 " the PC speed will slow down (to near freezing in the worst case).\n\n").toStdString();
        ss << tr("Press \"Cancel\" to stop or \"OK\" to continue.");
        auto message = QString::fromStdString(ss.str());
        auto result = GMessageBox::warning(this, message, true, true);
        if(result == QMessageBox::Cancel) {
            // ここでupdateQVTKWidgetを呼ばなくても、マウス操作すればQVTKWidgetは更新され
            // レンダリングが実行されてしまうので、キャンセル時にはセルのactorの全削除も必要。
            // removeAllActorsはグリッド線などもすべて消えるのでだめ。cellObjs_のアクターを削除
            displayedCellNames_.clear();
            for(auto &cellObjPair: cellObjMap_) {
                renderer_->RemoveActor(cellObjPair.second.actor_);
                cellObjPair.second.actor_ = nullptr;
                cellObjPair.second.numRefPoints_ = 0;
                cellObjPair.second.numRealPoints_ = 0;
                cellObjPair.second.polyDataSizeMB_ = 0;
            }
            polyDataTuples.clear();  // ポリゴン生成失敗と同じ扱いにする。
        } else {
            updateQVTKWidget(isFirstCall_);
        }
    }

	timer.stop();
	mDebug() << "Renderer updated in " << timer.msec() << "msec.";

	// キャンセルされた場合は事後処理しない。
	if(!polyDataTuples.empty()) {
		isFirstCall_ = false;
		addingCellNames_.clear();
		removingCellNames_.clear();
#ifndef DISABLE_PANE_COLOR
        colorPane_->updateChangedState(false); // colorPaneの変更が反映されたのでchanged_をfalseに戻す。
#endif
	}

	ui->pushButtonUpdateView->setEnabled(true);
    emit updateGeomViewFinished();
}

void GeometryViewer::handleGuiConfigChanged()
{
    if(buttonBar_ && guiConfig_) buttonBar_->setCheckedAutoStateSave(guiConfig_->restoreState);
}


void GeometryViewer::handleFontChanged()
{
    // fontはQApplication::setFontの後になるようにQTimerで遅延実行する。
    QTimer::singleShot(0, [=](){
        const QFont &uiFont = settings::loadUiFont();
        const QFont &edFont = settings::loadEditorFont();

        this->setFont(uiFont);
        // cellPane_等はuiではなくGeometyrViewrのコンストラクタなどで動的に作成されたため
        // QApplication::setFontやGeometyViewer::setFont()が自動的には反映されない。
        ui->pushButtonUpdateView->setFont(uiFont);
        ui->pushButtonReload->setFont(uiFont);
        ui->checkBoxAutoDrawingVolume->setFont(uiFont);
        ui->checkBoxAutoResolution->setFont(uiFont);
        if(toolBox) toolBox->setFont(uiFont);
        //panes
        if(cellPane_)cellPane_->updateFont(uiFont);
        if(settingPane_) settingPane_->updateFont(uiFont, edFont);

    #ifndef    DISABLE_PANE_COLOR
        if(colorPane_) colorPane_->updateFont(uiFont, edFont);
    #endif
    #ifndef DISABLE_PANE_TRAJECTORY
        if(trajectoryPane_) trajectoryPane_->updateFont(uiFont, edFont);
    #endif

        if(buttonBar_) buttonBar_->showMaterialLegend(buttonBar_->isLegendEnabled());
    });
}






void GeometryViewer::openTrackFile(std::pair<inp::ptrack::FORMAT, std::string> formatAndFile)
{
#ifndef DISABLE_PANE_TRAJECTORY
    if(!trajectoryPane_) return;
    this->toolBox->setCurrentIndex(TRAJECTORY_PANE_INDEX);


    // この時点ではtrajectoryPane_は初期化はされているが、入力ファイルの全体完全読み取りが完了するまで
    //  trajectoryPane_自体がdisabledされているので飛跡ファイル読み込みはうまく行かない。
    // 入力ファイル本体の読み取りが終了し、trajectoryPane_が有効化されてeventLoopへ落ちてから
    // 粒子飛跡ファイルを読み込む。
    QTimer::singleShot(100, this, [=](){trajectoryPane_->openFile(formatAndFile.first, formatAndFile.second);});

#else
    (void) formatAndFile;
    return;
#endif
}




#include  <vtkTexture.h>
#include "gui/io/texturereader.hpp"

// セルの色だけを更新
void GeometryViewer::updateCellsColor(const std::set<std::string> &targetCellNames)
{
    if(!guiConfig_->bgTextureFileName.isEmpty()) {
        vtkSmartPointer<vtkTexture> texture;
        try {
            texture = create2DTexture(guiConfig_->bgTextureFileName);
        } catch (std::exception &e) {
            std::stringstream ss;
            ss << tr("Creating vtk texture failed. reason = ").toStdString() << e.what() << std::endl;
            GMessageBox::critical(this, QString::fromStdString(ss.str()));
            return;
        }
        renderer_->GradientBackgroundOff();
        renderer_->TexturedBackgroundOn();
        renderer_->SetBackgroundTexture(texture);
    } else if(guiConfig_->bgGradation == gconf::Gradation::VERTICAL) {
        renderer_->TexturedBackgroundOff();
        renderer_->GradientBackgroundOn();
        renderer_->SetBackground(static_cast<double>(guiConfig_->bgColor3D.r)/255,
                                 static_cast<double>(guiConfig_->bgColor3D.g)/255,
                                 static_cast<double>(guiConfig_->bgColor3D.b)/255);
        renderer_->SetBackground2(static_cast<double>(guiConfig_->bgColor3D_2.r)/255,
                                  static_cast<double>(guiConfig_->bgColor3D_2.g)/255,
                                  static_cast<double>(guiConfig_->bgColor3D_2.b)/255);
    } else {
        renderer_->TexturedBackgroundOff();
        renderer_->GradientBackgroundOff();
        renderer_->SetBackground(static_cast<double>(guiConfig_->bgColor3D.r)/255,
                                 static_cast<double>(guiConfig_->bgColor3D.g)/255,
                                 static_cast<double>(guiConfig_->bgColor3D.b)/255);
    }


#ifndef DISABLE_PANE_COLOR
	// スカラバーは必ず更新関数を呼ぶ。更新するかはcolorPane次第。どうせ更新コストは安い。
    colorPane_->updateScalarBar(renderer_);
#endif
    // legendも更新
    if(buttonBar_->isLegendEnabled()) buttonBar_->showMaterialLegend(true);
    if(buttonBar_->isGridEnabled()) {
        auto col = guiConfig_->gridColor3D;
        settingPane_->setCubeAxesColor(col.rf(), col.gf(), col.bf());
    }
#ifndef DISABLE_PANE_COLOR
    // ############ fieldDataの取得とチェック
	std::shared_ptr<const fd::FieldColorData> fcData;
	try {
		fcData = colorPane_->fieldColorData();
	} catch (std::exception &e) {
		mWarning() << e.what();
		ui->pushButtonUpdateView->setEnabled(true);
		return;
    }
#endif

	/*
	 * 今はRenderingWorkerの結果を引数にしてActorの生成・色つけをしているが、
	 * polygonの新規生成をせずに色だけ変えるのはどうすればよいか。
	 * ・セル名、polyData,サンプル点数のタプルが必要
	 *		セル名、サンプル点数はactorMap_にある。
	 *		polydataはactorから取得できるか？
	 * できる。
	 * vtkSmartPointer<vtkPolyData> part1 = vtkPolyData::SafeDownCast(actor->GetMapper()->GetInputAsDataSet());
	 * こんな感じ。ただしactorにinputがセットされたmapperがセットされていなければならない。
	 * セットされていない時のactor->GetMapper()返り値は？ ソースみると0が返りそう。if(Mapper)みたいな箇所があるから。
	 */
    std::vector<std::tuple<std::string, vtkSmartPointer<vtkPolyData>, int, int, long>> polyDataTuples;
    polyDataTuples.reserve(targetCellNames.size());
    for(const auto& cellName: targetCellNames) {
        if(cellObjMap_.at(cellName).actor_ == nullptr) continue;

		assert(cellObjMap_.find(cellName) != cellObjMap_.end());


		// actorは色変え前のものは削除しないと二重に表示される。
		renderer_->RemoveActor(cellObjMap_.at(cellName).actor_);

		const vtkSmartPointer<vtkActor> &actor = cellObjMap_.at(cellName).actor_;
		// 表示中セルなのでactorは当然inputをもったmapperを持っているはず
		assert(actor->GetMapper() != nullptr);
		assert(actor->GetMapper()->GetInputAsDataSet() != nullptr);
		vtkSmartPointer<vtkPolyData> poly = vtkPolyData::SafeDownCast(actor->GetMapper()->GetInputAsDataSet());
        polyDataTuples.emplace_back(cellName, poly, cellObjMap_.at(cellName).numRefPoints_, cellObjMap_.at(cellName).numRealPoints_, 0);
	}

    // ここからポリゴン着色
    OperationInfo operationInfo = PolyPainter::info();
    operationInfo.numTargets = polyDataTuples.size();
    operationInfo.numThreads = static_cast<size_t>(guiConfig_->cuiConfig.numThread);
//    operationInfo.numThreads = 0;
    operationInfo.sleepMsec = 50;
    operationInfo.quiet = guiConfig_->cuiConfig.quiet;

	auto actorTuples = ProceedOperation<PolyPainter>(operationInfo, polyDataTuples, &cellObjMap_,
                                                    *simulation_->palette().get(),
#ifndef DISABLE_PANE_COLOR
                                                    fcData, colorPane_->lookupTable(),
#else
                                                    nullptr, vtkSmartPointer<vtkLookupTable>::New(),
#endif
                                                    guiConfig_);

	// レンダラへのセット
	for(const auto& actorTuple: actorTuples) {
		if(std::get<1>(actorTuple) != nullptr) {
			// targetActor->GetProperty()->SetRepresentationToWireframe(); //これでワイアフレーム化できる
			// NOTE 三角形ポリゴンのエッジを表示する場合。
			//	targetActor->GetProperty()->EdgeVisibilityOn();
			//	targetActor->GetProperty()->SetEdgeColor(1,0,1);
			const std::string &tmpCellName = std::get<0>(actorTuple);
			auto tmpActor = std::get<1>(actorTuple);
			renderer_->AddActor(tmpActor);
			cellObjMap_.at(tmpCellName).actor_ = tmpActor;
			cellObjMap_.at(tmpCellName).numRefPoints_ = std::get<2>(actorTuple);
		}
	}
	updateQVTKWidget(isFirstCall_);
}


void GeometryViewer::updateQVTKWidget(bool doResetCamera)
{
	/*
	 *  vtkRenderer::ResetCameraを呼ぶと可視物体が表示される。
	 * 但し可視領域が再計算され、カメラ位置も変わる。
	 * https://public.kitware.com/pipermail/vtkusers/2015-August/091998.html
	 * It resets the camera so that all visible objects in the renderer are displayed,
	 * so it will overwrite the position that you set.
	 */
    // 初回の描画ではカメラ自動調整で強制描画しないと、マウス操作をするまで画面が更新されない。
    if(doResetCamera && renderer_) renderer_->ResetCamera();

    // Renderでメモリリークする話はある.がそこではopenglドライバ側の問題とされている
    //    https://discourse.vtk.org/t/vtkwin32openglrenderwindow-resize-memory-leak/5176/5
    // qvtkWidget_->customGetRenderWindow()->SetMultiSamples(0);  // 意味なし

    if(qvtkWidget_)qvtkWidget_->customRender();
}




picojson::value GeometryViewer::json() const
{
    picojson::object obj;
    obj.insert(std::make_pair(GeometryViewerSettings::jkey::GEOMETRYVIEWERSETTINGS, geomSettings_.json()));
    obj.insert(std::make_pair(CellPane::jkey::CELLPANE, cellPane_->json()));
    obj.insert(std::make_pair(ButtonBar::jkey::BUTTONBAR, buttonBar_->json()));
    obj.insert(std::make_pair(CellCutter::jkey::CELLCUTTER, cellCutter_.json()));
    // Opacityは直接ペインで設定していないので、ここでkeyをjkey::OPACITIES にしたpj::valueを作る。
    picojson::object  opacityObj;
    for(const auto &cellObjPair: cellObjMap_) {
        if(cellObjPair.second.opacity_  < 1) {
            opacityObj.insert(std::make_pair(cellObjPair.first, cellObjPair.second.opacity_));
        }
    }
    obj.insert(std::make_pair(jkey::OPACITIES, picojson::value(opacityObj)));
    return picojson::value(obj);
}
void GeometryViewer::restoreJson(const picojson::object &obj)
{
    namespace pj = picojson;
    geomSettings_ = GeometryViewerSettings::fromJson(obj.at(GeometryViewerSettings::jkey::GEOMETRYVIEWERSETTINGS));
    // パーツの復元
    if(cellPane_)cellPane_->restoreJson(obj.at(CellPane::jkey::CELLPANE));
    if(buttonBar_)buttonBar_->restoreJson(obj.at(ButtonBar::jkey::BUTTONBAR));
   // ButtonBarからペインへの反映
    if(settingPane_) {
        settingPane_->setGeomConfig(geomSettings_);
        if(buttonBar_) {
            settingPane_->showCubeAxes(buttonBar_->isGridEnabled());
            settingPane_->showArrows(buttonBar_->isArrowsEnabled());
        }
    }
    //セルカッター
    cellCutter_ = CellCutter::fromJsonObject(obj.at(CellCutter::jkey::CELLCUTTER).get<pj::object>());

    mDebug() << "Restored cell cutter ===" << cellCutter_.toInfoString();
    isFirstCall_ = false;

    auto oit = obj.find(jkey::OPACITIES);
    if(oit != obj.cend()) {
        for (const auto &op: oit->second.get<pj::object>()) {
            // first: stringセル名, second: pj::value
            auto it = cellObjMap_.find(op.first);
            if(it != cellObjMap_.cend()) it->second.opacity_ = op.second.get<double>();
        }
    }
    this->updateView(false, false);

}


