#include "dictionary.h"
#include "letter.h" //jokerchar
#include "configpath.h"

#include <QMessageBox>
#include <QThread>
#include <QtConcurrent>
#include <QSet>
// #include <QThreadPool>

#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
#include <QDebug>
#endif

// TODO: Enable sorting for user-defined dictionaries
#undef doSort

//TODO: dicitionary: DAWG / Aho–Corasick algorithm

dictionary::dictionary(QObject* parent)
{
    Q_UNUSED(parent);
}

void dictionary::doClear()
{
    m_CategoryNames.clear();
    m_Words.clear();
    m_sChars.clear();
    replaceLetter.clear(); //letter.h
    m_sFileName.clear();
}

#ifdef doSort
bool sortByWords(dicEntry aItem, dicEntry bItem) {
    return aItem.word < bItem.word;
}
#endif

QString decrypt(QString aLine, QString aKey)
{
    if (aKey == "")
        return aLine;

    QByteArray aByteData = aLine.toUtf8();
    aByteData = QByteArray::fromBase64(aByteData, QByteArray::Base64Encoding);

    int keyLen = aKey.length();
    for (int i=0; i<aByteData.size(); i++)
        aByteData[i] = aByteData[i] xor aKey[(i % keyLen)].toLatin1();

    return QString::fromStdString(aByteData.toStdString());
}

