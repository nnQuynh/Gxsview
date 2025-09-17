/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CAMERADIALOG_HPP
#define CAMERADIALOG_HPP

#include <bitset>
#include <array>
#include <QDialog>
#include <QString>

#include "gui/geometryviewer/lightinfo.hpp"

class QPushButton;
class QLineEdit;

namespace Ui {
class CameraDialog;
}

class CameraInfo;


class CameraDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CameraDialog(const CameraInfo &cinfo, const LightInfo &linfo, QWidget *parent = nullptr);
    ~CameraDialog();

    CameraInfo getCameraInfo() const;
    LightInfo getLightInfo() const;
//    void setEnabledManualLight(bool flag);
//    bool isManualLightEnabled() const;

private:
    static constexpr size_t ARRAY_LENGTH = 9;
    Ui::CameraDialog *ui;
    QPushButton* okButton_;
    LightInfo linfo_;  // 今のdialogではpos,focal以外はexplicitに設定しないので、その他部分の情報を保持しておく
    // key: lineEdit, value: order (ex. lineEdit for camera xpos is 0)
    std::array<QLineEdit*, ARRAY_LENGTH> lineEdits_;
    std::bitset<ARRAY_LENGTH> checkBits_;  // states if all the lineEdits have numeric string.
    // Update checkBits_ depending edit and str. then enable/disable OK button.
    void updateState(const QLineEdit* edit, const QString &str);
    void loadFont();
};

#endif // CAMERADIALOG_HPP
