/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "settingpane.hpp"
#include "ui_settingpane.h"

#include <cmath>
#include <vtkTextProperty.h>
#include <vtkProperty.h>
#include <vtkRenderWindow.h>

#include "core/geometry/cell/boundingbox.hpp"
#include "core/utils/message.hpp"
#include "core/utils/numeric_utils.hpp"
#include "gui/subdialog/messagebox.hpp"
#include "gui/settings.hpp"

namespace {
//const double DEFAULT_NUM_PTS_CELL = 1000;
const double DEFAULT_NUM_SAMPLES = 5E+6; // 1Msamples total in default setting
}

const int SettingPane::DEFAULT_BB_SIZE = 50;



SettingPane::SettingPane(QWidget *parent, vtkSmartPointer<vtkRenderer> renderer) :
	QWidget(parent), ui(new Ui::SettingPane), renderer_(renderer),
	arrowAxesActor_(vtkSmartPointer<vtkAxesActor>::New()),
    cubeAxesActor_(vtkSmartPointer<vtkCubeAxesActor>::New())
{
	ui->setupUi(this);
    ui->comboBoxPolyDataAlgo->addItem(QString::fromStdString(polyDataAlgoToString(PolyDataAlgo::Auto)));
    ui->comboBoxPolyDataAlgo->addItem(QString::fromStdString(polyDataAlgoToString(PolyDataAlgo::FlyingEdges)));
    ui->comboBoxPolyDataAlgo->addItem(QString::fromStdString(polyDataAlgoToString(PolyDataAlgo::MarchingCubes)));

    setGeomConfig(GeometryViewerSettings());

////	ui->horizontalSliderRate->setValue(ui->spinBoxSampling->value());
//	ui->lineEditPointsPerCell->setText(QString::number(defaultConfig.numPoints()));
//	// ADVANCED設定値
//	ui->doubleSpinBoxSmoothingFactor->setValue(defaultConfig.smoothingFactor());
////	ui->doubleSpinBoxSmoothingFactor->setDisabled(true);
//	ui->spinBoxMemorySafetyFactor->setValue(defaultConfig.memoryUsagePercentLimit());


	// AXES
    // Unless SetUse2DMode(1), font functions of vtkTextProperty do not work.
    // But Z axis is not be drawn as long as ZAxisVisibilityOn() is called.
    cubeAxesActor_->SetUse2DMode(1);

//    for(size_t i = 0; i < 3; ++i) cubeAxesActor_->GetLabelTextProperty(i)->BoldOn();
    // Font size 16 pt is suitable for 72 dpi. proportional to screen dpi.
    constexpr double PT_PER_DPI = 16.0/72.0;
    int dpi = renderer_->GetRenderWindow()->GetDPI();
    int fontSize = dpi*PT_PER_DPI;
    for(size_t i = 0; i < 3; ++i) {
        cubeAxesActor_->GetLabelTextProperty(i)->BoldOn();
        cubeAxesActor_->GetLabelTextProperty(i)->SetFontSize(fontSize);
    }

    cubeAxesActor_->SetGridLineLocation(cubeAxesActor_->VTK_GRID_LINES_FURTHEST);
	cubeAxesActor_->SetCamera(renderer_->GetActiveCamera());
	cubeAxesActor_->GetTitleTextProperty(0)->SetColor(1.0, 0.0, 0.0);
    cubeAxesActor_->GetLabelTextProperty(0)->SetColor(1.0, 0.0, 0.0);
	cubeAxesActor_->GetTitleTextProperty(1)->SetColor(0.0, 1.0, 0.0);
	cubeAxesActor_->GetLabelTextProperty(1)->SetColor(0.0, 1.0, 0.0);
    cubeAxesActor_->GetTitleTextProperty(2)->SetColor(0.4, 0.4, 1.0);
    cubeAxesActor_->GetLabelTextProperty(2)->SetColor(0.4, 0.4, 1.0);
	cubeAxesActor_->DrawXGridlinesOn();
    cubeAxesActor_->DrawYGridlinesOn();
	cubeAxesActor_->DrawZGridlinesOn();
    cubeAxesActor_->XAxisVisibilityOn();
    cubeAxesActor_->YAxisVisibilityOn();
    cubeAxesActor_->ZAxisVisibilityOn();
    cubeAxesActor_->XAxisTickVisibilityOn();
    cubeAxesActor_->YAxisTickVisibilityOn();
    cubeAxesActor_->ZAxisTickVisibilityOn();
    cubeAxesActor_->XAxisMinorTickVisibilityOff();
    cubeAxesActor_->YAxisMinorTickVisibilityOff();
    cubeAxesActor_->ZAxisMinorTickVisibilityOff();



	// arrowをレンダリング領域にフィットさせる場合はdoublespinboxは無効化する
	ui->doubleSpinBoxArrowLength->setDisabled(ui->checkBoxFitArrowToRenderingRegion->isChecked());

	// ↓ これ結局this->updatePaneへ繋がれているけど、SettingPaneでは現在の最大BBがわからないからGeometryViewerを経由する。
    connect(ui->pushButtonAutoCalc, &QPushButton::pressed, this, &SettingPane::requestAutoCalcRegion);


    uiWidgets_ = std::vector<QWidget*> {
            this,
            ui->checkBoxFitArrowToRenderingRegion,
            ui->groupBoxAxesArrow, ui->groupBox_2, ui->groupBox_3, ui->groupBox_4,
            ui->labelArrowHeadRadius, ui->labelArrowLength, ui->labelMemorySafetyFactor,
            ui->label_4, ui->label_5, ui->label_6, ui->label_7, ui->label_8,
            ui->label_9, ui->label_10, ui->label_11, ui->label_2, ui->label,
            ui->pushButtonAutoCalc,

    };
    editorWidgets_ = std::vector<QWidget*>{
        ui->lineEditPointsPerCell, ui->lineEditRenderringRegionXmax, ui->lineEditRenderringRegionXmin,
        ui->lineEditRenderringRegionYmax, ui->lineEditRenderringRegionYmin, ui->lineEditRenderringRegionZmax,
        ui->lineEditRenderringRegionZmin, ui->spinBoxMemorySafetyFactor,
        ui->doubleSpinBoxArrowLength, ui->doubleSpinBoxHeadRadius, ui->doubleSpinBoxSmoothingFactor,
        ui->spinBoxMemorySafetyFactor, ui->doubleSpinBoxArrowLength, ui->doubleSpinBoxHeadRadius,
        ui->doubleSpinBoxSmoothingFactor, ui->doubleSpinBoxLatticeResolution
    };
}

