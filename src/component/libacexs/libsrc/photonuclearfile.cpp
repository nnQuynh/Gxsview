#include "photonuclearfile.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

#include "aceutils.hpp"
#include "utils/string_util.hpp"
#include "mt.hpp"
#include "acefile.hpp"
namespace {
const double SMALL = 1e-30;
template <class T>
void dumpVec(const std::vector<T>& vec) {
    for(size_t i = 0; i < vec.size(); i++) {
        std::cout << "i=" << i << ", v = " << vec.at(i) << std::endl;
    }
}

}




// AceFile(ifs, id)を呼ぶと対象ID核種あるいは最初の核種がseekされ、
// xss_, nxs_, jxs_が読み込まれる。
ace::PhotonuclearAceFile::PhotonuclearAceFile(std::ifstream &ifs, const std::string &id, std::size_t startline):
	AceFile(ifs, id, startline)
{
    // ###  NXS table
    assert(nxs_.size() >= 16);
    // Index starts with 1 in MCNP document(MCNP5 manual App.F)
    // but starts with 0 in C++.
    LXS = nxs_.at(0);
    ZA = nxs_.at(1);
    NES = nxs_.at(2);
    NTR = nxs_.at(3);
    NTYPE = nxs_.at(4);
    NPIXS = nxs_.at(5);
    NEIXS = nxs_.at(6);
    TVN = nxs_.at(15);

    // ### JXS table
    assert(jxs_.size() >= 7);
    ESZ = jxs_.at(0);
    TOT = jxs_.at(1);
    NON = jxs_.at(2);
    ELS = jxs_.at(3);
    THN = jxs_.at(4);
    MTR = jxs_.at(5);
    LQR = jxs_.at(6);
    LSIG = jxs_.at(7);
    SIG = jxs_.at(8);
    IXSA = jxs_.at(9);
    IXS = jxs_.at(10);

    // NOTE ここがACEファイル読み取りの核心。AceFileコンストラクタはヘッダの共通処理のみ。
    readXss();
//    DumpNXS(std::cout);
//    DumpJXS(std::cout);


}


#include "../../../core/utils/message.hpp"  // for DEBUG

struct IXSArray {
    int IPT;    // particle ipt number
    int NTRP;   // number of MT reactions producing this particle
    int PXS;    // Location of total particle production cross-section data
    int PHN;    // location of particle average heating number data
    int MTRP;   // location of particle production MT reaction numbers
    int TYRP;   // location of reaction coordinate system data
    int LSIGP;  // Reaction yield locators (relative to SIGP)
    int SIGP;   // Primary locator for reaction yield data
    int LANDP;  // Reaction angular distribution locaters (relative to ANDP
    int ANDP;   // Primary locator for angular distribution data
    int LDLWP;  // Reaction energy distribution locators (relative to DLWP)
    int DLWP;   // Primary locator for energy distribution data

    void dump()
    {
        std::cout << "IXS Array:";
        std::cout << "\n IPT   = " << IPT
                  << "\n NTRP  = " << NTRP
                  << "\n PXS   = " << PXS
                  << "\n PHN   = " << PHN
                  << "\n MTRP  = " << MTRP
                  << "\n TYRP  = " << TYRP
                  << "\n LSIGP = " << LSIGP
                  << "\n SIGP  = " << SIGP
                  << "\n LANDP = " << LANDP
                  << "\n ANDP  = " << ANDP
                  << "\n LDLWP = " << LDLWP
                  << "\n DLWP  = " << DLWP << std::endl;
    }
};


