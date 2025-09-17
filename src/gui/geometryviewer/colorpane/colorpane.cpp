/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "colorpane.hpp"
#include "ui_colorpane.h"

#include <cassert>
#include <fstream>
#include <regex>
#include <sstream>

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>

#include <vtkTextProperty.h>

#include "core/fielddata/meshtallyheader.hpp"
#include "core/fielddata/meshtallydata.hpp"

#include "core/fielddata/xyzmeshtallydata.hpp"
#include "core/fielddata/fieldcolordata.hpp"
#include "core/utils/system_utils.hpp"
#include "core/utils/string_utils.hpp"
#include "core/utils/message.hpp"
#include "gui/subdialog/messagebox.hpp"
#include "gui/utils/guiutils.hpp"

namespace {
constexpr double MIN_VALUE = std::numeric_limits<double>::min()*100;

const double DEFAULT_BAR_WIDTH = 0.1;
const double DEFAULT_BAR_HEIGHT = 0.8;

const double DEFAULT_VBAR_XPOS = 1 - 1.5*DEFAULT_BAR_WIDTH;
const double DEFAULT_VBAR_YPOS = DEFAULT_BAR_WIDTH;
const double DEFAULT_HBAR_XPOS = DEFAULT_BAR_WIDTH - 0.05;
const double DEFAULT_HBAR_YPOS = DEFAULT_BAR_WIDTH - 0.05;

const QColor DEFAULT_MINCOLOR = QColor(0, 0, 255);
const QColor DEFAULT_MAXCOLOR = QColor(255, 0, 0);

}  // end anonymous namespace
void ColorPane::retranslate() {ui->retranslateUi(this);}

void ColorPane::updateFont(const QFont &uiFont, const QFont &edFont)
{
    for(auto &wid: uiWidgets_) wid->setFont(uiFont);
    for(auto &wid: edWidgets_) wid->setFont(edFont);
}

ColorPane::ColorPane(QWidget *parent) :
	QWidget(parent),
    ui(new Ui::ColorPane), changed_(false),
    scalarBar_(vtkSmartPointer<vtkScalarBarActor>::New()),
    lookupTable_(vtkSmartPointer<vtkLookupTable>::New())
{
	ui->setupUi(this);
    gutils::setWidgetColor(DEFAULT_MINCOLOR, ui->pushButtonMinColor);
    gutils::setWidgetColor(DEFAULT_MAXCOLOR, ui->pushButtonMaxColor);
    updateColorLookupTable();

    scalarBar_->SetLookupTable(lookupTable_);
	scalarBar_->SetWidth(DEFAULT_BAR_WIDTH);
	scalarBar_->SetHeight(DEFAULT_BAR_HEIGHT);

	ui->doubleSpinBoxBarWidth->setValue(scalarBar_->GetWidth());
	ui->doubleSpinBoxBarHeight->setValue(scalarBar_->GetHeight());

	// ファイルを有効化するかはcheckBoxUseFileにかかっている
	connect(ui->checkBoxUseFile, &QCheckBox::toggled, this, &ColorPane::enableWidgets);
	// 更新通知のchanged_変更はuiファイルの方でconnectする。（読み込み成功時のみこのファイルで対応。uiでは読み込み成功不成功はわからないから）
	// Legend関係はchanged_にカウントしない。legendはupdateボタン押すと必ず更新にするから。

	connect(ui->groupBoxLegend, &QGroupBox::toggled, this, &ColorPane::requestShowLegend);

    // comboboxes and their labels are always linked.
    // QCombobox::currentIndexChanged requires overload macro. See https://doc.qt.io/qt-5/qcombobox.html#currentIndexChanged
    connect(ui->comboBoxERange, QOverload<int>::of(&QComboBox::currentIndexChanged),
            [=](int i){
                Q_UNUSED(i);
                this->setChanged();
                ui->labelERange->setEnabled(ui->comboBoxERange->count() != 0);
        });
    connect(ui->comboBoxTallyNames, QOverload<int>::of(&QComboBox::currentIndexChanged),
        [=](int i){
            ui->labelTallyName->setEnabled(ui->comboBoxTallyNames->count() != 0);
            if(i >= 0) {
                QString name = ui->comboBoxTallyNames->itemText(i);
                changeCurrentTallyData(meshTallyMap_.at(name.toStdString()));
            }
        });

    uiWidgets_ = std::vector<QWidget*>{
            this,
            ui->checkBoxInterpolation, ui->checkBoxLogScale, ui->checkBoxUseFile, ui->checkBoxUseMinValue,
            ui->groupBoxColors, ui->groupBoxLegend, ui->groupBoxUserDefinedRange, ui->groupBox_2,
            ui->label, ui->labelDataInfo, ui->labelERange, ui->labelFieldDataInfo, ui->labelFieldFileName,
            ui->labelTallyName, ui->label_2, ui->label_3, ui->label_4, ui->label_5, ui->label_6, ui->label_7,
            ui->label_8, ui->label_9,
            ui->pushButtonClearFile, ui->pushButtonMaxColor, ui->pushButtonMinColor, ui->pushButtonSelectFile,
    };
    edWidgets_ = std::vector<QWidget*>{
            ui->doubleSpinBoxBarHeight, ui->doubleSpinBoxBarWidth,
            ui->lineEditLegendTitle, ui->lineEditRangeMax, ui->lineEditRangeMin,
            ui->spinBoxFontSize, ui->spinBoxNumTics,
            ui->comboBoxERange, ui->comboBoxTallyNames,
    };
}

