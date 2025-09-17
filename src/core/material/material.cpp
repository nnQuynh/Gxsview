/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "material.hpp"

#include <algorithm>
#include <cstdlib>
#include <regex>
#include <stdexcept>
#include <vector>

#include "core/io/input/dataline.hpp"
#include "core/utils/numeric_utils.hpp"
#include "core/utils/utils.hpp"
#include "core/utils/system_utils.hpp"
#include "core/formula/fortran/fortnode.hpp"

#ifndef NO_ACEXS
#include "component/libacexs/libsrc/xsdir.hpp"
#endif

namespace {

#ifndef NO_ACEXS
// get Default NTY from particle type.
//ace::NTY getDefaultNty(phys::ParticleType ptype)
//{
//	if(ptype == phys::ParticleType::PHOTON) {
//		return ace::NTY::CONTIUNOUS_PHOTOATOMIC;
//	} else if (ptype == phys::ParticleType::NEUTRON) {
//		return ace::NTY::CONTINUOUS_NEUTRON;
//	} else {
//		std::cerr << "ProgramError: particle type other than neutron and photon is not implemented yet." << std::endl;
//		abort();
//	}
//}

ace::NTY particleTypeToNty(phys::ParticleType ptype, bool isPhotoNuclear)
{
    using PType = phys::ParticleType;
    static const std::unordered_map<PType, ace::NTY> ntyMap{
        {PType::NEUTRON, ace::NTY::CONTINUOUS_NEUTRON},
        {PType::PHOTON, ace::NTY::CONTIUNOUS_PHOTOATOMIC},
        {PType::ELECTRON, ace::NTY::ELECTRON},
        {PType::PROTON, ace::NTY::PROTON},
        {PType::DEUTERON, ace::NTY::DEUTERON},
        {PType::TRITON, ace::NTY::TRITON},
        {PType::HELION, ace::NTY::HELION},
        {PType::ALPHA, ace::NTY::ALPHA},
    };
    if(isPhotoNuclear && ptype == PType::PHOTON) return ace::NTY::PHOTONUCLEAR;

    auto it = ntyMap.find(ptype);
    if(it != ntyMap.end()) {
        return it->second;
    } else {
        std::string message = "No NTY is defined for particle = " + phys::particleTypeTostr(ptype);
        throw std::runtime_error(message);
    }

}

#endif

}  // end anonymous namesapce

constexpr int mat::Material::VOID_ID;
constexpr int mat::Material::UNDEF_ID;
constexpr int mat::Material::DDEF_ID;

using NuclideMultiMap = std::unordered_multimap<phys::ParticleType, std::pair<std::shared_ptr<const mat::Nuclide>, double>>;