void dictionary::doLoad(QString fileName, QString categories)
{
    QFile inputFile(config::file(fileName));

    bool bHasStandardCategory = false;
    double readSize = 0;
    double totSize = inputFile.size();
    int lastPct = -1;

    if (inputFile.open(QIODevice::ReadOnly))
    {
        //clear previous data
        doClear();
        m_Words.reserve(qMax<qsizetype>(1024, static_cast<qsizetype>(totSize / 12)));
        m_sFileName = fileName;
        QTextStream in(&inputFile);
        QString sKey="";
        QString sLine; //<word>=<meaning>;<category>
        int nEqual; //pos of =
        int nSemicolon; //pos of ;
        enum sectionType {scHeader, scCategory, scReplace, scWords};
        sectionType aSection = scHeader;

        while (!in.atEnd())
        {
            sLine = in.readLine();
            readSize += sLine.length();
            const int pct = totSize > 0 ? static_cast<int>(qRound((readSize / totSize) * 100.0)) : 0;
            if (pct != lastPct) {
                lastPct = pct;
                emit onProgress(pct);
            }

            if (!sLine.isEmpty() && sLine[0] == u'[') {
                if (sLine == u"[Header]") {
                    aSection = scHeader;
                    continue;
                }
                if (sLine == u"[Categories]") {
                    aSection = scCategory;
                    continue;
                }
                if (sLine == u"[Replace]") {
                    aSection = scReplace;
                    continue;
                }
                if (sLine == u"[Words]") {
                    aSection = scWords;
                    continue;
                }
            }

            switch (aSection) {
            case scHeader:
                // name of the (pseudo) standard category;
                // will be disabled and always enabled
                if (sLine.startsWith(u"StandardCategory")) {
                    catInfo aCatInfo;
                    nEqual = sLine.indexOf(u'=');
                    aCatInfo.value = 0;
                    aCatInfo.name = sLine.mid(nEqual + 1);
                    aCatInfo.enabled = true;
                    m_CategoryNames.insert(0, aCatInfo);
                    bHasStandardCategory = true;
                } else if (sLine.startsWith(u"Key")) {
                    nEqual = sLine.indexOf(u'=');
                    sKey = sLine.mid(nEqual + 1);
                }
                break;

            case scCategory: {
                nEqual = sLine.indexOf(u'=');
                if (nEqual > -1) {
                    const QStringView lineView(sLine);
                    catInfo aCatInfo;
                    aCatInfo.value = lineView.first(nEqual).toInt();
                    aCatInfo.name = lineView.mid(nEqual + 1).toString();
                    aCatInfo.enabled = false;
                    m_CategoryNames.append(aCatInfo);
                }
                break;
            }

            case scReplace: {
                nEqual = sLine.indexOf(u'=');
                if (nEqual > -1) {
                    replaceLetter[sLine.first(nEqual)] = sLine.mid(nEqual + 1);
                } else {
                    replaceLetter[sLine] = sLine;
                }
                break;
            }

            case scWords: {
                if (!sKey.isEmpty())
                    sLine = decrypt(sLine, sKey);
                const QStringView lineView(sLine);
                nEqual = lineView.indexOf(u'=');
                nSemicolon = lineView.indexOf(u';');
                const qsizetype wordEnd = (nEqual != -1) ? nEqual
                                                         : ((nSemicolon != -1) ? nSemicolon : lineView.size());
                dicEntry aItem;
                aItem.word = lineView.first(wordEnd).toString();
                if (nEqual != -1) {
                    const qsizetype meaningEnd = (nSemicolon != -1 && nSemicolon > nEqual)
                    ? nSemicolon : lineView.size();
                    aItem.meaning = lineView.mid(nEqual + 1, meaningEnd - nEqual - 1).toString();
                }
                aItem.category = (nSemicolon != -1)
                                     ? lineView.mid(nSemicolon + 1).toInt()
                                     : 0;
                m_Words.append(std::move(aItem));
                break;
            }; // scWords
            }; // aSection
        }; // while in file
        inputFile.close();

        if (!std::is_sorted(m_Words.cbegin(), m_Words.cend(),
                            [](const dicEntry &a, const dicEntry &b) {
                                return QString::compare(a.word, b.word) < 0;
                            })) {
            std::sort(m_Words.begin(), m_Words.end(),
                      [](const dicEntry &a, const dicEntry &b) {
                          return QString::compare(a.word, b.word) < 0;
                      });
        }

/* #ifdef doSort
        // the dictionary should be properly sorted in first place as it takes a couple of seconds here
        std::sort(m_Words.begin(), m_Words.end(), sortByWords);
        //save word list to replace dictionary content
        QFile aFile("test.txt");
        if (aFile.open(QIODevice::WriteOnly)) {
            QTextStream aOut(&aFile);
            for (int i=0; i<m_Words.count(); i++) {
                dicEntry aEntry = m_Words[i];
                aOut << aEntry.word;
                if (aEntry.word != aEntry.meaning)
                    aOut << "=" << aEntry.meaning;
                else
                    if (aEntry.category > 0)
                        aOut << "=";
                if (aEntry.category > 0)
                    aOut << ";" << m_Words[i].category;
                aOut << "\n";
            }
        }
        aFile.close();
#endif */
        emit onProgress(0);

        std::sort(m_CategoryNames.begin(), m_CategoryNames.end(), [](const catInfo &a, const catInfo &b) {
            return a.value < b.value;
        });

        if (!bHasStandardCategory) {
            catInfo aCatInfo;
            aCatInfo.value = 0;
            //: default category name if not defined in the dictionary
            aCatInfo.name = QObject::tr("Standard");
            aCatInfo.enabled = true;
            m_CategoryNames.insert(0, aCatInfo);
        }
        const QStringList cat = categories.split(",", Qt::SkipEmptyParts);
        for (int i = 0; i < cat.count(); i++) {
            bool ok = false;
            const int catIndex = cat[i].toInt(&ok);
            if (ok && catIndex >= 0 && catIndex < m_CategoryNames.count())
                m_CategoryNames[catIndex].enabled = true;
            else
                setCategoryChecked(cat[i], true);
        }
        charsFromWords();
        emit onLoadingFinished(m_sFileName);
    }

#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
    qDebug() << "Successfully read" << m_Words.count() << "words from" << fileName;
#endif
}

