#include <QCoreApplication>

#include "computemove.h"

#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
#include <QElapsedTimer>
#endif

#ifdef threaded
computemove::computemove(QObject* parent)
    : m_pMutex()
#else
computemove::computemove(QObject* parent)
#endif
{
    Q_UNUSED(parent);
}

// sort possible moves by their value (with deterministic tie-breakers so identical moves are adjacent)
bool sortByValue(sharedMove aMove, sharedMove bMove) {
    if (aMove->Value() != bMove->Value())
        return aMove->Value() > bMove->Value();
    if (aMove->letterCount() != bMove->letterCount())
        return aMove->letterCount() > bMove->letterCount(); // longer moves first on tied score
    for (int i = 0; i < aMove->letterCount(); i++) {
        const Letter a = aMove->getLetter(i);
        const Letter b = bMove->getLetter(i);
        if (a.Where != b.Where)
            return a.Where < b.Where;
        if (a.What != b.What)
            return a.What < b.What;
        if (a.IsJoker != b.IsJoker)
            return a.IsJoker < b.IsJoker;
        if (a.Value != b.Value)
            return a.Value > b.Value;
    }
    return false;
}

//TODO: compute: no letter found -> exchange
void computemove::run(const bool isFirstMove,
                      board* aBoard,
                      rackmodel* aRack,
                      dictionary* aDictionary,
                      int aScrabbleBonus,
                      bool aBackwardWords) // <-- Added parameter
{
    //clear previously calculated moves and disable spin edit in UI via emit=0
    clear();
    //progress
    m_nDone = 0;
    m_nProgress = 0;
    // Adjust total tasks for 3D (3 unique axis sets instead of 6)
    const int nBoardSize = aBoard->getBoardSize();
    m_nTotal = aBoard->is3D() ? (3 * nBoardSize * nBoardSize) : (2 * nBoardSize);
#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
    QElapsedTimer timer;
    timer.start();
#endif
    // In 3D mode:
    // - dmAbscissa (dim 0) scans Y (orient 0) and X (orient 1) across all Z planes
    // - dmOrdinate (dim 1) scans Z (orient 0) across all X planes (skip orient 1, which duplicates Y)
    // - dmApplicate (dim 2) is skipped completely (duplicates X and Z)
    for (int nDimension = 0; nDimension < 2; nDimension++) { //dx, dy, dz
        /* if (aBoard->is3D() && nDimension == 2)
            continue; */
        for (int nPlane = 0; nPlane < aBoard->getBoardSize(); nPlane++) { //plane per dimension

            //don't try if just 2D
            if (!aBoard->is3D() && ((nDimension > 0) || (nPlane > 0)))
                continue;

            //set plane at 3d board
            aBoard->setActiveDimension(static_cast<Dimension>(nDimension));
            aBoard->setActivePosition(nPlane);

            //iterate at the active plane
            for (int nOrientation = 0; nOrientation <= 1; nOrientation++) { //horizontal/vertical
                // Skip duplicate 3D axis scans
                if (nDimension == 1 && nOrientation == 1)
                    continue;
                for (int nColRow = 0; nColRow<aBoard->getBoardSize(); nColRow++) { //column/row

                    computeWord *compute = new computeWord(isFirstMove,
                                                           nColRow,
                                                           nOrientation,
                                                           aBoard,
                                                           aRack,
                                                           aDictionary,
                                                           aScrabbleBonus,
                                                           aBackwardWords); // <-- Pass to worker
                    QObject::connect(compute, SIGNAL(onValidWord(sharedMove)),
                                     this, SLOT(doAddWord(sharedMove)),
                                     Qt::DirectConnection);
                    QObject::connect(compute, SIGNAL(threadFinished()),
                                     this, SLOT(threadFinished()),
                                     Qt::DirectConnection);
#ifdef threaded
                    compute->setAutoDelete(true);
                    QThreadPool::globalInstance()->start(compute);
#else
                    compute->run();
                    delete compute;
#endif
                }
            }
        }
    }
#ifdef threaded
    // wait for the (potentially large) threads poll to be processed
    // INTERNAL: computemove: processEvents discouraged
    while (!QThreadPool::globalInstance()->waitForDone(100)) {
        QCoreApplication::processEvents();
    }
    QThreadPool::globalInstance()->waitForDone();
#endif
    std::sort(m_pMoves.begin(), m_pMoves.end(), sortByValue);
    // Remove duplicate moves (e.g., 1-tile plays found across perpendicular scans)
    m_pMoves.erase(std::unique(m_pMoves.begin(), m_pMoves.end(),
        [](const sharedMove &aMove, const sharedMove &bMove) {
            if (aMove->Value() != bMove->Value() || aMove->letterCount() != bMove->letterCount())
                return false;
            for (int i = 0; i < aMove->letterCount(); i++) {
                if (aMove->getLetter(i).Where != bMove->getLetter(i).Where
                    || aMove->getLetter(i).What != bMove->getLetter(i).What
                    || aMove->getLetter(i).IsJoker != bMove->getLetter(i).IsJoker
                    || aMove->getLetter(i).Value != bMove->getLetter(i).Value)
                    return false;
            }
            return true;
        }), m_pMoves.end());
#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
    qDebug() << "Compute move finished in" << timer.elapsed() << "ms";
#endif
//    qApp->processEvents(); // ensure 100% is send before resetting via 0
    emit onComputeResults( m_pMoves.count() );
    emit onComputeProgress(0);
}

