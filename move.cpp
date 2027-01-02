#include "move.h"
#include <vector>

namespace {
constexpr unsigned int MAX_SEQ = 1200;

const mpz_class& cachedSequence(const FieldType ft, const unsigned int n)
{
    static const auto tables = []() {
        std::vector<std::vector<mpz_class>> t(13, std::vector<mpz_class>(MAX_SEQ + 1));
        t[12][0] = 1;
        for (unsigned int i = 0; i <= MAX_SEQ; ++i) {
            mpz_fib_ui(t[0][i].get_mpz_t(), i);
            mpz_lucnum_ui(t[1][i].get_mpz_t(), i);
            mpz_primorial_ui(t[2][i].get_mpz_t(), i);
            mpz_bin_uiui(t[4][i].get_mpz_t(), 2 * i, i);
            t[3][i] = t[4][i] / (i + 1);
            mpz_2fac_ui(t[11][i].get_mpz_t(), i);
            if (i >= 1) t[12][i] = t[12][i - 1] * i;
        }
        t[5][0] = 1;
        for (unsigned int i = 1; i <= MAX_SEQ; ++i) {
            mpz_class acc = 0;
            for (unsigned int k = 1;; ++k) {
                const unsigned int g1 = k * (3 * k - 1) / 2;
                if (g1 > i) break;
                acc += (k & 1) ? t[5][i - g1] : -t[5][i - g1];
                const unsigned int g2 = k * (3 * k + 1) / 2;
                if (g2 > i) break;
                acc += (k & 1) ? t[5][i - g2] : -t[5][i - g2];
            }
            t[5][i] = acc;
        }
        t[6][0] = 1;
        for (unsigned int i = 1; i <= MAX_SEQ; ++i)
            t[6][i] = t[6][i - 1] * i + ((i & 1) ? -1 : 1);
        std::vector<mpz_class> bellRow(MAX_SEQ + 1);
        t[7][0] = bellRow[0] = 1;
        for (unsigned int i = 1; i <= MAX_SEQ; ++i) {
            mpz_class prev = bellRow[0];
            bellRow[0] = bellRow[i - 1];
            for (unsigned int j = 1; j <= i; ++j) {
                mpz_class nextVal = bellRow[j - 1] + prev;
                prev = bellRow[j];
                bellRow[j] = nextVal;
            }
            t[7][i] = bellRow[0];
        }
        t[8][1] = t[9][1] = t[9][2] = t[10][1] = t[10][2] = 1;
        t[10][3] = 2;
        for (unsigned int i = 2; i <= MAX_SEQ; ++i) {
            t[8][i] = 2 * t[8][i - 1] + t[8][i - 2];
            if (i >= 3) t[9][i] = t[9][i - 1] + t[9][i - 2] + t[9][i - 3];
            if (i >= 4) t[10][i] = t[10][i - 1] + t[10][i - 2] + t[10][i - 3] + t[10][i - 4];
        }
        return t;
    }();

    const unsigned int slot = (ft == ftFactorial) ? 12u : static_cast<unsigned int>(ft - ftFibonacci);
    if (n <= MAX_SEQ)
        return tables[slot][n];

    thread_local mpz_class fallback;
    switch (ft) {
    case ftFibonacci:       mpz_fib_ui(fallback.get_mpz_t(), n); break;
    case ftLucas:           mpz_lucnum_ui(fallback.get_mpz_t(), n); break;
    case ftPrimorial:       mpz_primorial_ui(fallback.get_mpz_t(), n); break;
    case ftCatalan:         mpz_bin_uiui(fallback.get_mpz_t(), 2 * n, n); fallback /= (n + 1); break;
    case ftCentralBinomial: mpz_bin_uiui(fallback.get_mpz_t(), 2 * n, n); break;
    case ftDoubleFactorial: mpz_2fac_ui(fallback.get_mpz_t(), n); break;
    case ftFactorial:       mpz_fac_ui(fallback.get_mpz_t(), n); break;
    case ftSubfactorial:
        fallback = tables[6][MAX_SEQ];
        for (unsigned int i = MAX_SEQ + 1; i <= n; ++i)
            fallback = fallback * i + ((i & 1) ? -1 : 1);
        break;
    case ftPell: {
        mpz_class a = tables[8][MAX_SEQ - 1], b = tables[8][MAX_SEQ];
        for (unsigned int i = MAX_SEQ + 1; i <= n; ++i) { fallback = 2 * b + a; a = b; b = fallback; }
        break;
    }
    case ftTribonacci: {
        mpz_class a = tables[9][MAX_SEQ - 2], b = tables[9][MAX_SEQ - 1], c = tables[9][MAX_SEQ];
        for (unsigned int i = MAX_SEQ + 1; i <= n; ++i) { fallback = a + b + c; a = b; b = c; c = fallback; }
        break;
    }
    case ftTetranacci: {
        mpz_class a = tables[10][MAX_SEQ - 3], b = tables[10][MAX_SEQ - 2], c = tables[10][MAX_SEQ - 1], d = tables[10][MAX_SEQ];
        for (unsigned int i = MAX_SEQ + 1; i <= n; ++i) { fallback = a + b + c + d; a = b; b = c; c = d; d = fallback; }
        break;
    }
    case ftPartition:
    case ftBell:
    default:
        return tables[slot][MAX_SEQ]; // O(n^2) / O(n*sqrt(n)) — keep clamped to avoid UI freeze on huge n
    }
    return fallback;
}

const mpz_class& cachedPower(const unsigned int base, const unsigned int exp)
{
    constexpr unsigned int MAX_BASE = 200;
    constexpr unsigned int MAX_EXP = 50;

    static const std::vector<std::vector<mpz_class>> table = []() {
        std::vector<std::vector<mpz_class>> t(MAX_BASE + 1, std::vector<mpz_class>(MAX_EXP + 1));
        for (unsigned int b = 0; b <= MAX_BASE; ++b) {
            t[b][0] = 1;
            for (unsigned int e = 1; e <= MAX_EXP; ++e)
                t[b][e] = t[b][e - 1] * b;
        }
        return t;
    }();

    if (base <= MAX_BASE && exp <= MAX_EXP)
        return table[base][exp];

    thread_local mpz_class fallback;
    mpz_ui_pow_ui(fallback.get_mpz_t(), base, exp);
    return fallback;
}
} // namespace