void dictionary::loadDictionary(const QString fileName, const QString categories)
{
    // config::reset() applies an empty filename
    // but configuration of dictionary should be kept
    if (fileName.isEmpty())
        return;

    doClear();

    if (!QFileInfo::exists(config::file(fileName))) {
        // message box
        QMessageBox msgBox;
        msgBox.setWindowTitle("Scrabble3D");
        msgBox.setText( QObject::tr("Dictionary %1 is not locally available.").arg(fileName) );
        msgBox.setInformativeText( QObject::tr("Do you want to download it now?") );
        msgBox.setIcon(QMessageBox::Question);
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        // download dictionary
        if (msgBox.exec() == QMessageBox::Yes)
            emit onDownload("Dictionaries/raw/main/" + fileName + ".zip");
    } else {
        /* load in extra thread
        QFuture<void> future = QtConcurrent::run(QThreadPool::globalInstance(), [this, fileName, categories]() {
            doLoad(fileName, categories);
        }); */
        (void) QtConcurrent::run(&dictionary::doLoad, this, fileName, categories);
    }
}

int dictionary::indexByWord(const QString sFind)
{
    int index;
    if (isWordInDictionary(sFind, &index) == srNotFound) {
        /* const QString upper = sFind.toUpper();
        if (upper == sFind || isWordInDictionary(upper, &index) == srNotFound) */
        index = -1;
    }
    return index;
}

dictionary::searchResult dictionary::isWordInDictionary(QString sFind, int *index)
{
    int i, z;
    int lo = 0;
    int hi = m_Words.count()-1;
    while (lo<=hi)
    {
        z = (lo+hi) >> 1; //shr
        i = QString::compare(m_Words[z].word, sFind);
        if (i < 0)
            lo = z+1;
        else if (i == 0)
        {
            *index = z;
            if (m_CategoryNames[m_Words[z].category].enabled)
                return srMatch;
            else
                return srDisabled;
        }
        else if (i > 0)
            hi = z-1;
    }
    *index = lo;
    return srNotFound;
}

void dictionary::charsFromWords()
{
    if (m_sChars.isEmpty())
    {
        QSet<QChar> seen;
        for (const dicEntry &entry : std::as_const(m_Words)) {
            for (QChar ch : entry.word)
                seen.insert(ch);
        }
        QList<QChar> sortedChars(seen.cbegin(), seen.cend());
        std::sort(sortedChars.begin(), sortedChars.end());
        m_sChars = QString(sortedChars.constData(), sortedChars.size());
    }

#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
    qDebug() << "contains" << m_sChars;
#endif
}

// INTERNAL: dictionary: More Efficient String Construction https://doc.qt.io/qt-6/qstring.html
QStringList dictionary::variation(const QString aChars, bool aReverse)
/* Scrabble-like variation of letters
   ABC:
   A    B    C
   AB   BA   CA
   AC   BC   CB
   ABC  BAC  CAB
   ACB  BCA  CBA
*/
{
    QStringList sResults;
    if (m_Words.isEmpty() || aChars.isEmpty())
        return sResults;

    int jokerCount = 0;
    QVector<QPair<QChar, int>> pool;
    for (QChar ch : aChars) {
        if (ch == JokerChar[0]) {
            ++jokerCount;
            continue;
        }
        bool found = false;
        for (auto &entry : pool) {
            if (entry.first == ch) {
                ++entry.second;
                found = true;
                break;
            }
        }
        if (!found)
            pool.append({ch, 1});
    }

    // Build alphabet of unique characters present in aChars (or m_sChars when jokers exist)
    QVector<QChar> candidates;
    if (jokerCount > 0) {
        if (m_sChars.isEmpty())
            charsFromWords();
        for (QChar ch : std::as_const(m_sChars)) {
            if (ch != JokerChar[0])
                candidates.append(ch);
        }
    } else {
        for (const auto &entry : std::as_const(pool))
            candidates.append(entry.first);
    }

    QString current;
    current.reserve(aChars.length());

    auto dfs = [&](auto &self) -> void {
        for (QChar ch : std::as_const(candidates)) {
            int poolIdx = -1;
            for (int k = 0; k < pool.size(); ++k) {
                if (pool[k].first == ch && pool[k].second > 0) {
                    poolIdx = k;
                    break;
                }
            }
            if (poolIdx == -1 && jokerCount == 0)
                continue;

            current.append(ch);
            int index = 0;
            const searchResult res = isWordInDictionary(current, &index);
            if (res == srMatch) {
                sResults.append(current);
                if (aReverse) {
                    const QString rev = reversedString(current);
                    int revIdx = 0;
                    if (isWordInDictionary(rev, &revIdx) != srMatch)
                        sResults.append(rev);
                }
            }

            if (index < m_Words.count() && m_Words[index].word.startsWith(current)) {
                if (poolIdx != -1) {
                    --pool[poolIdx].second;
                    self(self);
                    ++pool[poolIdx].second;
                } else {
                    --jokerCount;
                    self(self);
                    ++jokerCount;
                }
            }
            current.chop(1);
        }
    };

    dfs(dfs);
    return sResults;
}