SettingPane::~SettingPane() {delete ui;}
void SettingPane::retranslate() {ui->retranslateUi(this);}

// ペインの情報を更新する。
// regionのセットと
void SettingPane::updatePane(const geom::BoundingBox &maxbb)
{
	// 描画したいセルのBBが0というのは十分にあり得る。
	setRegionByBB(maxbb);
//    // ここで描画領域が確定したのでそれに合わせて分解能を設定する。
//    setAutomaticResolution();
}

void SettingPane::showCubeAxes(bool on)
{
	renderer_->RemoveActor(cubeAxesActor_);
	if(on) {
		std::array<double, 6> ranges;
		if(getRenderingRangeInput(true, &ranges)) {
            // Actorは一々newする必要はないはず。QVTKWidgetが更新されれば。
			cubeAxesActor_->SetBounds(ranges[0], ranges[1], ranges[2], ranges[3], ranges[4], ranges[5]);
            renderer_->AddActor(cubeAxesActor_);
		}
	}
    emit requestUpdateQVTKWidget(); // QVTKWidget更新関数が呼ばれないと描画には反映されない。
}


void SettingPane::setCubeAxesColor(double rf, double gf, double bf)
{
    cubeAxesActor_->GetXAxesLinesProperty()->SetColor(rf, gf, bf);
    cubeAxesActor_->GetYAxesLinesProperty()->SetColor(rf, gf, bf);
    cubeAxesActor_->GetZAxesLinesProperty()->SetColor(rf, gf, bf);
    cubeAxesActor_->GetXAxesGridlinesProperty()->SetColor(rf, gf, bf);
    cubeAxesActor_->GetYAxesGridlinesProperty()->SetColor(rf, gf, bf);
    cubeAxesActor_->GetZAxesGridlinesProperty()->SetColor(rf, gf, bf);
}