#ifndef NO_ACEXS
/*
 * Modify the zaid string depending on incident-particle, option, photonuclear-flag
 * to be suitable for serching in xsdir file.
 *
 * # definition
 * ZAID: ZZZAAA.IIC
 * ZZZ: Atomic number
 * AAA: Mass number
 * II: Idntifier
 * C: Class
 *
 * If inciden particle type is photon and photonuclear_flag is false,
 * input_zidString   particle_type   option    photonuclear_flag     returned_string
 *   26056.50c       neutron         nlib=80c                          26056.50c
 *   26056           neutron         nlib=80c                          26056.80c
 *   26056.49y       neutron         nlib=80c                          26056.49y
 *   26056.50c       photon          nlib=80c        false             26000
 *   26056.50c       photon          nlib=80c        true              26056
 *   26056.84p       photon          nlib=80c        false             26000.84p
*/
std::string mat::Material::modifyAceSrting(std::string zaidString,
    phys::ParticleType &ptype,
    const std::unordered_map<std::string, std::string> &opts,
    bool isPhotonuclear)
{
    using AceClass = ace::NTY;
    using PType = phys::ParticleType;

    // からの拡張子がある場合は削除する
    if(zaidString.at(zaidString.size()-1) == '.') zaidString = zaidString.substr(0, zaidString.size()-1);

    if(ace::hasClassStr(zaidString)) {
        AceClass aceClass = ace::getNtyFromZaidx(zaidString);
        // EARLY RETURN.  Since the dossimeter file is special, return it early. Hereafter, I don't have to think about dosimetry file
        if(aceClass == AceClass::DOSIMETRY) return (ptype == PType::NEUTRON ) ? zaidString : "";

        // Return ziadString as it is if particle type and AceClass is matched.
        if(    (aceClass == AceClass::CONTINUOUS_NEUTRON && ptype == PType::NEUTRON)
            || (aceClass == AceClass::CONTIUNOUS_PHOTOATOMIC && ptype == PType::PHOTON && !isPhotonuclear)
            || (aceClass == AceClass::PHOTONUCLEAR && ptype == PType::PHOTON && isPhotonuclear)
            || (aceClass == AceClass::ELECTRON && ptype == PType::ELECTRON)
            || (aceClass == AceClass::PROTON && ptype == PType::PROTON)) {
            return zaidString;
        } else {
            // Remove class string fron ZAID because ptype and class is not mathced.
            zaidString = ace::getZaStr(zaidString);
        }
    }

    // In photoatomic or electron case, the mass number is ignored. So AAA should be replaced by "000".
    // Since it is confirmed that there is no class character string here (replaced or returned), JUST the last 3 characters should be replaced.
    if((ptype == PType::PHOTON && !isPhotonuclear) || ptype == PType::ELECTRON) {
        zaidString = zaidString.substr(0, zaidString.size()-3) + "000";
    }

    // Apply options if exist.
    auto it = opts.cbegin();
    if(it == opts.cend()) return zaidString;
    switch(ptype) {
    case PType::NEUTRON:
        it = opts.find("nlib");
        break;
    case PType::PHOTON:
        it = isPhotonuclear ? opts.find("pnlib") : opts.find("plib");
        break;
    case PType::ELECTRON:
        it = opts.find("elib");
        break;
    case PType::PROTON:
        it = opts.find("hlib");
        break;
    default:
        mWarning() << "Cross section reading for the particle = "
                   << phys::particleTypeTostr(ptype) << " is not implemented." ;
        return "";
    }
    return (it == opts.cend()) ? zaidString : zaidString + "." + it->second;
}




void addNuclideData(const std::shared_ptr<const ace::XsDir> &xsdir,
    const std::string &targetID,
    double abundance,
    phys::ParticleType ptype,
    bool isPhotonuclear,
    bool doThrowException,
    NuclideMultiMap *nuclides)
{
    const ace::NTY nty = particleTypeToNty(ptype, isPhotonuclear);
    // ここまででtargetのIDが確定。
    ace::XsInfo info;
    try {
        // FIXME ここでは核種が見つからない例外と一般の例外を分ける。
        info = xsdir->getNuclideInfo(targetID, nty);
    } catch (std::exception &e) {
        std::string message = std::string("while reading nulide data, error = ") + e.what();
        mWarning() << message;
        if(doThrowException) {
            throw std::runtime_error(message);
        } else {
            // 輸送対象であるが、断面積が見つからないという状態もあり得るのでそのときは
            // 空のデータを追加する。
            mWarning() << "No ace file found for target =" << targetID
                       << ", incident particle =" << phys::particleTypeTostr(ptype)
                       << ", photonuclear =" << isPhotonuclear << ". Dummy data appeneded.";
            nuclides->emplace(ptype, std::make_pair(nullptr, 0));
            return;
        }
    }

    // Type2 Ace(バイナリフォーマット)には未対応なので例外発生にする。
    // 中途半端に核種を読み込むとMaterialレベルのfractionが合わなくなるなどの不都合が生じる。
    if(info.filetype == 2) {throw std::runtime_error("Binary ACE file (type = 2) is not supported yet.");}

    // 核種が重複する場合はmapに追加するのではなくabundanceを足し算する。
    auto range = nuclides->equal_range(ptype);
    bool hasEmplaced = false;
    for(auto it = range.first; it != range.second; ++it) {
        // ダミーデータの核種データにはnullptrが入っているので、その場合は無視する。
        if(it->second.first && it->second.first->zaid() == info.tableID) {
            it->second.second += abundance;
            hasEmplaced = true;
        }
    }
    // Xsdir::datapath()は環境変数の読み取りもサポートしている。
    std::string datapath = xsdir->datapath();
    if(!hasEmplaced) {
//        mDebug() << "Start reading Acefile, ID===" << info.tableID << "file=" << datapath + PATH_SEP + info.filename;
        utils::SimpleTimer timer;
        timer.start();
        std::shared_ptr<const mat::Nuclide> nuc
            = mat::Nuclide::createNuclide(datapath + PATH_SEP + info.filename,
                info.awr, info.tableID, info.address);
        nuclides->emplace(ptype, std::make_pair(nuc, abundance));
        timer.stop();
//        mDebug() << "Nuclide data from " << info.tableID << "for ZAIDX =" << info.tableID << "constructed in " << timer.msec() << "(ms)";
    }
}
#endif

