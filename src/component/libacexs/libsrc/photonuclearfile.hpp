#ifndef PHOTONUCLEARACEFILE_HPP
#define PHOTONUCLEARACEFILE_HPP

#include "acefile.hpp"

namespace ace {


class SRCSHARED_EXPORT PhotonuclearAceFile : public AceFile
{
public:
    PhotonuclearAceFile(std::ifstream& ifs, const std::string& id, std::size_t startline);
    void readXss();
	void DumpNXS(std::ostream& os) final;
	void DumpJXS(std::ostream& os) final;

private:

    int LXS, ZA, NES, NTR, NTYPE, NPIXS, NEIXS, TVN;
    int ESZ, TOT, NON, ELS, THN, MTR, LQR, LSIG, SIG, IXSA, IXS;

};

}  // end namespace ace
#endif // PHOTONuclearACEFILE_HPP