void SettingPane::showArrows(bool on)
{
	renderer_->RemoveActor(arrowAxesActor_);
	if(on){
		std::array<double, 3> arrowLengths{0, 0, 0};
		if(ui->checkBoxFitArrowToRenderingRegion->isChecked()) {
			std::array<double, 6> ranges;
			if(getRenderingRangeInput(true, &ranges)) {
				ranges[0] = ranges[2] = ranges[4] = 0;
				arrowLengths = decltype(arrowLengths){ranges[1] - ranges[0], ranges[3] - ranges[2], ranges[5] - ranges[4]};
			}
		} else {
			auto len = ui->doubleSpinBoxArrowLength->value();
			arrowLengths = decltype(arrowLengths){len, len, len};
		}

		if(arrowLengths[0] < 0 || arrowLengths[1] < 0 || arrowLengths[2] < 0) {
			// 矢印長さが負の場合描画領域にフィットさせない(できない)
			auto len = ui->doubleSpinBoxArrowLength->value();
			arrowLengths = decltype(arrowLengths){len, len, len};
			ui->checkBoxFitArrowToRenderingRegion->setChecked(false);
		}
		// ちゃんとQVTKWidgetがupdateされるのならActorは一々delte-and-newする必要は無いはず
		arrowAxesActor_->SetTotalLength(arrowLengths[0], arrowLengths[1], arrowLengths[2]);
		arrowAxesActor_->SetConeRadius(ui->doubleSpinBoxHeadRadius->value());
		renderer_->AddActor(arrowAxesActor_);
	}
    emit requestUpdateQVTKWidget();
}




#include <QSignalBlocker>
void SettingPane::setRenderingRegion(const std::array<double, 6> &arr)
{
	// GUIでRenderingRegionを変更する時以外はsignalをブロクする。
	QSignalBlocker blocker0(ui->lineEditRenderringRegionXmin);
	QSignalBlocker blocker1(ui->lineEditRenderringRegionXmax);
	QSignalBlocker blocker2(ui->lineEditRenderringRegionYmin);
	QSignalBlocker blocker3(ui->lineEditRenderringRegionYmax);
	QSignalBlocker blocker4(ui->lineEditRenderringRegionZmin);
	QSignalBlocker blocker5(ui->lineEditRenderringRegionZmax);
	ui->lineEditRenderringRegionXmin->setText(QString::number(arr[0]));
	ui->lineEditRenderringRegionXmax->setText(QString::number(arr[1]));
	ui->lineEditRenderringRegionYmin->setText(QString::number(arr[2]));
	ui->lineEditRenderringRegionYmax->setText(QString::number(arr[3]));
	ui->lineEditRenderringRegionZmin->setText(QString::number(arr[4]));
    ui->lineEditRenderringRegionZmax->setText(QString::number(arr[5]));
	Q_UNUSED(blocker0);
	Q_UNUSED(blocker1);
	Q_UNUSED(blocker2);
	Q_UNUSED(blocker3);
	Q_UNUSED(blocker4);
	Q_UNUSED(blocker5);
}





void SettingPane::setRegionByBB(const geom::BoundingBox &maxbb)
{
	using BB = geom::BoundingBox;
	std::array<double, 6> range = maxbb.range();
	static const std::vector<std::string> dirStrs{"-x", "+x", "-y", "+y", "-z", "+z"};
	// BBに無限大(計算不能)な部分があった場合規定の最大値に丸める
	for(size_t i = 0; i < 6; ++i) {
		if(std::abs(range.at(i)) > 0.1*BB::MAX_EXTENT) {
			range.at(i) = std::pow(-1, (i+1)%2)*DEFAULT_BB_SIZE;
			mWarning() << "Estimation of rendering region in " << dirStrs.at(i)
					   << " direction failed , applied =" << range.at(i);
		}
	}
	this->setRenderingRegion(range);
}