ColorPane::~ColorPane() {delete ui;}

// currentMeshData_は廃止する。currentTallyDataとui->erangeから求める。
std::shared_ptr<const fd::AbstractMeshFieldValues> ColorPane::meshData() const
{
    if(currentTallyData_->fieldValues().empty()) {
        mWarning() << "Tally field value data is empty.";
        return std::shared_ptr<const fd::AbstractMeshFieldValues>();
    } else {
        int erangeIndex = ui->comboBoxERange->currentIndex();
        if(erangeIndex >= 0) {
            return currentTallyData_->fieldValues().at(erangeIndex);
        } else {
            mWarning() << "current erange combobox is empty.";
            return std::shared_ptr<const fd::AbstractMeshFieldValues>();
        }
    }
}

QString ColorPane::scalarBarTitle() const {return ui->lineEditLegendTitle->text();}
int ColorPane::numTics() const {return ui->spinBoxNumTics->value();}
bool ColorPane::useFieldDataChecked() const {return static_cast<bool>(currentDataAbsPath_);}
bool ColorPane::isScalarBarEnabled() const {return ui->groupBoxLegend->isChecked();}

std::shared_ptr<const fd::FieldColorData> ColorPane::fieldColorData() const
{
    if(!ui->checkBoxUseFile->isChecked()) return std::shared_ptr<const fd::FieldColorData>();
	std::shared_ptr<double> lower, upper;
    auto meshData = this->meshData();
	bool isLog = false;
	bool useInterpolation = false;
    bool useMinValue = false;
    if(currentDataAbsPath_) {
        isLog = ui->checkBoxLogScale->isChecked();
		useInterpolation = ui->checkBoxInterpolation->isChecked();
        useMinValue = ui->checkBoxUseMinValue->isChecked();
		QString lowerStr = ui->lineEditRangeMin->text();
		QString upperStr = ui->lineEditRangeMax->text();
		bool ok = true;

		if(!lowerStr.isEmpty()) {
			double lowerValue = lowerStr.toDouble(&ok);
			if(!ok) {
                mWarning() << "Field data's lower limit contains invalid character(s) str = " << lowerStr.toStdString();
//                GMessageBox::warning(nullptr, tr("Warning"), tr("User defined lower limit contains invalid character(s) str = ") + lowerStr, true);
			} else {
				lower = std::make_shared<double>(lowerValue);
                mDebug() << "user-defined lower bound ===" << *lower.get();
                fd::AbstractMeshFieldValues::MIN_VALUE = lowerValue;
			}
		}
		if(!upperStr.isEmpty()) {
			double upperValue = upperStr.toDouble(&ok);
            if(!ok) {
                mWarning() << "Field data's upper limit contains invalid character(s) str=" << upperStr.toStdString();
//                GMessageBox::warning(nullptr, tr("Warning"), tr("User defined upper limit contains invalid character(s) str = ") + upperStr, true);
			} else {
				upper = std::make_shared<double>(upperValue);
                mDebug() << "user-defined upper bound ===" << *upper.get();
			}
		}
        // ここからlookupTableの更新
        double tablelower = (lower) ? *lower.get() : meshData->getMin();
        double tableupper = (upper) ? *upper.get() : meshData->getMax();
        // 下限と上限の大きさチェック
        if(tablelower > tableupper) {
            auto oldlower = tablelower, oldupper = tableupper;
            tablelower = meshData->getMin();
            tableupper = meshData->getMax();
            mWarning() << "In the scalar field data, lower bound is larger than upper bound. lower, upper ="
                       << oldlower << oldupper << "\nAuto scaling was used instead. low, up=" << tablelower << tableupper;
        }
        if(isLog) {
            // "tablelower" cannot not be less than MIN_VALUE, because meshData->getMin() returns more than 0.
            assert(tablelower > MIN_VALUE);
            tablelower = std::log10(tablelower);
            tableupper = std::log10(tableupper);
        }
        lookupTable_->SetTableRange (tablelower, tableupper);
        lookupTable_->Build();
	}
    return std::make_shared<fd::FieldColorData>(meshData, isLog, useInterpolation, useMinValue);
}