void computemove::markLettersForExchange(rackmodel* aRack)
{
    int nExchange = 0;
    // mark multiple letters for exchange
    for (int i=0; i<aRack->rackSize()-1; i++) {
        Letter aLetter = aRack->getLetter(i);
        if (!aLetter.IsEmpty())
            for (int j=i+1; j<aRack->rackSize(); j++) {
                Letter bLetter = aRack->getLetter(j);
                if ((aLetter.What == bLetter.What) && (!bLetter.IsExchange)) {
                    aRack->toggleExchangeFlag(j);
                    nExchange++;
                }
            }
    }
    // otherwise exchange all
    if (nExchange == 0) {
        for (int i=0; i<aRack->rackSize(); i++)
            aRack->toggleExchangeFlag(i);
    }
}

void computemove::clear()
{
    m_pMoves.clear();
    emit onComputeResults(0);
}

void computemove::doAddWord(sharedMove aMove)
{
#ifdef threaded
    m_pMutex.lock();
#endif
    m_pMoves.append(aMove);
#ifdef threaded
    m_pMutex.unlock();
#endif
}

void computemove::threadFinished()
{
    m_nDone++;
    const int nProgress = m_nProgress;
    m_nProgress = round((double(m_nDone)/double(m_nTotal))*100);
    if (nProgress != m_nProgress) {
        emit onComputeProgress(m_nProgress);
        // INTERNAL: computemove: processEvents discouraged
        qApp->processEvents();
    };
}

computeWord::computeWord(const bool isFirstMove,
                         const int nColRow,
                         const int nOrientation,
                         board *aBoard,
                         rackmodel *aRack,
                         dictionary *aDictionary,
                         int aScrabbleBonus,
                         bool aBackwardWords) // <-- Added parameter
{
    m_bIsFirstMove = isFirstMove;

    m_pBoard = new board();
    m_pBoard->initialize( aBoard );

    m_pRack = aRack;

    m_nColRow = nColRow;
    m_nOrientation = nOrientation;
    m_pDictionary = aDictionary;
    m_nScrabbleBonus = aScrabbleBonus;
    m_bBackwardWords = aBackwardWords;
}

computeWord::~computeWord()
{
    emit threadFinished();
    delete m_pBoard;
}

