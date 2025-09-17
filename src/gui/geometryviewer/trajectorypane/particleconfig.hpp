/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef PARTICLECONFIG_HPP
#define PARTICLECONFIG_HPP

#include <ostream>
#include <utility>

#include <QFont>
#include <QColor>
#include <QWidget>

#include "core/physics/physconstants.hpp"

namespace Ui {
class ParticleConfig;
}

namespace tjp {


// 粒子ごとの設定
struct ParticleSetting {

    enum class COLOR_SOURCE: int {NONE=0, WEIGHT=1, ENERGY=2};
    enum class COLOR_TARGET: int {BRIGHTNESS, SATURATION, OPACITY};

    static constexpr double E_MIN = -phys::MAX_ENERGY;
    static constexpr double E_MAX = phys::MAX_ENERGY;
    static constexpr double W_MIN = -phys::MAX_WEIGHT;
    static constexpr double W_MAX = phys::MAX_WEIGHT;
    static constexpr double T_MIN = -phys::MAX_TIME;
    static constexpr double T_MAX = phys::MAX_TIME;

    static constexpr int INDEX_NONE = 0;
    static constexpr int INDEX_WEIGHT = 1;
    static constexpr int INDEX_ENERGY = 2;

    bool enabled_;
    std::string name_;
    std::pair<double, double> energyFilter_;
    std::pair<double, double> weightFilter_;
    std::pair<double, double> timeFilter_;
    int lineWidth_;
    QColor color_;
    // ここから下はui widgetには直接載せない(乗らない)
    COLOR_SOURCE colorSource_;  // 色の修正に使用する物理量
    COLOR_TARGET colorTarget_;  // 修正する色の成分(明度、彩度)
    std::pair<double, double> colorSourceRange_;
    std::pair<int, int> colorTargetRange_;



    ParticleSetting()
        :enabled_(false), name_(""),
          energyFilter_({E_MIN, E_MAX}),
          weightFilter_({W_MIN, W_MAX}),
          timeFilter_({T_MIN, T_MAX}),
          lineWidth_(1),
          color_(QColor(255,255,255)),
          colorSource_(COLOR_SOURCE::NONE),
          colorTarget_(COLOR_TARGET::BRIGHTNESS),
          colorSourceRange_(std::make_pair(W_MAX, W_MIN)),
          colorTargetRange_(std::make_pair(0, 255))
   {}
   std::string toString() const;
};
std::ostream &operator << (std::ostream &os, const ParticleSetting &ps);



// ここからWidget
class ParticleConfigWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ParticleConfigWidget(const ParticleSetting &psettings, QWidget *parent);
    ~ParticleConfigWidget();
    std::string particleType() const;
    ParticleSetting particleSetting() const;
    void updateFont(const QFont &uiFont, const QFont &edFont);

signals:
    void requestDrawing();  // 再描画を要求する場合これをemitする。

private:
    Ui::ParticleConfig *ui;
    void setParticleSettings(const ParticleSetting &psettings);
    std::vector<QWidget*> uiWidgets_, edWidgets_;
    // ui widgetに乗らな情報は直接保持する。
    ParticleSetting::COLOR_SOURCE colorSource_;  // 色の修正に使用する物理量
    ParticleSetting::COLOR_TARGET colorTarget_;  // 修正する色の成分(明度、彩度)
    std::pair<double, double> colorSourceRange_;
    std::pair<int, int> colorTargetRange_;
};

}  // end namespace tjp
#endif // PARTICLECONFIG_HPP
