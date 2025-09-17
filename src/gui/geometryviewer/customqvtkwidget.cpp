/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "customqvtkwidget.hpp"

#include <QDebug>
#include <QEvent>
#include <QMouseEvent>
#include <QTimer>
#include "vtkRenderWindowInteractor.h"
#include "core/utils/message.hpp"
#include "gui/utils/guiutils.hpp"
#include "gui/subdialog/messagebox.hpp"

namespace {

    constexpr int MAX_RERENDERING = 5;
    constexpr int DUMMMY_SIZE = 600;

}

CustomQVTKWidget::CustomQVTKWidget(QWidget *parent)
    : QVTKOpenGLWrapperWidget(parent), isShadowEnabled_(false)
{}

void CustomQVTKWidget::setEnableShadow(bool flag) {isShadowEnabled_ = flag;}

void CustomQVTKWidget::customRender()
{
    if(!isShadowEnabled_) {
        this->customGetRenderWindow()->Render();
    } else {

#ifdef WORKAROUND_VTKBUG5057
        // バグ回避のために一旦アスペクト比を１にしてからrenderを呼んで、そのあとサイズを復元してからまたrenderする
        auto sz = this->size();
        this->resize(DUMMMY_SIZE, DUMMMY_SIZE);
#endif


        this->customGetRenderWindow()->Render();



#ifdef WORKAROUND_VTKBUG5057
        this->resize(sz);
        customGetRenderWindow()->Render();
#endif
    }
}

bool CustomQVTKWidget::event(QEvent *ev)
{
    auto tp = ev->type();
//        qDebug() << "type ===" << tp;
    // マウスイベントはQtで設定するのでVTKのデフォルトinteractorは無効化する。
    if(tp == QEvent::MouseButtonPress
            || tp == QEvent::MouseButtonRelease
            || tp == QEvent::MouseButtonDblClick
			|| tp == QEvent::MouseMove) {
		if(static_cast<QMouseEvent*>(ev)->button() == Qt::RightButton) {
            this->customGetInteractor()->Disable();
		} else {
            this->customGetInteractor()->Enable();
		}
    }
    return QVTKOpenGLWrapperWidget::event(ev);
}

void CustomQVTKWidget::mousePressEvent(QMouseEvent *ev)
{
//	emit customMouseEvent(ev);

	if(ev->button() == Qt::RightButton) {
        this->customGetInteractor()->Disable();
	} else {
        this->customGetInteractor()->Enable();
	}
	emit customMouseEvent(ev);
}


void CustomQVTKWidget::mouseReleaseEvent(QMouseEvent *ev)
{
//	emit customMouseEvent(ev);
	if(ev->button() == Qt::RightButton) {
        this->customGetInteractor()->Disable();
	} else {
        this->customGetInteractor()->Enable();
	}
    emit customMouseEvent(ev);
}

void CustomQVTKWidget::resizeEvent(QResizeEvent *evt)
{
    emit resized();
    QVTKOpenGLWrapperWidget::resizeEvent(evt);
}

//void CustomQVTKWidget::mouseDoubleClickEvent(QMouseEvent *ev)
//{
//	if(ev->button() == Qt::RightButton) {
//		emit customMouseEvent(ev);
//	} else {
//		QVTKOpenGLWidget::mouseReleaseEvent(ev);
//	}
//}