void computeWord::run()
{
    if (m_bIsFirstMove && (!isAtStart(m_nColRow, m_nOrientation)))
        return;

    Letter aLetter;
    QString sBoard;
    QVector<Letter> aRackLetter;
    bool canPlace;

    for (int i=0; i<m_pBoard->getBoardSize(); i++) {
        if ( m_nOrientation == 0 )
            aLetter = m_pBoard->getLetter(i, m_nColRow);
        else
            aLetter = m_pBoard->getLetter(m_nColRow, i);
        if (!aLetter.IsEmpty()) sBoard += aLetter.What;
    }

    // Skip empty lines that have no placed tiles in either adjacent parallel line
    if (!m_bIsFirstMove && sBoard.isEmpty()) {
        const int boardSize = m_pBoard->getBoardSize();
        bool hasAdjacentTile = false;
        for (int i = 0; i < boardSize && !hasAdjacentTile; ++i) {
            if (m_nOrientation == 0) {
                if ((m_nColRow > 0 && !m_pBoard->getLetter(i, m_nColRow - 1).IsEmpty()) ||
                    (m_nColRow + 1 < boardSize && !m_pBoard->getLetter(i, m_nColRow + 1).IsEmpty()))
                    hasAdjacentTile = true;
            } else {
                if ((m_nColRow > 0 && !m_pBoard->getLetter(m_nColRow - 1, i).IsEmpty()) ||
                    (m_nColRow + 1 < boardSize && !m_pBoard->getLetter(m_nColRow + 1, i).IsEmpty()))
                    hasAdjacentTile = true;
            }
        }
        if (!hasAdjacentTile)
            return;
    }

    //calculate possible words
    QString sRack;
    for (int i=0; i<m_pRack->rackSize(); i++)
        sRack += m_pRack->getLetter(i).What;

    QVector<Letter> initialRack;
    initialRack.reserve(m_pRack->rackSize());
    for (int slot = 0; slot < m_pRack->rackSize(); ++slot)
        initialRack.append(m_pRack->getLetter(slot));

    bool hasMixedValues = false;
    for (int i = 0; i < initialRack.count() && !hasMixedValues; ++i) {
        if (initialRack[i].IsEmpty() || initialRack[i].IsJoker)
            continue;
        for (int j = i + 1; j < initialRack.count(); ++j) {
            if (!initialRack[j].IsEmpty() && !initialRack[j].IsJoker
                && initialRack[i].What == initialRack[j].What
                && initialRack[i].Value != initialRack[j].Value) {
                hasMixedValues = true;
                break;
            }
        }
    }

    QStringList sWordList = m_pDictionary->variation(sRack + sBoard, m_bBackwardWords);
    QString sWord;
    //try to place words
    for (int nWordPos = 0; nWordPos < sWordList.count(); nWordPos++) {

        sWord = sWordList[nWordPos];

        //don't try to place empty words or only board letters
        if ((sWord == "") && (sWord == sBoard))
            continue;

        //iterate over the board
        for (int nBoardPos=0; nBoardPos<=m_pBoard->getBoardSize() - sWord.length(); nBoardPos++)
        {
            //do not try if there is nothing placed next
            if (hasWalls(sWord, nBoardPos, m_nColRow, m_nOrientation) || (!m_bIsFirstMove && !hasNeighbors(sWord, nBoardPos, m_nColRow, m_nOrientation)))
                continue;

            aRackLetter = initialRack;

            //create new move with reference to the temporary board
            QSharedPointer<move> aMove = QSharedPointer<move>(new move(m_bIsFirstMove, m_pBoard, m_pDictionary, m_bBackwardWords));

            //check whether placing the word is possible
            canPlace = canPlaceWord(sWord, nBoardPos, m_nColRow, m_nOrientation, aMove, m_pBoard, aRackLetter);
            //no letters placed meaning word consists only of previously placed letters
            canPlace = canPlace ? (aMove->letterCount() > 0) : false;
            //check whether placed letters comply with all rules
            canPlace = canPlace ? aMove->checkMove() : false;
            //check whether placed and connected words are known
            canPlace = canPlace ? (m_pDictionary->checkWords(
                                                    aMove->PlacedWord,
                                                    aMove->ConnectedWords).isEmpty()) : false;

            //store the move or drop it
            if (canPlace) {
                emit onValidWord(aMove);
                if (hasMixedValues)
                    emitMixedValuePermutations(aMove, initialRack);
            }

            clearMoveTiles(aMove);

            // Also test blank substitution if rack holds a joker and a matching regular tile
            if (canPlace && sRack.contains(JokerChar)) {
                for (int jIdx = 0; jIdx < sWord.length(); ++jIdx) {
                    if (!sRack.contains(sWord[jIdx]))
                        continue;
                    aRackLetter = initialRack;
                    auto blankCand = QSharedPointer<move>::create(m_bIsFirstMove, m_pBoard, m_pDictionary, m_bBackwardWords);
                    if (canPlaceWord(sWord, nBoardPos, m_nColRow, m_nOrientation, blankCand, m_pBoard, aRackLetter, jIdx)
                        && blankCand->letterCount() > 0 && blankCand->checkMove()
                        && m_pDictionary->checkWords(blankCand->PlacedWord, blankCand->ConnectedWords).isEmpty()) {
                        emit onValidWord(blankCand);
                        if (hasMixedValues)
                            emitMixedValuePermutations(blankCand, initialRack);
                    }
                    clearMoveTiles(blankCand);
                }
            }

            aRackLetter.clear();
        } //nBoardPos
    } //sWord.count()
    sWordList.clear();
}

