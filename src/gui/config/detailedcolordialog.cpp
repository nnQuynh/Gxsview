/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "detailedcolordialog.hpp"
#include "ui_detailedcolordialog.h"

#include <cmath>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include "gui/utils/guiutils.hpp"
#include "core/option/config.hpp"
#include "core/utils/message.hpp"

namespace {
constexpr int MAX_SLIDER_VALUE = 100;
constexpr int MAX_LIGHT_REFLECTION = 255;

enum gconf::Gradation SUPPORTED_GRADATIONS[] = {gconf::Gradation::NONE, gconf::Gradation::VERTICAL};

// カレントディレクトリを起点として相対パス化する
QString toRelative(const QString &filepath)
{
    return QFileInfo(filepath).isRelative() ? filepath : QDir::current().relativeFilePath(filepath);
}
// カレントディレクトリを起点として絶対パス化する
QString toAbsolute(const QString &filepath)
{
    return QFileInfo(filepath).isAbsolute() ? filepath : QDir::current().absoluteFilePath(filepath);
}

}

gconf::DetailedColorDialog::DetailedColorDialog(
        double colorChangingRatio,
        int diffuseLightIntensity,
        int ambientLightIntensity,
        gconf::Gradation gradation,
        img::Color bgColor3D,
        img::Color bgColor3D_2,
        img::Color gridColor3D,
        QString bgTextureFileName,
        QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DetailedColorDialog)
{
    ui->setupUi(this);

    // ########## コネクト
    connect(ui->comboBoxGradations, &QComboBox::currentTextChanged, this, [=](const QString &boxStr){
        gconf::Gradation gradation = gconf::stringToGradation(boxStr.toStdString());
        ui->pushButtonBgColor2->setDisabled(gradation == gconf::Gradation::NONE);
        ui->labelColor2->setDisabled(gradation == gconf::Gradation::NONE);
    });
    connect(ui->pushButtonBgColor1, &QPushButton::pressed, this, [=](){
        gutils::chooseAndSetColor(this, gutils::getWidgetColor(ui->pushButtonBgColor1), ui->pushButtonBgColor1);
    });
    connect(ui->pushButtonBgColor2, &QPushButton::pressed, this, [=](){
        gutils::chooseAndSetColor(this, gutils::getWidgetColor(ui->pushButtonBgColor2), ui->pushButtonBgColor2);
    });
    connect(ui->toolButtonSelectTextureFile, &QPushButton::pressed, this, [=](){
        QFileInfo fileInfo = QFileInfo(QDir::current(), "dummy");
        if(!ui->labelTextureFileName->text().isEmpty()) {
            fileInfo = QFileInfo(toAbsolute(ui->labelTextureFileName->text()));
        }
        QString absFilePathString = QFileDialog::getOpenFileName(this, tr("Select background texture file"),
                                                                 fileInfo.absolutePath(), tr("Images (*.png *.jpg *.bmp *.PNG *.JPG *.BMP)"));
        if(!absFilePathString.isEmpty())  {
            ui->labelTextureFileName->setText(toRelative(absFilePathString));
        }
    });
    connect(ui->pushButtonGridColor, &QPushButton::pressed, this, [=](){
        gutils::chooseAndSetColor(this, gutils::getWidgetColor(ui->pushButtonGridColor), ui->pushButtonGridColor);
    });

    // ######### 初期化
    // 密度色変え関連widget設定
    ui->horizontalSlider->setMaximum(MAX_SLIDER_VALUE);
    ui->groupBoxColorByDensity->setChecked(std::abs(colorChangingRatio) <= 1);
    if(std::abs(colorChangingRatio) <= 1) {
        ui->radioButtonChangeValue->setChecked(colorChangingRatio >= 0);
        ui->horizontalSlider->setValue(std::abs(colorChangingRatio)*ui->horizontalSlider->maximum());
    }

    // 反射係数関連
    ui->horizontalSliderAmbientLightIntensity->setMaximum(MAX_LIGHT_REFLECTION);
    ui->horizontalSliderDiffuseLightIntensity->setMaximum(MAX_LIGHT_REFLECTION);
    ui->horizontalSliderAmbientLightIntensity->setValue(ambientLightIntensity);
    ui->horizontalSliderDiffuseLightIntensity->setValue(diffuseLightIntensity);

    // BG関連
    ui->framePicture->setEnabled(ui->radioButtonBgPicture->isChecked());
    ui->radioButtonBgPicture->setChecked(!bgTextureFileName.isEmpty());
    ui->labelTextureFileName->setText(toRelative(bgTextureFileName));
    assert(bgColor3D.isValid());
    gutils::setWidgetColor(bgColor3D.toQColor(), ui->pushButtonBgColor1);
    if(bgColor3D_2.isValid()) gutils::setWidgetColor(bgColor3D_2.toQColor(), ui->pushButtonBgColor2);
    assert(gridColor3D.isValid());
    for(const auto &gradType: SUPPORTED_GRADATIONS) {
        ui->comboBoxGradations->addItem(QString::fromStdString(gconf::gradationToString(gradType)));
    }
    int index = ui->comboBoxGradations->findText(QString::fromStdString(gconf::gradationToString(gradation)));
    assert(index  >= 0);
    ui->comboBoxGradations->setCurrentIndex(index);
    auto st = QApplication::style();
    ui->toolButtonSelectTextureFile->setIcon(st->standardIcon(QStyle::SP_FileDialogStart ));
    ui->toolButtonClearTextureFile->setIcon(st->standardIcon(QStyle::SP_TrashIcon));

    // グリッド線色
    gutils::setWidgetColor(gridColor3D.toQColor(), ui->pushButtonGridColor);
}


gconf::DetailedColorDialog::~DetailedColorDialog() {delete ui;}

double gconf::DetailedColorDialog::colorChangingRatio()
{
    double value = conf::Config().colorChangingRatio;
    if(ui->groupBoxColorByDensity->isChecked()) {
        value = ui->spinBoxColorDensPercent->value()*0.01;
        if(value > 1) value = 1;
        if(ui->radioButtonChangeSaturation->isChecked()) value *= -1;
    }
    return value;
}

int gconf::DetailedColorDialog::diffuseLightIntensity()
{
    return ui->spinBoxDiffuseLightIntensity->value();
}

int gconf::DetailedColorDialog::ambientLightIntensity()
{
    return ui->spinBoxAmbientLightIntensity->value();
}

gconf::Gradation gconf::DetailedColorDialog::bgGradation()
{
    return gconf::stringToGradation(ui->comboBoxGradations->currentText().toStdString());
}

img::Color gconf::DetailedColorDialog::bgColor3D()
{
    return img::Color::fromQColor(gutils::getWidgetColor(ui->pushButtonBgColor1));
}

img::Color gconf::DetailedColorDialog::bgColor3D_2()
{
    return img::Color::fromQColor(gutils::getWidgetColor(ui->pushButtonBgColor2));
}

img::Color gconf::DetailedColorDialog::gridColor3D()
{
    return img::Color::fromQColor(gutils::getWidgetColor(ui->pushButtonGridColor));
}

QString gconf::DetailedColorDialog::textureAbsFilePath()
{
    if(!ui->radioButtonBgPicture->isChecked()) return "";
    return toAbsolute(ui->labelTextureFileName->text());
}