move::move(bool IsFirstMove, board* aBoard, dictionary* aDictionary, bool aBackwardWords)
    : m_Dimension(dmAbscissa),
      m_PlacedLetters(0),
      m_Value(0),
      m_nBonusValue(0),
      m_IsFirstMove(IsFirstMove),
      m_IsScrabble(false),
      m_bBackwardWords(aBackwardWords),
      m_pBoard(aBoard),
      m_pDictionary(aDictionary)
{
}

bool move::addLetter(Letter aLetter, const bool doCheck)
{
    m_PlacedLetters.append(aLetter);
    if (doCheck)
        return checkMove(); //to set LastError
    else
        return true;
}

Letter move::getLetter(int index) const
{
    if (index < m_PlacedLetters.count())
        return m_PlacedLetters[index];
    else
        return EmptyLetter;
}

bool move::deleteLetter(const unsigned int x)
{
    for (int i = 0; i < m_PlacedLetters.count(); i++)
        if (x == m_PlacedLetters.at(i).Where) {
            m_PlacedLetters.remove(i);
            m_IsScrabble = false;
            m_nBonusValue = 0;
            return checkMove();
        }
    return true;
}

bool sortByPos(const Letter &v1, const Letter &v2)
{
    return v1.Where < v2.Where;
}

bool move::checkMove()
{
    m_Value = 0;
    PlacedWord = "";
    ConnectedWords = "";
    m_Valid = true;

    if (m_PlacedLetters.count()>0)
    {
        if (m_IsFirstMove && !checkFirstMove()) {
            m_LastError = QObject::tr("At the first move, place a piece on the start square");
            return false;
        }

        std::sort(m_PlacedLetters.begin(), m_PlacedLetters.end(), sortByPos);

        if (m_PlacedLetters.count()>1) {
            if (!checkOneRowColumn()) {
                m_LastError = QObject::tr("Place pieces in one row or column");
                return false;
            }
            if (!checkConsecutive()) {
                m_LastError = QObject::tr("Place pieces consecutively without gaps");
                return false;
            }
        }
        //dimension is a side result from checkConsecutive but only in case of >1 piece
        else if (m_PlacedLetters.count()==1)
        {
            if (m_IsFirstMove) //single piece on start square
                m_Dimension = dmAbscissa;
            else
            {
                Point3D aPoint = m_PlacedLetters[0].Point;

                if ((leftOf(aPoint).State == LetterState::lsPlaced) ||
                    (rightOf(aPoint).State == LetterState::lsPlaced))
                    m_Dimension = dmAbscissa;
                else if ((aboveOf(aPoint).State == LetterState::lsPlaced) ||
                         (belowOf(aPoint).State == LetterState::lsPlaced))
                    m_Dimension = dmOrdinate;
                else if (m_pBoard->is3D() &&
                         ((behindOf(aPoint).State == LetterState::lsPlaced) ||
                          (infrontOf(aPoint).State == LetterState::lsPlaced)))
                    m_Dimension = dmApplicate;
            }
        }

        ConnectedWords = "";
        //connected words are gathered per getResults() in checkConnection()
        if (!m_IsFirstMove && !checkConnection())
        {
            m_LastError = QObject::tr("Pieces need to be connected with previous");
            m_Value = 0;
            PlacedWord = "";
            ConnectedWords = "";
            m_Valid = true;
            return false;
        }
    }
    if (m_PlacedLetters.count()>0)
    {
        PlacedWord = getResults(m_Dimension, m_PlacedLetters.first().Point, false);
        if (m_bBackwardWords) {
            if (!PlacedWord.isEmpty())
                PlacedWord += ",";
            PlacedWord += getResults(m_Dimension, m_PlacedLetters.first().Point, true);
        }
    }

    m_LastError = "";
    return true;
}