int computeWord::getRackLetter(QVector<Letter>& aRackLetter, const QString& aChar)
{
    for (int i = 0; i < aRackLetter.count(); i++)
        if (aRackLetter[i].What == aChar)
            return i;
    return -1;
}

void computeWord::clearMoveTiles(const sharedMove& candidate) {
    for (int idx = 0; idx < candidate->letterCount(); ++idx)
        m_pBoard->removeLetter(candidate->getLetter(idx).Where);
}

void computeWord::emitMixedValuePermutations(const sharedMove& baseMove, const QVector<Letter>& initialRack)
{
    const int nPlaced = baseMove->letterCount();
    if (nPlaced <= 0)
        return;

    // Collect distinct non-joker letters in baseMove that have multiple point values on the rack
    QStringList mixedChars;
    for (int i = 0; i < nPlaced; ++i) {
        const Letter &placed = baseMove->getLetter(i);
        if (placed.IsJoker || mixedChars.contains(placed.What))
            continue;

        bool hasDiff = false;
        unsigned int firstVal = 0;
        bool foundFirst = false;
        for (const Letter &r : initialRack) {
            if (!r.IsEmpty() && !r.IsJoker && r.What == placed.What) {
                if (!foundFirst) {
                    firstVal = r.Value;
                    foundFirst = true;
                } else if (r.Value != firstVal) {
                    hasDiff = true;
                    break;
                }
            }
        }
        if (hasDiff)
            mixedChars.append(placed.What);
    }

    if (mixedChars.isEmpty())
        return;

    struct TileChoice {
        unsigned int value;
        unsigned int rackPos;
        bool operator<(const TileChoice &other) const {
            if (value != other.value) return value < other.value;
            return rackPos < other.rackPos;
        }
    };

    // Snapshot original board tiles for this move so we can restore them cleanly
    QVector<Letter> origBoardLetters(nPlaced);
    for (int i = 0; i < nPlaced; ++i)
        origBoardLetters[i] = m_pBoard->getLetter(baseMove->getLetter(i).Where);

    // For each mixed-value letter group, permute matching rack tiles across the placed positions
    QVector<QPair<QVector<int>, QVector<QVector<TileChoice>>>> charGroups;
    for (const auto &letterKey : std::as_const(mixedChars)) {
        // collect slotList, initVals, initChoices; sort rack pool; permute unique k-tuples into choiceList
        QVector<int> slotList;
        QVector<unsigned int> initVals;
        QVector<TileChoice> initChoices;
        for (int i = 0; i < nPlaced; ++i) {
            const Letter &placed = baseMove->getLetter(i);
            if (!placed.IsJoker && placed.What == letterKey) {
                slotList.append(i);
                initVals.append(placed.Value);
                initChoices.append({placed.Value, placed.RackPos});
            }
        }
        const int k = slotList.size();
        if (k == 0)
            continue;

        QVector<TileChoice> rackPool;
        for (int r = 0; r < initialRack.size(); ++r) {
            if (!initialRack[r].IsEmpty() && !initialRack[r].IsJoker && initialRack[r].What == letterKey)
                rackPool.append({initialRack[r].Value, static_cast<unsigned int>(r)});
        }
        if (rackPool.size() < k)
            continue;

        std::sort(rackPool.begin(), rackPool.end());

        QVector<QVector<unsigned int>> valueHistory = {initVals};
        QVector<QVector<TileChoice>> choiceList = {initChoices}; // already emitted by baseMove

        do {
            QVector<unsigned int> seq(k);
            for (int j = 0; j < k; ++j)
                seq[j] = rackPool[j].value;

            if (!valueHistory.contains(seq)) {
                valueHistory.append(seq);
                choiceList.append(rackPool.mid(0, k));
            }
        } while (std::next_permutation(rackPool.begin(), rackPool.end()));

        charGroups.append(qMakePair(slotList, choiceList));
    }

    QVector<Letter> workTiles = origBoardLetters;
    auto stepGroups = [&](auto &self, int idx, bool isZero) -> void {
        if (idx == charGroups.size()) {
            if (isZero)
                return;
            auto cand = QSharedPointer<move>::create(m_bIsFirstMove, m_pBoard, m_pDictionary, m_bBackwardWords);
            for (Letter t : std::as_const(workTiles)) {
                m_pBoard->setLetter(t);
                cand->addLetter(t, false);
            }
            if (cand->letterCount() == initialRack.size())
                cand->setBonus(m_nScrabbleBonus, true);
            if (cand->checkMove())
                emit onValidWord(cand);
            return;
        }
        for (int c = 0; c < charGroups[idx].second.size(); ++c) {
            for (int j = 0; j < charGroups[idx].first.size(); ++j) {
                workTiles[charGroups[idx].first[j]].Value = charGroups[idx].second[c][j].value;
                workTiles[charGroups[idx].first[j]].RackPos = charGroups[idx].second[c][j].rackPos;
            }
            self(self, idx + 1, isZero && (c == 0));
        }
    };

    stepGroups(stepGroups, 0, true);

    // Restore baseline board tiles before checking any next mixedChar group
    for (int i = 0; i < nPlaced; ++i)
        m_pBoard->setLetter(origBoardLetters[i]);
}

