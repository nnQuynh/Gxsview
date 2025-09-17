/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "opacityslider.hpp"

#include <QDebug>
#include <QMouseEvent>

OpacitySlider::OpacitySlider(Qt::Orientation orientation, QWidget *parent)
    :QSlider(orientation, parent)
{

}


void OpacitySlider::mouseReleaseEvent(QMouseEvent *ev)
{
    if (ev->button() == Qt::LeftButton && !this->isSliderDown()) {
        setValue(minimum() + (maximum() - minimum()) * (static_cast<float>(ev->x()) / static_cast<float>(width())));
        emit cursorJumpEnded();
    }

    QSlider::mouseReleaseEvent(ev);

}