void move::setJokerLetter(const uint aWhere, const QString aWhat)
{
    for (int i = 0; i < m_PlacedLetters.count(); i++) {
        if ((m_PlacedLetters[i].Where == aWhere) &&
             m_PlacedLetters[i].IsJoker )
        {
            m_PlacedLetters[i].What = aWhat;
            return;
        }
    }
#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
    qWarning() << "No joker in move";
#endif
}

void move::clear()
{
    PlacedWord = "";
    ConnectedWords = "";
    m_PlacedLetters.clear();
    m_Value = 0;
    m_nBonusValue = 0;
    m_IsScrabble = false;
    m_Valid = true;
}

bool move::checkFirstMove()
{
    for (unsigned int i=0; i<qPow(m_pBoard->getBoardSize(), m_pBoard->is3D() ? 3 : 2); i++)
        if ((m_pBoard->getFieldtype(i) == FieldType::ftStart) &&
            (m_pBoard->getLetter(i).State != LetterState::lsEmpty))
           return true;

    return false;
}

bool move::checkOneRowColumn()
{
    const int nx = m_PlacedLetters[0].Point.x();
    const int ny = m_PlacedLetters[0].Point.y();
    const int nz = m_PlacedLetters[0].Point.z();

    if ((nx == m_PlacedLetters[1].Point.x()) &&
        (ny == m_PlacedLetters[1].Point.y()))
        m_Dimension = dmApplicate;
    else
    if ((nx == m_PlacedLetters[1].Point.x()) &&
        (nz == m_PlacedLetters[1].Point.z()))
        m_Dimension = dmOrdinate;
    else
    if ((ny == m_PlacedLetters[1].Point.y()) &&
        (nz == m_PlacedLetters[1].Point.z()))
        m_Dimension = dmAbscissa;
    else
        return false;

    for (int i = 2; i < m_PlacedLetters.count(); i++) {
        if (((m_Dimension == dmAbscissa) &&
             ((ny != m_PlacedLetters[i].Point.y()) ||
              (nz != m_PlacedLetters[i].Point.z()))
             ) ||
             ((m_Dimension == dmOrdinate) &&
              ((nx != m_PlacedLetters[i].Point.x()) ||
               (nz != m_PlacedLetters[i].Point.z()))
             ) ||
             ((m_Dimension == dmApplicate) &&
              ((nx != m_PlacedLetters[i].Point.x()) ||
               (ny != m_PlacedLetters[i].Point.y()))
              )
           ) return false;
    }

    return true;
}

