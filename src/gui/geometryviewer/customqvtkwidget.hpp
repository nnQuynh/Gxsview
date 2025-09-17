/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef CUSTOMQVTKWIDGET_HPP
#define CUSTOMQVTKWIDGET_HPP


#include "../qvtkopenglwrapperwidget.hpp"

class QMouseEvent;
class QEvent;
class QRenderWindow;

// QVTKOpenGLWidgetの右クリックデフォルト動作をカスタムするために
// 新クラスを作った。
// またCustomRender()はvtkのshadowバグを修正するために作られた
// https://discourse.vtk.org/t/vtk-incorrect-shadows/5057
class CustomQVTKWidget : public QVTKOpenGLWrapperWidget
{
	Q_OBJECT
public:
    CustomQVTKWidget(QWidget *parent);
    void disableInteractor(bool flag);
    void setEnableShadow(bool flag);
    void customRender();

protected:
	bool event(QEvent *ev) override;
	void mousePressEvent(QMouseEvent* ev) override;
	void mouseReleaseEvent(QMouseEvent* ev) override;

    void resizeEvent(QResizeEvent *evt) override;

signals:
	void customMouseEvent(QMouseEvent* ev);
    void resized();

private:
    bool isShadowEnabled_;

};


#endif // CUSTOMQVTKWIDGET_HPP
