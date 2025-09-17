/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "guiconfigdialog.hpp"
#include "ui_guiconfigdialog.h"


#include <algorithm>
#include <unordered_map>

#include <QColorDialog>
#include <QFileDialog>
#include <QFontMetrics>
#include <QDebug>
#include <QString>
#include <QTableWidgetItem>

#include "core/utils/message.hpp"
#include "gui/config/guiconfig.hpp"
#include "gui/config/detailedcolordialog.hpp"

#include "gui/settings.hpp"
#include "gui/utils/guiutils.hpp"

namespace {

constexpr int MAT_COL_NUMBER = 0;
constexpr int ALIAS_COL_NUMBER = 1;
constexpr int FSCALE_COL_NUMBER = 2;
constexpr int COLOR_COL_NUMBER = 3;


}




gconf::GuiConfigDialog::GuiConfigDialog(QWidget *parent,
                                 const GuiConfig &gconf,
                                 const matcolor_map_type &initialColorMap,
                                 const matcolor_map_type &defaultColorMap) :
    QDialog(parent), ui(new Ui::GuiConfigDialog),
    initialColorMap_(initialColorMap), defaultColorMap_(defaultColorMap)
{
    ui->setupUi(this);
    setDefault();
    ui->pushButtonGetXsdir->setFixedWidth(2*QFontMetrics(settings::loadUiFont()).horizontalAdvance(".."));

	// 初期化・コネクト
	// ########## color
	// bg
	// material
    connect(ui->tableWidgetColor, &QTableWidget::itemPressed, this, &GuiConfigDialog::handleItemPressed);

    setConfigToGui(gconf); // guiに設定を反映させる
    std::pair<int, QSize> indexAndSize = settings::loadGuiconfigDialogState();
    if(indexAndSize.second != QSize(0,0)) {
        this->resize(indexAndSize.second);
        ui->tabWidget->setCurrentIndex(indexAndSize.first);
    }

#ifdef DISABLE_TAB_XSVIEW
    ui->groupBoxCrossSection->hide();
#endif
}



gconf::GuiConfigDialog::~GuiConfigDialog()
{
    settings::saveGuiconfigDialogState(ui->tabWidget->currentIndex(), this->size());
    delete ui;
}

gconf::GuiConfig gconf::GuiConfigDialog::currentConfig() const
{
	GuiConfig gconf;
	gconf.cuiConfig.numThread = ui->spinBoxThreads->value();
	QString modeStr = ui->comboBoxMcMode->itemText(ui->comboBoxMcMode->currentIndex());
	gconf.cuiConfig.mode = inp::stringToMcMode(modeStr.toStdString());
	gconf.cuiConfig.xsdir = ui->lineEditXsdir->text().toStdString();
	gconf.cuiConfig.noXs = !ui->checkBoxReadXs->isChecked();
	gconf.cuiConfig.verbose = ui->checkBoxVerbose->isChecked();
    gconf.restoreState = ui->checkBoxRestore->isChecked();
//    gconf.drawImmediately = ui->checkBoxDrawImmediately->isChecked();

	// ################ COLOR
    gconf.cuiConfig.colorChangingRatio = colorChangingRatio_;
    gconf.diffuseLightIntensity = diffuseLightIntensity_;
    gconf.ambientLightIntensity = ambientLightIntensity_;
    gconf.bgGradation = bgGradation_;
    gconf.bgColor3D = bgColor3D_;
    gconf.bgColor3D_2 = bgColor3D_2_;
    gconf.gridColor3D =  gridColor3D_;
    gconf.bgTextureFileName = bgTextureFileName_;


    // palette
    gconf.cuiConfig.colorMap.clear();
	for(int rowIndex = 0; rowIndex < ui->tableWidgetColor->rowCount(); ++rowIndex) {
		auto matItem = ui->tableWidgetColor->item(rowIndex, MAT_COL_NUMBER);
        auto colItem = ui->tableWidgetColor->item(rowIndex, COLOR_COL_NUMBER);
        auto aliasItem = ui->tableWidgetColor->item(rowIndex, ALIAS_COL_NUMBER);
        auto fscaleItem = ui->tableWidgetColor->item(rowIndex, FSCALE_COL_NUMBER);
        if(!matItem || matItem->text().isEmpty()) {
			mWarning() << "Material name is empty in color table, row index =" << rowIndex << ", Ignored.";
			continue;
        } else if (!colItem) {
            mWarning() << "Color is not set, row index =" << rowIndex << ", Ignored.";
            continue;
		} else {
            QColor qc = colItem->background().color();
			auto mName = matItem->text().toStdString();
            auto col = std::make_shared<const img::Color>(qc.red(), qc.green(), qc.blue(), qc.alpha());
            std::string aliasName = aliasItem ? aliasItem->text().toStdString() : "";
            QString scaleStr = (fscaleItem) ? fscaleItem->text() : "";
            bool ok = true;
            double fontScale = scaleStr.toDouble(&ok);
            if(!ok) fontScale = 1.0;
            gconf.cuiConfig.colorMap.emplace(mName, img::MaterialColorData(mName, aliasName, fontScale, col));
		}
	}


	// ################ advanced
	gconf.cuiConfig.timeoutBB = ui->spinBoxBBTimeout->value();
    gconf.maxInfoLines = ui->spinBoxMaxLines->value();
    gconf.infoFontSize = ui->spinBoxFontSize->value();
    return gconf;
}