bool move::checkConsecutive()
{
    bool bConsecutive = true;

    const int nx = m_PlacedLetters[0].Point.x();
    const int ny = m_PlacedLetters[0].Point.y();
    const int nz = m_PlacedLetters[0].Point.z();
    int z;

    switch (m_Dimension) {
        case dmAbscissa: {
            for (int i=nx; i < m_PlacedLetters.last().Point.x(); i++) {
                z = m_pBoard->pointToWhere(Point3D(i,ny,nz));
                if (m_pBoard->getLetter(z).State == LetterState::lsEmpty) {
                    bConsecutive = false;
                    break;
                }
            }
            break;
        }
        case dmOrdinate: {
            for (int i = ny; i < m_PlacedLetters.last().Point.y(); i++) {
                z = m_pBoard->pointToWhere(Point3D(nx,i,nz));
                if (m_pBoard->getLetter(z).State == LetterState::lsEmpty) {
                    bConsecutive = false;
                    break;
                }
            }
            break;
        }
        case dmApplicate: {
            for (int i = nz; i < m_PlacedLetters.last().Point.z(); i++) {
                z = m_pBoard->pointToWhere(Point3D(nx,ny,i));
                if (m_pBoard->getLetter(z).State == LetterState::lsEmpty) {
                    bConsecutive = false;
                    break;
                }
             break;
            }
        }
    } //switch

    return bConsecutive;
}

Letter move::leftOf(Point3D aPoint)
{
    if (aPoint.x() > 0)
    {
        aPoint.setX(aPoint.x() - 1);
        return m_pBoard->getLetter(m_pBoard->pointToWhere(aPoint));
    }
    else
        return EmptyLetter;
}
Letter move::rightOf(Point3D aPoint)
{
    if (aPoint.x() < m_pBoard->getBoardSize()-1)
    {
        aPoint.setX(aPoint.x() + 1);
        return m_pBoard->getLetter(m_pBoard->pointToWhere(aPoint));
    }
    else
        return EmptyLetter;
}
Letter move::aboveOf(Point3D aPoint)
{
    if (aPoint.y() > 0)
    {
        aPoint.setY(aPoint.y() - 1);
        return m_pBoard->getLetter(m_pBoard->pointToWhere(aPoint));
    }
    else
        return EmptyLetter;
}
Letter move::belowOf(Point3D aPoint)
{
    if (aPoint.y() < m_pBoard->getBoardSize()-1)
    {
        aPoint.setY(aPoint.y() + 1);
        return m_pBoard->getLetter(m_pBoard->pointToWhere(aPoint));
    }
    else
        return EmptyLetter;
}
Letter move::infrontOf(Point3D aPoint)
{
    if (aPoint.z() > 0)
    {
        aPoint.setZ(aPoint.z() - 1);
        return m_pBoard->getLetter(m_pBoard->pointToWhere(aPoint));
    }
    else
        return EmptyLetter;
}
Letter move::behindOf(Point3D aPoint)
{
    if (aPoint.z() < m_pBoard->getBoardSize()-1)
    {
        aPoint.setZ(aPoint.z() + 1);
        return m_pBoard->getLetter(m_pBoard->pointToWhere(aPoint));
    }
    else
        return EmptyLetter;
}