GeometryViewerSettings SettingPane::getGeomConfig()
{
	std::array<double, 6> region;
	getRenderingRangeInput(false, &region);

	double smFactor = ui->doubleSpinBoxSmoothingFactor->value();
	int msFactor = ui->spinBoxMemorySafetyFactor->value();
    auto algo = stringToPolyDataAlgo(ui->comboBoxPolyDataAlgo->currentText().toStdString());
    double resoFactor = ui->doubleSpinBoxLatticeResolution->value();
    return GeometryViewerSettings(numberOfPoints(), region, smFactor, msFactor, algo, resoFactor);
}



void SettingPane::setGeomConfig(const GeometryViewerSettings &geomConfig)
{
    // smapling points
    ui->lineEditPointsPerCell->setText(QString::number(geomConfig.numPoints()));
    // drawingRegion
    ui->lineEditRenderringRegionXmin->setText(QString::number(geomConfig.region().at(0)));
    ui->lineEditRenderringRegionXmax->setText(QString::number(geomConfig.region().at(1)));
    ui->lineEditRenderringRegionYmin->setText(QString::number(geomConfig.region().at(2)));
    ui->lineEditRenderringRegionYmax->setText(QString::number(geomConfig.region().at(3)));
    ui->lineEditRenderringRegionZmin->setText(QString::number(geomConfig.region().at(4)));
    ui->lineEditRenderringRegionZmax->setText(QString::number(geomConfig.region().at(5)));
    // smoothingFactor
    ui->doubleSpinBoxSmoothingFactor->setValue(geomConfig.smoothingFactor());
    ui->spinBoxMemorySafetyFactor->setValue(geomConfig.memoryUsagePercentLimit());
    ui->doubleSpinBoxLatticeResolution->setValue(geomConfig.latticeResolutionFactor());
}


size_t SettingPane::numberOfPoints()
{
	static const QString DEFAULT_MESSAGE = "\nDefault value("+ QString::number(GeometryViewerSettings().numPoints()) + ") was applied";
	bool ok = false;
	QString numStr = ui->lineEditPointsPerCell->text();
	double numPoints = numStr.toDouble(&ok);
	if(!ok) {
		QString message = "Number of sampling points should be a number, ex 10000 or 1e+4. input = "
							+ numStr + DEFAULT_MESSAGE;
        GMessageBox::warning(Q_NULLPTR, message, true);
		numPoints = GeometryViewerSettings().numPoints();
		ui->lineEditPointsPerCell->setText(QString::number(numPoints));
	}

	if(numPoints < 1) {
		numPoints = GeometryViewerSettings().numPoints();
		QString message = "Number of sampling points should be > 1. current = "
				+ QString::number(numPoints) + DEFAULT_MESSAGE;
        GMessageBox::warning(Q_NULLPTR, message, true);
	}
	if(numPoints > std::numeric_limits<size_t>::max()) {
		numPoints = GeometryViewerSettings().numPoints();
		QString message = "Number of sampling points is too large, should be < "
				+ QString::number(std::numeric_limits<size_t>::max())
				+ ". current = " + QString::number(numPoints) + DEFAULT_MESSAGE;
        GMessageBox::warning(Q_NULLPTR, message, true);
	}
	return static_cast<size_t>(numPoints);
}

int SettingPane::minimumNoScrollWidth() const
{
	// 一番長いのはsliderの部分
	int padsize = 15;
	return ui->lineEditPointsPerCell->width() + padsize*2;
}




void SettingPane::clear()
{

	renderer_->RemoveActor(arrowAxesActor_);
	renderer_->RemoveActor(cubeAxesActor_);

    GeometryViewerSettings gconf;
	ui->lineEditPointsPerCell->setText(QString::number(gconf.numPoints()));
	ui->spinBoxMemorySafetyFactor->setValue(gconf.memoryUsagePercentLimit());
	ui->doubleSpinBoxSmoothingFactor->setValue(gconf.smoothingFactor());
	auto range = gconf.region();
	ui->lineEditRenderringRegionXmin->setText(QString::number(range.at(0)));
	ui->lineEditRenderringRegionXmax->setText(QString::number(range.at(1)));
	ui->lineEditRenderringRegionYmin->setText(QString::number(range.at(2)));
	ui->lineEditRenderringRegionYmax->setText(QString::number(range.at(3)));
	ui->lineEditRenderringRegionZmin->setText(QString::number(range.at(4)));
	ui->lineEditRenderringRegionZmax->setText(QString::number(range.at(5)));   
}