gconf::GuiConfig gconf::GuiConfigDialog::getGuiConfig(
        const GuiConfig &gconf,
        const GuiConfigDialog::matcolor_map_type &initialMap,
        const GuiConfigDialog::matcolor_map_type &defaultMap
        )
{
    GuiConfigDialog gcd(Q_NULLPTR, gconf, initialMap, defaultMap);
    auto result = gcd.exec();
    return (result == QDialog::Accepted) ? gcd.currentConfig() : gconf;
}


#include <QDebug>
void gconf::GuiConfigDialog::setConfigToGui(const GuiConfig &gconf)
{
    // 詳細設定はこのwidgetで持ちきれないのでprivate変数で保持する。
    colorChangingRatio_ = gconf.cuiConfig.colorChangingRatio;
    diffuseLightIntensity_ = gconf.diffuseLightIntensity;
    ambientLightIntensity_ = gconf.ambientLightIntensity;
    bgGradation_ = gconf.bgGradation;
    bgColor3D_ = gconf.bgColor3D;
    bgColor3D_2_ = gconf.bgColor3D_2;
    gridColor3D_ = gconf.gridColor3D;
    bgTextureFileName_ = gconf.bgTextureFileName;

	// ########################  General
	//ui->checkBoxIntegerName->setChecked(gconf.cuiConfig.useIntegerName);
	// thread
	ui->spinBoxThreads->setValue(gconf.cuiConfig.numThread);
	// Mc mode
	std::unordered_map<McMode, int> comboMap;
	int index = 0;
    ui->comboBoxMcMode->clear();
    for(const auto&mode: SUPPORTED_MCMODE_LIST) {
		comboMap.emplace(mode, index++);
		ui->comboBoxMcMode->addItem(QString::fromStdString(inp::getModeString(mode)),
									static_cast<int>(mode));
	}
	ui->comboBoxMcMode->setCurrentIndex(comboMap.at(gconf.cuiConfig.mode));

    // verbose, xsdir, noXs
    ui->checkBoxRestore->setChecked(gconf.restoreState);
//    ui->checkBoxDrawImmediately->setChecked(gconf.drawImmediately);
    ui->checkBoxVerbose->setChecked(gconf.cuiConfig.verbose);
	ui->lineEditXsdir->setText(QString::fromStdString(gconf.cuiConfig.xsdir));
	ui->checkBoxReadXs->setChecked(!gconf.cuiConfig.noXs);


	// #######################  Color
//    ui->spinBoxDiffuseLightIntensity->setValue(gconf.diffuseLightIntensity);
//    ui->spinBoxAmbientLightIntensity->setValue(gconf.ambientLightIntensity);
//	// BG
//	QColor bgColor(gconf.bgColor3D.r, gconf.bgColor3D.g, gconf.bgColor3D.b);
//	gutils::setWidgetColor(bgColor, ui->pushButtonBackgroundColor);
//    QColor gridColor(gconf.gridColor3D.r, gconf.gridColor3D.g, gconf.gridColor3D.b);
//    gutils::setWidgetColor(gridColor, ui->pushButtonGridColor);
//    // density
//    double colorRatio = std::abs(gconf.cuiConfig.colorChangingRatio);
//    ui->radioButtonChangeValue->setChecked(gconf.cuiConfig.colorChangingRatio > 0);
//    ui->radioButtonChangeSaturation->setChecked(gconf.cuiConfig.colorChangingRatio <= 0);
//    ui->groupBoxColorByDensity->setChecked(colorRatio <= 1);
//    ui->spinBoxColorDensPercent->setValue(static_cast<int>(std::round(colorRatio*100)));

    // material
    // セル用色テーブルはダイアログのtableから一旦すべて削除する。
    for(int i = ui->tableWidgetColor->rowCount()-1; i >= 0; --i) {
        ui->tableWidgetColor->removeRow(i);
    }
    QFontMetrics fontMs = QFontMetrics(this->uiFont_);
    // 列幅の調整。列幅は列タイトルと中身のサイズの大きい方とする。
    int matNameWidth = fontMs.horizontalAdvance(ui->tableWidgetColor->horizontalHeaderItem(MAT_COL_NUMBER)->text());
    int aliasWidth = fontMs.horizontalAdvance(ui->tableWidgetColor->horizontalHeaderItem(ALIAS_COL_NUMBER)->text());
    int fsWidth = fontMs.horizontalAdvance(ui->tableWidgetColor->horizontalHeaderItem(FSCALE_COL_NUMBER)->text());
    QString buff;
    for(const auto &colorMapPair: gconf.cuiConfig.colorMap) {
        buff = QString::fromStdString(colorMapPair.second.matName());
        matNameWidth = std::max(matNameWidth, fontMs.horizontalAdvance(buff));
        buff = QString::fromStdString(colorMapPair.second.aliasName());
        aliasWidth = std::max(aliasWidth, fontMs.horizontalAdvance(buff));
        buff = QString::number(colorMapPair.second.printSize());
        fsWidth = std::max(fsWidth, fontMs.horizontalAdvance(buff));
    }
//    mDebug() << "mat,alias,fs width===" << matNameWidth << aliasWidth << fsWidth;
    constexpr int OFFSET = 10;
    constexpr int MAX_COL_WIDTH = 200;
    matNameWidth = std::min(matNameWidth, MAX_COL_WIDTH);
    aliasWidth = std::min(aliasWidth, MAX_COL_WIDTH);
    fsWidth = std::min(fsWidth, MAX_COL_WIDTH);
    ui->tableWidgetColor->setColumnWidth(MAT_COL_NUMBER, matNameWidth + OFFSET);
    ui->tableWidgetColor->setColumnWidth(ALIAS_COL_NUMBER, aliasWidth + OFFSET);
    ui->tableWidgetColor->setColumnWidth(FSCALE_COL_NUMBER, fsWidth + OFFSET);


	for(const auto &colorMapPair: gconf.cuiConfig.colorMap) {
		int rowNumber = ui->tableWidgetColor->rowCount();
		ui->tableWidgetColor->insertRow(rowNumber);

		// material名
		const std::string &matName = colorMapPair.first;
		auto itemMatname = new QTableWidgetItem(QString::fromStdString(matName));
        itemMatname->setFlags(itemMatname->flags() ^ Qt::ItemIsEditable ^Qt::ItemIsSelectable);
		ui->tableWidgetColor->setItem(rowNumber, MAT_COL_NUMBER, itemMatname);

        const img::MaterialColorData &matColData =colorMapPair.second;
		// 色
        QTableWidgetItem *itemColorCell = new QTableWidgetItem("");
        auto color = matColData.color();
        itemColorCell->setBackground(QColor(color->r, color->g, color->b, color->a));
        // selected状態になると色がわかりづらいので非selectable
        itemColorCell->setFlags(itemColorCell->flags() & ~Qt::ItemIsSelectable);
        ui->tableWidgetColor->setItem(rowNumber, COLOR_COL_NUMBER, itemColorCell);
        // 別名
        const std::string &aliasName = matColData.aliasName();
        auto itemAlias = new QTableWidgetItem(QString::fromStdString(aliasName));
        ui->tableWidgetColor->setItem(rowNumber, ALIAS_COL_NUMBER, itemAlias);
        // fontScale
        double fontScale = matColData.printSize();
        auto itemFontScale = new QTableWidgetItem(QString::number(fontScale));
        ui->tableWidgetColor->setItem(rowNumber, FSCALE_COL_NUMBER, itemFontScale);

	}


	// ####################### Advanced
	ui->spinBoxBBTimeout->setValue(gconf.cuiConfig.timeoutBB);
    ui->spinBoxMaxLines->setValue(gconf.maxInfoLines);
    ui->spinBoxFontSize->setValue(gconf.infoFontSize);


	ui->labelOpenGL->setText("");
}

