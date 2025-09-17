/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef GUIUTILS_HPP
#define GUIUTILS_HPP

#include <string>

#include <QColor>
#include <QFont>
#include <QPushButton>
#include <QString>
#include <QWidget>

#ifndef ENABLE_GUI
#include <iostream>
std::ostream &operator <<(std::ostream &os, const QString &qstr);
#endif

namespace gutils {


struct OpenGLInfo{
	OpenGLInfo():version(-1), isMesa(false){;}
	std::string vendor;
	std::string renderer;
	std::string versionStr;
	double version;
	bool isMesa;

	std::string toString() const;
};

OpenGLInfo getOpenGLInfo();

// CSSによるWidget背景色へのにcolorを適用/取得
void setWidgetColor(const QColor& color, QWidget *widget);
QColor getWidgetColor(const QWidget *widget);

// 色をダイアログで取得し、col, widgetにセットする。
// col: 初期色、返り値：選択した色
QColor chooseAndSetColor(QWidget* parent, const QColor &col, QWidget *widget);

// QFont::toString()の大半は不要な情報なので削除
QString simpleFontString(const QString &fontString);

// fontDialogからフォントを取得してfontへ代入し、labelへ反映させる
void chooseAndSetFont(QWidget *parent, QFont *font, QPushButton *button);

void checkOpenGLEnv(bool verbose = false);

QString inputFileName(const QString &stateFileName);
// inputファイル名を与えてstateファイル名を返す。
QString stateFileName(const QString &inputFileName);

bool isStateFileName(const QString &fileName);

} // end namespace gutils

#endif // GUIUTILS_HPP
