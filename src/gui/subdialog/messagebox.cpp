/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "messagebox.hpp"

#include <QMessageBox>


namespace {
constexpr int MAX_MESSAGE_LENGTH = 300;
}  // end anonymous namespace


template<QMessageBox::Icon ICON>
int execMessageBox(QWidget *parent, const QString &title, const QString &message, bool copyable, bool hasCancelButton)
{
	QString dispMessage = message;
	if(dispMessage.size() > MAX_MESSAGE_LENGTH) {
		// 前半MAX_MESSAGE_LENGTH文字 + " ...... " + 後ろ20文字で代表させる
		dispMessage = dispMessage.mid(0, MAX_MESSAGE_LENGTH)
				+ " ...*snip*(see log widget on the status bar)... "
				+ dispMessage.mid(message.size()-20);
	}

    QMessageBox qmb(ICON, title, dispMessage, QMessageBox::Ok, parent);
    if(hasCancelButton) qmb.addButton(QMessageBox::Cancel);
	if(copyable) qmb.setTextInteractionFlags(Qt::TextSelectableByMouse);
	return qmb.exec();
}

int GMessageBox::warning(QWidget *parent, const QString &title, const QString &message, bool copyable, bool hasCancelButton)
{
    return execMessageBox<QMessageBox::Warning>(parent, title, message, copyable, hasCancelButton);
}


int GMessageBox::critical(QWidget *parent, const QString &title, const QString &message, bool copyable, bool hasCancelButton)
{
    return execMessageBox<QMessageBox::Critical>(parent, title, message, copyable, hasCancelButton);
}

int GMessageBox::info(QWidget *parent, const QString &title, const QString &message, bool copyable, bool hasCancelButton)
{
    return execMessageBox<QMessageBox::Information>(parent, title, message, copyable, hasCancelButton);
}

int GMessageBox::info(QWidget *parent, const QString &message, bool copyable, bool hasCancelButton)
{
    return info(parent, QObject::tr("Information"), message, copyable, hasCancelButton);
}

int GMessageBox::warning(QWidget *parent, const QString &message, bool copyable, bool hasCancelButton)
{
    return warning(parent, QObject::tr("Warning"), message, copyable, hasCancelButton);
}

int GMessageBox::critical(QWidget *parent, const QString &message, bool copyable, bool hasCancelButton)
{
    return critical(parent, QObject::tr("Critical"), message, copyable, hasCancelButton);
}