//void gconf::GuiConfigDialog::chooseBgColor()
//{
//	auto currentColor = gutils::getWidgetColor(ui->pushButtonBackgroundColor);
//    gutils::chooseAndSetColor(this, currentColor, ui->pushButtonBackgroundColor);
//}

//void gconf::GuiConfigDialog::chooseGridColor()
//{
//    auto currentColor = gutils::getWidgetColor(ui->pushButtonGridColor);
//    gutils::chooseAndSetColor(this, currentColor, ui->pushButtonGridColor);
//}


// ######################## 以下 private ルーチン

void gconf::GuiConfigDialog::chooseXsdir()
{
	QString fileName = QFileDialog::getOpenFileName(this, tr("Select xsdir file"), ".");
	if(!fileName.isEmpty()) {
		ui->lineEditXsdir->setText(fileName);
	}
}


void gconf::GuiConfigDialog::handleItemPressed(QTableWidgetItem *item)
{
	if(item->column() == COLOR_COL_NUMBER) {
//		auto color = QColorDialog::getColor(item->backgroundColor(), this, tr("Color"));
//		if(color.isValid()) item->setBackgroundColor(color);
        auto color = QColorDialog::getColor(item->background().color(), this, tr("Color"), QColorDialog::ShowAlphaChannel);
		if(color.isValid()) item->setBackground(color);
	}
}

