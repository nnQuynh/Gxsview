/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#include "physconstants.hpp"

#include <iostream>
#include <sstream>
#include <unordered_map>
#include "component/libacexs/libsrc/acefile.hpp"



// TODO particle typeの変換はもっと充実させる必要がある。
phys::ParticleType phys::strToParticleType(const std::string &str)
{
	static std::unordered_map<std::string, phys::ParticleType> ptypeMap {
		{"photon", phys::ParticleType::PHOTON},
		{"22", phys::ParticleType::PHOTON},
		{"p", phys::ParticleType::PHOTON},

		{"neutron", phys::ParticleType::NEUTRON},
		{"2112", phys::ParticleType::NEUTRON},
		{"n", phys::ParticleType::NEUTRON},

        {"electron", phys::ParticleType::ELECTRON},
        {"11", phys::ParticleType::ELECTRON},
        {"e", phys::ParticleType::ELECTRON},

        {"positron", phys::ParticleType::POSITRON},
        {"-11", phys::ParticleType::POSITRON},

		{"proton", phys::ParticleType::PROTON},
		{"2212", phys::ParticleType::PROTON},
        {"h", phys::ParticleType::PROTON},

        {"deuteron", phys::ParticleType::DEUTERON},
        {"d", phys::ParticleType::DEUTERON},
        {"1000002", phys::ParticleType::DEUTERON},      

        {"triton", phys::ParticleType::TRITON},
        {"1000003", phys::ParticleType::TRITON},
        {"t", phys::ParticleType::TRITON},

        {"helion", phys::ParticleType::HELION},
        {"3he", phys::ParticleType::HELION},
        {"2000003", phys::ParticleType::HELION},
        {"s", phys::ParticleType::HELION},

        {"alpha", phys::ParticleType::ALPHA},
        {"2000004", phys::ParticleType::ALPHA},
        {"a", phys::ParticleType::ALPHA},

        {"muon", phys::ParticleType::MUON},
        {"muon-", phys::ParticleType::MUON},
        {"13", phys::ParticleType::MUON},

        {"antimuon", phys::ParticleType::ANTIMUON},
        {"muon+", phys::ParticleType::ANTIMUON},
        {"-13", phys::ParticleType::ANTIMUON},

        {"electron_neutrino", phys::ParticleType::ELECTRON_NEUTRINO},
        {"electron neutrino", phys::ParticleType::ELECTRON_NEUTRINO},
        {"12", phys::ParticleType::ELECTRON_NEUTRINO},

        {"electron_antineutrino", phys::ParticleType::ELECTRON_ANTINEUTRINO},
        {"electron antineutrino", phys::ParticleType::ELECTRON_ANTINEUTRINO},
        {"-12", phys::ParticleType::ELECTRON_ANTINEUTRINO},

        {"muon_neutrino", phys::ParticleType::MUON_NEUTRINO},
        {"muon neutrino", phys::ParticleType::MUON_NEUTRINO},
        {"14", phys::ParticleType::MUON_NEUTRINO},

        {"muon_antineutrino", phys::ParticleType::MUON_ANTINEUTRINO},
        {"muon antineutrino", phys::ParticleType::MUON_ANTINEUTRINO},
        {"-14", phys::ParticleType::MUON_ANTINEUTRINO},

        {"tracing", phys::ParticleType::TRACING},
        {"uncollide_photon", phys::ParticleType::U_PHOTON},

	};
    auto lowerStr = str;
    std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), ::tolower);
    auto it = ptypeMap.find(lowerStr);
	//
	return (it == ptypeMap.end()) ? ParticleType::NOT_DEFINED : it->second;
}