// See Mcnp5 manual App.F P. F-54
void ace::PhotonuclearAceFile::readXss()
{
    static const std::unordered_map<int, ace::Reaction> iptReactionMap {
        {1, ace::Reaction::PRODUCT_N},
        {2, ace::Reaction::PRODUCT_G},
//        {3, ace::Reaction::ANYTHING_OTHER},  // There is no suitable MT for electron production.
        {9, ace::Reaction::PRODUCT_P},
        {31, ace::Reaction::PRODUCT_D},
        {32, ace::Reaction::PRODUCT_T},
        {33, ace::Reaction::PRODUCT_He3},
        {34, ace::Reaction::PRODUCT_A}
    };

    // ### ESZ Block
    auto epoints = ace::getXssData<double>(xss_, NES, ESZ);
//    mDebug() << "epoints size ===" << epoints.size() << " data === " << epoints;
    // ### TOT Block
    assert(TOT != 0);
//    auto totalxs = ace::getXssData<double>(xss_, NES, TOT);
    XSmap_.emplace(ace::Reaction::PHOTONUCLEAR_TOTAL,
        CrossSection(epoints, ace::getXssData<double>(xss_, NES, TOT), ace::Reaction::PHOTONUCLEAR_TOTAL, 0, 0, 0, 0));

    // ### NON Block
    int nonelasticLocation = (ELS == 0) ? TOT : NON;
//    auto nonelastic   = ace::getXssData<double>(xss_, NES, nonelasticLocation);
    XSmap_.emplace(ace::Reaction::NONELASTIC,
        CrossSection(epoints, ace::getXssData<double>(xss_, NES, nonelasticLocation), ace::Reaction::NONELASTIC, 0, 0, 0, 0));

    // ### ELS Block (empty if ELS ==0)
    if(ELS != 0) {
//        auto elastic      = ace::getXssData<double>(xss_, NES, ELS);
        XSmap_.emplace(ace::Reaction::ELASTIC,
            CrossSection(epoints, ace::getXssData<double>(xss_, NES, ELS), ace::Reaction::ELASTIC, 0, 0, 0, 0));
    }

    // ### THN Block
    if(THN != 0) {
//        auto averageHeating = ace::getXssData<double>(xss_, NES, THN);
        XSmap_.emplace(ace::Reaction::TOTAL_HEATING_NUMBER,
            CrossSection(epoints, ace::getXssData<double>(xss_, NES, THN), ace::Reaction::TOTAL_HEATING_NUMBER, 0, 0, 0, 0));
    }





    // MTR, LQR, LSIG, SIG
    // ### MTR Block
    auto mtNumList = ace::getXssData<int>(xss_, NTR, MTR);
//    mDebug() << "MT list ===" << mtNumList;

    // ### LQR Block
    auto qvalueList = ace::getXssData<double>(xss_, NTR, LQR);
//    mDebug() << "QValues=" << qvalueList;

    // ### LSIG Block
    auto xsLocationList = ace::getXssData<int>(xss_, NTR, LSIG);
//    mDebug() << "LSIG locators =" << xsLocationList;

    // ### SIG block
    // There are "ne" poinnts of cross section. energy = from epoints.at(ie-1) to epoints.at(ie+neｆ-1)
    for(size_t i = 0; i < mtNumList.size(); ++i) {
        size_t ie = getXssData<size_t>(xss_, SIG + xsLocationList.at(i) - 1);
        size_t ne = getXssData<size_t>(xss_, SIG + xsLocationList.at(i));
        auto startIt = epoints.cbegin() + (ie - 1), endIt = epoints.cbegin() + ie - 1 + ne;
        decltype(epoints) mtEpoints(startIt, endIt);
//        auto mtXs = getXssData<double>(xss_, ne, SIG+xsLocationList.at(i)+1);
//        mDebug() << "mt==============" << mtNumList.at(i) << "ie, ne===" << ie << ne;
//        mDebug() << "mt=" << mtNumList.at(i) << "epoints==" << mtEpoints << " xs===" << mtXs;

        // NOTE There is no TYR block in photonuclear file. So 4th argument is 0 tempolary.
//        CrossSection(std::move(mtEpoints), getXssData<double>(xss_, ne, SIG+xsLocationList.at(i)+1), ace::mt::toReaction(mtNumList.at(i)), 0, qvalueList.at(i), ie, 0);
        auto reaction = ace::mt::toReaction(mtNumList.at(i));

        XSmap_.emplace(reaction, CrossSection(std::move(mtEpoints), getXssData<double>(xss_, ne, SIG+xsLocationList.at(i)+1), reaction, 0, qvalueList.at(i), ie, 0));
    }

    //### IXS Block (secondary particle production cross section)
    std::vector<IXSArray> ixsArrays;
    for(int secondaryParticleIndex = 0; secondaryParticleIndex < NTYPE; ++secondaryParticleIndex) {
        IXSArray ixsArr;
        int headLocation = IXSA + NEIXS*(secondaryParticleIndex);
//        mDebug() << "For secondary particle index ===" << secondaryParticleIndex << "head locator ===" << headLocation;

        // IXS array parameters
        ixsArr.IPT  = ace::getXssData<int>(xss_, headLocation);
        ixsArr.NTRP = ace::getXssData<int>(xss_, headLocation + 1);
        ixsArr.PXS  = ace::getXssData<int>(xss_, headLocation + 2);
        ixsArr.PHN  = ace::getXssData<int>(xss_, headLocation + 3);
        ixsArr.MTRP  = ace::getXssData<int>(xss_, headLocation + 4);
        ixsArr.TYRP  = ace::getXssData<int>(xss_, headLocation + 5);
        ixsArr.LSIGP  = ace::getXssData<int>(xss_, headLocation + 6);
        ixsArr.SIGP  = ace::getXssData<int>(xss_, headLocation + 7);
        ixsArr.LANDP  = ace::getXssData<int>(xss_, headLocation + 8);
        ixsArr.ANDP  = ace::getXssData<int>(xss_, headLocation + 9);
        ixsArr.LDLWP  = ace::getXssData<int>(xss_, headLocation + 10);
        ixsArr.DLWP  = ace::getXssData<int>(xss_, headLocation + 11);


        // # PXS Block (total secondary particle-production cross section)
        size_t ie = getXssData<size_t>(xss_, ixsArr.PXS);
        size_t ne = getXssData<size_t>(xss_, ixsArr.PXS + 1);
        assert(static_cast<int>(ie) <= NES && static_cast<int>(ne) <= NES);
        decltype(epoints) prod2ndParXsEpoints(epoints.cbegin() + ie - 1, epoints.cbegin() + ie - 1 + ne);
        auto prod2ndParXs = ace::getXssData<double>(xss_, ne, ixsArr.PXS+2);
//        std::cout << "\n2nd particle === " << secondaryParticleIndex << "  "; ixsArr.dump();
//        mDebug() << "Epoints===" << prod2ndParXsEpoints;
//        mDebug() << "Xs ===" << prod2ndParXs;

        // NOTE 多分このあたりのデータには発生個数がかかっているせいで全断面積より大きくなっているのだと思われる。
        auto reactionIt = iptReactionMap.find(ixsArr.IPT);
        if(reactionIt == iptReactionMap.cend()) {
            std::cerr << "Warning: Reaction for secondary particle IPT = " << ixsArr.IPT << " not found. Ignored." << std::endl;
        } else {
            XSmap_.emplace(reactionIt->second,
                           CrossSection(std::move(prod2ndParXsEpoints), std::move(prod2ndParXs), reactionIt->second, 0, 0, ie, 0));
        }

        // NOTE: reading secondary particle data is not implemented yet
//        std::cout << "reading secondary particle data is not implemented yet." << std::endl;
// ##################  Note: PHN Block is passed because there is no appropriate MT number for them.
//         # PHN Block (particle average heating numbers
//        ie = getXssData<size_t>(xss_, ixsArr.PHN);
//        ne = getXssData<size_t>(xss_, ixsArr.PHN + 1);
//        assert(ie <= NES && ne <= NES);
//        mDebug() << "ie, ne===" << ie << ne;

//        // # MTRP Block (MT numbers that produce this secondary particle)
//        auto mtList = ace::getXssData<int>(xss_, ixsArr.NTRP, ixsArr.MTRP);
//        mDebug() << "Mt list ===" << mtList;

//        // # TYRP Block (coodinate system of the reaction produce this 2nd particle)
//        auto coodinateList = ace::getXssData<int>(xss_, ixsArr.NTRP, ixsArr.TYRP);
//        mDebug() << "Coordinate list === " << coodinateList;

//        // # LSIG Block (locator for reaction yield.)
//        auto yieldLocatorList = ace::getXssData<int>(xss_, ixsArr.NTRP, ixsArr.LSIGP);
//        mDebug() << "yield locator list ===" << yieldLocatorList;

//        // # SIGP Block
//        for(size_t k = 0; k < mtList.size(); ++k) {
//            auto mftype = ace::getXssData<int>(xss_, ixsArr.SIGP + yieldLocatorList.at(k) - 1);
//            mDebug() << "mftype===" << mftype;
//            if(mftype == 13) {
//                //production cross section case
//            } else if (mftype == 6 || mftype == 12 || mftype == 16) {
//                // Reaction multiplyer case
//                auto mtmulti = ace::getXssData<int>(xss_, ixsArr.SIGP  + yieldLocatorList.at(k));
//                auto nr = ace::getXssData<size_t>(xss_, ixsArr.SIGP  + yieldLocatorList.at(k) + 1);
//                auto nbt = ace::getXssData<size_t>(xss_, nr, ixsArr.SIGP  + yieldLocatorList.at(k) + 2);
//            }
//        }
    }
}

