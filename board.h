#pragma once

#include <QObject>

#include "letter.h"

enum FieldType {ftStart=0,
                ftRegular=1,
                ftDoubleLetter=2,
                ftTripleLetter=3,
                ftQuadrupleLetter=4,
                ftDoubleWord=5,
                ftTripleWord=6,
                ftQuadrupleWord=7,
                ftDoubleConsonants=8,
                ftTripleVowels=9,
                ftProduct=10,
                ftWordLengthSquare=11,
                ftLetterSquare=12,
                ftFactorial=13,
                ftFloor=14,
                ftPlus=15,
                ftTimes=16,
                ftPower=17,
                ftMimic=18,
                ftCeiling=19,
                ftSum=20,
                ftZero=21,
                ftOne=22,
                ftTwo=23,
                ftThree=24,
                ftFour=25,
                ftFive=26,
                ftSix=27,
                ftSeven=28,
                ftEight=29,
                ftNine=30,
                ftTen=31,
                ftFifty=32,
                ftHundred=33,
                ftDoubleVerticalSymmetry=34,
                ftTripleHorizontalSymmetry=35,
                ftQuadrupleRotationalSymmetry=36,
                ftInverter=37,
                ftPositionInAlphabet=38,
                ftReviver = 39,
                ft5L = 40, ft6L = 41, ft7L = 42, ft8L = 43, ft9L = 44, ft10L = 45,
                ft5W = 46, ft6W = 47, ft7W = 48, ft8W = 49, ft9W = 50, ft10W = 51,
                ft3Consonants = 52, ft4Consonants = 53, ft5Consonants = 54, ft6Consonants = 55,
                ft7Consonants = 56, ft8Consonants = 57, ft9Consonants = 58, ft10Consonants = 59,
                ft2Vowels = 60, ft4Vowels = 61, ft5Vowels = 62, ft6Vowels = 63,
                ft7Vowels = 64, ft8Vowels = 65, ft9Vowels = 66, ft10Vowels = 67,
                ft3VerticalSymmetry = 68, ft4VerticalSymmetry = 69, ft5VerticalSymmetry = 70, ft6VerticalSymmetry = 71,
                ft7VerticalSymmetry = 72, ft8VerticalSymmetry = 73, ft9VerticalSymmetry = 74, ft10VerticalSymmetry = 75,
                ft2HorizontalSymmetry = 76, ft4HorizontalSymmetry = 77, ft5HorizontalSymmetry = 78, ft6HorizontalSymmetry = 79,
                ft7HorizontalSymmetry = 80, ft8HorizontalSymmetry = 81, ft9HorizontalSymmetry = 82, ft10HorizontalSymmetry = 83,
                ft2RotationalSymmetry = 84, ft3RotationalSymmetry = 85, ft5RotationalSymmetry = 86, ft6RotationalSymmetry = 87,
                ft7RotationalSymmetry = 88, ft8RotationalSymmetry = 89, ft9RotationalSymmetry = 90, ft10RotationalSymmetry = 91,
                ftFibonacci = 92,
                ftLucas = 93,
                ftPrimorial = 94,
                ftCatalan = 95,
                ftCentralBinomial = 96,
                ftPartition = 97,
                ftSubfactorial = 98,
                ftBell = 99,
                ftPell = 100,
                ftTribonacci = 101,
                ftTetranacci = 102,
                ftDoubleFactorial = 103,
                ftLetterPower3 = 104, ftLetterPower4 = 105, ftLetterPower5 = 106, ftLetterPower6 = 107,
                ftLetterPower7 = 108, ftLetterPower8 = 109, ftLetterPower9 = 110, ftLetterPower10 = 111,
                ftWordLengthPower3 = 112, ftWordLengthPower4 = 113, ftWordLengthPower5 = 114, ftWordLengthPower6 = 115,
                ftWordLengthPower7 = 116, ftWordLengthPower8 = 117, ftWordLengthPower9 = 118, ftWordLengthPower10 = 119,
                ftWall = 120,
                ftPiece = 121};

enum Dimension {
    dmAbscissa  = 0, //x-axis
    dmOrdinate  = 1, //y-axis
    dmApplicate = 2  //z-axis
};

class board
{
public:
    board();

    void initialize(const QVariantList fieldTypeArray, const bool Is3D);
    void initialize(const board* aParentBoard, const int nMove = -1);
    FieldType getFieldtype(const int index);

    void setLetter(Letter &aLetter);
    Letter getLetter(const int index);//@1..n
    Letter getLetter(const Point3D aWhere); //@x,y,z
    Letter getLetter(const int col, const int row); //@ col/row at m_nActivePos, m_eActivDim
    void placeLetters(); //set state for all lsBoard to lsPlaced on NextPlayer
    void setJokerLetter(const int aLetterIndex, const QString aWhat);
    void removeLetter(const int aLetterIndex);
    int getBoardSize() { return m_nBoardSize; }
    int getFieldSize() { return m_nFieldSize; }
    int pointToWhere(const Point3D nPoint); //convert x,y,z coordinates into continuous index 0..m_nFieldSize
    int pointToPlane(const Point3D nPoint); //convert x,y,z coordinates into continuous index at the current plane 0..n_BoardSize
    Point3D whereToPoint(const int aWhere); //converts x,y,z coord into index
    Point3D pos3D(int nIndex2D); //converts x,y aka 2D index into true x,y,z point depending on active dimension/position
    int index2D(Point3D aPoint3D);
    bool is3D() { return m_bIs3D; }
    Dimension getActiveDimension() { return m_eActiveDimension; }
    void setActiveDimension(Dimension aDimension) { m_eActiveDimension = aDimension; }
    int getActivePosition() { return m_nActivePosition; } //2D plane in 3D; always zero in 2D games
    void setActivePosition(int aPosition) { m_nActivePosition = aPosition; }
    QString getWordsAt(const int index); //comma delimited list of words (abscissa, ordinate, applicate) at this position
    QString reversedString(QString str);
    void setBackwardWords(const bool aBackwardWords) { m_bBackwardWords = aBackwardWords; }
    // int getIndex(const int col, const int row);

private:
    QList<Letter> m_Letters; //initialized with EmptyLetter
    QList<FieldType> m_Fieldtypes;
    int m_nBoardSize; //one side, eg. 15 for classic 15x15
    int m_nFieldSize; //total size, ie. fieldTypeArray.length
    Dimension m_eActiveDimension;
    int m_nActivePosition;
    bool m_bIs3D;
    bool m_bBackwardWords = false;
};
