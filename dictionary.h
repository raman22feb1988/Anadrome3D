#pragma once

#include <QObject>
#include <QVariant>

class dictionary : public QObject
{
    Q_OBJECT

public:
    explicit dictionary(QObject* parent);

    // parent needed to emit wordcountchange notification
    void loadDictionary(const QString fileName, const QString categories);

    // shuffle letters and return possible words
    QStringList variation(const QString chars, bool aReverse);
    // returns a comma delimited string of unknown (or excluded) words
    QStringList checkWords(const QString placedWord, QString connectedWords);

    // returns the word at index, if category is enabled
    QString getWord(const uint index);
    // return the meaning of the word
    QString getMeanings(const QString aWords);
    // returns word, meaning, category, including excluded for index
    QVariantMap wordByIndex(const uint index);
    // returns index of word
    int indexByWord(const QString sFind);
    int count() const { return m_Words.count(); }
    int enabledWordCount() const {
        int total = 0;
        for (const dicEntry &entry : m_Words) {
            if (entry.category >= 0 && entry.category < m_CategoryNames.count()
                && m_CategoryNames[entry.category].enabled) {
                ++total;
            }
        }
        return total;
    }
    // used in dictionaries.data() to update categories
    QString fileName() { return m_sFileName; }
    // the m_sChars are used for variation()
    // set at newgame() based on letter distribution including ? for blank tiles
    void setLetterSet(QString aChars) {
        QString unique;
        unique.reserve(aChars.size());
        for (QChar ch : aChars) {
            if (!unique.contains(ch))
                unique.append(ch);
        }
        m_sChars = unique;
    }
    QString getLetterSet() { return m_sChars; }
    enum searchResult {srMatch, srDisabled, srNotFound};
    searchResult isWordInDictionary(QString sFind, int *index);
    QString reversedString(QString str);

    // getter/setter used in ConfigDictionary
    void setCategoryChecked(const QString catName, const bool isChecked);
    bool getCategoryChecked(const QString catName) const;
    void setBackwardWords(const bool aBackwardWords) { m_bBackwardWords = aBackwardWords; }
    int categoryCount() const { return m_CategoryNames.count(); }

    QString getCheckedCategories() const {
        QStringList indices;
        for (int i = 0; i < m_CategoryNames.count(); i++) {
            if (m_CategoryNames[i].enabled)
                indices.append(QString::number(i));
        }
        return indices.join(",");
    }

    void setCategoryCheckedByIndex(const int index, const bool isChecked) {
        if (index >= 0 && index < m_CategoryNames.count())
            m_CategoryNames[index].enabled = isChecked;
    }

signals:
    void onLoadingFinished(QString fileName);
    void onProgress(int nProgress);
    void onDownload(QString fileName);

public slots:
    void doClear();

private:
    struct dicEntry {
        QString word;
        QString meaning;
        int category;
    };

    struct catInfo {
        QString name;
        int value;
        bool enabled;
    };
    QList<dicEntry> m_Words;

    QList<catInfo> m_CategoryNames;

    //all different chars A..Z etc. contained in the dictionary
    QString m_sChars;
    QString m_sFileName;
    bool m_bBackwardWords = false;
    //iterate over words to collect the m_sChars
    void charsFromWords();
    //true if word is found and category enabled;
    //otherwise index of partially words is returned,
    //eg. 100="Foo" returns 100 but false for "Fo"
    void doLoad(QString fileName, QString categories);
};