QString dictionary::getWord(const uint index)
{
    if (qsizetype(index) < m_Words.count())
        return m_Words[index].word;
    else
    {
#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
        qWarning() << "Word index" << index << "out of bounds" << "(" << m_Words.count() << ")";
#endif
        return "";
    }
}

QString dictionary::getMeanings(const QString aWords)
{
    QStringList sWords = aWords.split(",");
    QString sResult = "<html>\n";
    int aIndex;

    for (int i = 0; i < sWords.count(); i++) {
        aIndex = indexByWord(sWords[i]);
        if (aIndex > -1) {
            if (sResult.length() >= 8) sResult += "</p>";
            sResult += replaceAllLetters(sWords[i]) + (m_Words[aIndex].meaning.isEmpty() ? " [" :
                       ": <i>" + m_Words[aIndex].meaning + "</i> [") + (m_CategoryNames.at(m_Words[aIndex].category)).name + "]";
        }
    }
    sResult += "</html>";
    return sResult;
}

QStringList dictionary::checkWords(const QString sPlacedWord, QString sConnectedWords)
{
    QStringList unknownWords;
    unknownWords.append(sPlacedWord.split(","));
    if (!sConnectedWords.isEmpty())
        unknownWords.append(sConnectedWords.split(","));

    int i = unknownWords.count()-1;
    int tmp;
    while (i >= 0)
    {
        if (unknownWords[i].isEmpty() || isWordInDictionary(unknownWords[i], &tmp) == srMatch
            || (m_bBackwardWords && isWordInDictionary(reversedString(unknownWords[i]), &tmp) == srMatch))
                unknownWords.remove(i);
        i--;
    }
    return unknownWords;
}

QVariantMap dictionary::wordByIndex(const uint index)
{
    QVariantMap dicEntry;
    if (qsizetype(index) < m_Words.count()) {
        dicEntry["word"] = m_Words[index].word;
        dicEntry["category"] = m_CategoryNames[m_Words[index].category].name;
        dicEntry["meaning"] = m_Words[index].meaning;
        dicEntry["included"] = m_CategoryNames[m_Words[index].category].enabled;
    }
    return dicEntry;
}

void dictionary::setCategoryChecked(const QString catName, const bool isChecked)
{
    for (int i=0; i<m_CategoryNames.count(); i++)
        if (m_CategoryNames[i].name == catName) {
            m_CategoryNames[i].enabled = isChecked;
            break;
        }
}

bool dictionary::getCategoryChecked(const QString catName) const
{
    for (int i=0; i<m_CategoryNames.count(); i++)
        if (m_CategoryNames[i].name == catName) {
            return m_CategoryNames[i].enabled;
        }

    return true;
}

QString dictionary::reversedString(QString str)
{
    std::reverse(str.begin(), str.end());
    return str;
}
