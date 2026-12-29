#pragma once

#include <QObject>
#include <QVariant>
#include <QPoint>

namespace LetterState {
    Q_NAMESPACE
    enum State {lsEmpty,    //no letter placed
                lsBag,      //in bag
                lsRack,     //on rack, can be changed or dragged
                lsDragging, //needed for removing a letter from board by calling in Pieces.DoUpdate
                lsChange,   //on rack, marked for change, can't be dragged
                lsBoard,    //on board, currently placed, can be dragged
                lsPlaced};  //on board placed, can't be dragged
    Q_ENUM_NS(State)
}


class Point3D
{
public:
    constexpr Point3D() noexcept
        : mx(0), my(0), mz(0) {};
    constexpr Point3D(int x, int y, int z) noexcept
        : mx(x), my(y), mz(z) {}
    constexpr inline int x() const noexcept { return mx; };
    constexpr inline int y() const noexcept { return my; };
    constexpr inline int z() const noexcept { return mz; };
    constexpr inline void setX(int x) noexcept { mx = x; };
    constexpr inline void setY(int y) noexcept { my = y; };
    constexpr inline void setZ(int z) noexcept { mz = z; };

private:
    int mx;
    int my;
    int mz;
};

//Q_GLOBAL_STATIC(QList<QString>, replaceBy);
inline QMap<QString, QString> replaceLetter;

inline QString replaceAllLetters(QString sWord) {
    QString sResult = "";
    for (int i=0; i<sWord.length(); i++)
        sResult += replaceLetter.value(sWord[i], sWord[i]);
    return sResult;
}

/* inline QString encodeUcs4(const QString &str) {
    QString out;
    const auto ucs4 = str.toUcs4();
    for (char32_t cp : ucs4) {
        if (cp <= 0xFFFF)
            out += QString("\\u%1").arg(static_cast<uint>(cp), 4, 16, QChar('0'));
        else
            out += QString("\\U%1").arg(static_cast<uint>(cp), 8, 16, QChar('0'));
    }
    return out;
} */

inline QString decodeUcs4(const QString &str) {
    QString out;
    int idx = 0;
    while (idx < str.length()) {
        if (str[idx] == '\\' && idx + 5 < str.length() && str[idx + 1] == 'u') {
            bool ok = false;
            const char32_t cp = QStringView(str).mid(idx + 2, 4).toUInt(&ok, 16);
            if (ok) {
                out += QString::fromUcs4(&cp, 1);
                idx += 6;
                continue;
            }
        } else if (str[idx] == '\\' && idx + 9 < str.length() && str[idx + 1] == 'U') {
            bool ok = false;
            const char32_t cp = QStringView(str).mid(idx + 2, 8).toUInt(&ok, 16);
            if (ok) {
                out += QString::fromUcs4(&cp, 1);
                idx += 10;
                continue;
            }
        }
        out += str[idx];
        ++idx;
    }
    return out;
}

/* Optional helper to escape only non-ASCII characters (cp > 0x7F) as \uXXXX / \UXXXXXXXX:
inline QString encodeNonAsciiUcs4(const QString &str) {
    QString out;
    const auto ucs4 = str.toUcs4();
    for (char32_t cp : ucs4) {
        if (cp <= 0x7F)
            out += QChar(static_cast<char16_t>(cp));
        else if (cp <= 0xFFFF)
            out += QString("\\u%1").arg(static_cast<uint>(cp), 4, 16, QChar('0'));
        else
            out += QString("\\U%1").arg(static_cast<uint>(cp), 8, 16, QChar('0'));
    }
    return out;
}
*/

struct Letter
{
    QString What = QString(QChar::Null);
    unsigned int Value = 0;
    bool IsJoker = false;
    bool IsRandom = false;
    bool IsExchange = false;
    unsigned int When = 0;
    unsigned int Who = 0;
    unsigned int RackPos = 0;
    unsigned int Where = 0;
    Point3D Point = Point3D(0,0,0);
    LetterState::State State = LetterState::lsEmpty;
    unsigned int Revalue = 0;

    QVariantList toVariant()
    {
        QVariantList aList;
        aList.append(What);
        aList.append(Value);
        aList.append(IsJoker);
        aList.append(IsRandom);
        aList.append(When);
        aList.append(Who);
        aList.append(RackPos);
        aList.append(Where);
        aList.append(Point.x());
        aList.append(Point.y());
        aList.append(Point.z());
        aList.append(State);
        aList.append(Revalue);
        return aList;
    };
    void fromString(QStringList aList) {
        What = decodeUcs4(aList[0]);
        Value = aList[1].toUInt();
        IsJoker = aList[2] == "true";
        IsRandom = aList[3] == "true";
        When = aList[4].toUInt();
        Who = aList[5].toUInt();
        RackPos = aList[6].toUInt();
        Where = aList[7].toUInt();
        Point = Point3D(aList[8].toUInt(),aList[9].toUInt(),aList[10].toUInt());
        State = static_cast<LetterState::State>(aList[11].toInt());
        Revalue = (aList.size() > 12 ? aList[12].toUInt() : Value);
        if (State == LetterState::lsEmpty || What.isEmpty() || What == QString(QChar::Null))
            *this = Letter{};
    }
    bool IsEmpty() const
    {
        return State == LetterState::lsEmpty
               || What.isEmpty()
               || What == QString(QChar::Null);
    }
    void setRevalue(unsigned int newValue)
    {
        Revalue = newValue;
    }
    unsigned int getRevalue()
    {
        return Revalue;
    }
};
const QString JokerChar = "?";
const Letter EmptyLetter = {QString(QChar::Null), 0,
                            false, false, false,
                            0, 0, 0, 0, Point3D(0,0,0),
                            LetterState::lsEmpty, 0};

//Q_DECLARE_METATYPE(Letter)