void ColorPane::clear()
{
    meshTallyMap_.clear();
    currentTallyData_.reset();
    currentDataAbsPath_.reset();
	ui->labelFieldDataInfo->setText("");
    ui->labelFieldFileName->setText("");
    ui->comboBoxERange->clear();
    ui->comboBoxTallyNames->clear();
	enableWidgets(false);
	ui->checkBoxUseFile->setChecked(false);
}


// ファイル選択ボタン以外の有効化無効化
void ColorPane::enableWidgets(bool flag)
{
    ui->labelTallyName->setDisabled(!flag);
    ui->labelERange->setDisabled(!flag);
    ui->comboBoxERange->setDisabled(!flag);
    ui->comboBoxTallyNames->setDisabled(!flag);
    ui->groupBoxColors->setDisabled(!flag);
	ui->groupBoxUserDefinedRange->setDisabled(!flag);
	ui->groupBoxLegend->setDisabled(!flag);
	ui->checkBoxLogScale->setDisabled(!flag);
	ui->checkBoxInterpolation->setDisabled(!flag);
    ui->checkBoxUseMinValue->setDisabled(!flag);
//    ui->checkBoxUseFile->setDisabled(!flag);
	ui->pushButtonClearFile->setDisabled(!flag);
	ui->labelDataInfo->setDisabled(!flag);
	ui->labelFieldDataInfo->setDisabled(!flag);
    ui->labelFieldFileName->setDisabled(!flag);
}

void ColorPane::updateColorLookupTable()
{
    auto minColor = gutils::getWidgetColor(ui->pushButtonMinColor);
    auto maxColor = gutils::getWidgetColor(ui->pushButtonMaxColor);
    lookupTable_->SetHueRange (minColor.hsvHueF(), maxColor.hsvHueF());
    lookupTable_->SetSaturationRange (minColor.hsvSaturationF(), maxColor.hsvSaturationF());
    lookupTable_->SetValueRange (minColor.valueF(), maxColor.valueF());
    lookupTable_->Build();
}

void ColorPane::selectFile()
{
    namespace stf = std::filesystem;
    QString meshTalFile  = QFileDialog::getOpenFileName(this, tr("Select field (mesh tally) file"),
                                                        currentDataAbsPath_ ? QString::fromStdString(currentDataAbsPath_->string()) : "");
    if(meshTalFile.isEmpty()) return;
    if(currentDataAbsPath_ && currentDataAbsPath_->string() == meshTalFile.toStdString()) return;
    currentDataAbsPath_ = std::make_shared<const stf::path>(meshTalFile.toStdString());
	/*
	 * ファイル選択時にenableするのはcheckBoxUseFileだけ。
	 * checkBoxUseFileがチェックされたら他widgetをenableする。
	 * QFileDialogがキャンセルされた場合何もせずにリターンは↑でk実施済みなのでここで考える必要はない。
	 */
    if(!currentDataAbsPath_) {
		ui->checkBoxUseFile->setEnabled(false);
		return;
   } else {
		setChanged();
		ui->checkBoxUseFile->setEnabled(true);
		ui->checkBoxUseFile->setChecked(true);
		if(ui->checkBoxUseFile->isChecked()) enableWidgets(true);
   }

    if(currentDataAbsPath_->is_relative()) currentDataAbsPath_ = std::make_shared<const stf::path>(stf::absolute(*currentDataAbsPath_));

    /*
     * 先にタリーのヘッダを読み取って、tally値データは使用前に必要に応じてアクセスすれば良い、
     * と思ったがMCNPのmeshtallyファイル構造だとヘッダの取得にファイル全体をパースする必要が有るので
     * 結局その時に全データ読み込んだほうが効率がいい(メモリ使用量を除いて)。
     * ヘッダだけ読めるような構造化されたファイルでなければ、ヘッダ先読みするのは無駄。
     */
#ifndef FATAL_ABORT
    try {
#endif
        meshTallyMap_ = fd::MeshTallyData::readFromFile(currentDataAbsPath_);
        if(meshTallyMap_.empty()) throw std::runtime_error("Tally data is empty.");
#ifndef FATAL_ABORT
    } catch (std::exception &e) {
        std::stringstream ss;
        ss << currentDataAbsPath_->string()
           << " is not a valid mesh tally file. reason = " << e.what();
        GMessageBox::critical(this, QString::fromStdString(ss.str()), true);
    }
#endif
    // init GUI
    ui->comboBoxTallyNames->clear();
    for(auto it = meshTallyMap_.cbegin(); it != meshTallyMap_.cend(); ++it) {
        ui->comboBoxTallyNames->addItem(QString::fromStdString(it->first));
    }
    auto initialTalllyData = meshTallyMap_.at(ui->comboBoxTallyNames->currentText().toStdString());
    changeCurrentTallyData(initialTalllyData);
}

