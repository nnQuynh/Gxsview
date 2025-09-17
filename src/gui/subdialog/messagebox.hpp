/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef MESSAGEBOX_HPP
#define MESSAGEBOX_HPP

#include <QMessageBox>
#include <QString>
#include <QWidget>

namespace GMessageBox{
int info(QWidget *parent, const QString &title, const QString &message, bool copyable=true, bool hasCancelButton = false);
int warning(QWidget *parent, const QString &title, const QString &message, bool copyable=true, bool hasCancelButton = false);
int critical(QWidget *parent, const QString &title, const QString &message, bool copyable=true, bool hasCancelButton = false);

int info(QWidget *parent, const QString &message, bool copyable=true, bool hasCancelButton = false);
int warning(QWidget *parent, const QString &message, bool copyable=true, bool hasCancelButton = false);
int critical(QWidget *parent, const QString &message, bool copyable=true, bool hasCancelButton = false);
}

#endif // MESSAGEBOX_HPP
