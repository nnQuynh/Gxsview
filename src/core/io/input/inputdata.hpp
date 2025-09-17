/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef INPUTDATA_HPP
#define INPUTDATA_HPP

#include <list>
#include <limits>
#include <fstream>
#include <vector>
#include "core/filesystem_mod.hpp"

#include "core/io/input/dataline.hpp"
#include "core/io/input/mcmode.hpp"
#include "core/io/input/phits/phits_metacards.hpp"
#include "core/io/input/common/trcard.hpp"
#include "core/io/input/patricletrackformat.hpp"

#include "core/physics/physconstants.hpp"
#include "core/option/config.hpp"

enum class McMode;

namespace inp {


/*
 * MCNP, Phitsの入力データ共通処理
 * 1.ファイル読み込み、
 * 2.インクルード処理
 * 3.コメント削除
 * 4.IJMR展開
 * を行う。
 *
 */

/*
 * 先頭空白継続行が認められるセクション
 * ・cell
 * ・surface
 * ・material
 * ・transform
 * 認められないセクション
 * ・parameter
 * ・source
 * ・tally
 *
 * というように分かれている。
 * 行連結の前に実施できるメタカード処理はファイルインクルードのみとしているので
 * sectionに分ける前に実施できる作業はinclude処理のみとなる。
 * よってgeometry,やsourceのconstruct時にはメタカード処理をそれぞれ実施しなければならない。
 *
 * 但し行連結はセクション構造に影響を与えないと考えられるのでセクション分けの後に
 * meta処理をすれば良い
 */


// std::list<DataLine>をラップ
#ifdef ENABLE_GUI
#include <QObject>
class InputData: public QObject
{
	Q_OBJECT
signals:
	void fileOpenSucceeded(std::pair<std::string, std::string> filePair) const;
    void requestOpenTrackFile(std::pair<inp::ptrack::FORMAT, std::string>) const;
#else
class InputData
{
#endif

// static
public:
	static void removeComment(McMode mode, std::list<DataLine> *inputData);
	static void concatLine(std::list<DataLine> *inputData, bool enablePreConcat, bool warnPhitsCompat);
	static void replaceSemicolon(std::list<DataLine> *inputData, bool warnPhitsCompat);  // phitsでは;で行内複数入力できるので;は改行に置き換える
	static void expandIjmr(std::list<DataLine> *inputData, bool warnPhitsCompat);
//    static void replaceConstants(std::list<DataLine> *inputData);
    static std::string getAlternativeXsdirFileName(bool quiet);
	static void toLowerDataLines(std::list<inp::DataLine> *lines);

public:
    InputData(const std::shared_ptr<const std::filesystem::path> &absInpPath, const conf::Config &config);
	virtual ~InputData(){;}

    McMode mode() const {return config_.mode;}  // deprecated
	std::list<DataLine>* dataLines() {return &dataLines_;}
    const std::string dir() const {return absInputFilePath_->parent_path().u8string();}
    const std::string file() const {return absInputFilePath_->filename().u8string();}
    const std::string path() const {return absInputFilePath_->u8string();}

	// xsdirファイルの実在を確認する。
	bool confirmXsdir() const;

	// インターフェイス
    virtual void init();  // MCNPとphitsに共通する初期化
	virtual std::vector<phys::ParticleType> particleTypes() const = 0;
    virtual bool isPhotonuclearEnabled() const {return false;}

    const std::string &xsdirFilePath() const {return config_.xsdir;}
	const std::list<DataLine> &cellCards() const {return cellCards_;}
	const std::list<DataLine> &surfaceCards() const {return surfaceCards_;}
	const std::list<DataLine> &materialCards() const {return materialCards_;}
	const std::list<DataLine> &transformCards() const {return transformCards_;}
	// 色指定があるのはphitsだけである。
	virtual std::list<DataLine> colorCards() const {return std::list<DataLine>();}

	// データダンプ
	void dump(std::ostream &os)  const;
	void dumpData(std::ostream &os)  const;
	static void dump(std::ostream& os, const std::list<DataLine>& dataList);
	static void dumpData(std::ostream& os, const std::list<DataLine>& dataList);

protected:
    std::shared_ptr<const std::filesystem::path> absInputFilePath_;
    conf::Config config_;

	std::list<DataLine> dataLines_;

	std::list<DataLine> cellCards_;
	std::list<DataLine> surfaceCards_;
	std::list<DataLine> materialCards_;
	std::list<DataLine> transformCards_;

    // readFileはGUIを有効化している場合Qtのsignalをemitするので非staticのメンバ関数である必要がある
    // stopFunctionは読み込んだ文字列が一定の条件を満たす場合にtrueを返し、その場合ファイル読み込みを打ち切るための関数
    std::list<DataLine> readFile(const std::string &parentFileName,
								 const std::shared_ptr<const std::filesystem::path> &absFilePath,
                                 bool echo = true,
                                 std::size_t startLine = 0 ,
                                 std::size_t endLine = phits::MAX_LINE_NUMBER,
                                 std::function<bool(std::string)> stopFunction = nullptr);
};


}  // end namespace inp

#endif // INPUTDATA_HPP
