#include "gamecoursemodel.h"
#include <QDateTime>

gamecoursemodel::gamecoursemodel(QObject *parent)
    : QAbstractTableModel(parent),
      m_pData(0)
{
}

QVariant gamecoursemodel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    const int i = m_pData.count() - index.row() - 1;
    if ((i<0) || (i>m_pData.count()-1))
        return QVariant();

    ModelData aData = m_pData[i];

    switch (role) {
      case MoveRole:
          return i+1;
          break;
      case WordRole:
          return aData.placedWord;
          break;
      case ValueRole:
          return QString::fromStdString((aData.value).get_str());
          break;
      case BestValueRole:
          return aData.bestValue == 0 ? "" : QString::fromStdString((aData.bestValue).get_str());
          break;
      case TimeRole:
          {
              qint64 totalSecs = aData.time;
              qint64 hours = totalSecs / 3600;
              qint64 mins = qAbs((totalSecs % 3600) / 60);
              qint64 secs = qAbs(totalSecs % 60);
              return QString("%1:%2:%3")
                  .arg(hours, 2, 10, QChar('0'))
                  .arg(mins, 2, 10, QChar('0'))
                  .arg(secs, 2, 10, QChar('0'));
          }
          break;
      case WhoRole:
          return aData.who;
          break;
      case ConnectedWords:
          return aData.connectedWords;
          break;
      case IsScrabbleRole:
          return aData.isScrabble;
          break;
      case BonusWho:
          return aData.bonuswho;
          break;
      case Bonus:
          return aData.bonus;
          break;
    }
    return QVariant();
}

QVariant gamecoursemodel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if ((role == Qt::DisplayRole) && (orientation == Qt::Horizontal))
    {
        if (section == 0)
            return tr("#");
        else if (section == 1)
            return tr("Word");
        else if (section == 2)
            return tr("Value");
        else if (section == 3)
            return tr("Best");
        else if (section == 4)
            return tr("Time");
    }
    return QVariant();
}

int gamecoursemodel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return m_pData.count();
}

int gamecoursemodel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return 5;
}

QHash<int, QByteArray> gamecoursemodel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[Qt::DisplayRole] = "display"; // needed for headerdata
    roles[WhoRole] = "who";
    roles[MoveRole] = "move";
    roles[WordRole] = "word";
    roles[ConnectedWords] = "connectedWords";
    roles[ValueRole] = "value";
    roles[IsScrabbleRole] = "isScrabble";
    roles[BestValueRole] = "best";
    roles[TimeRole] = "time";
    roles[BonusWho] = "bonuswho";
    roles[Bonus] = "bonus";
    return roles;
}

void gamecoursemodel::setSelected(const int nSelected)
{
    beginResetModel();
    if (m_nSelected == nSelected)
        m_nSelected = -1;
    else if ((nSelected > 0) && (nSelected <= m_pData.count()))
        m_nSelected = nSelected;
    endResetModel();
    //change board & rack via gameplay
    emit onSelectedMoveChanged( m_nSelected );
}

void gamecoursemodel::clear()
{
    beginResetModel();
    for (int i=0; i<MaxPlayers; i++)
        m_Total[i] = 0;
    m_pData.clear();
    m_nSelected = -1;
    endResetModel();
}

void gamecoursemodel::addMove(QString PlacedWord,
                              QString ConnectedWords,
                              uint Who,
                              mpz_class value,
                              mpz_class bestValue,
                              bool IsScrabble,
                              int moveTime,
                              QList<Letter> rack)
{
    if (Who >= MaxPlayers)
        return;

    ModelData aData;
    aData.placedWord = PlacedWord;
    aData.connectedWords = ConnectedWords;
    aData.who = Who;
    m_Total[Who] += value;
    aData.value = value;
    aData.bestValue = bestValue;
    aData.isScrabble = IsScrabble;
    aData.time = moveTime;
    aData.bonuswho = -1;
    aData.bonus = 0;
    aData.rack << rack;

    // const int i = m_pData.count();
    beginInsertRows(QModelIndex(), 0, 0);
    m_pData.append(aData);
    endInsertRows();
}

void gamecoursemodel::clearLastMove()
{
    if (m_pData.isEmpty())
        return;

    beginResetModel();

    const int nLastMove = m_pData.count() - 1;
    m_pData[nLastMove].placedWord = "";
    m_pData[nLastMove].connectedWords = "";
    m_Total[m_pData[nLastMove].who] -= m_pData[nLastMove].value;
    m_pData[nLastMove].value = 0;
    m_pData[nLastMove].isScrabble = false;
    // keep: who, bestValue, time, rack;

    endResetModel();
}

void gamecoursemodel::addBonus(int player, int value, int offset)
{
    if (player < 0 || player >= MaxPlayers)
        return;

    beginResetModel();
    const int nLastMove = m_pData.count() - offset - 1;
    if (nLastMove >= 0 && nLastMove < m_pData.count()) {
        m_pData[nLastMove].bonuswho = player;
        m_pData[nLastMove].bonus = value;
    }
    m_Total[player] += value;
    endResetModel();
}

mpz_class gamecoursemodel::getScore(const int nPlayer)
{
    if (nPlayer < 0 || nPlayer >= MaxPlayers)
        return 0;
    return m_Total[nPlayer];
}

int gamecoursemodel::timeTotalPerPlayer(const uint nPlayer)
{
    int nResult = 0;
    for (int i = 0; i < m_pData.count(); i++)
        if (m_pData[i].who == nPlayer)
            nResult += m_pData[i].time;
    return nResult;
}

struct Winner {
    int player;
    mpz_class value;
};

bool sortByValue(Winner &p1, Winner &p2) {
    return p1.value > p2.value;
}

void gamecoursemodel::getWinner(QList<int> &result, const uint nPlayerCount)
{
    QList<Winner> lWinner;
    Winner aWinner;
    const int count = qMin(static_cast<int>(nPlayerCount), MaxPlayers);
    for (int i = 0; i < count; i++) {
        aWinner.player = i;
        aWinner.value = m_Total[i];
        lWinner.append(aWinner);
    }

    std::sort(lWinner.begin(), lWinner.end(), sortByValue);
    if (lWinner.count() > 0)
        result.append(lWinner[0].player);

    // TODO: gamecourse: getWinner draw?
    if (lWinner.count() > 1) {
        int i = 1;
        while (i < lWinner.count() && lWinner[i].value == lWinner[0].value) {
            result.append(lWinner[i].player);
            i++;
        }
    }
}
