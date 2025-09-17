/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GUICONFIGDIALOG_HPP
#define GUICONFIGDIALOG_HPP

#include <map>
#include <QDialog>
#include <QFont>
#include <QString>

#include "core/utils/string_utils.hpp"
#include "core/image/color.hpp"
#include "gui/config/guiconfig.hpp"


namespace Ui {
class GuiConfigDialog;
}

namespace img{
class MaterialColorData;
}
class QTableWidgetItem;



namespace gconf {


class GuiConfigDialog : public QDialog
{
	Q_OBJECT

    using matcolor_map_type = GuiConfig::matcolor_map_type;
public:
	// 初期値を指定してコンストラクト
    explicit GuiConfigDialog(QWidget *parent,
                             const GuiConfig &gconf,
                             const matcolor_map_type &initialColorMap,
                             const matcolor_map_type &defaultMap);

	~GuiConfigDialog();
	// 現在セットされている設定を返す。
    GuiConfig currentConfig() const;
    // GUIでguiConfigを設定・取得。引数はwidgetに初期値としてセットする値
    static GuiConfig getGuiConfig(const GuiConfig &gconf,
                                  const matcolor_map_type &initialMap,
                                  const matcolor_map_type &defaultMap);

private:
	Ui::GuiConfigDialog *ui;

	QFont uiFont_;
	QFont editorFont_;
    const matcolor_map_type &initialColorMap_;
    const matcolor_map_type &defaultColorMap_;

    // 詳細設定はボタンを押してから詳細ダイアログにセットするので、
    // 直ちにWidgetで保持しておくことができない。そこでprivate変数で持つ必要がある。
    double colorChangingRatio_;  // 密度に応じて色を変える因子
    int diffuseLightIntensity_;  // 拡散光の強度[0,255]
    int ambientLightIntensity_;  // 環境光の強度[0,255]
    gconf::Gradation bgGradation_; // グラデーションタイプ
    img::Color bgColor3D_;    // 背景色
    img::Color bgColor3D_2_;  // 背景色がグラデーションの時の２番めの色
    img::Color gridColor3D_;  // グリッド色
    QString bgTextureFileName_;  // 背景画像のファイル名

    void setConfigToGui(const GuiConfig &gconf);

private slots:
//    void chooseBgColor();
//    void chooseGridColor();
	void chooseXsdir();
	void handleItemPressed(QTableWidgetItem *item);
    void setDefault();
    void openDetailedDialog();
};


}  // end namespace gconf
#endif // GUICONFIGDIALOG_HPP
