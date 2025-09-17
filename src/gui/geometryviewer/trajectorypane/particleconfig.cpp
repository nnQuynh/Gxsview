/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "particleconfig.hpp"
#include "ui_particleconfig.h"

#include <limits>
#include <sstream>
#include <QDebug>
#include <QColorDialog>
#include "core/utils/message.hpp"
#include "core/utils/string_utils.hpp"
#include "gui/utils/guiutils.hpp"
#include "gui/geometryviewer/trajectorypane/trackcolormodificationdialog.hpp"

namespace {



// minEdit, maxEditの２つのQLineEditから最小値と最大値を読み取ってpairにして返す。
// 入力値が不正な文字列の場合デフォルト値を使用する。
std::pair<double, double> GetMinMax(const QLineEdit *minEdit, const QLineEdit *maxEdit, double MIN_DEFAULT, double MAX_DEFAULT)
{
    bool ok;
    double minValue = MIN_DEFAULT, maxValue = MAX_DEFAULT;
    // まずはminから
    QString minText = minEdit->text(), maxText = maxEdit->text();
    if(!minText.isEmpty()) {
        minValue = minText.toDouble(&ok);
        if(!ok) {
            mWarning() << "minimum input is invalid, default used. Input = " << minText;
            minValue = MIN_DEFAULT;
        }
    }
    if(!maxText.isEmpty()) {
        maxValue = maxText.toDouble(&ok);
        if(!ok) {
            mWarning() << "maximum input is invalid, default used. Input = " << maxText;
            maxValue = MAX_DEFAULT;
        }
    }
    return {minValue, maxValue};
}

}  //end anonymous namespace

std::string tjp::ParticleSetting::toString() const
{
    std::stringstream ss;
    ss << "enabled = " << enabled_ << ", "
       << "name = " << name_ << ", ";
    if(energyFilter_.first > E_MIN || energyFilter_.second < E_MAX) ss << "E filter = (" << energyFilter_.first << "," << energyFilter_.second << "), ";
    if(weightFilter_.first > W_MIN || weightFilter_.second < W_MAX) ss << "W filter = (" << weightFilter_.first << "," << weightFilter_.second << "), ";
    if(timeFilter_.first > T_MIN || weightFilter_.second < T_MAX) ss << "T filter = (" << timeFilter_.first << "," << timeFilter_.second << "), ";
    ss << "lineWidth = " << lineWidth_
       << ", color = (" << color_.red() << " " << color_.green() << " " << color_.blue() << ")";
    return ss.str();
}
std::ostream &tjp::operator <<(std::ostream &os, const tjp::ParticleSetting &ps) {return os << ps.toString();}





tjp::ParticleConfigWidget::ParticleConfigWidget(const ParticleSetting &psettings, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ParticleConfig)
{
    ui->setupUi(this);
    uiWidgets_ = std::vector<QWidget*>{
        this, ui->groupBox, ui->checkBoxEnergy, ui->checkBoxWeight, ui->label_2,  ui->label_12, ui->pushButtonDetail,
    };
    edWidgets_ = std::vector<QWidget*>{
        ui->lineEditEmax, ui->lineEditEmin, ui->lineEditWmax, ui->lineEditWmin,
        ui->spinBoxLineWidth
    };

    ui->groupBox->setContentsMargins(0,0,0,0);
    setParticleSettings(psettings);
    // 色ボタンの設定
    connect(ui->pushButtonColor, &QPushButton::pressed, this, [=](){
        auto currentColor = gutils::getWidgetColor(ui->pushButtonColor);
        auto retcolor = QColorDialog::getColor(currentColor);
        if(retcolor.isValid() && currentColor != retcolor) {
            gutils::setWidgetColor(retcolor, ui->pushButtonColor);
            emit requestDrawing();
        }
    });
    // detailボタンを押した場合は
    connect(ui->pushButtonDetail, &QPushButton::pressed, this, [=](){
        tjp::TrackColorModificationDialog dialog(this->particleSetting(), this);
        auto result = dialog.exec();
        if(result != QDialog::Accepted) return;
        colorSource_ = static_cast<ParticleSetting::COLOR_SOURCE>(dialog.colorSource());  // 色の修正に使用する物理量
        colorTarget_ = static_cast<ParticleSetting::COLOR_TARGET>(dialog.colorTarget());;  // 修正する色の成分(明度、彩度)
        colorSourceRange_ = dialog.sourceRange();
        colorTargetRange_ = dialog.targetRange();
        emit requestDrawing();
    });



    // 飛跡の再描画を要求するケース
    connect(ui->lineEditEmin, &QLineEdit::editingFinished, this, &ParticleConfigWidget::requestDrawing);
    connect(ui->lineEditEmax, &QLineEdit::editingFinished, this, &ParticleConfigWidget::requestDrawing);
    connect(ui->lineEditWmin, &QLineEdit::editingFinished, this, &ParticleConfigWidget::requestDrawing);
    connect(ui->lineEditWmax, &QLineEdit::editingFinished, this, &ParticleConfigWidget::requestDrawing);
    connect(ui->checkBoxEnergy, &QCheckBox::clicked, this, &ParticleConfigWidget::requestDrawing);
    connect(ui->checkBoxWeight, &QCheckBox::clicked, this, &ParticleConfigWidget::requestDrawing);
    connect(ui->spinBoxLineWidth, &QSpinBox::textChanged, this, [=](QString v){(void) v; emit requestDrawing();});
    connect(ui->groupBox, &QGroupBox::toggled, this, &ParticleConfigWidget::requestDrawing);

}