void ace::PhotonuclearAceFile::DumpNXS(std::ostream &os)
{
    assert(nxs_.size() == NXS_SIZE);
// ややこしい話だがACEフォーマットの解説で使われている配列は1から始まるのでずれる。
    os << "### NXS table" << std::endl;
    os << "NXS( 1):LXS   Length of the XSS data block                                        = " << LXS << std::endl;
    os << "NXS( 2):ZA    Z and A                                                             = " << ZA << std::endl;
    os << "NXS( 3):NES   Number of Energies                                                  = " << NES << std::endl;
    os << "NXS( 4):NTR   Number of MT entries in the main energy grid                        = " << NTR << std::endl;
    os << "NXS( 5):NTYPE Number of secondary particle types with IXS info                    = " << NTYPE << std::endl;
    os << "NXS( 6):NPIXS Number of parameter entries in the IXS array per secondary particle = " << NPIXS << std::endl;
    os << "NXS( 7):NEIXS Number of entries in the IXS array per secondary particle           = " << NEIXS << std::endl;
    if(nxs_.at(8)  != 0) os << "NXS( 9) is not defined but used                              = " << nxs_.at(8) << std::endl;
    if(nxs_.at(9) != 0) os << "NXS(10) is not defined but used                               = " << nxs_.at(9) << std::endl;
    if(nxs_.at(10) != 0) os << "NXS(11) is not defined but used                              = " << nxs_.at(10) << std::endl;
    if(nxs_.at(11) != 0) os << "NXS(12) is not defined but used                              = " << nxs_.at(11) << std::endl;
    if(nxs_.at(12) != 0) os << "NXS(13) is not defined but used                              = " << nxs_.at(12) << std::endl;
    if(nxs_.at(13) != 0) os << "NXS(14) is not defined but used                              = " << nxs_.at(13) << std::endl;
    if(nxs_.at(14) != 0) os << "NXS(15) is not defined but used                              = " << nxs_.at(14) << std::endl;
    os << "NXS(16):TVN   Tabel format version                                                = " << TVN << std::endl;

}

