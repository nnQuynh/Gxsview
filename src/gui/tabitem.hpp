/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef TABITEM_HPP
#define TABITEM_HPP

#include <cassert>
#include <QWidget>

#include "component/picojson/picojson.h"
namespace gconf{
struct GuiConfig;
}

class TabItem : public QWidget
{
	Q_OBJECT
public:
    explicit TabItem(QWidget *parent = nullptr, const QString &text = "", const gconf::GuiConfig* gconf = nullptr);
    virtual ~TabItem();
    virtual void activate() = 0;  // active化された時に呼ぶ関数
    virtual void applyDefaultSize() = 0;
    virtual void closeTab() = 0;
	virtual void retranslate() = 0;
	// タブによってはwidgetパーツのインスタンスにcssを適用したい。がそれをするとQApplicationでcss変更した時にsegvする。
	// これを防止するためには個別のインスタンスのcssをクリアする必要がある。
	virtual void clearStyleSheet(){;}
	// タブの中身をエクスポートするインターフェイス
	virtual void exportToRasterGraphics() {assert(!"exportToRaster should be implemented or shouldn't be called.");}
	virtual void exportToVectorGraphics() {assert(!"exportToVector should be implemented or shouldn't be called.");}

	const QString &tabText() const {return tabText_;}

    virtual picojson::value json() const {return picojson::value();}

public slots:
    virtual void handleFontChanged();

signals:
	void tabFocused(bool);

protected:

	virtual void showEvent(QShowEvent *ev) override;
	virtual void hideEvent(QHideEvent *ev) override;


	QString tabText_;


    const gconf::GuiConfig *const guiConfig_;
};

#endif // TABITEM_HPP
