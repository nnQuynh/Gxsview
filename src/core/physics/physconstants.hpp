/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef PHYSCONSTANTS_HPP
#define PHYSCONSTANTS_HPP

#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace ace {
enum class NTY;
}


namespace phys {

enum class ParticleType : int {NOT_DEFINED, PHOTON,  ELECTRON, POSITRON, NEUTRON,PROTON, DEUTERON, TRITON, HELION, ALPHA,
                               MUON, ANTIMUON,
                               ELECTRON_NEUTRINO, ELECTRON_ANTINEUTRINO, MUON_NEUTRINO, MUON_ANTINEUTRINO,
                               U_PHOTON, TRACING};



constexpr double ELEMENTARY_CHARGE = 1.602176620898E-19;       // 電荷素量(C)
constexpr double NA                 = 6.022140857E+23;          // アボガドロ数
constexpr double PLANK_CONSTANT    = 6.62607004081E-34;        // プランク定数Js
constexpr double NEUTRON_MASS_AMU  = 1.0086649158849;          // 中性子質量(amu)
constexpr double NEUTRON_MASS_KG   = 1e-3*NEUTRON_MASS_AMU/NA; // 中性子質量(kg)

// 中性子の波長(オングストローム)→MeV変換
constexpr double nAngToMeV(double waveLengthAng){
	return 1.0E-6*0.5*PLANK_CONSTANT*PLANK_CONSTANT
	        /(waveLengthAng*waveLengthAng*1e-20*NEUTRON_MASS_KG*ELEMENTARY_CHARGE);
}

constexpr double MAX_ENERGY = std::numeric_limits<float>::max();
constexpr double MAX_WEIGHT = std::numeric_limits<float>::max();
constexpr double MAX_TIME = std::numeric_limits<float>::max(); // これ以上は無限大の時間として扱う



ParticleType strToParticleType(const std::string &str);
std::string particleTypeTostr(ParticleType ptype);
std::ostream &operator << (std::ostream &os, ParticleType ptype);

#ifndef NO_ACEXS
std::vector<ace::NTY> ptypesToNtys(const std::vector<phys::ParticleType> &ptypes);
#endif

}  // end namespace phys


#endif // PHYSCONSTANTS_HPP
