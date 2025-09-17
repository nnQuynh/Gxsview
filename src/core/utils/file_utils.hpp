/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef FILE_UTILS_HPP
#define FILE_UTILS_HPP

#include <fstream>
#include <regex>
#include <string>
#include <vector>



namespace utils {

/*!
 * Seek and get data.
 * @param[in] (regpair) Regex pair. first: regex string, second: std::regex object
 * @param[in, out] (ifs) Input file stream.
 * @param[in] (removeCr) If true, CR at end of the matched line (=the tail of the last element of the reruned vector).
 * @return  vector<string> submatch results. The fist element is always whole of the matched line whatever the submatch is.
 */
std::vector<std::string> seekAndGetData(const std::pair<std::string, std::regex> &regpair, std::ifstream &ifs, bool removeCR = false);

/*!
 * Seek and get only argument data.
 * @param[in] (regpair) Regex pair. first: regex string, second: std::regex object
 * @param[in, out] (ifs) Input file stream.
 * @param[in] (removeCr) If true, CR at end of the matched line (=the tail of the last element of the reruned vector).
 * @return  string Argument string of the regex.
 */
std::string seekAndGetDataArg(const std::pair<std::string, std::regex> &regpair, std::ifstream &ifs, bool removeCR = false);

/*!
 * \brief GetLine with counting line number.
 * \param[in] ifs    Input file stream.
 * \param[out] buff  String read from the ifstream
 * \param[out] line  Current line number.
 * \return true if reading a line succeeded
 */
bool GetLine(std::ifstream &ifs, std::string &buff, size_t &line, bool doTrim);

}  // end namespace utils

#endif // FILE_UTILS_HPP
