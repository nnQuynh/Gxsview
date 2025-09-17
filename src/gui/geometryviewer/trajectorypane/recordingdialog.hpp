/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef RECORDINGDIALOG_HPP
#define RECORDINGDIALOG_HPP

#include <vector>
#include <QDialog>
#include <QFileInfo>
#include <QWidget>

#include "core/io/fileformat.hpp"

namespace Ui {
class RecordingDialog;
}

namespace tjp {


struct RecordingSetting {
    RecordingSetting()
        :format_(ff::FORMAT2D::PNG),
          startFrame_(0), endFrame_(0), fps_(10), output_(".")
    {}
    ff::FORMAT2D format_;
    int startFrame_;
    int endFrame_;
    int fps_;
    QFileInfo output_;
    bool isVideo() const {return fps_ > 0;}
};



class RecordingDialog : public QDialog
{
    Q_OBJECT

public:


    explicit RecordingDialog(QWidget *parent, int startFrame, int endFrame, int maxFrameNumber);
    ~RecordingDialog();
    RecordingSetting setting() const;

private:
    Ui::RecordingDialog *ui;
    bool isVideoMode_;
    std::vector<QWidget*> videoWidgets_;
    QFileInfo outputFileInfo_;
    // video モードにする。falseならimagesモード
    void setVideoMode(bool flag);

private slots:
    void enableVideoWidgets(bool flag);
};

}

#endif // RECORDINGDIALOG_HPP