void ace::PhotonuclearAceFile::DumpJXS(std::ostream &os)
{
	assert( jxs_.size() == JXS_SIZE );
    os << "### JXS table" << std::endl;
    os << "JSX( 1):ESZ  location of energy table                             = " << ESZ << std::endl;
    os << "JSX( 2):TOT  location of total cross-section data                 = " << TOT << std::endl;
    os << "JSX( 3):NON  location of total nonelastic cross-section data      = " << NON << std::endl;
    os << "JSX( 4):ELS  location of elastic cross-section data               = " << ELS << std::endl;
    os << "JSX( 5):THN  location of total heating number data                = " << THN << std::endl;
    os << "JSX( 6):MTR  location of MT reaction numbers                      = " << MTR << std::endl;
    os << "JSX( 7):LQR  location of Q-value reaction energy data             = " << LQR << std::endl;
    os << "JSX( 8):LSIG location of cross-section locators (relative to SIG) = " << LSIG << std::endl;
    os << "JSX( 9):SIG  location of primary locator for cross-section data   = " << SIG << std::endl;
    os << "JSX(10):IXSA location of first word of ixs array                  = " << IXSA << std::endl;
    os << "JSX(11):IXS  location of first word of ixs block                  = " << IXS << std::endl;
    for(size_t i = 11; i < JXS_SIZE; ++i) {
        if(jxs_.at(i) != 0) os << "JSX("<< i << "): not defined but used = " << jxs_.at(i) << std::endl;
    }
}




