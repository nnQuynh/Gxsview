/*!
 * Gxsview  Copyright (c) 2022 Ohnishi Seiki and National Maritime Research Institute, Japan
 * Released under the AGPLv3  (https://www.gnu.org/licenses/agpl-3.0.txt)
 *
 * If you need to distribute with another license, ask ohnishi@m.mpat.go.jp
 */
#ifndef COMMANDCLASS_HPP
#define COMMANDCLASS_HPP

#include <functional>
#include <QString>
#include <QStringList>


class CommandClass{
public:
    static constexpr char SEP[] = ":";
    static inline QString OK() {return QString("OK") + SEP;}
    static inline QString NG() {return QString("NG") + SEP;}

    typedef std::function<QString (const QStringList &)> func_type;
    CommandClass(const QString &com, const QString &effect, const QString &argTypeStr, func_type fun);
    QString command() const {return command_;}
    QString execute(const QStringList &params) const {return function_(params);}
    QString help() const ;
private:
    QString command_;
    func_type function_;
    QString effect_;
    QString argStr_;

};

#endif // COMMANDCLASS_HPP