const std::shared_ptr<const mat::Material> mat::Material::void_material_ptr()
{
    static std::shared_ptr<const Material> voidMatPtr = std::make_shared<const Material>(VOID_ID, res::VOID_MATNAME);
    return voidMatPtr;
}

const std::shared_ptr<const mat::Material> mat::Material::undef_material_ptr()
{
    static std::shared_ptr<const Material> undefMatPtr = std::make_shared<const Material>(UNDEF_ID, res::UNDEF_MATNAME);
    return undefMatPtr;
}

const std::shared_ptr<const mat::Material> mat::Material::ddef_material_ptr()
{
    static std::shared_ptr<const Material> ddefMatPtr = std::make_shared<const Material>(DDEF_ID, res::DOUBLE_MATNAME);
    return ddefMatPtr;
}









// ptypesが空ならば断面積データは読み込まない
std::shared_ptr<const mat::Material> mat::Material::createMaterial(const std::string &idStr,
																   std::size_t id,
																   const std::shared_ptr<const ace::XsDir> &xsdir,
																   const std::vector<phys::ParticleType> &ptypes,
																   const std::vector<std::string> &nuclideParams,
                                                                   const std::unordered_map<std::string, std::string> &opts,
                                                                   const bool isPhotonuclearEnabled,
																   const std::string buildupFactorName)
{
//    mDebug() << "#### Enter create Material idStr ===" << idStr << "ptypes===" << ptypes << "photonuclear ===" << isPhotonuclearEnabled;
// NO_ACEXSが定義されている場合、パラメータは全て無視してvoidマテリアルを返す。
#ifndef NO_ACEXS
    assert(xsdir);  // xsdirは未割り当てではいけない(aceを使うなら)

	/*
	 * ptypesが空ならばnuclidesは空の値が入り、mat::MaterialはIDだけの空のmaterialが返る。
	 * この時はxsdirは使用されないのでxsdirは空でも良い。
	 *
	 * ptypesとxsdirの整合性を取る必要があるのは設計が良くない。
	 *
	 * ptypesが非emptyでxsdirがemptyの場合多分バグるのでとりあえずチェックしておく。
	 * TODO sourceセクションが定義済みなのにxsdirが未定義の場合問題になる。
	 */
	//assert(ptypes.empty() || !xsdir->empty());
	if(!ptypes.empty() && xsdir->empty()) {
        std::stringstream ss;
        ss << "No xs file was found in the xsdir file for patricle(s) = {";
        for(size_t i = 0; i < ptypes.size(); ++i) {
            ss << phys::particleTypeTostr(ptypes.at(i));
            if(i != ptypes.size()-1) ss << ", ";
        }
        ss << "}";
        throw std::invalid_argument(ss.str());
	}

    // particleをキーにして核種スマポと存在比のペアを保存する。
    NuclideMultiMap nuclides;
	for(size_t i = 0; i < nuclideParams.size(); i += 2) {
        std::string nuclideName = nuclideParams.at(i);
        double abundance = fort::eq(nuclideParams.at(i+1));
//        mDebug() << "nuclideName===" << nuclideName << "abundance===" << abundance;
		/*
		 * ここで 核種名と存在量が与えられる。
		 * ・問題1：ZAIDのidentifier,classが省略されている場合。→ 最初に見つかったライブラリを読み込む
		 * ・問題2：フルZAIDが与えられている場合でも、ptypesに存在する粒子種の分は読み込む必要がる。
		 *			→ フルZAIDの分は指定されたテーブルを、それ以外の粒子についてはidentifier, classなしとして最初に見つかったライブラリを読み込む
		 */
		/*
		 * ZAIDは
		 * ZZZAAA.ddC
		 * Z:atomic number、A:mass number, d:identifier, c:class
		 *
		 * SZAX(拡張ZAID)
		 * SSSZZZAAA.dddCC
		 * S:excited state, Z:atomic number, A:mass number, d:identifier, c:class
		 * ※SZAXのclassはZAIDのクラスを拡張していて非互換。
		 *
		 */
        for(phys::ParticleType ptype: ptypes) {
//            mDebug() << "Creating material instance for particle ===" << ptype;
            // とりあえず中性子,光子、p,d,t,s,aはできたのでそれ以外はエラーにしておく
            if(ptype != phys::ParticleType::NEUTRON
                    && ptype != phys::ParticleType::PHOTON
                    && ptype != phys::ParticleType::PROTON
                    && ptype != phys::ParticleType::DEUTERON
                    && ptype != phys::ParticleType::TRITON
                    && ptype != phys::ParticleType::HELION
                    && ptype != phys::ParticleType::ALPHA) {
                std::string message = "Reading cross sections for this kind of particle is not implmented. particle = ";
                mWarning() << message + "\"" + phys::particleTypeTostr(ptype) + "\"";
//                throw std::invalid_argument(message + "\"" + phys::particleTypeTostr(ptype) + "\"");
            }
            // ここでtargetIDをptype, opts, isPhotonuclearに応じた核種入力に修正する。
            std::string targetID = mat::Material::modifyAceSrting(nuclideName, ptype, opts, false);
            if(targetID.empty()) continue;
            // 入射粒子に応じたaceファイルがない場合があるがこれは警告に留める(第6引数=falseで例外を出さない)
            // 荷電粒子入射を有りにした場合、aceファイルはない場合の方が多いため。
            addNuclideData(xsdir, targetID, abundance, ptype, false, false, &nuclides);

            // Add photonuclear file if ptype==photon and photonuclea enabled.
            if(ptype == phys::ParticleType::PHOTON && isPhotonuclearEnabled) {
                targetID = mat::Material::modifyAceSrting(nuclideName, ptype, opts, true);
                addNuclideData(xsdir, targetID, abundance, ptype, true, false, &nuclides);
            }
        }


    } // 核種入力ループ




	/*
	 *  nuclidesには{ParticleType, pair<shared<Nuclide>,abundance>} が入っているので
	 * これをMaterialの内部表現に合わせる。
	 */

	// まずabundanceが1になるように規格化
    std::unordered_map<phys::ParticleType, double> totalAbundances;
    std::set<phys::ParticleType> actualPtypes;
    for(auto it = nuclides.begin(); it != nuclides.end(); ++it) actualPtypes.insert(it->first);
    for(auto ptype: actualPtypes) totalAbundances[ptype] = 0;  // 核種ごとの合計値
    for(auto it = nuclides.begin(); it != nuclides.end(); ++it) {
		// it->firstがparticle
        // FIXME これだと光子の場合光核と光原子で２倍になるのでは？
		totalAbundances.at(it->first) += (it->second).second;
	}

    bool doNormalization = true;
	for(auto totalPair: totalAbundances) {
		if(utils::isSameDouble(totalPair.second, 0)) {
            mWarning() << "Total fraction is zero in material " << idStr << "for incident-particle ="
                       << phys::particleTypeTostr(totalPair.first);
            doNormalization = false;
		} else if(!utils::isSameDouble(std::abs(totalPair.second), 1)) {
			mWarning() << "In material" << idStr << "for" << phys::particleTypeTostr(totalPair.first)
			           << ", Sum of each nuclides' fraction is not 1 in material\"" << idStr << "\""
			           << " , sum = " << std::abs(totalPair.second) << ", normalized.";
		}
	}
    if(doNormalization) {
        for(auto it = nuclides.begin(); it != nuclides.end(); ++it) {
            (it->second).second /= totalAbundances.at(it->first);
        }  // 規格化終わり。
    }

    // 今のデータ構造では、photoatomicもphotonuclearも同じphotonキーに格納されているので
    // photonuclearが有効化されている場合、photonキーに格納されているnuclideのabundanceは2倍する
    if(isPhotonuclearEnabled && std::find(ptypes.begin(), ptypes.end(), phys::ParticleType::PHOTON) != ptypes.end()) {
        auto range = nuclides.equal_range(phys::ParticleType::PHOTON);
        for(auto it = range.first; it != range.second; ++it) {
            it->second.second *= 2.0;
        }
    }


	/*
	 * FIXME mode Pの時、6012, 6013両者とも6000として扱っているが、(密度が正、即ち1e24 g/atomで入力している場合)実際には原子量を考慮して密度換算する必要がある。
     * これは密度を正の値(個数密度)で与えた時に問題となる。実際には6012は6000より軽く、 6013は6000よりも重い。
     * 天然組成 "6012 0.989  6013 0.011" 以外の場合一致しない。
	 */



	// さらにabundanceが負の場合は原子数比に変換する。
	// NOTE あとでの使用を考えるとnuclides.secondは質量割合にしたほうが良いかも???
	for(auto it = totalAbundances.begin(); it != totalAbundances.end(); ++it) {
		if(it->second < 0) {
			auto particleType = it->first;
			double newTotal = 0;
			for(auto nit = nuclides.begin(); nit != nuclides.end(); ++nit) {
				if(nit->first == particleType) {
					newTotal += (nit->second).second * (nit->second).first->awr();
				}
			}
			for(auto nit = nuclides.begin(); nit != nuclides.end(); ++nit) {
				if(nit->first == particleType) {
					(nit->second).second /= newTotal;  // newTotalもsecondも負だからこれで正になる
				}
			}
		}
	}

	// ipモードではptypesが空になっているので、totalAbundances及びnuclidesも空のままとなっている。

    return std::make_shared<const mat::Material>(idStr, id, nuclides, buildupFactorName);
#else
    (void) idStr;
    (void) id;
    (void) xsdir;
    (void) ptypes;
    (void) nuclideParams;
    (void) opts;
    (void) buildupFactorName;
    (void) isPhotonuclearEnabled;
    return std::make_shared<const mat::Material>(idStr, id);
#endif


}