tjp::ParticleConfigWidget::~ParticleConfigWidget() {delete ui;}

std::string tjp::ParticleConfigWidget::particleType() const
{
    std::string name = ui->groupBox->title().toStdString();
    return name;
//    return phys::strToParticleType(name);
}


tjp::ParticleSetting tjp::ParticleConfigWidget::particleSetting() const
{
    using PS = ParticleSetting;
    ParticleSetting ps;
    ps.enabled_ = ui->groupBox->isChecked();
    ps.name_ = ui->groupBox->title().toStdString();
    utils::toupper(&ps.name_);
    if(ui->checkBoxEnergy->isChecked()) ps.energyFilter_ = GetMinMax(ui->lineEditEmin, ui->lineEditEmax, PS::E_MIN, PS::E_MAX);
    if(ui->checkBoxWeight->isChecked()) ps.weightFilter_ = GetMinMax(ui->lineEditWmin, ui->lineEditWmax, PS::W_MIN, PS::W_MAX);
    ps.lineWidth_ = ui->spinBoxLineWidth->value();
    ps.color_ = gutils::getWidgetColor(ui->pushButtonColor);
    ps.colorSource_ = this->colorSource_;
    ps.colorTarget_ = this->colorTarget_;
    ps.colorSourceRange_ = this->colorSourceRange_;
    ps.colorTargetRange_ = this->colorTargetRange_;
    return ps;
}

void tjp::ParticleConfigWidget::updateFont(const QFont &uiFont, const QFont &edFont)
{
    for(auto &wid: uiWidgets_) wid->setFont(uiFont);
    for(auto &wid: edWidgets_) wid->setFont(edFont);
}



void tjp::ParticleConfigWidget::setParticleSettings(const tjp::ParticleSetting &psettings)
{
    using PS = ParticleSetting;
    ui->groupBox->setChecked(psettings.enabled_);
    ui->groupBox->setTitle(QString::fromStdString(psettings.name_));
    QString textEmin, textEmax, textWmin, textWmax, textTmin, textTmax;

    double vemin = psettings.energyFilter_.first, vemax = psettings.energyFilter_.second;
    ui->checkBoxEnergy->setChecked(vemin > PS::E_MIN || vemax < PS::E_MAX);
    textEmin = vemin <= PS::E_MIN ? "" : QString::number(vemin);
    textEmax = vemax >= PS::E_MAX ? "" : QString::number(vemax);

    double vwmin = psettings.weightFilter_.first, vwmax = psettings.weightFilter_.second;
    ui->checkBoxWeight->setChecked(vwmin > PS::W_MIN || vwmax < PS::W_MAX);
    textWmin = vwmin <= PS::W_MIN ? "" : QString::number(vwmin);
    textWmax = vwmax >= PS::W_MAX ? "" : QString::number(vwmax);

    double vtmin = psettings.timeFilter_.first, vtmax = psettings.timeFilter_.second;
    textTmin = vtmin <= PS::T_MIN ? "" : QString::number(vtmin);
    textTmax = vtmax >= PS::T_MAX ? "" : QString::number(vtmax);

    ui->lineEditEmin->setText(textEmin);
    ui->lineEditEmax->setText(textEmax);
    ui->lineEditWmin->setText(textWmin);
    ui->lineEditWmax->setText(textWmax);
    ui->spinBoxLineWidth->setValue(psettings.lineWidth_);
    gutils::setWidgetColor(psettings.color_, ui->pushButtonColor);

    colorSource_ = psettings.colorSource_;  // 色の修正に使用する物理量
    colorTarget_ = psettings.colorTarget_;  // 修正する色の成分(明度、彩度)
    colorSourceRange_ = psettings.colorSourceRange_;
    colorTargetRange_ = psettings.colorTargetRange_;

}


