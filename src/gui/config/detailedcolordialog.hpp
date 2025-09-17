/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef DETAILEDCOLORDIALOG_HPP
#define DETAILEDCOLORDIALOG_HPP

#include <QDialog>

#include "core/image/color.hpp"
#include "gui/config/gradation.hpp"

namespace Ui {
class DetailedColorDialog;
}


namespace gconf{

class DetailedColorDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DetailedColorDialog(
            double colorChangingRatio,  // 密度に応じて色を変える因子
            int diffuseLightIntensity,  // 拡散光の強度[0,255]
            int ambientLightIntensity,  // 環境光の強度[0,255]
            gconf::Gradation gradation, // グラデーションタイプ
            img::Color bgColor3D,    // 背景色
            img::Color bgColor3D_2,  // 背景色がグラデーションの時の２番めの色
            img::Color gridColor3D,  // グリッド色
            QString bgTextureFileName,  // 背景画像のファイル名
            QWidget *parent = nullptr
            );
    ~DetailedColorDialog();

    double colorChangingRatio(); // conf::Config::colorChangingRatioに保持する値
    int diffuseLightIntensity();  // 拡散光の強度[0,255]
    int ambientLightIntensity();  // 環境光の強度[0,255]
    gconf::Gradation bgGradation();
    img::Color bgColor3D();
    img::Color bgColor3D_2();
    img::Color gridColor3D();
    QString textureAbsFilePath();


private:
    Ui::DetailedColorDialog *ui;


};


}  // end namespace gconf
#endif // DETAILEDCOLORDIALOG_HPP