bool isMaterialTitle(const std::string str)
{
	std::string argstr(str);
	utils::toupper(&argstr);
	auto inputVec = utils::splitString(" ", argstr, true);
	if(inputVec.empty()) return false;  // 空白行はMaterialタイトルではない
	return inputVec.at(0).substr(0,1) == "M";
}





// nuclidesはparticleをキーにして、 shared<Nuclide>と質量割合のペアを格納
mat::Material::Material(const std::string &name, int id,
						const nuclide_map_type &nuclides,
						const std::string &bfName)
	: id_(id), name_(name), buildupFactorName_(bfName)
{
	// nuclides_ は高速アクセスできるようにvectorなのでまずnuclideが全粒子データを格納できるように拡張する。
	int maxParticleCount = 0; // 粒子種数
	for(auto it = nuclides.begin(); it != nuclides.end(); ++it) {
		int particleNumber = static_cast<int>(it->first);
//        mDebug() << "particle====" << it->first << "particleNumber === " << particleNumber;
		if(maxParticleCount < particleNumber) maxParticleCount = particleNumber;
	}
	nuclides_.resize(maxParticleCount + 1);
	for(auto it = nuclides.begin(); it != nuclides.end(); ++it) {
		// it->first はParticleType, secondはpair<shared_ptr<const Nuclide>, double>
		nuclides_.at(static_cast<int>(it->first)).emplace_back(it->second);
	}

    // マテリアルの平均原子量を計算。
    if(nuclides.empty()) {
        // sourceなしやipモードで表示のみの場合はnuclidesが空
        // 原子質量はACEファイル記載の値を使用しているので、--no-xsにはamuが不明になる。
        // 不明時は負の値を返すこととする。
        averageNuclideMassAmu_ = -1;
	} else {
        // 平均原子量を計算
        // nuclide_map_type はmultimap<ParticleType, pair<shared_ptr<Nuclide>, double>>
        // なぜならキーとなる粒子が光子の場合、光原子、光核の２個が格納されている場合がるから。
        //
        // ※　M1 1002 1　となっている場合
        // 光核ライブラリのawrは2(ZAID=1002)を返し、 光原子ライブラリのawrは1(ZAID=1000)を返す。
        // 基本的に光原子ファイルがある場合はそちらの方が正しい。
        // 光子入射時に光核のみで計算することは無いので光原子で計算する。
        auto ptype = nuclides.begin()->first;  // 最初の粒子種を使って計算する。
        auto range = nuclides.equal_range(ptype);
        double total = 0;
        /*
         * nuclidesはunordered_multimapで、
         * キーがphys::ParticleType,
         * バリューが std::pair<std::shared_ptr<const Nuclide>, double>>でfirstが核種クラスでsecondが存在比
         */
        for(auto it = range.first; it != range.second; ++it) {
            // 核種クラススマポが未割当か光核ファイルなら飛ばす（光核と光原子でファイルでの二重カウントを避けるため）
            if(!it->second.first || it->second.first->isPhotonuclearFile()) continue;
//            mDebug() << "abandance =" << it->second.second << "nucmass=" << it->second.first->awr();
            total += it->second.second * it->second.first->awr();
        }
//        mDebug() << "total====" << total << "nmass=" << phys::NEUTRON_MASS_AMU;
        averageNuclideMassAmu_ = total*phys::NEUTRON_MASS_AMU;

	}

}

