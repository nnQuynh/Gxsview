/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "cameradialog.hpp"
#include "ui_cameradialog.h"

#include <algorithm>
#include <QPushButton>
#include <QLineEdit>
#include "gui/geometryviewer/camerainfo.hpp"
#include "gui/geometryviewer/lightinfo.hpp"
#include "gui/settings.hpp"



CameraDialog::CameraDialog(const CameraInfo &cinfo, const LightInfo &linfo, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::CameraDialog), linfo_(linfo)
{
    ui->setupUi(this);

    this->setWindowTitle(tr("Camera information"));
    okButton_ = ui->buttonBox->button(QDialogButtonBox::StandardButton::Ok);
    ui->lineEditCameraX->setText(QString::number(cinfo.posX()));
    ui->lineEditCameraY->setText(QString::number(cinfo.posY()));
    ui->lineEditCameraZ->setText(QString::number(cinfo.posZ()));
    ui->lineEditFocalX->setText(QString::number(cinfo.focalX()));
    ui->lineEditFocalY->setText(QString::number(cinfo.focalY()));
    ui->lineEditFocalZ->setText(QString::number(cinfo.focalZ()));
    ui->lineEditUpX->setText(QString::number(cinfo.upX()));
    ui->lineEditUpY->setText(QString::number(cinfo.upY()));
    ui->lineEditUpZ->setText(QString::number(cinfo.upZ()));

    ui->lineEditLightPosX->setText(QString::number(linfo.posX()));
    ui->lineEditLightPosY->setText(QString::number(linfo.posY()));
    ui->lineEditLightPosZ->setText(QString::number(linfo.posZ()));
    ui->lineEditLightFocalX->setText(QString::number(linfo.focalX()));
    ui->lineEditLightFocalY->setText(QString::number(linfo.focalY()));
    ui->lineEditLightFocalZ->setText(QString::number(linfo.focalZ()));

    lineEdits_ = std::array<QLineEdit*, 9> {
                ui->lineEditCameraX, ui->lineEditCameraY, ui->lineEditCameraZ,
                ui->lineEditFocalX,  ui->lineEditFocalY,  ui->lineEditFocalZ,
                ui->lineEditUpX,     ui->lineEditUpY,     ui->lineEditUpZ,
    };
    checkBits_ = std::bitset<9>("111111111"); // initail values are always numeric.
    for(size_t i = 0; i < lineEdits_.size(); ++i) {
        connect(lineEdits_.at(i), &QLineEdit::textChanged, this, [=](const QString &str){updateState(lineEdits_.at(i), str);});
    }

    ui->groupBoxLightPosition->setChecked(!linfo.linkedWithCamera());
    ui->checkBoxEnableShadow->setChecked(linfo.shadowEnabled());
    ui->comboBoxShadowResolution->setCurrentIndex(linfo.resolutionLevel()-1);

    loadFont();

    // デフォルトボタンを押したら光源位置をカメラ位置に持っていく
    connect(ui->pushButtonSetDefault, &QPushButton::pressed, this, [=](){
        ui->groupBoxLightPosition->setChecked(false);
        ui->lineEditLightPosX->setText(ui->lineEditCameraX->text());
        ui->lineEditLightPosY->setText(ui->lineEditCameraY->text());
        ui->lineEditLightPosZ->setText(ui->lineEditCameraZ->text());
        ui->lineEditLightFocalX->setText(ui->lineEditFocalX->text());
        ui->lineEditLightFocalY->setText(ui->lineEditFocalY->text());
        ui->lineEditLightFocalZ->setText(ui->lineEditFocalZ->text());
        ui->checkBoxEnableShadow->setChecked(false);
        ui->comboBoxShadowResolution->setCurrentIndex(0);
    });
    // 光源手動入力してもShadow設定は直ちには有効にしない
    connect(ui->groupBoxLightPosition, &QGroupBox::toggled, this, [=](const bool flag) {
        if(!flag) return;
        bool isShadowEnabled = ui->checkBoxEnableShadow->isChecked();
        ui->labelShadowResolution->setEnabled(isShadowEnabled);
        ui->comboBoxShadowResolution->setEnabled(isShadowEnabled);
    });
}

CameraDialog::~CameraDialog() {delete ui;}

CameraInfo CameraDialog::getCameraInfo() const
{
    std::array<double, ARRAY_LENGTH > camArray;
    for(size_t i = 0; i < lineEdits_.size(); ++i) {
        camArray.at(i) = lineEdits_.at(i)->text().toDouble();
    }
    return CameraInfo(camArray);
}

LightInfo CameraDialog::getLightInfo() const
{
    std::array<double,3> pos, focal, ambient, diffuse, specular;
    pos[0] = ui->lineEditLightPosX->text().toDouble();
    pos[1] = ui->lineEditLightPosY->text().toDouble();
    pos[2] = ui->lineEditLightPosZ->text().toDouble();
    focal[0] =   ui->lineEditLightFocalX->text().toDouble();
    focal[1] =   ui->lineEditLightFocalY->text().toDouble();
    focal[2] =   ui->lineEditLightFocalZ->text().toDouble();
    ambient = this->linfo_.ambient();
    diffuse = this->linfo_.diffuse();
    specular = this->linfo_.specular();
    bool enableShadow = ui->checkBoxEnableShadow->isChecked();
    int resoLevel = ui->comboBoxShadowResolution->currentIndex()+1;
    bool linkedWithCamera = !ui->groupBoxLightPosition->isChecked();
    // 光源ーカメラ連動時には影は無効化する。
    if(linkedWithCamera) enableShadow = false;
    return LightInfo(pos, focal, ambient, diffuse, specular, enableShadow, resoLevel, linkedWithCamera);
}


void CameraDialog::updateState(const QLineEdit *edit, const QString &str)
{
    auto iter = std::find(lineEdits_.begin(), lineEdits_.end(), edit);
    size_t index = std::distance(lineEdits_.begin(), iter);
    assert(index < ARRAY_LENGTH );
    bool isNumeric;
    str.toDouble(&isNumeric);
    checkBits_[index] = isNumeric;
    if(checkBits_.all()) {
        okButton_->setEnabled(true);
    } else {
        okButton_->setEnabled(false);
    }
}

void CameraDialog::loadFont()
{
    // 動的にインスタンスを作成する場合は手動でのフォント設定が必要
    const QFont &uiFont = settings::loadUiFont();
    std::vector<QWidget*> uiWidgets {
        ui->groupBoxLightPosition,
        ui->labelCameraFocal, ui->labelCameraPos, ui->labelCameraViewup,
        ui->labelCameraX, ui->labelCameraY, ui->labelCameraZ,
        ui->labelLightFocal, ui->labelLightPos, ui->labelLightX, ui->labelLightY, ui->labelLightZ,
        ui->labelShadowResolution, ui->comboBoxShadowResolution, ui->checkBoxEnableShadow
    };
    for(auto &wid: uiWidgets) wid->setFont(uiFont);
    const QFont &editorFont = settings::loadEditorFont();
    std::vector<QWidget*> editorWidgets{
        ui->lineEditCameraX, ui->lineEditCameraY, ui->lineEditCameraZ,
        ui->lineEditFocalX, ui->lineEditFocalY, ui->lineEditFocalZ,
        ui->lineEditLightFocalX, ui->lineEditLightFocalY, ui->lineEditLightFocalZ,
        ui->lineEditLightPosX, ui->lineEditLightPosY, ui->lineEditLightPosZ,
        ui->lineEditUpX, ui->lineEditUpY, ui->lineEditUpZ
    };
    for(auto &wid: editorWidgets) wid->setFont(editorFont);
}


