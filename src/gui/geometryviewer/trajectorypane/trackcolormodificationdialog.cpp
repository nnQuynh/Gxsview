/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "trackcolormodificationdialog.hpp"
#include "ui_trackcolormodificationdialog.h"

#include "core/utils/message.hpp"

#include "gui/geometryviewer/trajectorypane/particleconfig.hpp"

tjp::TrackColorModificationDialog::TrackColorModificationDialog(const ParticleSetting &psettings, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::TrackColorModificationDialog)
{
    ui->setupUi(this);
    connect(ui->comboBoxSource, QOverload<int>::of(&QComboBox::currentIndexChanged), [=](int index){
        setEnabledContents(index != static_cast<int>(tjp::ParticleSetting::COLOR_SOURCE::NONE));
        if(index == static_cast<int>(ParticleSetting::COLOR_SOURCE::WEIGHT)) {
            ui->lineEditFrom->setText(QString::number(psettings.weightFilter_.first));
            ui->lineEditTo->setText(QString::number(psettings.weightFilter_.second));
        } else if(index == static_cast<int>(ParticleSetting::COLOR_SOURCE::ENERGY)) {
            ui->lineEditFrom->setText(QString::number(psettings.energyFilter_.first));
            ui->lineEditTo->setText(QString::number(psettings.energyFilter_.second));
        }
    });
    connect(ui->horizontalSliderLowerValue, &QSlider::valueChanged, [=](int value){
        if(value > ui->spinBoxUpperValue->value()) ui->spinBoxUpperValue->setValue(value);
    });
    connect(ui->horizontalSliderUpperValue, &QSlider::valueChanged, [=](int value) {
        if(value < ui->spinBoxLowerValue->value()) ui->spinBoxLowerValue->setValue(value);
    });
    uiWidgets_ = std::vector<QWidget*>{this};
    edWidgets_ = std::vector<QWidget*>{
        ui->lineEditFrom, ui->lineEditTo,
        ui->spinBoxLowerValue, ui->spinBoxUpperValue
    };

    // 初期値設定
    ui->comboBoxSource->setCurrentIndex(static_cast<int>(psettings.colorSource_));
    setEnabledContents(psettings.colorSource_ != ParticleSetting::COLOR_SOURCE::NONE);
    QString fromString = "", toString = "";
    if(psettings.colorSource_ == ParticleSetting::COLOR_SOURCE::WEIGHT) {
        fromString = QString::number(psettings.weightFilter_.first);
        toString = QString::number(psettings.weightFilter_.second);
    } else if(psettings.colorSource_ == ParticleSetting::COLOR_SOURCE::ENERGY) {
        fromString = QString::number(psettings.energyFilter_.first);
        toString = QString::number(psettings.energyFilter_.second);
    }
    ui->lineEditFrom->setText(fromString);
    ui->lineEditTo->setText(toString);
    if(psettings.colorTarget_ == ParticleSetting::COLOR_TARGET::BRIGHTNESS) {
        ui->radioButtonBrightness->setChecked(true);
    } else if(psettings.colorTarget_ == ParticleSetting::COLOR_TARGET::SATURATION) {
        ui->radioButtonSaturation->setChecked(true);
    } else if(psettings.colorTarget_ == ParticleSetting::COLOR_TARGET::OPACITY) {
        ui->radioButtonOpacity->setChecked(true);
    }
    ui->spinBoxLowerValue->setValue(psettings.colorTargetRange_.first);
    ui->spinBoxUpperValue->setValue(psettings.colorTargetRange_.second);
    this->update();
}

tjp::TrackColorModificationDialog::~TrackColorModificationDialog() {delete ui;}

void tjp::TrackColorModificationDialog::updateFont(const QFont &uiFont, const QFont &edFont)
{
    for(auto &wid: uiWidgets_) wid->setFont(uiFont);
    for(auto &wid: edWidgets_) wid->setFont(edFont);
}

std::pair<double, double> tjp::TrackColorModificationDialog::sourceRange() const
{
    bool ok;
    double from = ui->lineEditFrom->text().toDouble(&ok);
    if(!ok) from = ParticleSetting::W_MAX;
    double to = ui->lineEditTo->text().toDouble(&ok);
    if(!ok) to = ParticleSetting::W_MIN;
    return std::make_pair(from, to);
}

std::pair<int, int> tjp::TrackColorModificationDialog::targetRange() const
{
    return std::make_pair(ui->spinBoxLowerValue->value(), ui->spinBoxUpperValue->value());
}

int tjp::TrackColorModificationDialog::colorSource() const
{
    return ui->comboBoxSource->currentIndex();
}

int tjp::TrackColorModificationDialog::colorTarget() const
{
    if(ui->radioButtonBrightness->isChecked()) {
        return static_cast<int>(ParticleSetting::COLOR_TARGET::BRIGHTNESS);
    }if(ui->radioButtonSaturation->isChecked()) {
        return static_cast<int>(ParticleSetting::COLOR_TARGET::SATURATION);
    }if(ui->radioButtonOpacity->isChecked()) {
        return static_cast<int>(ParticleSetting::COLOR_TARGET::OPACITY);
    } else {
        throw std::invalid_argument("ProgramError: invalid color_target");
    }

}

void tjp::TrackColorModificationDialog::setEnabledContents(bool flag)
{
    ui->horizontalSliderLowerValue->setEnabled(flag);
    ui->horizontalSliderUpperValue->setEnabled(flag);
    ui->label_2->setEnabled(flag);
    ui->label_3->setEnabled(flag);
    ui->label_4->setEnabled(flag);
    ui->label_5->setEnabled(flag);
    ui->lineEditFrom->setEnabled(flag);
    ui->lineEditTo->setEnabled(flag);
    ui->radioButtonBrightness->setEnabled(flag);
    ui->radioButtonSaturation->setEnabled(flag);
    ui->radioButtonOpacity->setEnabled(flag);
    ui->spinBoxLowerValue->setEnabled(flag);
    ui->spinBoxUpperValue->setEnabled(flag);
}