void ColorPane::setChanged() {changed_ = true;}


void ColorPane::changeMinColor()
{
    auto currentColor = gutils::getWidgetColor(ui->pushButtonMinColor);
    gutils::chooseAndSetColor(this, currentColor, ui->pushButtonMinColor);
    updateColorLookupTable();
}

void ColorPane::changeMaxColor()
{
    auto currentColor = gutils::getWidgetColor(ui->pushButtonMaxColor);
    gutils::chooseAndSetColor(this, currentColor, ui->pushButtonMaxColor);
    updateColorLookupTable();
}


/*
 * Change current tally.
 *
 * 1. update currentTallyData_
 * 2. update current index of combBoxTallyNames
 * 3. update current erange of comboBoxERange
 *
 */
void ColorPane::changeCurrentTallyData(const std::shared_ptr<const fd::MeshTallyData> talData)
{
    if(currentTallyData_ == talData) return;
    setChanged();
    currentTallyData_ = talData;
    if(!currentTallyData_) {
        mWarning() << "current tally data is empty.";
        return;
    }
    auto index = ui->comboBoxTallyNames->findText(QString::fromStdString(currentTallyData_->header()->name));
    if(index < 0) {
        mWarning() << "Tally name not found in the GUI combobox";
        return;
    } else {
        ui->comboBoxTallyNames->setCurrentIndex(index);
    }
    ui->labelFieldDataInfo->setText(QString::fromStdString(currentTallyData_->header()->info()));

    ui->comboBoxERange->clear();
    for(size_t i = 0; i < currentTallyData_->header()->energyGrid().size()-1; ++i) {
        ui->comboBoxERange->insertItem(static_cast<int>(i), QString::fromStdString(currentTallyData_->header()->energyRangeStr(i)));
    }
    ui->comboBoxERange->setCurrentIndex(0);
}


void ColorPane::updateChangedState(bool state) {changed_ = state;}


bool ColorPane::updateScalarBar(vtkSmartPointer<vtkRenderer> renderer)
{
	//  SetUnconstrainedしないと horizontal時にフォントサイズがでかくなる。
	int fontSize = ui->spinBoxFontSize->value();
	if(fontSize > 0) {
		scalarBar_->GetLabelTextProperty()->SetFontSize(fontSize);
        scalarBar_->GetTitleTextProperty()->SetFontSize(fontSize);
        scalarBar_->SetUnconstrainedFontSize(true);  // fontsize固定
	}

    if(ui->checkBoxUseFile->isChecked() && currentDataAbsPath_ && !currentDataAbsPath_->string().empty()  && ui->groupBoxLegend->isChecked()) {
        renderer->RemoveActor2D(scalarBar_);
		scalarBar_->SetLookupTable(lookupTable_);
        auto titleStr = ui->lineEditLegendTitle->text().toStdString();
        if(ui->checkBoxLogScale->isChecked()) titleStr += " log10";
        scalarBar_->SetTitle(titleStr.c_str());
		scalarBar_->SetNumberOfLabels(ui->spinBoxNumTics->value());
		scalarBar_->SetWidth(ui->doubleSpinBoxBarWidth->value());
		scalarBar_->SetHeight(ui->doubleSpinBoxBarHeight->value());

		// TODO verticalでも幅を広げると短くなる。
		if(ui->radioButtonScalarBarV->isChecked()) {
            scalarBar_->SetOrientationToVertical();
			scalarBar_->GetPositionCoordinate()->SetValue(DEFAULT_VBAR_XPOS, DEFAULT_VBAR_YPOS);

        } else {
            scalarBar_->SetOrientationToHorizontal();
			scalarBar_->GetPositionCoordinate()->SetValue(DEFAULT_HBAR_XPOS, DEFAULT_HBAR_YPOS);
			scalarBar_->GetPosition2Coordinate()->SetValue(DEFAULT_HBAR_XPOS + scalarBar_->GetHeight(), DEFAULT_HBAR_YPOS + scalarBar_->GetWidth());
       }

        renderer->AddActor2D(scalarBar_);
		return true;
    } else {
        renderer->RemoveActor2D(scalarBar_);
		return false;
	}
}




