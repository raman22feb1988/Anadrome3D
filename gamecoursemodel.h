#pragma once

#include <QAbstractTableModel>
#include "letter.h"
#include <gmpxx.h>

class gamecoursemodel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum ModelRoles {
        WhoRole = Qt::UserRole + 1,
        MoveRole,
        WordRole,
        ConnectedWords,
        ValueRole,
        IsScrabbleRole,
        BestValueRole,
        TimeRole,
        BonusWho,
        Bonus,
    };

    explicit gamecoursemodel(QObject *parent = nullptr);
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const Q_DECL_OVERRIDE;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const Q_DECL_OVERRIDE;
    int rowCount(const QModelIndex &parent) const Q_DECL_OVERRIDE;
    int columnCount(const QModelIndex &parent) const Q_DECL_OVERRIDE;
    Q_PROPERTY(int selectedMove READ getSelected WRITE setSelected NOTIFY onSelectedMoveChanged)
    Q_INVOKABLE int roleForName(const QByteArray &name) const { return roleNames().key(name, -1); }

    void addMove(QString PlacedWord,
                 QString ConnectedWords,
                 uint Who,
                 mpz_class value,
                 mpz_class bestValue,
                 bool IsScrabble,
                 int moveTime,
                 QList<Letter> rack);
    void clearLastMove(); //legimately challenged
    void addBonus(int player, int value, int offset);
    mpz_class getScore(const int nPlayer);
    int timeTotalPerPlayer(const uint nPlayer);
    int timePerMove(const int nMove) { return (nMove >= 0 && nMove < m_pData.count()) ? m_pData[nMove].time : 0; }
    void getWinner(QList<int> &result, const uint nPlayerCount);
    void clear();
    void zerototal(const uint nPlayer) { if (nPlayer < MaxPlayers) m_Total[nPlayer] = 0; }
    QList<Letter> getRack(const int nMove) { return (nMove >= 0 && nMove < m_pData.count()) ? m_pData[nMove].rack : QList<Letter>{}; }
    int getBonus(const int nMove) { return (nMove >= 0 && nMove < m_pData.count()) ? m_pData[nMove].bonus : 0; }
    int getBonusWho(const int nMove) { return (nMove >= 0 && nMove < m_pData.count()) ? m_pData[nMove].bonuswho : -1; }

signals:
    void onSelectedMoveChanged(int nMove);

protected:
    QHash<int, QByteArray> roleNames() const Q_DECL_OVERRIDE;

private:
    static constexpr int MaxPlayers = 4;

    struct ModelData {
      QString placedWord;
      QString connectedWords;
      uint who;
      mpz_class value;
      mpz_class bestValue;
      bool isScrabble;
      int time;
      int bonuswho;
      int bonus;
      QList<Letter> rack;
    };

    int getSelected() { return m_nSelected; }
    void setSelected(const int nSelected);

    QList<ModelData> m_pData;
    mpz_class m_Total[MaxPlayers];
    int m_nSelected = -1;
};
