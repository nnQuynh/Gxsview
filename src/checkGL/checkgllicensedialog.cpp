/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "checkgllicensedialog.hpp"
#include "ui_checkgllicensedialog.h"

#include <QString>
#include <QTextCursor>

#include "gui/utils/guiutils.hpp"

LicenseDialog::LicenseDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::LicenseDialog)
{
    ui->setupUi(this);
    QString text;
    text += "<p> This softoware includes <i>Open Source Softwares</i> below:";
    text += "<p><ul>";

    text +=
        "<li>Qt</li>"
        "<p>Copyright (c) 2018 The Qt Company Ltd."
        "<p>https://www.qt.io/"
        "<p> Released under GNU LESSER GENERAL PUBLIC LICENSE Version 3"
        "<ul>"
        "<li>LGPLv3 https://www.gnu.org/licenses/lgpl-3.0.en.html</li>"
        "<li>GPLv3 https://www.gnu.org/licenses/gpl-3.0.en.html</li>"
        "</ul>"
        "<p> See more detail in http://doc.qt.io/qt-5/licenses-used-in-qt.html"
        "<p> Source code is available from https://www.qt.io/download-qt-installer or"
        "<p> https://drive.google.com/open?id=1GSjRZay-N7rK6yc3J0bQmmz8SWlGHKsi"
        "<p>";

    if(gutils::getOpenGLInfo().isMesa) {
        text +=
            "<li>The Mesa 3D Graphics Library</li>"
            "<p>https://docs.mesa3d.org"
            "<p>Permission is hereby granted, free of charge, to any person obtaining a "
            "copy of this software and associated documentation files (the \"Software\"), "
            "to deal in the Software without restriction, including without limitation "
            "the rights to use, copy, modify, merge, publish, distribute, sublicense, "
            "and/or sell copies of the Software, and to permit persons to whom the "
            "Software is furnished to do so, subject to the following conditions: "
            "<p>The above copyright notice and this permission notice shall be included "
            "in all copies or substantial portions of the Software. "
            "<p>THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS "
            "OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, "
            "FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL "
            "THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER "
            "LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, "
            "OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE "
            "SOFTWARE."
            "<p><p>";
    }

    text += "</ul>";

    ui->textBrowser->document()->setHtml(text);//  ->document()->setPlainText(QString::fromStdString(ss.str()));
    ui->textBrowser->moveCursor(QTextCursor::Start);
    ui->textBrowser-> ensureCursorVisible();
}

LicenseDialog::~LicenseDialog() {delete ui;}


