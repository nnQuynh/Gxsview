/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "recordingdialog.hpp"
#include "ui_recordingdialog.h"

#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QString>

#include "gui/subdialog/messagebox.hpp"




tjp::RecordingDialog::RecordingDialog(QWidget *parent, int startFrame, int endFrame, int maxFrameNumber) :
    QDialog(parent),
    ui(new Ui::RecordingDialog)
{
    ui->setupUi(this);
    this->setWindowTitle(tr("Recording dialog"));
    ui->buttonBox->button(QDialogButtonBox::Ok)->setDisabled(true);
    videoWidgets_ = std::vector<QWidget*>{
            ui->labelFPS, ui->spinBoxFps
    };
    ui->spinBoxStartFrame->setMaximum(maxFrameNumber);
    ui->spinBoxEndFrame->setMaximum(maxFrameNumber);
    ui->spinBoxStartFrame->setValue(startFrame);
    ui->spinBoxEndFrame->setValue(endFrame);
    ui->spinBoxFps->setValue(RecordingSetting().fps_);
    ui->comboBoxFormat2D->addItem(QString::fromStdString(ff::format2DToStr(ff::FORMAT2D::PNG)));
    ui->comboBoxFormat2D->addItem(QString::fromStdString(ff::format2DToStr(ff::FORMAT2D::OGV)));
#if  defined(_WIN32) || defined(__WIN32__) || defined(_WIN64) || defined(__WIN64__) || defined(_MSC_VER)
    ui->comboBoxFormat2D->addItem(QString::fromStdString(ff::format2DToStr(ff::FORMAT2D::AVI)));
	ui->comboBoxFormat2D->addItem(QString::fromStdString(ff::format2DToStr(ff::FORMAT2D::MP4)));
#endif


    setVideoMode(false);
    auto st = QApplication::style();
    ui->pushButtonSelectOutput->setIcon(st->standardIcon(QStyle::SP_FileDialogStart ));
    connect(ui->pushButtonSelectOutput, &QPushButton::pressed, [=](){
        if(!isVideoMode_) {
            outputFileInfo_ = QFileDialog::getExistingDirectory(this, tr("Select output directory"), ".");
        } else {
            outputFileInfo_ = QFileDialog::getSaveFileName(this, tr("Select output file"), ".");
        }
        ui->labelTarget->setText(outputFileInfo_.absoluteFilePath());
        ui->buttonBox->button(QDialogButtonBox::Ok)->setDisabled(false);
    });
    connect(ui->comboBoxFormat2D, &QComboBox::currentTextChanged, [=](const QString &str){
        ff::FORMAT2D format = ff::strToFormat2D(str.toStdString());
        ui->labelTarget->clear();
		bool isMovie = ff::isMovieFormat(format);
        setVideoMode(isMovie);
    });

    setVideoMode(false);
}

tjp::RecordingDialog::~RecordingDialog() {delete ui;}

tjp::RecordingSetting tjp::RecordingDialog::setting() const
{
    RecordingSetting setting;
    setting.format_ = ff::strToFormat2D(ui->comboBoxFormat2D->currentText().toStdString());
    setting.startFrame_ = ui->spinBoxStartFrame->value();
    setting.endFrame_ = ui->spinBoxEndFrame->value();
    setting.fps_ = ui->spinBoxFps->value();
    setting.output_ = outputFileInfo_;
    return setting;
}

void tjp::RecordingDialog::setVideoMode(bool flag)
{
    isVideoMode_ = flag;
    enableVideoWidgets(flag);
    ui->labelOutputFileButton->setText(flag ? tr("Output file:") : tr("Output dir:"));
}

void tjp::RecordingDialog::enableVideoWidgets(bool flag)
{
    for(auto &w: videoWidgets_) w->setEnabled(flag);
}