bool computeWord::isAtStart(const int pos, const int colrow)
{
    int nIndex = 0;
    const int aBoardSize(m_pBoard->getBoardSize());
    for (int i = 0; i < aBoardSize; i++) {
        switch (colrow) {
        case 0: nIndex = m_pBoard->pointToWhere(m_pBoard->pos3D( i*aBoardSize + pos )); break;
        case 1: nIndex = m_pBoard->pointToWhere(m_pBoard->pos3D( pos*aBoardSize + i )); break;
        }
        if (m_pBoard->getFieldtype(nIndex) == ftStart)
           return true;
    }
    return false;
}

bool computeWord::hasNeighbors(const QString sWord, const int nBoardPos, const int nColRow, const int dim)
{
    Point3D aPoint;
    const int aBoardSize(m_pBoard->getBoardSize());
    const int aWordLength(sWord.length());

    switch (dim) {
    case 0: if (nBoardPos > 0) {
                aPoint = m_pBoard->pos3D((nBoardPos - 1) * aBoardSize + nColRow); //left of word
                if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                    return true;
            }
            if (nBoardPos + aWordLength < aBoardSize) {
                aPoint = m_pBoard->pos3D((nBoardPos + aWordLength) * aBoardSize + nColRow); //right of the word
                if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                    return true;
            }
            break;
    case 1: if (nBoardPos > 0) {
                aPoint = m_pBoard->pos3D(nColRow * aBoardSize + (nBoardPos - 1)); //above of word
                if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                    return true;
            }
            if (nBoardPos + aWordLength < aBoardSize) {
                aPoint = m_pBoard->pos3D(nColRow * aBoardSize + (nBoardPos + aWordLength)); //below of the word
                if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                    return true;
            }
            break;
    } //switch

    for (int nWordPos=0; nWordPos < aWordLength; nWordPos++)
    {
        switch (dim) {
        case 0: if (nColRow > 0) {
                    aPoint = m_pBoard->pos3D((nBoardPos + nWordPos) * aBoardSize + (nColRow - 1)); //above
                    if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                      return true;
                }
                if (int(nColRow) < m_pBoard->getBoardSize() - 1) {
                    aPoint = m_pBoard->pos3D((nBoardPos + nWordPos) * aBoardSize + (nColRow + 1)); //below
                    if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                        return true;
                }
                break;
        case 1: if  (nColRow > 0) {
                    aPoint = m_pBoard->pos3D((nColRow - 1) * aBoardSize + (nBoardPos + nWordPos)); //left
                    if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                        return true;
                }
                if (int(nColRow) < m_pBoard->getBoardSize() - 1) {
                    aPoint = m_pBoard->pos3D((nColRow + 1) * aBoardSize + (nBoardPos + nWordPos)); //right
                    if (m_pBoard->getLetter(aPoint).State != LetterState::lsEmpty)
                        return true;
                }
                break;
        } //switch
    } // for to
    return false;
}