void gconf::GuiConfigDialog::setDefault()
{
    auto defaultConf = GuiConfig();
//    std::map<std::string, img::MaterialColorData> tmpColorMap = initialColorMap_;
    GuiConfig::matcolor_map_type tmpColorMap = defaultColorMap_;
    for(auto it = tmpColorMap.begin(); it != tmpColorMap.end();) {
        if(img::MaterialColorData::isAppReservedColor(it->second)) {
            it = tmpColorMap.erase(it);
        } else {
            ++it;
        }
    }
    defaultConf.cuiConfig.colorMap = tmpColorMap;
    setConfigToGui(defaultConf);
}

void gconf::GuiConfigDialog::openDetailedDialog()
{
    DetailedColorDialog dcd(
                colorChangingRatio_,
                diffuseLightIntensity_,
                ambientLightIntensity_,
                bgGradation_,
                bgColor3D_,
                bgColor3D_2_,
                gridColor3D_,
                bgTextureFileName_,
                this
                );
    auto result = dcd.exec();
    if(result != QDialog::Accepted) return;

    // TODO ここから
    colorChangingRatio_ = dcd.colorChangingRatio();
    diffuseLightIntensity_ = dcd.diffuseLightIntensity();
    ambientLightIntensity_ = dcd.ambientLightIntensity();
    bgGradation_ = dcd.bgGradation();
    bgColor3D_ = dcd.bgColor3D();
    bgColor3D_2_ = dcd.bgColor3D_2();
    gridColor3D_ = dcd.gridColor3D();

    bgTextureFileName_ = dcd.textureAbsFilePath();
}