bool move::checkConnection()
{
    bool bHasConnection = false;
    Point3D aPoint;

    for (int i = 0; i <= m_PlacedLetters.count()-1; i++)
    {
        aPoint = m_PlacedLetters[i].Point;
        if ((leftOf(aPoint).State == LetterState::lsPlaced) ||
            (rightOf(aPoint).State == LetterState::lsPlaced))
        {
           if (m_Dimension != dmAbscissa)
           {
               if (!ConnectedWords.isEmpty())
                   ConnectedWords += ",";
               ConnectedWords += getResults(dmAbscissa, aPoint, false);
               if (m_bBackwardWords) {
                   if (!ConnectedWords.isEmpty())
                       ConnectedWords += ",";
                   ConnectedWords += getResults(dmAbscissa, aPoint, true);
               }
           }
           bHasConnection = true;
        }
        if ((aboveOf(aPoint).State == LetterState::lsPlaced) ||
            (belowOf(aPoint).State == LetterState::lsPlaced))
        {
            if (m_Dimension != dmOrdinate)
            {
                if (!ConnectedWords.isEmpty())
                    ConnectedWords += ",";
                ConnectedWords += getResults(dmOrdinate, aPoint, false);
                if (m_bBackwardWords) {
                    if (!ConnectedWords.isEmpty())
                        ConnectedWords += ",";
                    ConnectedWords += getResults(dmOrdinate, aPoint, true);
                }
            }
            bHasConnection = true;
        }
        if (m_pBoard->is3D() &&
            ((behindOf(aPoint).State == LetterState::lsPlaced) ||
             (infrontOf(aPoint).State == LetterState::lsPlaced)))
        {
            if (m_Dimension != dmApplicate)
            {
                if (!ConnectedWords.isEmpty())
                    ConnectedWords += ",";
                ConnectedWords += getResults(dmApplicate, aPoint, false);
                if (m_bBackwardWords) {
                    if (!ConnectedWords.isEmpty())
                        ConnectedWords += ",";
                    ConnectedWords += getResults(dmApplicate, aPoint, true);
                }
            }
            bHasConnection = true;
        }
    }
    return bHasConnection;
}

