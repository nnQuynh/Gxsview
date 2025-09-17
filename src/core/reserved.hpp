/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef RESERVED_HPP
#define RESERVED_HPP

#include <string>
namespace res{

constexpr char RESERVER_CHAR[] = "*";
constexpr char MATERIAL_CHAR[]= "M_";


// reserved material names
// Specific material names used in sectional xpm image creation.
constexpr char UNDEF_MATNAME[] = "*M_undef*";
constexpr char VOID_MATNAME[] = "*M_void*";
constexpr char BOUND_MATNAME[] = "*M_bound*";  // Usual bounds
constexpr char UBOUND_MATNAME[] = "*M_ubound*";  // bounds facing undef region
constexpr char DOUBLE_MATNAME[] = "*M_double*";  // double defined region
constexpr char OMITTED_MATNAME[] = "*M_omitted*";  // omitted region


// reserved cell names
// 特殊領域で使われるセル名。通常セルはセル名文字列で表現される
constexpr char UNDEF_CELLNAME[] = "*C_undef";
constexpr char VOID_CELLNAME[] = "*C_v";
constexpr char UBOUND_CELLNAME[] = "*C_ub";
constexpr char BOUND_CELLNAME[] = "*C_b";
constexpr char DOUBLE_CELLNAME[] = "*C_d";
constexpr char OMITTED_CELLNAME[] = "*C_o";
// セル名で使う特殊名。二重領域は重複するセル名を↓で繋ぐ
constexpr char DDEF_AND_STRING[] = "_&_";



// img
#ifdef CREATE_PHITSVIEW
constexpr char UNDEF_COLSTR[]   = "#BB42F6AA";  // undefined region color
#else
constexpr char UNDEF_COLSTR[]   = "#FF0000AA";  // undefined region color
#endif

constexpr char DOUBLE_COLSTR[]  = "#333333";  // double defined region
constexpr char VOID_COLSTR[]    = "#FFFFFF";  // void
constexpr char UBOUND_COLSTR[]  = "#FF0000";  // bound between undefine region
constexpr char BOUND_COLSTR[]   = "#000000";  // usual bounds
constexpr char OMITTED_COLSTR[] = "#330099";

// CSGモデルを作成するときに大きさがわからなければこれを使う
constexpr double DEFAULT_CSG_EXTENT = 300000;


}  // end namespace res
#endif // RESERVED_HPP