constexpr double NAbarn = phys::NA*1e-24; // NA * 1e-24
double mat::Material::macroTotalXs(phys::ParticleType ptype, double dens, double energy) const
{
#ifndef NO_ACEXS
	if(dens < 0) {
        throw std::invalid_argument("ProgramError, negative density is set to calculate macroscopic total xs.");
	}
	double microTotalXs = 0;
	int paritcleIndex = static_cast<int>(ptype);
	if(nuclides_.empty()) return 0;  // voidなら核種データなしなのでxsは0
	//mDebug() << "AverageNuclideMass=" << averageNuclideMassAmu_;
	for(auto &nuclidePair: nuclides_[paritcleIndex]) {
		try {
//            mDebug() << "nuclide=" << nuclidePair.first->zaid() << "abandance(num)=" << nuclidePair.second
//                     << "abandance(wt)=" << nuclidePair.second*nuclidePair.first->awr()*phys::NEUTRON_MASS_AMU/averageNuclideMassAmu_
//                     << "E=" << energy << "totXs=" << nuclidePair.first->getTotalXs(energy);
			microTotalXs += nuclidePair.first->getTotalXs(energy)
			                *nuclidePair.second/averageNuclideMassAmu_;
		} catch (std::out_of_range &oor) {
            throw std::invalid_argument(std::string(oor.what()) + ", in nuclide =" + nuclidePair.first->zaid() + ", material =" + name_);
		}
	}
//    mDebug() << "NAb, dens, microTotalXs===" << NAbarn << dens << microTotalXs;
	return NAbarn*dens*microTotalXs;
#else
    (void) ptype;
    (void) dens;
    (void) energy;
    return 0;
#endif
}

bool mat::Material::isReservedMaterialName(const std::string &matName)
{
    if(matName.size() <= 2)  return false;
    const std::string reservedSuffix = std::string(res::RESERVER_CHAR) + res::MATERIAL_CHAR;
    return matName.substr(0,3) == reservedSuffix;
}