QString move::getResults(const Dimension eDimension, const Point3D nStart, bool aReverse)
{
    //iterate the dimension until the first/last empty square
    unsigned int nfirst = 0;
    unsigned int nlast = 0;
    QString aWord;

    switch (eDimension)
    {
        case dmAbscissa:
            nfirst = nStart.x();
            for (int i=nfirst-1; i>=0; i--)
                if (m_pBoard->getLetter(m_pBoard->pointToWhere(Point3D(i, nStart.y(), nStart.z()))).State == LetterState::lsEmpty)
                    break;
                else nfirst = i;
            nlast = nStart.x();
            for (int i=nlast+1; i<m_pBoard->getBoardSize(); i++)
                if (m_pBoard->getLetter(m_pBoard->pointToWhere(Point3D(i, nStart.y(), nStart.z()))).State == LetterState::lsEmpty)
                    break;
                else nlast = i;
            break;
        case dmOrdinate:
            nfirst = nStart.y();
            for (int i=nfirst-1; i>=0; i--)
                if (m_pBoard->getLetter(m_pBoard->pointToWhere(Point3D(nStart.x(), i, nStart.z()))).State == LetterState::lsEmpty)
                    break;
                else nfirst = i;
            nlast = nStart.y();
            for (int i=nlast+1; i<m_pBoard->getBoardSize(); i++)
                if (m_pBoard->getLetter(m_pBoard->pointToWhere(Point3D(nStart.x(), i, nStart.z()))).State == LetterState::lsEmpty)
                    break;
                else nlast = i;
            break;
        case dmApplicate:
            nfirst = nStart.z();
            for (int i=nfirst-1; i>=0; i--)
                if (m_pBoard->getLetter(m_pBoard->pointToWhere(Point3D(nStart.x(), nStart.y(), i))).State == LetterState::lsEmpty)
                    break;
                else nfirst = i;
            nlast = nStart.z();
            for (int i=nlast+1; i<m_pBoard->getBoardSize(); i++)
                if (m_pBoard->getLetter(m_pBoard->pointToWhere(Point3D(nStart.x(), nStart.y(), i))).State == LetterState::lsEmpty)
                    break;
                else nlast = i;
            break;
    }

    bool aReviver = false;
    int aIndex;

    const unsigned int wordLength = nlast - nfirst + 1;
    std::vector<unsigned int> zIndices;
    zIndices.reserve(wordLength);
    // Populate zIndices, build aWord, and evaluate aReviver in a single pass
    for (unsigned int i = nfirst; i <= nlast; i++)
    {
        unsigned int z = 0;
        switch (eDimension)
        {
        case dmAbscissa: z = m_pBoard->pointToWhere(Point3D(i, nStart.y(), nStart.z())); break;
        case dmOrdinate: z = m_pBoard->pointToWhere(Point3D(nStart.x(), i, nStart.z())); break;
        case dmApplicate: z = m_pBoard->pointToWhere(Point3D(nStart.x(), nStart.y(), i)); break;
        }
        zIndices.push_back(z);
        aWord += m_pBoard->getLetter(z).What;
        aReviver |= (m_pBoard->getFieldtype(z) == ftReviver);
    }

    if (aReverse)
        std::reverse(aWord.begin(), aWord.end());

    if (m_Valid)
    {
        if (m_pDictionary->isWordInDictionary(aWord, &aIndex) == m_pDictionary->srMatch)
        {
            unsigned int aWordBonus = 0;
            mpz_class aLetterBonus;
            mpz_class aValue = 0;
            unsigned int aWordLengthSquare = 0;
            int aCeiling = 0;
            unsigned int aDoubleConsonants = 0;
            unsigned int aTripleVowels = 0;
            unsigned int aDoubleVerticalSymmetry = 0;
            unsigned int aTripleHorizontalSymmetry = 0;
            unsigned int aQuadrupleRotationalSymmetry = 0;
            unsigned int aProduct = 0;
            mpz_class aSum = 0;
            unsigned int aMaximum = 0;
            Letter aLetter;

            for (const unsigned int z : zIndices)
            {
                Letter aRevaluedLetter = m_pBoard->getLetter(z);
                if (!aReviver && aRevaluedLetter.State == LetterState::lsPlaced)
                    aRevaluedLetter.setRevalue(aRevaluedLetter.Value);
                else
                {
                    switch (m_pBoard->getFieldtype(z))
                    {
                      case ftZero: aRevaluedLetter.setRevalue(0); break;
                      case ftOne: aRevaluedLetter.setRevalue(1); break;
                      case ftTwo: aRevaluedLetter.setRevalue(2); break;
                      case ftThree: aRevaluedLetter.setRevalue(3); break;
                      case ftFour: aRevaluedLetter.setRevalue(4); break;
                      case ftFive: aRevaluedLetter.setRevalue(5); break;
                      case ftSix: aRevaluedLetter.setRevalue(6); break;
                      case ftSeven: aRevaluedLetter.setRevalue(7); break;
                      case ftEight: aRevaluedLetter.setRevalue(8); break;
                      case ftNine: aRevaluedLetter.setRevalue(9); break;
                      case ftTen: aRevaluedLetter.setRevalue(10); break;
                      case ftFifty: aRevaluedLetter.setRevalue(50); break;
                      case ftHundred: aRevaluedLetter.setRevalue(100); break;
                      case ftInverter: aRevaluedLetter.setRevalue(std::max(10 - static_cast<int>(aRevaluedLetter.Value), 0)); break;
                      case ftPositionInAlphabet: aRevaluedLetter.setRevalue(aRevaluedLetter.What.isEmpty() ? 0 : (aRevaluedLetter.What.front().toUpper().unicode() - 64)); break;
                      case ftCeiling: aCeiling++; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      case ftFloor: aCeiling--; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      case ftDoubleConsonants: aDoubleConsonants++; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      case ftTripleVowels: aTripleVowels++; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      case ftDoubleVerticalSymmetry: aDoubleVerticalSymmetry++; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      case ftTripleHorizontalSymmetry: aTripleHorizontalSymmetry++; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      case ftQuadrupleRotationalSymmetry: aQuadrupleRotationalSymmetry++; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      case ftProduct: aProduct++; aRevaluedLetter.setRevalue(aRevaluedLetter.Value); break;
                      default: aRevaluedLetter.setRevalue(aRevaluedLetter.Value);
                    }
                }
                aMaximum = std::max(aMaximum, aRevaluedLetter.getRevalue());
                m_pBoard->setLetter(aRevaluedLetter);
            }

            if (aProduct > 0)
                aValue = 1;

            for (const unsigned int z : zIndices)
            {
                Letter aCategoryBonusLetter = m_pBoard->getLetter(z);
                unsigned int aCategoryBonus = (aCeiling == 0 ? aCategoryBonusLetter.getRevalue() : (aCeiling > 0 ? aMaximum : 1));
                const ushort chCode = aCategoryBonusLetter.What.isEmpty()
                                      ? 0 : aCategoryBonusLetter.What.front().toUpper().unicode();
                switch (chCode)
                {
                case 65: aCategoryBonus *= (std::max(aTripleVowels * 3, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 66: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aTripleHorizontalSymmetry * 3, 1u)); break;
                case 67: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aTripleHorizontalSymmetry * 3, 1u)); break;
                case 68: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aTripleHorizontalSymmetry * 3, 1u)); break;
                case 69: aCategoryBonus *= (std::max(aTripleVowels * 3, 1u) * std::max(aTripleHorizontalSymmetry * 3, 1u)); break;
                case 70: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u)); break;
                case 71: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u)); break;
                case 72: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)
                                       * std::max(aTripleHorizontalSymmetry * 3, 1u) * std::max(aQuadrupleRotationalSymmetry * 4, 1u)); break;
                case 73: aCategoryBonus *= (std::max(aTripleVowels * 3, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)
                                       * std::max(aTripleHorizontalSymmetry * 3, 1u) * std::max(aQuadrupleRotationalSymmetry * 4, 1u)); break;
                case 74: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u)); break;
                case 75: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aTripleHorizontalSymmetry * 3, 1u)); break;
                case 76: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u)); break;
                case 77: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 78: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aQuadrupleRotationalSymmetry * 4, 1u)); break;
                case 79: aCategoryBonus *= (std::max(aTripleVowels * 3, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)
                                       * std::max(aTripleHorizontalSymmetry * 3, 1u) * std::max(aQuadrupleRotationalSymmetry * 4, 1u)); break;
                case 80: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u)); break;
                case 81: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 82: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u)); break;
                case 83: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aQuadrupleRotationalSymmetry * 4, 1u)); break;
                case 84: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 85: aCategoryBonus *= (std::max(aTripleVowels * 3, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 86: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 87: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 88: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)
                                        * std::max(aTripleHorizontalSymmetry * 3, 1u) * std::max(aQuadrupleRotationalSymmetry * 4, 1u)); break;
                case 89: aCategoryBonus *= (std::max(aTripleVowels * 3, 1u) * std::max(aDoubleVerticalSymmetry * 2, 1u)); break;
                case 90: aCategoryBonus *= (std::max(aDoubleConsonants * 2, 1u) * std::max(aQuadrupleRotationalSymmetry * 4, 1u)); break;
                default:;
                }
                aCategoryBonusLetter.setRevalue(aCategoryBonus);
                aSum += aCategoryBonus;
                m_pBoard->setLetter(aCategoryBonusLetter);
            }

            for (unsigned int idx = 0; idx < wordLength; ++idx)
            {
                const unsigned int z = zIndices[idx];
                const unsigned int next_z = zIndices[(idx + 1) % wordLength];
                const unsigned int previous_z = zIndices[(idx + wordLength - 1) % wordLength];
                if (!aReviver && m_pBoard->getLetter(z).State == LetterState::lsPlaced)
                    if (aProduct == 0)
                        aValue += m_pBoard->getLetter(z).getRevalue();
                    else
                        aValue *= m_pBoard->getLetter(z).getRevalue();
                else
                {
                    mpz_class aSingleLetterBonus = m_pBoard->getLetter(z).getRevalue();
                    switch (m_pBoard->getFieldtype(z))
                    {
                      case ftDoubleLetter: aLetterBonus = aSingleLetterBonus * 2; break;
                      case ftTripleLetter: aLetterBonus = aSingleLetterBonus * 3; break;
                      case ftQuadrupleLetter: aLetterBonus = aSingleLetterBonus * 4; break;
                      case ftLetterSquare: aLetterBonus = aSingleLetterBonus * aSingleLetterBonus; break;
                      case ftFactorial: aLetterBonus = cachedFactorial(m_pBoard->getLetter(z).getRevalue()); break;
                      case ftPlus: aLetterBonus = aSingleLetterBonus + m_pBoard->getLetter(aReverse ? previous_z : next_z).getRevalue(); break;
                      case ftTimes: aLetterBonus = aSingleLetterBonus * m_pBoard->getLetter(aReverse ? previous_z : next_z).getRevalue(); break;
                      case ftPower: aLetterBonus = cachedPower(m_pBoard->getLetter(z).getRevalue(),
                                                   m_pBoard->getLetter(aReverse ? previous_z : next_z).getRevalue()); break;
                      case ftMimic: aLetterBonus = m_pBoard->getLetter(aReverse ? previous_z : next_z).getRevalue(); break;
                      case ftSum: aLetterBonus = aSum; break;
                      case ftDoubleWord: aLetterBonus = aSingleLetterBonus; aWordBonus += 2; break;
                      case ftTripleWord: aLetterBonus = aSingleLetterBonus; aWordBonus += 3; break;
                      case ftQuadrupleWord: aLetterBonus = aSingleLetterBonus; aWordBonus += 4; break;
                      case ftWordLengthSquare: aLetterBonus = aSingleLetterBonus; aWordLengthSquare++; break;
                      case ftPiece: qFatal("Field is occupied"); break;
                      default: aLetterBonus = aSingleLetterBonus;
                    }
                    if (aProduct == 0)
                        aValue += aLetterBonus;
                    else
                        aValue *= aLetterBonus;
                }
            }

            const unsigned int exponent = std::max(aProduct, 1u);
            const unsigned int wordBonus = std::max(aWordBonus, 1u);
            const unsigned long wordLengthBonus = static_cast<unsigned long>(wordLength) * wordLength * aWordLengthSquare;

            if (exponent == 1) {
                m_Value += (aValue * wordBonus) + wordLengthBonus;
            } else if (aValue >= 0 && aValue <= 200) {
                m_Value += (cachedPower(static_cast<unsigned int>(aValue.get_ui()), exponent) * wordBonus) + wordLengthBonus;
            } else {
                mpz_class aPower;
                mpz_pow_ui(aPower.get_mpz_t(), aValue.get_mpz_t(), exponent);
                m_Value += (aPower * wordBonus) + wordLengthBonus;
            }
        }
        else if (!m_bBackwardWords || m_pDictionary->isWordInDictionary(reversedString(aWord), &aIndex) != m_pDictionary->srMatch)
        {
            m_Valid = false;
        }
    }

    return aWord;
}

int move::getPosition()
{
    int aResult;

    if (m_PlacedLetters.length() > 0) {
        switch (m_Dimension) {
        case dmAbscissa:
            aResult = m_PlacedLetters[0].Point.z();
            break;
        case dmOrdinate:
            aResult = m_PlacedLetters[0].Point.x();
            break;
        case dmApplicate:
            aResult = m_PlacedLetters[0].Point.y();
            break;
        default:
#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
            qWarning() << "Unexpected dimension in getPosition()";
#endif
            break;
        }
    } else
        aResult = m_pBoard->getBoardSize() / 2; //some default for moves w/o placed letters

    return aResult;
}

QString move::reversedString(QString str)
{
    std::reverse(str.begin(), str.end());
    return str;
}

/* mpz_class move::factorial(unsigned int n)
{
    if (n == 0)
    {
        mpz_class aFactorial = 1;
        return aFactorial;
    }
    else
    {
        return n * factorial(n - 1);
    }
} */
