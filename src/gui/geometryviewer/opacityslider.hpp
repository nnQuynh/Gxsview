/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef OPACITYSLIDER_HPP
#define OPACITYSLIDER_HPP


#include <QSlider>
#include <QWidget>

class QMouseEvent;


// クリック時にクリック位置まで段階的ではなく一度に飛ぶようにしたスライドバー
//https://stackoverflow.com/questions/11132597/qslider-mouse-direct-jump
// 今の実装はhorizontal専用なので要注意。

class OpacitySlider: public QSlider
{
    Q_OBJECT
public:
    OpacitySlider(Qt::Orientation orientation, QWidget *parent);

signals:
    void cursorJumpEnded();

protected:
    void mouseReleaseEvent(QMouseEvent *ev) override;
};

#endif // OPACITYSLIDER_HPP
