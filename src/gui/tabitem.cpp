/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "tabitem.hpp"

#include <iostream>
#include "config/guiconfig.hpp"

TabItem::TabItem(QWidget *parent, const QString &text, const gconf::GuiConfig *gconf)
    : QWidget(parent), tabText_(text), guiConfig_(gconf)
{}

TabItem::~TabItem(){}

void TabItem::handleFontChanged() {}

void TabItem::showEvent(QShowEvent *ev)
{
	Q_UNUSED(ev);
	emit tabFocused(true);
}

void TabItem::hideEvent(QHideEvent *ev)
{
	Q_UNUSED(ev);
	emit tabFocused(false);
}