void SettingPane::updateFont(const QFont &uiFont, const QFont &edFont)
{
    for(auto &wid: uiWidgets_) wid->setFont(uiFont);
    for(auto &wid: editorWidgets_) wid->setFont(edFont);
}



void SettingPane::setEnableArrowConfig(bool state)
{
	if(!ui->checkBoxFitArrowToRenderingRegion->isChecked()) {
		ui->labelArrowLength->setEnabled(state);
		ui->doubleSpinBoxArrowLength->setEnabled(state);
	}
	ui->doubleSpinBoxHeadRadius->setEnabled(state);
	ui->labelArrowHeadRadius->setEnabled(state);
	ui->checkBoxFitArrowToRenderingRegion->setEnabled(state);
}

void SettingPane::emitDisableAutoResolution() {	emit requestDisableAutoResolution();}

void SettingPane::emitDisableAutoRegion() {	emit requestDisableAutoRegion();}

/*!
 * LineEdit群に入力されている文字列から描画領域データを取得する。
 * LineEdit群に数値化できない文字列が入っている場合取得に失敗しfalseを返す。
 * @param[in] (warn) 失敗時MessageBoxで警告を出すフラグ
 * @param[out] (rangeArray) 取得結果を格納するstd::array<double,6>*
 * @return 領域データの取得に成功したらtrue
 */
bool SettingPane::getRenderingRangeInput(bool warn, std::array<double, 6> *rangeArray) const
{
	std::array<bool, 6> valueOks;
	std::array<std::string, 6> dirStrs{"xmin", "xmax", "ymin", "ymax", "zmin", "zmax"};
	std::array<QLineEdit*, 6> rangeEdits {
		ui->lineEditRenderringRegionXmin, ui->lineEditRenderringRegionXmax,
		ui->lineEditRenderringRegionYmin, ui->lineEditRenderringRegionYmax,
		ui->lineEditRenderringRegionZmin, ui->lineEditRenderringRegionZmax,
	};
	for(size_t i = 0; i < valueOks.size(); ++i) {
		rangeArray->at(i) = rangeEdits.at(i)->text().toDouble(&valueOks[i]);
		if(!valueOks.at(i)) {
			rangeArray->at(i) = -1*std::pow(-1, i)*DEFAULT_BB_SIZE;
			QString message = tr("Input for rendering region is invalid.")
					+ " input = " + rangeEdits.at(i)->text()
					+ " applied = " + QString::number(rangeArray->at(i));
            if(warn) GMessageBox::warning(Q_NULLPTR, message, true);
			// lineEditにも反映させる
			rangeEdits.at(i)->setText(QString::number(rangeArray->at(i)));
		}
	}
	// xmin,xmaxの大小関係も要チェック
	for(size_t i = 0; i < valueOks.size(); i+=2) {
		if(rangeArray->at(i) > rangeArray->at(i+1)) {
			double newMin = -1*std::pow(-1, i)*DEFAULT_BB_SIZE, newMax = std::pow(-1, i)*DEFAULT_BB_SIZE;
			QString message = tr("Upper limit is smaller than lower one. Default values applied\n")
					+ "(lower, upper) = (" + QString::number(rangeArray->at(i))
					+ ", " + QString::number(rangeArray->at(i+1)) + "),  "
					+ "applied = (" + QString::number(newMin) + ", " + QString::number(newMax) + ")";
            if(warn) GMessageBox::warning(Q_NULLPTR, message, true);
			rangeArray->at(i) = newMin;
			rangeArray->at(i+1) = newMax;
		}
	}
    assert(rangeArray->at(0) <= rangeArray->at(1));
    assert(rangeArray->at(2) <= rangeArray->at(3));
    assert(rangeArray->at(4) <= rangeArray->at(5));

	// 結局入力エラーはデフォルト値適用するようにしたので常にtrueが返ることにした。つまり返り値いらないんじゃね？
	return true;
}
