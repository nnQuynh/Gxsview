/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef QVTKOPENGLWRAPPERWIDGET_H
#define QVTKOPENGLWRAPPERWIDGET_H

#include <QWidget>
#include <QVTKInteractor.h>

#include <vtkVersion.h>
#include <vtkRenderWindow.h>
#include <vtkGenericOpenGLRenderWindow.h>

#if VTK_MAJOR_VERSION >= 9

#include <QVTKOpenGLNativeWidget.h>
#include <QVTKInteractor.h>
class QVTKOpenGLWrapperWidget: public QVTKOpenGLNativeWidget
{
public:
    QVTKOpenGLWrapperWidget(QWidget*& wid):QVTKOpenGLNativeWidget(wid){}
    QVTKOpenGLWrapperWidget():QVTKOpenGLNativeWidget(){}

    vtkRenderWindow* customGetRenderWindow() {return this->renderWindow();}
    QVTKInteractor* customGetInteractor() {return this->interactor();}
    void customSetRenderWindow(vtkGenericOpenGLRenderWindow* arg) {this->setRenderWindow(arg);}

protected:


};

#else
#include <QVTKOpenGLWidget.h>
#include <vtkRenderWindowInteractor.h>
//typedef QVTKOpenGLWidget QVTKOpenGLWrapperWidget;
class QVTKOpenGLWrapperWidget: public QVTKOpenGLWidget
{
public:
    QVTKOpenGLWrapperWidget(QWidget*& wid):QVTKOpenGLWidget(wid){};
    QVTKOpenGLWrapperWidget():QVTKOpenGLWidget(){};

    vtkRenderWindow* customGetRenderWindow() {return this->GetRenderWindow();}
    vtkRenderWindowInteractor* customGetInteractor() {return this->GetInteractor();}
    void customSetRenderWindow(vtkGenericOpenGLRenderWindow* arg) {SetRenderWindow(arg);};
};
#endif



#endif  // end include gurad.