std::string phys::particleTypeTostr(phys::ParticleType ptype)
{
	static std::unordered_map<phys::ParticleType, std::string> strMap {
        {phys::ParticleType::NOT_DEFINED, "unknown or not implemented"},
        {phys::ParticleType::TRACING, "tracing"},
        {phys::ParticleType::U_PHOTON, "uncollide_photon"},

        {phys::ParticleType::NEUTRON, "neutron"},
		{phys::ParticleType::PHOTON, "photon"},
        {phys::ParticleType::ELECTRON, "electron"},
        {phys::ParticleType::POSITRON, "positron"},

		{phys::ParticleType::PROTON, "proton"},
        {phys::ParticleType::DEUTERON, "deuteron"},
        {phys::ParticleType::TRITON, "triton"},
        {phys::ParticleType::HELION, "helion"},
		{phys::ParticleType::ALPHA, "alpha"},
        {phys::ParticleType::MUON, "muon"},
        {phys::ParticleType::ANTIMUON, "antimuon"},
        {phys::ParticleType::ELECTRON_NEUTRINO, "electron_neutrino"},
        {phys::ParticleType::ELECTRON_ANTINEUTRINO, "electron_antineutrino"},
        {phys::ParticleType::MUON_NEUTRINO, "muon_neutrino"},
        {phys::ParticleType::MUON_ANTINEUTRINO, "muon_antineutrino"},


//        {phys::ParticleType::, ""},
    };
    auto it = strMap.find(ptype);
    if(it == strMap.cend()) {
        std::stringstream ss;
        ss << "particle type =" << ptype << " is not implemented in patricleTypeToStr()";
        throw std::out_of_range(ss.str());
    }
    return it->second;
}

std::ostream &phys::operator <<(std::ostream &os, phys::ParticleType ptype)
{
	os << particleTypeTostr(ptype);
	return os;
}

#include <set>
std::unordered_map<phys::ParticleType, std::set<ace::NTY>> createNtyMap()
{
    using Nset = std::set<ace::NTY>;
    static const std::unordered_map<phys::ParticleType, std::set<ace::NTY>> nmap{
        {phys::ParticleType::PHOTON, Nset{ace::NTY::CONTIUNOUS_PHOTOATOMIC}}
    };
    return nmap;
}

#ifndef NO_ACEXS
// ptypesに応じたntyのvectorを返す。
// ptype=中性子なら対応するNTYは連続エネルギー中性子と多群中性子、離散中性子、ドシメトリとなる。
std::vector<ace::NTY> phys::ptypesToNtys(const std::vector<phys::ParticleType> &ptypes)
{
    using NTYSet = std::set<ace::NTY>;
    static const NTYSet PHOTON_SET{ace::NTY::CONTIUNOUS_PHOTOATOMIC,
                                   ace::NTY::PHOTONUCLEAR};
    static const NTYSet NEUTRON_SET{ace::NTY::CONTINUOUS_NEUTRON,
                                    ace::NTY::DISCRETE_NEUTRON,
                                    ace::NTY::MULTIGROUP_NEUTRON,
                                    ace::NTY::DOSIMETRY};


    static const std::unordered_map<ParticleType, std::set<ace::NTY>> ntymap{
        {ParticleType::PHOTON, PHOTON_SET},
        {ParticleType::U_PHOTON, PHOTON_SET},
        {ParticleType::NEUTRON, NEUTRON_SET},
        {ParticleType::PROTON, NTYSet{ace::NTY::PROTON}},
        {ParticleType::DEUTERON, NTYSet{ace::NTY::DEUTERON}},
        {ParticleType::TRITON, NTYSet{ace::NTY::TRITON}},
        {ParticleType::HELION, NTYSet{ace::NTY::HELION}},
        {ParticleType::ALPHA, NTYSet{ace::NTY::ALPHA}}

    };


	std::vector<ace::NTY> retVec;
	for(auto &ptype: ptypes) {
        auto it = ntymap.find(ptype);
        if(it != ntymap.end()) {
            for(const auto &nty: it->second) retVec.emplace_back(nty);
        }
//		if(ptype == phys::ParticleType::PHOTON || ptype == phys::ParticleType::U_PHOTON) {
//			retVec.emplace_back(ace::NTY::CONTIUNOUS_PHOTOATOMIC);
//			retVec.emplace_back(ace::NTY::PHOTONUCLEAR);
//		} else if (ptype == phys::ParticleType::NEUTRON) {
//			retVec.emplace_back(ace::NTY::CONTINUOUS_NEUTRON);
//			retVec.emplace_back(ace::NTY::DISCRETE_NEUTRON);
//			retVec.emplace_back(ace::NTY::MULTIGROUP_NEUTRON);
//			retVec.emplace_back(ace::NTY::DOSIMETRY);
//        }
	}
	return retVec;
}
#endif
