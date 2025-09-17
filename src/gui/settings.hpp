/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef SETTINGS_HPP
#define SETTINGS_HPP

#include <QFont>
#include <QSize>
#include <QString>

namespace settings {

void clearSettings();

QString loadLastOpenedFolderName();
void saveLastOpenedFolderName(const QString &folderName);

void saveGuiconfigDialogState(int currentIndex, const QSize &sz);
std::pair<int, QSize> loadGuiconfigDialogState();


QFont loadUiFont();
void saveUiFont(const QFont &font);
QFont loadEditorFont();
void saveEditorFont(const QFont &font);


namespace defaults {

QFont uiFont();
QFont editorFont();

}  // end namespace defaults

}  // end namespace setting
#endif // SETTINGS_HPP