bool computeWord::hasWalls(const QString sWord, const int nBoardPos, const int nColRow, const int dim)
{
    Point3D aCurrent;
    const int aBoardSize(m_pBoard->getBoardSize());
    const int aWordLength(sWord.length());

    for (int nWordPos=0; nWordPos < aWordLength; nWordPos++)
    {
        switch (dim) {
        case 0: aCurrent = m_pBoard->pos3D((nBoardPos + nWordPos) * aBoardSize + nColRow);
            if (m_pBoard->getFieldtype(m_pBoard->pointToWhere(aCurrent)) == ftWall)
                    return true;
                break;
        case 1: aCurrent = m_pBoard->pos3D(nColRow * aBoardSize + nBoardPos + nWordPos);
            if (m_pBoard->getFieldtype(m_pBoard->pointToWhere(aCurrent)) == ftWall)
                    return true;
                break;
        }
    }
    return false;
}

bool computeWord::canPlaceWord(const QString sWord, const int nBoardPos,
                               const int nColRow, const int dim, QSharedPointer<move> aMove,
                               board* aBoard, QVector<Letter>& aRackLetter, int jokerWordPos)
{
    Letter aLetter;
    for (int nWordPos = 0; nWordPos < sWord.length(); nWordPos++) {
        if (dim==0) {
            aLetter = aBoard->getLetter(nBoardPos+nWordPos, nColRow);
        }
        else {
            aLetter = aBoard->getLetter(nColRow, nBoardPos+nWordPos);
        }
        if ( aLetter.IsEmpty() ) {
            const bool forceJoker = (nWordPos == jokerWordPos);
            int nRack = forceJoker ? getRackLetter(aRackLetter, JokerChar)
                                   : getRackLetter(aRackLetter, sWord[nWordPos]);
            if (nRack == -1)
                nRack = forceJoker ? getRackLetter(aRackLetter, sWord[nWordPos])
                                   : getRackLetter(aRackLetter, JokerChar); // try joker
            if (nRack >= 0) {
                aLetter = aRackLetter[nRack];
                if (aLetter.IsJoker) aLetter.What = sWord[nWordPos];
                aLetter.State = LetterState::lsBoard;
                aLetter.When = 1;
                aLetter.Who = 1;
                if (dim==0)
                    aLetter.Point = aBoard->pos3D( (nBoardPos + nWordPos) * aBoard->getBoardSize() + nColRow );
                else
                    aLetter.Point = aBoard->pos3D( nColRow * aBoard->getBoardSize() + (nBoardPos + nWordPos) );
                aLetter.Where = aBoard->pointToWhere(aLetter.Point);
                aLetter.RackPos = nRack;
                aBoard->setLetter(aLetter);
                aRackLetter[nRack] = EmptyLetter;
                aMove->addLetter(aLetter, false); //false = don't check the move now
                if (aMove->letterCount() == aRackLetter.count())
                    aMove->setBonus( m_nScrabbleBonus, true ); //add some bonus for sorting; the real value is done in gameplay::dropletter
            }
            else
                return false;
        } else
        if (aLetter.What != sWord[nWordPos])
            return false;
    }
    return true;
}
