#include "gameplay.h"
#include "configpath.h"

#include <QMessageBox>
#include <QSettings>
#include <QQmlEngine> // localize()
#include <utility>

GamePlay::GamePlay(QQmlEngine *engine)
{
    m_pTranslator = new QTranslator(this);
    m_pEngine = engine;

    m_bIsRunning = false;

    m_pBoard = new board();
    m_pRackModel = new rackmodel(this);
    m_pBoardModel = new boardmodel(this, m_pBoard);
    m_pCubeModel = new cubemodel(this, m_pBoard);
    m_pMsgModel = new msgmodel(this);
    m_pGameCourseModel = new gamecoursemodel(this);
    QObject::connect(m_pGameCourseModel, SIGNAL(onSelectedMoveChanged(int)),
                     this, SLOT(doSelectedMoveChanged(int)));

    // download manager
    m_pDownloadManager = new DownloadManager(this);
    QObject::connect(m_pDownloadManager, SIGNAL(onFinished(DlType,QString)),
                     this, SLOT(doDownloadFinished(DlType,QString)));
    QObject::connect(m_pDownloadManager, SIGNAL(onMessage(QString)),
                     m_pMsgModel, SLOT(addMessage(QString)));
    QObject::connect(m_pDownloadManager, SIGNAL(onProgress(int)),
                     this, SLOT(setComputeProgress(int)));

    // dictionary
    m_pDictionary = new dictionary(this);
    m_pDicListModel = new dictionarymodel(this);
    QObject::connect(m_pDictionary, SIGNAL(onLoadingFinished(QString)),
                     this, SLOT(doDictionaryLoadingFinished(QString)));
    QObject::connect(m_pDicListModel, SIGNAL(onClearDictionary()),
                     m_pDictionary, SLOT(doClear()));
    QObject::connect(m_pDicListModel, SIGNAL(onMessage(QString)),
                     m_pMsgModel, SLOT(addMessage(QString)));
    QObject::connect(m_pDictionary, SIGNAL(onProgress(int)),
                     this, SLOT(setComputeProgress(int)));
    QObject::connect(m_pDictionary, SIGNAL(onDownload(QString)),
                     this, SLOT(download(QString)));
    m_pDicListModel->updateList(); //update after message is connected

    //localization
    m_pLocListModel = new locList(this);
    QObject::connect(m_pLocListModel, SIGNAL(onMessage(QString)),
                     m_pMsgModel, SLOT(addMessage(QString)));
    m_pLocListModel->updateList();

    //compute
    m_pComputeMove = new computemove(this);
    QObject::connect(m_pComputeMove, SIGNAL(onComputeProgress(int)),
                     this, SLOT(setComputeProgress(int)));
    QObject::connect(m_pComputeMove, SIGNAL(onComputeResults(int)),
                     this, SLOT(setComputeResults(int)));

    m_bIsConnected = false;
    m_PlayersTreeModel = new playersTree();
    m_RemoteGamesModel = new remoteGamesModel(this);

    if (m_pDownloadManager->lastChecked() > 7)
        checkForUpdates();

    QSettings settings(config::ini(), QSettings::IniFormat);
    QString locFile = settings.value("General/110n", "").toString();
    if (!locFile.isEmpty()) {
        QFileInfo finfo(config::file(locFile));
        if (finfo.exists()) //loading a l10n-file that has been deleted triggers a download confirmation, but shouldn't on startup
            localize(locFile);
    }

#ifdef Q_OS_ANDROID
    loadGame(config::file("lastgame.ssg"), true); //silent
#endif
}

void GamePlay::checkForUpdates()
{
    download("Binaries/raw/main/Scrabble3D.conf");
}

void GamePlay::localize(const QString fileName)
{
    QFileInfo finfo(config::file(fileName));
    if (finfo.exists()) {
        qApp->removeTranslator(m_pTranslator);
        if ( m_pTranslator->load(fileName, config::file("")) ) {
            qApp->installTranslator(m_pTranslator);
            m_pEngine->retranslate();
            m_pLocListModel->loadingFinished(fileName);

            QSettings settings(config::ini(), QSettings::IniFormat);
            settings.setValue("General/110n", fileName);
        } else
            addMessage(tr("Failed to load localization %1.").arg(fileName));
    } else {
        QMessageBox msgBox;
        msgBox.setWindowTitle("Scrabble3D");
        msgBox.setText( QObject::tr("Localization %1 is not locally available.").arg(fileName) );
        msgBox.setInformativeText( QObject::tr("Do you want to download it now?") );
        msgBox.setIcon(QMessageBox::Question);
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        if (msgBox.exec() == QMessageBox::Yes)
            download("Localizations/raw/main/" + fileName);
    };
}

//TODO: gameplay: better signal/slot when dic has been loaded
void GamePlay::doDictionaryLoadingFinished(QString aFileName)
{
    m_pDicListModel->doLoadingFinished(aFileName);
    emit loadingFinished(m_pDicListModel->indexOf(aFileName));
    emit wordCountChanged(); //update word search spinbox max
}

void GamePlay::doDownloadFinished(DlType fileType, QString fileName)
{
    switch (fileType) {
    case DlType::dmConfig: {
        m_pDicListModel->updateList();
        m_pLocListModel->updateList();

        QStringList canUpdate;

        QFile rFile(config::conf());
        if ( rFile.open(QIODevice::ReadOnly) ) {
            QXmlStreamReader xmlReader;
            xmlReader.setDevice(&rFile);
            while (!xmlReader.atEnd()) {
                xmlReader.readNext();
                if (xmlReader.isStartElement() &&
                    (xmlReader.name().toString() == "version"))
                {
                    // TODO: gameplay: make 'binaries' server a variable in *conf
                    QString sRemoteVersion = xmlReader.readElementText();
                    if ( version::fromString( version::current() ) <
                        version::fromString( sRemoteVersion ) ) {
                        m_pMsgModel->addMessage( tr("Application: %1 < %2").arg(
                            version::current(), sRemoteVersion));
                        // TODO: gameplay: make link interactive or auto update
                        if (!InstFileName.isEmpty()) {
                            m_pMsgModel->addMessage( tr("Please update from %1").arg(binaries) );
                        }
                    }
                }
            } //start
            rFile.close();
        }
        canUpdate << m_pLocListModel->canUpdate()
                  << m_pDicListModel->canUpdate();
        canUpdate.removeAll({}); //clear empty entries
        m_pDownloadManager->checkUpdates(canUpdate);
        break;
    }
    case DlType::dmDictionary: {
        m_pDicListModel->updateList();
        if (!fileName.isEmpty())
            loadDictionary(fileName, "");
        break;
    }
    case DlType::dmLocalization: {
        const QString activeLang = m_pLocListModel->currentLang();
        m_pLocListModel->updateList();
        if (!fileName.isEmpty() && !activeLang.isEmpty() && fileName.startsWith(activeLang))
            localize(fileName);
        break;
    }
    } //switch
    emit usedWordCountChanged();
}

void GamePlay::syncChallengeWord()
{
    if (!m_bIsConnected)
    {
        endChallenge();
        // ... (score modifications and messages)
        if (!doCheckWords(true))
        {
            rollbackLastMove();
            m_pGameCourseModel->addBonus(m_nCurrentPlayer, m_nWordCheckBonus, 0);
            const QString fmt1 = (m_nWordCheckBonus == 1)
                                 ? tr("%1 legitimately challenged the last move and receives a bonus of %2 point.")
                                 : tr("%1 legitimately challenged the last move and receives a bonus of %2 points.");
            m_pMsgModel->addMessage(fmt1.arg(m_lPlayerNames[m_nCurrentPlayer], QString::number(m_nWordCheckBonus)));
        } else
        {
            m_pGameCourseModel->addBonus(m_nCurrentPlayer, -m_nWordCheckPenalty, 0);
            const QString fmt2 = (m_nWordCheckPenalty == 1)
                                 ? tr("%1 illegitimately challenged the last move and receives a penalty of %2 point.")
                                 : tr("%1 illegitimately challenged the last move and receives a penalty of %2 points.");
            m_pMsgModel->addMessage(fmt2.arg(m_lPlayerNames[m_nCurrentPlayer], QString::number(m_nWordCheckPenalty)));
        }
        emit statInfoChanged();
        emit statTotalChanged();
    } else
        doNetworkSyncChallengeWord();
}

void GamePlay::startNewGame(QVariantMap gameConfig)
{
    doSelectedMoveChanged(-1);
    m_lPlayerNames.clear();
    emit numberOfPlayersChanged(); //refresh names in case the number is equal
    m_lPlayerNames = gameConfig["PlayerNames"].toStringList();
    const QString defaultNames[4] = {
        tr("1st Player"),
        tr("2nd Player"),
        tr("3rd Player"),
        tr("4th Player")
    };
    if (m_lPlayerNames.isEmpty()) {
        m_lPlayerNames.append(defaultNames[0]);
    } else {
        for (int i = 0; i < m_lPlayerNames.count(); ++i) {
            if (m_lPlayerNames[i].trimmed().isEmpty()) {
                m_lPlayerNames[i] = (i < 4) ? defaultNames[i] : tr("Player %1").arg(i + 1);
            }
        }
    }

    bool ok = false;
    m_nSeed = gameConfig["Seed"].toString().toLongLong(&ok);
    if (!ok || m_nSeed == -1)
        m_nSeed = static_cast<qint64>(time(0));
    emit seedChanged();

    if (gameConfig["RandomSequence"].toBool()) {
        std::mt19937_64 rng(static_cast<uint64_t>(m_nSeed));
        std::shuffle(m_lPlayerNames.begin(), m_lPlayerNames.end(), rng);
    }
    m_pMsgModel->playerNames(m_lPlayerNames); //to highlight player messages
    m_nPlayerCount = m_lPlayerNames.count();
    emit numberOfPlayersChanged();
    emit playerNamesChanged();

    m_pBoard->initialize(gameConfig["FieldTypeArray"].toList(), gameConfig["Is3D"].toBool());
    m_pBoardModel->reset();
    if ( gameConfig["Is3D"].toBool() ) m_pCubeModel->updateSquare();
    emit boardSizeChanged();
    emit is3DChanged();
    m_nCurrentPlayer = 0;
    m_pRackModel->initialize( m_nPlayerCount, gameConfig["RackSize"].toInt() );

    m_lBag.clear();
    m_lLetterSetOrder.clear();
    QString sChars;
    struct DistEntry {
        QString what;
        unsigned int value;
        int count;
    };
    QVector<DistEntry> mergedEntries;
    QVector<QPair<QString, unsigned int>> randomPool;

    QVariantList aLetterList = gameConfig["LetterList"].toList();
    for (int i = 0; i + 2 < aLetterList.count(); i += 3) {
        const QString what = aLetterList[i].toString().trimmed();
        if (what.isEmpty())
            continue;
        const unsigned int val = aLetterList[i + 1].toUInt();
        const int cnt = aLetterList[i + 2].toInt();

        randomPool.append({what, val});

        bool merged = false;
        for (DistEntry &entry : mergedEntries) {
            if (entry.what == what && entry.value == val) {
                entry.count += cnt;
                merged = true;
                break;
            }
        }
        if (!merged)
            mergedEntries.append({what, val, cnt});
    }

    for (const DistEntry &entry : std::as_const(mergedEntries)) {
        sChars += entry.what;
        buildLetterSetOrder(entry.what);
        Letter aLetter;
        aLetter.What = entry.what;
        aLetter.Value = entry.value;
        aLetter.State = LetterState::lsBag;
        for (int j = 0; j < entry.count; ++j)
            m_lBag.append(aLetter);
    }
    m_pDictionary->setLetterSet(sChars);

    m_nLetterSet = gameConfig.contains("cbLetterSet") ? gameConfig["cbLetterSet"].toInt() : -1;
    if (m_nLetterSet == -1) {
        QStringList listStr;
        for (const QVariant &v : std::as_const(aLetterList))
            listStr.append(v.toString());
        m_sLetterSetData = listStr.join(",");
    } else {
        m_sLetterSetData.clear();
    }

    // random letters weighted by how many times each (letter, value) row is defined
    const int nRandom = gameConfig["NumberOfRandoms"].toInt();
    if (nRandom > 0 && !randomPool.isEmpty()) {
        std::mt19937_64 randGen(static_cast<uint64_t>(m_nSeed));
        std::uniform_int_distribution<int> dist(0, randomPool.count() - 1);
        for (int i = 0; i < nRandom; i++) {
            const auto &picked = randomPool[dist(randGen)];
            Letter randomTile;
            randomTile.What = picked.first;
            randomTile.Value = picked.second;
            randomTile.IsRandom = true;
            randomTile.State = LetterState::lsBag;
            m_lBag.append(randomTile);
        }
    }

    const int nJoker = gameConfig["NumberOfJokers"].toInt();
    if (nJoker > 0) {
        for (int i = 0; i < nJoker; i++) {
            Letter aLetter;
            aLetter.IsJoker = true;
            aLetter.What = JokerChar;
            aLetter.Value = 0;
            aLetter.State = LetterState::lsBag;
            m_lBag.append(aLetter);
        }
    }

    m_nNumberOfRandoms = nRandom;
    m_nNumberOfJokers = nJoker;
    m_nReadingDirectionLTR = gameConfig.contains("ReadingDirectionLTR")
                             ? (gameConfig["ReadingDirectionLTR"].toBool() ? 1 : 0)
                             : -1;

//    std::random_device rd;
    std::mt19937_64 rng(static_cast<uint64_t>(m_nSeed));
    std::shuffle(m_lBag.begin(), m_lBag.end(), rng);

    for (uint nPlayerIndex = 0; nPlayerIndex < m_nPlayerCount; nPlayerIndex++) {
        for (int nRackIndex = 0; nRackIndex < m_pRackModel->rackSize(); nRackIndex++) {
            Letter aLetter = m_lBag[0];
            aLetter.State = LetterState::lsRack;
            aLetter.RackPos = nRackIndex;
            m_pRackModel->setLetter(aLetter, true, nPlayerIndex);
            m_lBag.removeAt(0);
        }
    }

    m_bCanJokerExchange = gameConfig["CanJokerExchange"].toBool();
    m_nGameEndBonus = gameConfig["GameEndBonus"].toInt();
    m_nNumberOfPasses = gameConfig["NumberOfPasses"].toInt() * m_nPlayerCount;
    m_nJokerPenalty = gameConfig["JokerPenalty"].toInt();
    m_bChangeIsPass = gameConfig["ChangeIsPass"].toBool();
    m_eTimeControlType = static_cast<TimeControlType>(gameConfig["TimeControlType"].toInt());
    m_nTimeControlValue = gameConfig["TimeControlValue"].toInt();
    m_nLimitedExchange = gameConfig["LimitedExchange"].toInt();
    const bool bCambioSecco = gameConfig["CambioSecco"].toBool();
    m_bCanCambioSecco.clear();
    for (uint nPlayerIndex = 0; nPlayerIndex < m_nPlayerCount; nPlayerIndex++)
        m_bCanCambioSecco.append( bCambioSecco );
    emit cambioSeccoChanged();
    m_bWhatif = gameConfig["Whatif"].toBool();
    m_bBackwardWords = gameConfig["BackwardWords"].toBool();
    m_pBoard->setBackwardWords(m_bBackwardWords); // Add setter to board
    m_pDictionary->setBackwardWords(m_bBackwardWords); // Add setter to dictionary
    m_bAdd = gameConfig["Add"].toBool();
    m_bSubtract = gameConfig["Subtract"].toBool();
    m_bTimeGameLost = gameConfig["TimeGameLost"].toBool();
    m_nTimePenaltyValue = gameConfig["TimePenaltyValue"].toInt();
    m_nTimePenaltyCount.clear();
    for (uint i = 0; i < m_nPlayerCount; i++)
        m_nTimePenaltyCount.append(!m_bTimeGameLost ? gameConfig["TimePenaltyCount"].toInt() : 0);
    m_nScrabbleBonus = gameConfig["ScrabbleBonus"].toInt();
    m_eWordCheckMode = static_cast<WordCheckMode>(gameConfig["WordCheckType"].toInt());
    m_nWordCheckPeriod = gameConfig["WordCheckPeriod"].toInt();
    m_nWordCheckPenalty = gameConfig["WordCheckPenalty"].toInt();
    m_nWordCheckBonus = gameConfig["WordCheckBonus"].toInt();
    m_bIsCLABBERS = gameConfig["IsCLABBERS"].toBool();
    m_bIsRunning = true;
    m_bIsAccepted = true;
    m_bIsInitialized = true;
    m_bIsFirstMove = true;
    m_nPasses = 0;
    m_nPerformance = gameConfig["slPerformance"].isNull() ? 0 : gameConfig["slPerformance"].toUInt() + 1;
    m_pMoves.clear();
    m_pMoves.append(sharedMove(new move(m_bIsFirstMove, m_pBoard, m_pDictionary, m_bBackwardWords)));
    m_nCurrentMove = 0;
    m_nCurrentPlayer = 0;

    if (m_bIsConnected)
        m_pRackModel->setLocalPlayer(m_lPlayerNames.indexOf(m_pNetwork->localPlayerName()));
    else
        m_pRackModel->setLocalPlayer(m_nCurrentPlayer);
    m_pRackModel->setActivePlayer(m_nCurrentPlayer);

    if (m_pBoard->is3D()) {
        setActiveDimension(dmAbscissa);
        setActivePosition(m_pBoard->getBoardSize() / 2);
    }

    m_pGameCourseModel->clear();
    m_pComputeMove->clear();
    doStartTimer();
    emit currentMoveChanged();
    emit currentPlayerChanged();
    emit placedValueChanged("0");
    emit isLocalPlayerChanged();
    emit isRunningChanged();
    emit isInitializedChanged();
    emit statInfoChanged();
    emit statTotalChanged();
    m_bIsComputing = false;
    emit isComputingChanged();

    if ( gameConfig["IsLoading"].toBool() )
        m_pMsgModel->addMessage( tr("New game has been started successfully :-).") );

    //compute and place if player is "Computer"
    if (m_lPlayerNames[m_nCurrentPlayer] == "Computer")
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents);
        doComputeMove();
    }
}

void GamePlay::nextPlayer(const bool bIsLoading, const bool bIsGameEnded)
{
    // stop the timer
    if (!bIsLoading && (m_nTimerID > -1)) {
        killTimer(m_nTimerID);
        m_nTimerID = -1;
    }

    //check word(s)
    if ((!bIsLoading) && //no check necessary when called from loadGame()
        (!m_bIsConnected) && //word check has been done before in network mode
        (!m_pMoves.last()->PlacedWord.isEmpty()))
    {
        if (m_eWordCheckMode != wcChallenge)
        {
            if (!doCheckWords())
            {
                if (m_eWordCheckMode == wcPoll || IsTimePerMoveOver())
                    GamePlay::resetPieces();
                else
                {
                    // restart the timer
                    if ((m_eTimeControlType != tcNoLimit) && (m_nMoveTime < m_nTimeLeft))
                        m_nTimerID = startTimer(1000);
                    return;
                }
            }
        } else
        {
            m_bIsChallenge = true;
            emit isChallengeChanged();
            QTimer::singleShot(m_nWordCheckPeriod * 1000, this, SLOT(endChallenge()));
        }
    }

    QString aPlacedWord = getValidWords(m_pMoves.last()->PlacedWord);
    QString aConnectedWords = getValidWords(m_pMoves.last()->ConnectedWords);

    //result message
    if ((!bIsLoading) && (!m_pMoves.last()->PlacedWord.isEmpty())) {
        //: <Player 1> places <Foo> <<and>> <Far, Faz> and receives 42 points. ("and" is only added if the connected words = %2 are not empty)
        // Example in nextPlayer():
        const QString fmt3 = (m_pMoves.last()->Value() == 1)
                             ? tr("%1 places %2%3 and receives %4 point.")
                             : tr("%1 places %2%3 and receives %4 points.");
        m_pMsgModel->addMessage(fmt3.arg(m_lPlayerNames[m_nCurrentPlayer]
                                   , replaceAllLetters(aPlacedWord)
                                   , aConnectedWords.isEmpty() ? "" : tr(" and") + " " + replaceAllLetters(aConnectedWords)
                                   , QString::fromStdString((m_pMoves.last()->Value()).get_str()))
                                   , static_cast<int>(m_nCurrentPlayer)); // <-- pass int index instead of QString name
    }

    // increase number of passes
    const int nExchange = m_pRackModel->exchangeNumber();
    bool isPass = m_pMoves.last()->PlacedWord.isEmpty();
    if ((nExchange > 0) && !m_bChangeIsPass)
        isPass = false;
    if (isPass) {
        m_nPasses++;
        if (!bIsLoading) {
            if (nExchange == 0)
                resetPieces();
            emit placedValueChanged("0");
            m_pMsgModel->addMessage(tr("%1 passes the move.").arg(
                                        m_lPlayerNames[m_nCurrentPlayer]),
                                        static_cast<int>(m_nCurrentPlayer)); // <-- pass int index instead of QString name
        }
    }
    else
        m_nPasses = 0;

    // exchange message
    /* const QString numerals[] = { tr("one"), tr("two"), tr("three"), tr("four"),
                                    tr("five"), tr("six"), tr("seven"), tr("eight"),
                                    tr("nine"), tr("ten"), tr("eleven"), tr("twelve"),
                                    tr("thirteen"), tr("fourteen"), tr("fifteen"), tr("sixteen"),
                                    tr("seventeen"), tr("eighteen"), tr("nineteen"), tr("twenty") };

    if (nExchange > 0) {
        emit placedValueChanged("0");
        m_pMsgModel->addMessage(tr("%1 exchanges %n piece(s).", "%1 = player name", nExchange)
                                    .arg(m_lPlayerNames[m_nCurrentPlayer]),
                                         static_cast<int>(m_nCurrentPlayer)); // <-- pass int index instead of QString name
    } */

    if (nExchange > 0) {
        emit placedValueChanged("0");
        m_pMsgModel->addMessage((nExchange == 1 ? tr("%1 exchanges %2 piece.", "%1 = player name, %2 = count")
                                 : tr("%1 exchanges %2 pieces.", "%1 = player name, %2 = count"))
                                       .arg(m_lPlayerNames[m_nCurrentPlayer])
                                       .arg(nExchange),
                                            static_cast<int>(m_nCurrentPlayer)); // <-- pass int index instead of QString name
    }

    //lMoves is zero before first move
    if (m_pMoves.last()->Value() > 0)
        m_bIsFirstMove = false;

    //update game course
    m_pGameCourseModel->addMove(replaceAllLetters(aPlacedWord),
                                replaceAllLetters(aConnectedWords),
                                m_nCurrentPlayer,
                                m_pMoves.last()->Value(),
                                m_nComputeResults > 0 ? m_pComputeMove->result(0)->Value() : 0,
                                m_pMoves.last()->isScrabble(),
                                m_nMoveTime,
                                m_pRackModel->getInitialRack());

    //check game end
    if (bIsGameEnded || // allow doGameEnd() on the final move when loading a finished game
         (!bIsLoading && //when loading bIsRunning is saved and restored
        ((m_pRackModel->isRackEmpty() && //all letters placed and...
          (m_lBag.count()==0)) || //... no letter left in bag or...
         (m_nPasses == m_nNumberOfPasses)))) //max numbers of passes reached
    {
        doGameEnd(); //game end is not done in nextplayer when loading but m_bIsRunning needs to be true
    }

    //updates the UI
    m_pBoard->placeLetters();
    m_pBoardModel->updateAllSquares();

    if (!m_bIsRunning) //game has ended
        return;

    //new pieces for the placed or marked to exchange
    doUpdateRack();

    //new empty move
    m_pMoves.append( sharedMove(new move(m_bIsFirstMove, m_pBoard, m_pDictionary, m_bBackwardWords)) );

    //increase currentmove and currentplayer
    m_nCurrentMove++;
    m_nCurrentPlayer = m_nCurrentMove % m_nPlayerCount;
    if (!bIsLoading) {
        if (m_bIsConnected)
            m_pRackModel->setLocalPlayer(m_lPlayerNames.indexOf(m_pNetwork->localPlayerName()));
        else
            m_pRackModel->setLocalPlayer(m_nCurrentPlayer);
        m_pRackModel->setActivePlayer(m_nCurrentPlayer);
        emit currentPlayerChanged();
        emit isLocalPlayerChanged();
    }
    emit currentMoveChanged();

    if (m_lBag.count() < m_pRackModel->rackSize())
        for (int idx = 0; idx < m_bCanCambioSecco.count(); ++idx)
            m_bCanCambioSecco[idx] = false;
    emit cambioSeccoChanged();

    //start the timer
    doStartTimer(!bIsLoading);
    emit statInfoChanged();
    emit statTotalChanged();

    if ( m_bIsConnected && // only in network mode
        (m_eWordCheckMode == wcChallenge) && // if wordcheck mode is active
        !m_bIsFirstMove && // not in case of the first move
        m_pMoves.count() >= 2 &&
        !m_pMoves[m_pMoves.count()-2]->PlacedWord.isEmpty() ) // if the last move was not a pass
    {
        m_bIsChallenge = true;
        emit isChallengeChanged();
        QTimer::singleShot(m_nWordCheckPeriod * 1000, this, SLOT(endChallenge()));
    }

    if (bIsLoading)
        return; //do not update the board when loading a game

    //allow next player action
    m_bIsAccepted = true;

    if (m_bIsRunning)
    {
        m_pMsgModel->addMessage(tr("It's %1's turn.").arg(
                                m_lPlayerNames[m_nCurrentPlayer]),
                                static_cast<int>(m_nCurrentPlayer)); // <-- pass int index instead of QString name
    }

    emit isAcceptedChanged();
    emit lastErrorChanged();

#ifdef Q_OS_ANDROID //store moves on Android to load when coming back from sleep
    if (!m_bIsConnected)
        saveGame(config::file("lastgame.ssg"), true); //silent
#endif

    //clear computemove
    m_pComputeMove->clear();

    //compute and place if player is "Computer"
    if (m_lPlayerNames[m_nCurrentPlayer] == "Computer")
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents);
        doComputeMove();
    }
}

void GamePlay::doGameEnd()
{
    // if all pieces are placed, ie. not ending by passes, the end game bonus is
    // given to the player who ended the game; which is last()-1 here
    // first call of setGameEndBonus() will also find the winner, after adding the game end bonus
    if (m_nPasses < m_nNumberOfPasses && m_nGameEndBonus > 0) {
        m_pGameCourseModel->addBonus(m_nCurrentPlayer, m_nGameEndBonus, 0);
        const QString fmt4 = (m_nGameEndBonus == 1)
                             ? tr("%1 has ended the game and receives a bonus of %2 point.")
                             : tr("%1 has ended the game and receives a bonus of %2 points.");
        m_pMsgModel->addMessage(fmt4.arg(m_lPlayerNames[m_nCurrentPlayer], m_nGameEndBonus));
    } else
        m_pMsgModel->addMessage(tr("%1 has ended the game.")
                                    .arg(m_lPlayerNames[m_nCurrentPlayer]));

    int nAdd = 0;
    int nSubtract;
    Letter aLetter;
    for (uint nPlayer = 0; nPlayer < m_nPlayerCount; nPlayer++) {
        nSubtract = 0;
        for (int nRackPos = 0; nRackPos < m_pRackModel->rackSize(); nRackPos++) {
            aLetter = m_pRackModel->getLetter(nRackPos, nPlayer);
            nSubtract += aLetter.Value;
            nAdd += aLetter.Value;
            if (aLetter.IsJoker)
                nSubtract += m_nJokerPenalty;
        }
        if (m_bSubtract && nSubtract > 0) {
            m_pGameCourseModel->addBonus(nPlayer, -nSubtract, (m_nCurrentPlayer - nPlayer + m_nPlayerCount) % m_nPlayerCount);
            mpz_class aTotal = m_pGameCourseModel->getScore(nPlayer) + nSubtract;
            const QString fmt5 = (nSubtract == 1)
                                 ? tr("%1: %2 minus %3 point.")
                                 : tr("%1: %2 minus %3 points.");
            m_pMsgModel->addMessage(fmt5.arg(m_lPlayerNames[nPlayer],
                                       QString::fromStdString(aTotal.get_str()),
                                       QString::number(nSubtract)));
        }
    }

    if (m_bAdd && m_nPasses < m_nNumberOfPasses) {
        m_pGameCourseModel->addBonus(m_nCurrentPlayer, nAdd, 0);
        mpz_class aTotal = m_pGameCourseModel->getScore(m_nCurrentPlayer) - nAdd;
        const QString fmt6 = (nAdd == 1)
                             ? tr("%1: %2 plus %3 point.")
                             : tr("%1: %2 plus %3 points.");
        m_pMsgModel->addMessage(fmt6.arg(m_lPlayerNames[m_nCurrentPlayer],
                                   QString::fromStdString(aTotal.get_str()),
                                   QString::number(nAdd)));
    }

    /* for (uint nPlayer = 0; nPlayer < m_nPlayerCount; nPlayer++) {
        if ((m_eTimeControlType == tcPerGame) && //time control per game
            (m_pGameCourseModel->timeTotalPerPlayer(nPlayer) >= int(m_nTimeControlValue)) &&
            (m_bTimeGameLost))
            m_pGameCourseModel->zerototal(nPlayer);
    } */

    QList<int> nWinner;
    m_pGameCourseModel->getWinner(nWinner, m_nPlayerCount);
    QString sWinner;
    if (nWinner.count() > 1) {
        QStringList winners;
        for (int idx : std::as_const(nWinner))
            winners.append(m_lPlayerNames[idx]);
        const QString last = winners.takeLast();
        sWinner = tr("Draw between %1 and %2").arg(winners.join(", "), last);
    }
    else if (nWinner.count() > 0) //all player score 0 or below
        sWinner = tr("%1 wins the game.").arg(m_lPlayerNames[nWinner[0]]);

    if (!sWinner.isEmpty())
        m_pMsgModel->addMessage(sWinner);

    //network
    if (m_bIsConnected) {
        QStringList aData;
        mpz_class nScore;
        aData.append("NumberOfPlayers=" + QString::number(m_nPlayerCount));
        for (uint i=0; i<m_nPlayerCount; i++) {
            aData.append("Player"+QString::number(i)+"Name="+m_lPlayerNames[i]);
            nScore = m_pGameCourseModel->getScore(i);
            aData.append("Player"+QString::number(i)+"Value="+QString::fromStdString(nScore.get_str()));
            if (m_lPlayerNames[i] == m_pNetwork->localPlayerName())
                aData.append("MyResult="+QString::fromStdString(nScore.get_str()));
        }
        emit onSend(network::nwGameResult, "group", aData.join("\a"));
    }

    m_bIsRunning = false;
    emit statInfoChanged();
    emit statTotalChanged();
    emit isRunningChanged();
}

// called from nextPlayer() and cambioSecco()
void GamePlay::doUpdateRack()
{
    // Pass 1: Return all marked-for-exchange tiles into random positions in the bag first
    for (int i = 0; i < m_pRackModel->rackSize(); i++) {
        Letter rackLetter = m_pRackModel->getLetter(i);
        if (!rackLetter.IsEmpty() && rackLetter.IsExchange) {
            rackLetter.State = LetterState::lsBag;
            rackLetter.RackPos = 0;
            rackLetter.IsExchange = false;
            const int insertPos = QRandomGenerator::global()->bounded(m_lBag.count() + 1);
            m_lBag.insert(insertPos, rackLetter);
            m_pRackModel->placeLetter(i, false); // set empty
        }
    }

    // Pass 2: Draw new tiles from the bag for all empty rack slots
    for (int i = 0; i < m_pRackModel->rackSize(); i++) {
        Letter rackLetter = m_pRackModel->getLetter(i);
        if (rackLetter.IsEmpty() && !m_lBag.isEmpty()) {
            Letter aLetter = m_lBag[0];
            aLetter.State = LetterState::lsRack;
            aLetter.RackPos = i;
            m_pRackModel->setLetter(aLetter);
            m_lBag.removeAt(0);
        }
    }
}

bool GamePlay::doCheckWords(const bool bPrevious)
{
    if (bPrevious && m_pMoves.count() < 2) return true;

    const QString placed = bPrevious ? m_pMoves[m_pMoves.count()-2]->PlacedWord
                                     : m_pMoves.last()->PlacedWord;
    const QString connected = bPrevious ? m_pMoves[m_pMoves.count()-2]->ConnectedWords
                                        : m_pMoves.last()->ConnectedWords;

    QStringList unknownWords = m_pDictionary->checkWords(placed, connected);
    if (!unknownWords.isEmpty())
    {
        QStringList filteredWords;
        for (const QString &item : std::as_const(unknownWords)) {
            QString mirror = item;
            std::reverse(mirror.begin(), mirror.end());
            if (!m_bBackwardWords || !filteredWords.contains(mirror))
                filteredWords.append(item);
        }

        QMessageBox msgBox;
        msgBox.setWindowTitle("Scrabble3D");
        QString aInvalid = replaceAllLetters(filteredWords.join(","));
        QString aInvalidWords = replaceAllLetters(unknownWords.join(","));
        const int wordCount = filteredWords.count();
        // const QString unknownHeader = tr("%n unknown word(s):", "", wordCount);
        const QString unknownHeader = (wordCount == 1)
                                      ? tr("Unknown word:")
                                      : tr("Unknown words:");

        if (m_bBackwardWords) {
            QStringList reversedWords;
            reversedWords.reserve(filteredWords.size());

            std::transform(filteredWords.cbegin(), filteredWords.cend(), std::back_inserter(reversedWords),
                           [](QString str) {
                               std::reverse(str.begin(), str.end());
                               return str;
                           });

            // const QString reversedHeader = tr("%n reversed word(s):", "", wordCount);
            const QString reversedHeader = (wordCount == 1)
                                           ? tr("Reversed word:")
                                           : tr("Reversed words:");

            msgBox.setText(QString("%1\n%2").arg(unknownHeader, aInvalid));
            msgBox.setInformativeText(QString("%1\n%2").arg(reversedHeader, replaceAllLetters(reversedWords.join(","))));
        }
        else {
            // msgBox.setText(QString("%1\n%2").arg(unknownHeader, aInvalid));
            // msgBox.setInformativeText(tr("Do you want to accept anyway?"));
            msgBox.setText(unknownHeader);
            msgBox.setInformativeText(aInvalid);
        }

        msgBox.setIcon(QMessageBox::Warning);
        // msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        // if (msgBox.exec() == QMessageBox::No)
        msgBox.setStandardButtons(QMessageBox::Ok);
        msgBox.exec();
        if (unknownWords.count() == 1) {
            m_pMsgModel->addMessage(tr("The word %1 is not known.")
                                        .arg(aInvalidWords));
        } else {
            m_pMsgModel->addMessage(tr("The words %1 are unknown.")
                                        .arg(aInvalidWords));
        }
        return false;
    }
    return true;
}

void GamePlay::doStartTimer(const bool doRun)
{
    m_nMoveTime = 0;
    if (m_eTimeControlType == tcNoLimit)
        m_nTimeLeft = 0;
    else if (m_eTimeControlType == tcPerMove)
        m_nTimeLeft = m_nTimeControlValue;
    else if (m_eTimeControlType == tcPerGame)
        m_nTimeLeft = m_nTimeControlValue - m_pGameCourseModel->timeTotalPerPlayer(m_nCurrentPlayer);

    if (doRun) { //do not run when loading
        if ((m_eTimeControlType != tcNoLimit) && (m_nTimeLeft == 0))
            nextPlayer();
        else
            m_nTimerID = startTimer(1000);
    }
}

bool GamePlay::canDrop(const unsigned int boardIndex)
{
    if (!m_bIsRunning || m_bIsHistory || m_bIsComputing || !getIsLocalPlayer())
        return false;
    int z = m_pBoard->pointToWhere( m_pBoard->pos3D(boardIndex) );
    return (m_pBoard->getLetter(z).State == LetterState::lsEmpty && m_pBoard->getFieldtype(z) != ftWall);
}

bool GamePlay::canDrag()
{
    if (!m_bIsRunning || m_bIsHistory || m_bIsComputing || !getIsLocalPlayer())
        return false;

    for (int i=0; i<m_pRackModel->rackSize(); i++)
        if (m_pRackModel->getLetter(i).IsExchange) {
            m_pMoves.last()->setLastError(tr("No placing possible after tiles have been marked for exchange."));
            emit lastErrorChanged();
            return false;
        }

    return true;
}

void GamePlay::exchangeLetter(const unsigned int rackIndex)
{
    // bag needs to have at least m_nLimitedExchange tiles (and > 0 tiles to draw from)
    if (m_lBag.count() < static_cast<int>(m_nLimitedExchange)) {
        m_pMoves.last()->setLastError(tr("Not enough tiles left."));
        emit lastErrorChanged();
        return;
    }

    // no letter must have been placed
    const Letter aLetter = m_pRackModel->getLetter(rackIndex);
    if (!aLetter.IsExchange) {
        for (int i = 0; i < m_pRackModel->rackSize(); i++) {
            if (m_pRackModel->getLetter(i).IsEmpty()) {
                m_pMoves.last()->setLastError(tr("No tile exchange possible after placing."));
                emit lastErrorChanged();
                return;
            }
        }
    }

    // do toggle
    m_pRackModel->toggleExchangeFlag(rackIndex);
}

void GamePlay::resetPieces()
{
    if (!m_bIsHistory && m_bIsRunning)
        m_pMoves.last()->clear();
    Letter aLetter;
    for (int i=0; i<m_pBoard->getFieldSize(); i++)
    {
        aLetter = m_pBoard->getLetter(i);
        if (aLetter.State == LetterState::lsBoard)
            removeLetter(aLetter);
    }
}

void GamePlay::rollbackLastMove()
{
    if (m_pMoves.count() < 2 || m_nCurrentMove < 1) return;

    const int nLastPlayer = (m_nCurrentMove - 1) % m_nPlayerCount;
    m_pMoves[m_pMoves.count() - 2]->clear();
    m_pGameCourseModel->clearLastMove();

    Letter boardLetter;
    Letter rackLetter;
    for (int i=0; i<m_pBoard->getFieldSize(); i++) {
        boardLetter = m_pBoard->getLetter(i);
        if ((boardLetter.State == LetterState::lsPlaced) &&
            (static_cast<int>(boardLetter.When) == m_nCurrentMove-1)) {
            int aWhere = boardLetter.Where;
            Point3D aPoint = boardLetter.Point;

            boardLetter.State = LetterState::lsRack;
            boardLetter.When = 0;
            boardLetter.Who = 0;
            boardLetter.Where = 0;
            if (boardLetter.IsJoker) boardLetter.What = JokerChar;
            boardLetter.Point = Point3D(0,0,0);

            rackLetter = m_pRackModel->getLetter(boardLetter.RackPos, nLastPlayer);
            rackLetter.State = LetterState::lsBag;
            rackLetter.RackPos = 0;
            m_lBag.insert(0, rackLetter);

            m_pRackModel->setLetter(boardLetter, false, nLastPlayer);

            m_pBoard->removeLetter(aWhere);
            m_pBoardModel->updateSquare(aPoint);
            if (m_pBoard->is3D()) cubeModel()->updateSquare(aPoint);//aIndex);

            //TODO: gameplay: rollbackLastMove() fails with multiple start fields
            if (m_pBoard->getFieldtype(i) == FieldType::ftStart) { // make current move the first
                m_pMoves.last()->setFirstMove(true);
                m_bIsFirstMove = true;
            }
        }
    }
    emit statInfoChanged();
    emit statTotalChanged();
}

void GamePlay::timerEvent(QTimerEvent *event)
{
    if ((m_eTimeControlType == tcPerGame) && //time control per game
        (m_nMoveTime >= m_nTimeLeft) &&      //no time left
        (m_nCurrentPlayer >= 0 && m_nCurrentPlayer < m_nTimePenaltyCount.count()) &&
        (m_nTimePenaltyCount[m_nCurrentPlayer] > 0) && //buying time is possible
        (m_pGameCourseModel->getScore(m_nCurrentPlayer) > int(m_nTimePenaltyValue))) { //player has enough points to buy time

        m_nMoveTime -= 60; //deduct 60s from current move time
        m_nTimePenaltyCount[m_nCurrentPlayer]--; //decrease number of possible additions
        m_pGameCourseModel->addBonus(m_nCurrentPlayer, -m_nTimePenaltyValue, 0); //add penalty
        const QString fmt7 = (m_nTimePenaltyValue == 1)
                             ? tr("Player %1 run out of time and one minute was added at a penalty of %2 point (%3 remaining).")
                             : tr("Player %1 run out of time and one minute was added at a penalty of %2 points (%3 remaining).");
        m_pMsgModel->addMessage(fmt7.arg(m_lPlayerNames.at(m_nCurrentPlayer),
                                   QString::number(m_nTimePenaltyValue),
                                   QString::number(m_nTimePenaltyCount[m_nCurrentPlayer])));
        if (m_nStatInfoType == 1)
            emit statInfoChanged();
        emit statTotalChanged();
    }

    if ( m_pRackModel->isLocalIsActive() && IsTimePerMoveOver() )
        nextPlayer();

    // in network games with word check mode takeback a player may show the
    // confirmation dialog which halts the timer for this player;
    // if the time is over it makes no sense to further increase the ticks
    if (!IsTimePerMoveOver())
        m_nMoveTime++;

    if (m_nStatInfoType == 2)
        emit statInfoChanged();

    Q_UNUSED(event);
}

//called directly or via syncCambioSecco() => onCambioSecco() in network mode
void GamePlay::doCambioSecco()
{
    m_pMsgModel->addMessage(tr("%1 uses the Cambio Secco to exchange all letters.").arg(
                                m_lPlayerNames[m_nCurrentPlayer]),
                                static_cast<int>(m_nCurrentPlayer)); // <-- pass int index instead of QString name

    resetPieces(); //remove if pieces are on the board
    m_pComputeMove->clear(); //reset computed moves
    for (int i = 0; i < m_pRackModel->rackSize(); i++)
        m_pRackModel->toggleExchangeFlag(i);
    doUpdateRack();
    m_pRackModel->setInitialRack(); //update rack for game history; done in first place with setActivePlayer()

    if (m_nCurrentPlayer >= 0 && m_nCurrentPlayer < m_bCanCambioSecco.count())
        m_bCanCambioSecco[m_nCurrentPlayer] = false;
    emit cambioSeccoChanged();
}

QString GamePlay::getStatInfoType(const int aType)
{
    switch (aType) {
    case 0:
        return QString::number(m_lBag.count());
    case 1: {
        QString aResult;
        for (uint i = 0; i < m_nPlayerCount; i++)
            aResult += QString::fromStdString((m_pGameCourseModel->getScore(i)).get_str()) + ",\n";
        aResult.chop(2);
        return aResult;
    }
    case 2: {
        int totalSeconds = 0;

        if (m_bIsRunning) {
            if (m_eTimeControlType == tcNoLimit)
                totalSeconds = m_nMoveTime;
            else
                totalSeconds = m_nTimeLeft - m_nMoveTime; // Allows negative time
        }

        QString sign = (totalSeconds < 0) ? "-" : "";
        int absSeconds = qAbs(totalSeconds);

        int hours = absSeconds / 3600;
        int minutes = (absSeconds % 3600) / 60;
        int seconds = absSeconds % 60;

        return QString("%1%2:%3:%4")
            .arg(sign)
            .arg(hours, 2, 10, QChar('0'))
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }
    default:
        return "";
    } //switch
}

QString GamePlay::getAllStat()
{
    QString sResult = tr("Letter:") + " " + getStatInfoType(0) + "\n";
    sResult += tr("Game score:") + "\n" + getStatInfoType(1) + "\n";
    if (m_eTimeControlType == tcNoLimit)
        sResult += tr("Time spent:" );
    else
        sResult += tr("Time left:" );
    sResult += " " + getStatInfoType(2);

    return sResult;
}

void GamePlay::dropLetter(const uint rackIndex, const uint boardIndex)
{
    Letter aLetter = m_pRackModel->getLetter(rackIndex);
    aLetter.RackPos = rackIndex;
    aLetter.State = LetterState::lsBoard;
    aLetter.When = m_bIsHistory ? m_nMoveHistory : m_nCurrentMove;
    aLetter.Who = m_nCurrentPlayer;
    aLetter.Point = m_pBoard->pos3D(boardIndex);
    aLetter.Where = m_pBoard->pointToWhere(aLetter.Point);
    m_pBoard->setLetter(aLetter);
    m_pBoardModel->updateSquare(aLetter.Point);
    if (m_pBoard->is3D()) cubeModel()->updateSquare(aLetter.Point);
    m_pRackModel->placeLetter(rackIndex);

    if (!m_bIsHistory) {
        m_bIsAccepted = m_pMoves.last()->addLetter(aLetter);
        if (m_bIsAccepted) //TODO: gameplay: history bonus not done correctly due to last()
        {
            if (m_pRackModel->rackSize() == m_pMoves.last()->letterCount())
                m_pMoves.last()->setBonus( m_nScrabbleBonus, true );
        }
    }

    emit placedValueChanged(QString::fromStdString((m_pMoves.last()->Value()).get_str()));
    emit isAcceptedChanged();
    emit lastErrorChanged();
}

void GamePlay::dropLetterRack(const uint fromIndex, const uint toIndex)
{
    m_pRackModel->move(fromIndex, toIndex);
}

void GamePlay::jokerLetter(const uint boardIndex, const QString aWhat)
{
    int z = m_pBoard->pointToWhere( m_pBoard->pos3D(boardIndex) );
    m_pBoard->setJokerLetter(z, aWhat);
    if (!m_bIsHistory) {
        m_pMoves.last()->setJokerLetter(z, aWhat);
        m_bIsAccepted = m_pMoves.last()->checkMove(); // re-check to update placed word & score
        if (m_bIsAccepted && (m_pRackModel->rackSize() == m_pMoves.last()->letterCount()))
            m_pMoves.last()->setBonus(m_nScrabbleBonus, true);
    }
    Letter aLetter = m_pBoard->getLetter(z);
    m_pBoardModel->updateSquare(aLetter.Point);
    if (m_pBoard->is3D())
        cubeModel()->updateSquare(aLetter.Point);

    emit placedValueChanged(QString::fromStdString((m_pMoves.last()->Value()).get_str()));
    emit isAcceptedChanged();
    emit lastErrorChanged();
}

int GamePlay::removeLetter(const uint boardIndex)
{
    int z = m_pBoard->pointToWhere( m_pBoard->pos3D(boardIndex) );
    Letter aLetter = m_pBoard->getLetter(z);
    removeLetter(aLetter);
    return aLetter.RackPos;
}

int GamePlay::removeLetter(Letter aLetter)
{
    Point3D aPoint = aLetter.Point;
    int z = aLetter.Where;
    if (aLetter.State == LetterState::lsBoard) {
        aLetter.State = LetterState::lsRack;
        aLetter.When = 0;
        aLetter.Who = 0;
        aLetter.Where = 0;
        if (aLetter.IsJoker) aLetter.What = JokerChar;
        aLetter.Point = Point3D(0,0,0);

        // If the original RackPos is already occupied (e.g., player shuffled rack), use the first empty slot
        if (aLetter.RackPos >= static_cast<unsigned int>(m_pRackModel->rackSize())
            || m_pRackModel->getLetter(aLetter.RackPos).State == LetterState::lsRack) {
            for (int s = 0; s < m_pRackModel->rackSize(); ++s) {
                if (m_pRackModel->getLetter(s).State != LetterState::lsRack) {
                    aLetter.RackPos = s;
                    break;
                }
            }
        }

        m_pBoard->removeLetter(z);
        m_pBoardModel->updateSquare(aPoint);
        if (m_pBoard->is3D()) cubeModel()->updateSquare(aPoint); // aIndex);
        m_pRackModel->setLetter(aLetter);

        if (!m_bIsHistory && m_bIsRunning)
            m_bIsAccepted = m_pMoves.last()->deleteLetter(z); // deleteLetter() clears the bonus too

        emit placedValueChanged(QString::fromStdString((m_pMoves.last()->Value()).get_str()));
        emit isAcceptedChanged();
        emit lastErrorChanged();
    }
    return aLetter.RackPos;
}

void GamePlay::setActiveDimension(const unsigned int aDimension)
{
    Dimension aDim;
    if (aDimension<3)
       aDim = static_cast<Dimension>(aDimension);
    else
       aDim = dmAbscissa;

    if (aDim != m_pBoard->getActiveDimension())
    {
        m_pBoard->setActiveDimension(aDim);
        m_pBoardModel->updateAllSquares();
        emit activeDimensionChanged();
    }
}

unsigned int GamePlay::getActiveDimension()
{
    return static_cast<int>(m_pBoard->getActiveDimension());
}

void GamePlay::setActivePosition(const int aPosition, const bool bSilent)
{
    if ( m_pBoard->is3D() &&
         (aPosition < m_pBoard->getBoardSize()) && (aPosition>=0) &&
         (aPosition != getActivePosition())
       )
    {
        m_pBoard->setActivePosition(aPosition);
        if (bSilent) return;
        m_pBoardModel->updateAllSquares();
        emit activePositionChanged();
    }
}

int GamePlay::getActivePosition()
{
    return m_pBoard->getActivePosition();
}

QString GamePlay::getMeaningAt(const int index)
{
    QString sWords = m_pBoard->getWordsAt(index);

    /* bool bDoShow = true;

    if (!m_bIsHistory && m_bIsRunning) //local player is on move
    {
        for (int i = 0; i < m_pRackModel->rackSize(); i++)
            if (m_pRackModel->getLetter(i).IsEmpty())
                bDoShow = false;
    }
    if (bDoShow)
    { */
    sWords = m_pDictionary->getMeanings(sWords);
    /* sWords = replaceAllLetters(sWords);
    } */
    return sWords;
}

void GamePlay::doSelectedMoveChanged(int move)
{
    if (move == -1 && !m_bIsHistory && m_pTempBoard == nullptr)
        return;

    m_nMoveHistory = move;
    QList<Letter> aLetters;

    if (m_nMoveHistory == -1) {
        m_bIsHistory = false; emit isHistoryChanged();
        // restore board
        if (m_pTempBoard != nullptr)
            m_pBoard->initialize(m_pTempBoard);
        delete m_pTempBoard;
        m_pTempBoard = nullptr;
        // restore rack
        if ( !m_pTempLetters.isEmpty() ) {
            aLetters = m_pTempLetters;
            m_pTempLetters.clear();
        }
        m_nCurrentPlayer = m_nCurrentMove % m_nPlayerCount;
        // reset move flags and 3d position
        if ( m_pMoves.count() > 0 ) {
            m_bIsFirstMove = m_pMoves.last()->isFirstMove();
            if (m_pBoard->is3D()) {
                setActivePosition(m_pMoves.last()->activePosition());
                emit activePositionChanged();
                setActiveDimension(m_pMoves.last()->activeDimension()); // move's dimension is also used for position at col/row
                emit activeDimensionChanged();
            }
        }
    } else {
        // store live board and rack BEFORE resetPieces() clears unconfirmed current-turn tiles
        if (m_pTempBoard == nullptr) {
            // store board and rack
            m_pTempBoard = new board();
            m_pTempBoard->initialize(m_pBoard);
            m_pTempLetters.clear();
            for (int i=0; i<m_pRackModel->rackSize(); i++)
                m_pTempLetters.append( m_pRackModel->getLetter(i) );
        }
        // clear current turn's unconfirmed pieces for history view
        if (!m_bIsHistory && m_bIsRunning) // clear last() move
            resetPieces(); // clear unconfirmed live move only if game is still running
        m_bIsHistory = true; emit isHistoryChanged();
        // setup board and rack resp. selected move
        m_pBoard->initialize(m_pTempBoard, m_nMoveHistory-1);
        aLetters = m_pGameCourseModel->getRack(m_nMoveHistory-1);

        // Align aLetters slots with each played tile's saved RackPos (handles legacy saves where rack order differed)
        if (!aLetters.isEmpty()) {
            for (int i = 0; i < m_pMoves[m_nMoveHistory - 1]->letterCount(); i++) {
                const Letter mvLetter = m_pMoves[m_nMoveHistory - 1]->getLetter(i);
                const QString targetChar = mvLetter.IsJoker ? JokerChar : mvLetter.What;
                const int targetPos = static_cast<int>(mvLetter.RackPos);
                if (targetPos >= 0 && targetPos < aLetters.count()
                    && (aLetters[targetPos].IsEmpty()
                        || aLetters[targetPos].What != targetChar
                        || aLetters[targetPos].IsJoker != mvLetter.IsJoker)) {
                    for (int s = 0; s < aLetters.count(); ++s) {
                        if (!aLetters[s].IsEmpty()
                            && aLetters[s].What == targetChar
                            && aLetters[s].IsJoker == mvLetter.IsJoker) {
                            aLetters.swapItemsAt(targetPos, s);
                            break;
                        }
                    }
                }
            }
        }

        m_bIsFirstMove = m_pMoves[m_nMoveHistory-1]->isFirstMove();
        m_nCurrentPlayer = (m_nMoveHistory-1) % m_nPlayerCount;
        if (m_pBoard->is3D()) {
            setActivePosition(m_pMoves[m_nMoveHistory-1]->activePosition());
            setActiveDimension(m_pMoves[m_nMoveHistory-1]->activeDimension()); // move's dimension is also used for position at col/row
        }
    }
    emit currentPlayerChanged();
    emit currentMoveChanged();

    m_pRackModel->setActivePlayer(m_nCurrentPlayer);
    if (!m_bIsConnected)
        m_pRackModel->setLocalPlayer(m_nCurrentPlayer);
    emit isLocalPlayerChanged();

    // resets the 2D and 3D board models
    m_pBoardModel->updateAllSquares();
    if (m_pBoard->is3D())
        m_pCubeModel->updateSquare(m_pCubeModel->WhatRole);

    /* reset rack
    for (int i = 0; i < aLetters.count(); i++)
        m_pRackModel->setLetter(aLetters[i]); */

    // clear all slots and restore rack for the selected move's player
    for (int i = 0; i < m_pRackModel->rackSize(); i++) {
        m_pRackModel->placeLetter(i, false);
        if (i < aLetters.count() && !aLetters[i].IsEmpty()) {
            Letter slotLetter = aLetters[i];
            slotLetter.RackPos = i;
            m_pRackModel->setLetter(slotLetter);
        }
    }

    // drop placed letters
    if (m_nMoveHistory > -1) {
        for (int i = 0; i < m_pMoves[m_nMoveHistory - 1]->letterCount(); i++) {
            Letter aLetter = m_pMoves[m_nMoveHistory - 1]->getLetter(i);
            const QString targetChar = aLetter.IsJoker ? JokerChar : aLetter.What;
            int rackSlot = aLetter.RackPos;
            Letter directSlot = (rackSlot >= 0 && rackSlot < m_pRackModel->rackSize())
                                    ? m_pRackModel->getLetter(rackSlot)
                                    : EmptyLetter;

            if (directSlot.IsEmpty() || directSlot.What != targetChar || directSlot.IsJoker != aLetter.IsJoker) {
                rackSlot = -1;
                for (int s = 0; s < m_pRackModel->rackSize(); ++s) {
                    Letter candidate = m_pRackModel->getLetter(s);
                    if (!candidate.IsEmpty() && candidate.What == targetChar && candidate.IsJoker == aLetter.IsJoker) {
                        rackSlot = s;
                        break;
                    }
                }
            }

            const int originalRackPos = aLetter.RackPos;
            if (rackSlot >= 0 && rackSlot < m_pRackModel->rackSize()) {
                const int planeIndex = m_pBoard->pointToPlane(aLetter.Point);
                dropLetter(rackSlot, planeIndex);
                const int boardWhere = m_pBoard->pointToWhere(m_pBoard->pos3D(planeIndex));
                if (aLetter.IsJoker) {
                    m_pBoard->setJokerLetter(boardWhere, aLetter.What);
                    m_pBoardModel->updateSquare(aLetter.Point);
                }
                if (originalRackPos >= 0 && originalRackPos < m_pRackModel->rackSize()) {
                    Letter boardLetter = m_pBoard->getLetter(boardWhere);
                    boardLetter.RackPos = originalRackPos;
                    m_pBoard->setLetter(boardLetter);
                }
            }
        }
        emit placedValueChanged(QString::fromStdString((m_pMoves[m_nMoveHistory - 1]->Value()).get_str()));
    }
    m_pComputeMove->clear(); // clear computed moves; allow to recalculate
}

void GamePlay::computeMove()
{
    resetPieces(); //return previously placed pieces
    m_bIsComputing = true;  emit isComputingChanged();
    m_pComputeMove->run( m_bIsFirstMove, m_pBoard, m_pRackModel, m_pDictionary, m_nScrabbleBonus, m_bBackwardWords );
    m_bIsComputing = false; emit isComputingChanged();
    emit placedValueChanged(QStringLiteral("0"));
    //feedback
    if (m_bIsHistory || (m_lPlayerNames[m_nCurrentPlayer] != "Computer")) {
        if (m_nComputeResults == 0) {
            addMessage(tr("No words found"));
        } else {
            const mpz_class bestValue = m_pComputeMove->result(0)->Value();
            const QString sCount = QString::number(m_nComputeResults);
            const QString sPoints = QString::fromStdString(bestValue.get_str());
            const bool isOneWord = (m_nComputeResults == 1);
            const bool isOnePoint = (bestValue == 1);

            QString msg;
            if (isOneWord && isOnePoint)
                msg = tr("Out of %1 possible word found, the best scores %2 point.").arg(sCount, sPoints);
            else if (isOneWord)
                msg = tr("Out of %1 possible word found, the best scores %2 points.").arg(sCount, sPoints);
            else if (isOnePoint)
                msg = tr("Out of %1 possible words found, the best scores %2 point.").arg(sCount, sPoints);
            else
                msg = tr("Out of %1 possible words found, the best scores %2 points.").arg(sCount, sPoints);

            addMessage(msg);
        }
    }
}

void GamePlay::doComputeMove()
{
    computeMove();
    const bool canExchange = !m_lBag.isEmpty()
                             && (m_lBag.count() >= static_cast<int>(m_nLimitedExchange));

    int rackTiles = 0;
    for (int i = 0; i < m_pRackModel->rackSize(); ++i)
        if (!m_pRackModel->getLetter(i).IsEmpty())
            ++rackTiles;

    auto isAcceptableMove = [&](const sharedMove &m) -> bool {
        if (m->Value() >= 0)
            return true;
        if (canExchange)
            return false; // Prefer exchanging over taking negative points when bag has tiles

        mpz_class dumpedValue = 0;
        for (int i = 0; i < m->letterCount(); ++i)
            dumpedValue += m->getLetter(i).Value;

        const bool goesOut = m_lBag.isEmpty() && (m->letterCount() == rackTiles);
        mpz_class savedValue = 0;
        if (m_bSubtract)
            savedValue += dumpedValue;
        if (m_bAdd && goesOut)
            savedValue += dumpedValue; // Fair estimate of opponents' remaining rack bonus without peeking

        return (m->Value() + savedValue) >= 0;
    };

    int validCount = 0;
    const int limit = qMin(m_nComputeResults, static_cast<int>(m_nPerformance));
    while (validCount < limit && isAcceptableMove(m_pComputeMove->result(validCount)))
        ++validCount;

    if (validCount == 0)
    {
        if (canExchange)
            m_pComputeMove->markLettersForExchange(m_pRackModel);
        // Otherwise pass (0 points) rather than taking a net negative score
    }
    else
    {
        int nMove = QRandomGenerator::global()->bounded(validCount);
        placeBestMove(nMove + 1);
    }
    nextPlayer();
}

void GamePlay::runDemo()
{
    while (!m_lBag.isEmpty() && (m_lBag.count() >= static_cast<int>(m_nLimitedExchange)))
    {
        doComputeMove();
    }
}

void GamePlay::placeBestMove(const int index)
{
    //clear board
    resetPieces();

    if ( (index < 1) || (index > m_nComputeResults) )
        return;

    Letter aLetter;
    sharedMove aMove = m_pComputeMove->result(index-1);

    if (m_pBoard->is3D()) {
        setActivePosition(aMove->activePosition());
        setActiveDimension(aMove->activeDimension()); //move's dimension is also used for position at col/row
    }

    for (int j=0; j<aMove->letterCount(); j++) {
        aLetter = aMove->getLetter(j);
        const int boardIndex = m_pBoard->pointToPlane(aLetter.Point);
        dropLetter(aLetter.RackPos, boardIndex);
        if (aLetter.IsJoker)
            jokerLetter(boardIndex, aLetter.What);
    }

    emit placedValueChanged(QString::fromStdString((aMove->Value()).get_str()));
}

void GamePlay::setComputeProgress(const int aProgress)
{
    if (m_nProgress != aProgress) {
        m_nProgress = aProgress;
        emit computeProgressChanged();
    }
}

void GamePlay::saveConfig(QString fileName, QVariantMap configData)
{
    if (fileName.isEmpty()) //new game
        fileName = config::ini();
#ifndef Q_OS_ANDROID
    else
        fileName = QUrl(fileName).toLocalFile();
#endif

    QSettings settings(fileName, QSettings::IniFormat);

    settings.beginGroup("config");
    for (auto i = configData.begin(); i!=configData.end(); i++)
        settings.setValue(i.key(), i.value());
    settings.endGroup();
}

QVariantMap GamePlay::loadConfig(QString fileName)
{
    if (fileName.isEmpty()) //new game
        fileName = config::ini();
#ifndef Q_OS_ANDROID
    else
        fileName = QUrl(fileName).toLocalFile();
#endif

    QSettings settings(fileName, QSettings::IniFormat);

    QVariantMap configData;
    settings.beginGroup("config");
    QStringList keys = settings.childKeys();
    for (int i=0; i<keys.count(); i++)
        configData[keys[i]] = settings.value(keys[i]).toString();
    settings.endGroup();
    return configData;
}

void GamePlay::saveGame(QString fileName, const bool bSilent)
{
#ifndef Q_OS_ANDROID
    fileName = QUrl(fileName).toLocalFile(); //android reports content:// while it's file:// on desktop
#endif

    QSettings settings(fileName, QSettings::IniFormat);

    //clear previous values
    settings.clear();

    if (m_pBoard->is3D())
    {
        settings.setValue("ActiveDimension", m_pBoard->getActiveDimension());
        settings.setValue("ActivePosition", m_pBoard->getActivePosition());
    }
    settings.beginGroup("game");
    {
        settings.setValue("PlayerNames", m_lPlayerNames);
        settings.setValue("Seed", m_nSeed);
        settings.setValue("RackSize", m_pRackModel->rackSize());
        settings.setValue("3D", m_pBoard->is3D());
        settings.setValue("CanJokerExchange", m_bCanJokerExchange);
        settings.setValue("GameEndBonus", m_nGameEndBonus);
        settings.setValue("NumberOfPasses", m_nNumberOfPasses);
        settings.setValue("JokerPenalty", m_nJokerPenalty);
        settings.setValue("ChangeIsPass", m_bChangeIsPass);
        settings.setValue("TimeControlType", m_eTimeControlType);
        settings.setValue("TimeControlValue", m_nTimeControlValue);
        settings.setValue("LimitedExchange", m_nLimitedExchange);
        QStringList aList;
        for (int i = 0; i < m_bCanCambioSecco.count(); i++)
            aList.append(QString::number(m_bCanCambioSecco[i]));
        settings.setValue("CambioSecco", aList.join(","));
        settings.setValue("Whatif", m_bWhatif);
        settings.setValue("BackwardWords", m_bBackwardWords);
        settings.setValue("Add", m_bAdd);
        settings.setValue("Subtract", m_bSubtract);
        settings.setValue("TimePenaltyValue", m_nTimePenaltyValue);
        aList.clear();
        for (uint i = 0; i < m_nPlayerCount; i++)
            aList.append(QString::number(m_nTimePenaltyCount[i]));
        settings.setValue("TimePenaltyCount", aList.join(","));
        settings.setValue("TimeGameLost", m_bTimeGameLost);
        settings.setValue("WordCheckMode", m_eWordCheckMode);
        settings.setValue("WordCheckPeriod", m_nWordCheckPeriod);
        settings.setValue("WordCheckPenalty", m_nWordCheckPenalty);
        settings.setValue("WordCheckBonus", m_nWordCheckBonus);
        settings.setValue("ScrabbleBonus", m_nScrabbleBonus);
        settings.setValue("CLABBERS", m_bIsCLABBERS);
        settings.setValue("IsRunning", m_bIsRunning);
        settings.setValue("slPerformance", m_nPerformance);
        if (m_nNumberOfJokers >= 0)
            settings.setValue("NumberOfJokers", m_nNumberOfJokers);
        if (m_nNumberOfRandoms >= 0)
            settings.setValue("NumberOfRandoms", m_nNumberOfRandoms);
        if (m_nReadingDirectionLTR >= 0)
            settings.setValue("ReadingDirectionLTR", m_nReadingDirectionLTR == 1);
    }
    settings.endGroup();

    settings.beginWriteArray("bag");
    {
        for (int i = 0; i < m_lBag.count(); ++i) {
            settings.setArrayIndex(i);
            settings.setValue("letter", m_lBag[i].toVariant());
        }
    }
    settings.endArray();

    settings.beginGroup("board");
    {
        QVariantList aList;
        for (int i=0; i<m_pBoard->getFieldSize(); i++)
            aList.append( m_pBoard->getFieldtype(i) );
        settings.setValue("fieldtypes", aList);
    }
    settings.endGroup();

    settings.beginWriteArray("moves");
    {
        for (int i = 0; i < m_pMoves.count(); i++) {
            settings.setArrayIndex(i);
            //move
            settings.beginWriteArray("move");
            for (int j = 0; j < m_pMoves[i]->letterCount(); j++) {
                settings.setArrayIndex(j);
                settings.setValue("letter", m_pMoves[i]->getLetter(j).toVariant());
            }
            settings.endArray();
            //rack
            QList<Letter> aLetters;
            if (i < m_pGameCourseModel->rowCount(QModelIndex())) { // current move has no history yet
                aLetters = m_pGameCourseModel->getRack(i); // includes final move when game has ended
                settings.beginWriteArray("rack");
                for (int j = 0; j < aLetters.count(); j++) {
                    settings.setArrayIndex(j);
                    settings.setValue("letter", aLetters[j].toVariant());
                }
                settings.endArray();
            }
            settings.setValue("time", m_pGameCourseModel->timePerMove(i));
            settings.setValue("bonuswho", m_pGameCourseModel->getBonusWho(i));
            settings.setValue("bonus", m_pGameCourseModel->getBonus(i));
        }
    }
    settings.endArray();

    settings.beginWriteArray("player");
    {
        for (uint nPlayerIndex = 0; nPlayerIndex < m_nPlayerCount; nPlayerIndex++) {
            settings.setArrayIndex( nPlayerIndex );
            settings.beginWriteArray("rack");
            {
                for (int nRackIndex = 0; nRackIndex < m_pRackModel->rackSize(); nRackIndex++) {
                    settings.setArrayIndex( nRackIndex );
                    settings.setValue("letter",m_pRackModel->getLetter( nRackIndex, nPlayerIndex ).toVariant());
                }
            }
            settings.endArray();
        }
    }
    settings.endArray();

    settings.beginGroup("extra");
    {
        settings.setValue("letterset", m_pDictionary->getLetterSet());
        settings.setValue("dictionary", m_pDictionary->fileName());
        settings.setValue("categories", m_pDictionary->getCheckedCategories());
        settings.setValue("cbLetterSet", m_nLetterSet);
        if (m_nLetterSet == -1)
            settings.setValue("cbLetterSetData", m_sLetterSetData);
    }
    settings.endGroup();

    if (!bSilent)
        m_pMsgModel->addMessage(tr("Game saved to %1.").arg(fileName));
}

void GamePlay::loadGame(QString fileName, const bool bSilent)
{
#ifndef Q_OS_ANDROID
    fileName = QUrl(fileName).toLocalFile(); //android reports content:// while desktop uses file://
#endif

    QFile aFile;
    if (!aFile.exists(fileName))
        return;

    if (m_bIsRunning && (m_nTimerID > -1)) {
        killTimer(m_nTimerID);
        m_nTimerID = -1;
    }

    QSettings settings(fileName, QSettings::IniFormat);
    m_pGameCourseModel->clear();
    m_pComputeMove->clear();
    m_lPlayerNames.clear();
    bool bIs3D;
    int aRackSize;
    settings.beginGroup("game");
    {
        m_lPlayerNames = settings.value("PlayerNames").toStringList();
        const QString defaultNames[4] = {
            tr("1st Player"),
            tr("2nd Player"),
            tr("3rd Player"),
            tr("4th Player")
        };
        if (m_lPlayerNames.isEmpty()) {
            m_lPlayerNames.append(defaultNames[0]);
        } else {
            for (int i = 0; i < m_lPlayerNames.count(); ++i) {
                if (m_lPlayerNames[i].trimmed().isEmpty()) {
                    m_lPlayerNames[i] = (i < 4) ? defaultNames[i] : tr("Player %1").arg(i + 1);
                }
            }
        }
        m_pMsgModel->playerNames(m_lPlayerNames); // to highlight player messages
        m_nPlayerCount = m_lPlayerNames.count();
        m_nSeed = settings.value("Seed", -1).toLongLong();
        emit seedChanged();
        aRackSize = settings.value("RackSize").toUInt();
        bIs3D = settings.value("3D").toBool();
        m_bCanJokerExchange = settings.value("CanJokerExchange").toBool();
        m_nGameEndBonus = settings.value("GameEndBonus").toUInt();
        m_nNumberOfPasses = settings.value("NumberOfPasses").toUInt();
        m_nJokerPenalty = settings.value("JokerPenalty").toUInt();
        m_bChangeIsPass = settings.value("ChangeIsPass").toBool();
        m_eTimeControlType = static_cast<TimeControlType>(settings.value("TimeControlType").toInt());
        m_nTimeControlValue = settings.value("TimeControlValue").toUInt();
        m_nLimitedExchange = settings.value("LimitedExchange", aRackSize).toUInt();
        QStringList aList = settings.value("CambioSecco").toString().split(",");
#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
        if (aList.count() != m_nPlayerCount)
            qWarning() << "Cambio Secco count doesn't match player count!";
#endif
        m_bCanCambioSecco.clear();
        for (int i = 0; i < aList.count(); i++)
            m_bCanCambioSecco.append(aList[i].toInt());
        m_bWhatif = settings.value("Whatif").toBool();
        m_bBackwardWords = settings.value("BackwardWords").toBool();
        m_bAdd = settings.value("Add").toBool();
        m_bSubtract = settings.value("Subtract", settings.value("Substract")).toBool();
        m_nTimePenaltyValue = settings.value("TimePenaltyValue").toUInt();
        aList.clear();
        aList = settings.value("TimePenaltyCount").toString().split(",");
#if defined(Q_OS_LINUX) && defined(QT_DEBUG)
        if (aList.count() != m_nPlayerCount)
            qWarning() << "Penalty count doesn't match player count!";
#endif
        m_nTimePenaltyCount.clear();
        for (int i = 0; i < aList.count(); i++)
            m_nTimePenaltyCount.append(aList[i].toUInt());
        while (static_cast<uint>(m_nTimePenaltyCount.count()) < m_nPlayerCount)
            m_nTimePenaltyCount.append(0);
        m_bTimeGameLost = settings.value("TimeGameLost").toBool();
        m_eWordCheckMode = static_cast<WordCheckMode>(settings.value("WordCheckMode").toInt());
        m_nWordCheckPeriod = settings.value("WordCheckPeriod").toUInt();
        m_nWordCheckPenalty = settings.value("WordCheckPenalty").toUInt();
        m_nWordCheckBonus = settings.value("WordCheckBonus").toUInt();
        m_nScrabbleBonus = settings.value("ScrabbleBonus").toUInt();
        m_bIsCLABBERS = settings.value("CLABBERS").toBool();

        QSettings cfgSettings(config::ini(), QSettings::IniFormat);
        const uint defaultPerf = cfgSettings.value("config/Performance", 0).toUInt() + 1;
        m_nPerformance = settings.value("slPerformance", defaultPerf).toUInt();
        if (m_nPerformance == 0)
            m_nPerformance = 1;
        m_nNumberOfJokers = settings.contains("NumberOfJokers") ? settings.value("NumberOfJokers").toInt() : -1;
        m_nNumberOfRandoms = settings.contains("NumberOfRandoms") ? settings.value("NumberOfRandoms").toInt() : -1;
        m_nReadingDirectionLTR = settings.contains("ReadingDirectionLTR")
                                 ? (settings.value("ReadingDirectionLTR").toBool() ? 1 : 0)
                                 : -1;
    }
    settings.endGroup();

    settings.beginGroup("board");
    {
        QVariantList aList;
        aList = settings.value("fieldtypes").toList();
        m_pBoard->initialize(aList, bIs3D);
        m_pBoard->setBackwardWords(m_bBackwardWords);
        m_pDictionary->setBackwardWords(m_bBackwardWords);
        m_pBoardModel->reset();
        if (bIs3D) m_pCubeModel->updateSquare();
        emit boardSizeChanged();
        emit is3DChanged();
    }
    settings.endGroup();

    int size = settings.beginReadArray("bag");
    {
        m_lBag.clear();
        Letter aLetter;
        for (int i = 0; i < size; ++i) {
            settings.setArrayIndex(i);
            QStringList parts = settings.value("letter").toStringList();
            if (parts.size() > 11 && parts[11] == "0" && !parts[0].isEmpty())
                parts[11] = QString::number(LetterState::lsBag);
            aLetter.fromString(parts);
            if (!aLetter.IsEmpty())
                m_lBag.append(aLetter);
        }
    }
    settings.endArray();

    m_pRackModel->initialize(m_nPlayerCount, aRackSize);
    Letter aLetter;
    settings.beginReadArray("player");
    {
        for (uint nPlayerIndex = 0; nPlayerIndex < m_nPlayerCount; nPlayerIndex++) {
            settings.setArrayIndex(nPlayerIndex);

            settings.beginReadArray("rack");
            for (int nRackIndex = 0; nRackIndex < m_pRackModel->rackSize(); nRackIndex++) {
                settings.setArrayIndex(nRackIndex);
                aLetter.fromString(settings.value("letter").toStringList());
                aLetter.RackPos = nRackIndex;
                m_pRackModel->setLetter(aLetter, true, nPlayerIndex);
            }
            settings.endArray();
        }
    }
    settings.endArray();

    QString sCategories;
    settings.beginGroup("extra");
    {
        const QString sDicFile = settings.value("dictionary").toString();
        if (!sDicFile.isEmpty() && (sDicFile != m_pDictionary->fileName())) {
            m_pMsgModel->addMessage(tr("Game was played with another dictionary: %1.").arg(sDicFile));
        } else {
            sCategories = settings.value("categories").toString();
            if (!sCategories.isEmpty()) {
                // Reset all categories (index 0 stays enabled) and enable saved indices
                for (int i = 1; i < m_pDictionary->categoryCount(); i++)
                    m_pDictionary->setCategoryCheckedByIndex(i, false);

                const QStringList catList = sCategories.split(",", Qt::SkipEmptyParts);
                for (const QString &catStr : catList) {
                    bool ok = false;
                    const int idx = catStr.toInt(&ok);
                    if (ok)
                        m_pDictionary->setCategoryCheckedByIndex(idx, true);
                }
                m_pDicListModel->doReset();
            }
        }
        const QString decodedLetterSet = decodeUcs4(settings.value("letterset").toString());
        m_pDictionary->setLetterSet(decodedLetterSet);
        m_nLetterSet = settings.value("cbLetterSet", -2).toInt(); // -2 = not present in older save files
        m_sLetterSetData = decodeUcs4(settings.value("cbLetterSetData").toString());
        m_lLetterSetOrder.clear();
        if (!decodedLetterSet.isEmpty()) {
            buildLetterSetOrder(decodedLetterSet);
        } else if (!m_sLetterSetData.isEmpty()) {
            const QStringList parts = m_sLetterSetData.split(",");
            for (int i = 0; i + 2 < parts.count(); i += 3)
                buildLetterSetOrder(parts[i]);
        }
    }
    settings.endGroup();

    m_bIsAccepted = true;
    int nMoves = settings.beginReadArray("moves");
    {
        m_nCurrentMove = 0;
        m_nCurrentPlayer = 0;
        m_bIsRunning = true;
        m_bIsFirstMove = true;

        m_pMoves.clear();
        //initialize game
        m_pMoves.append(sharedMove(new move(m_bIsFirstMove, m_pBoard, m_pDictionary, m_bBackwardWords)));

        Letter aLetter;
        m_nMoveTime = 0; //zero at beginning
        for (int i = 0; i < nMoves; i++) {
            settings.setArrayIndex(i);
            m_nMoveTime = settings.value("time").toInt();
            //update move
            int nLetters = settings.beginReadArray("move");
            for (int j=0; j < nLetters; j++) {
                settings.setArrayIndex(j);
                aLetter.fromString(settings.value("letter").toStringList());
                aLetter.State = LetterState::lsBoard;
                m_pBoard->setLetter(aLetter);
                m_bIsAccepted = m_pMoves.last()->addLetter(aLetter);
            }
            if (nLetters == m_pRackModel->rackSize())
                m_pMoves.last()->setBonus( m_nScrabbleBonus, true ); //while playing done in dropLetter()
            settings.endArray();
            //update rack for gamecourse browsing
            QList<Letter> aLetters;
            nLetters = settings.beginReadArray("rack");
            for (int j=0; j < nLetters; j++) {
                settings.setArrayIndex(j);
                aLetter.fromString(settings.value("letter").toStringList());
                aLetters.append(aLetter);
            }
            settings.endArray();

            /* if (i < nMoves-1 || !settings.value("game/IsRunning").toBool()) //initial rack of very last move is stored in setLocalPlayer()
                m_pRackModel->setInitialRack(aLetters); */

            if (i < nMoves - 1) {
                m_pRackModel->setInitialRack(aLetters);
            } else if (!settings.value("game/IsRunning").toBool()) {
                if (!aLetters.isEmpty()) {
                    // New save files: exact rack was saved
                    m_pRackModel->setInitialRack(aLetters);
                } else {
                    // Older save files: reconstruct final turn's starting rack from remaining rack + played move tiles preserving original slot positions:
                    // Reconstruct final turn's starting rack:
                    // 1. Place unplayed remaining tiles at their saved rack positions
                    // 2. Place played move tiles at their saved RackPos if available, else first empty slot
                    QList<Letter> reconstructedRack(m_pRackModel->rackSize(), EmptyLetter);
                    const int finalPlayer = i % m_nPlayerCount;
                    for (int r = 0; r < m_pRackModel->rackSize(); r++) {
                        Letter rem = m_pRackModel->getLetter(r, finalPlayer);
                        if (!rem.IsEmpty()) {
                            rem.RackPos = r;
                            reconstructedRack[r] = rem;
                        }
                    }
                    for (int m = 0; m < m_pMoves.last()->letterCount(); m++) {
                        Letter played = m_pMoves.last()->getLetter(m);
                        if (played.IsJoker)
                            played.What = JokerChar;
                        played.State = LetterState::lsRack;

                        int slot = played.RackPos;
                        if (slot < 0 || slot >= reconstructedRack.size() || !reconstructedRack[slot].IsEmpty()) {
                            slot = -1;
                            for (int s = 0; s < reconstructedRack.size(); ++s) {
                                if (reconstructedRack[s].IsEmpty()) {
                                    slot = s;
                                    break;
                                }
                            }
                        }
                        if (slot >= 0) {
                            played.RackPos = slot;
                            reconstructedRack[slot] = played;
                        }
                    }
                    m_pRackModel->setInitialRack(reconstructedRack);
                }
            }

            if (i < nMoves-1) {
                nextPlayer(true); //bIsLoading = true; last move when game has ended follows below

                // Check for end-of-game bonus on any move (including the ultimate one)
                // Restore saved bonus for all moves (including the final move)
                // Only restore saved bonuses if the game is still running;
                // finished games recalculate end-of-game bonuses / penalties in doGameEnd()
                if (settings.value("game/IsRunning").toBool()) {
                    int nBonusWho = settings.value("bonuswho", -1).toInt();
                    if (nBonusWho > -1)
                        m_pGameCourseModel->addBonus(nBonusWho, settings.value("bonus", 0).toInt(), 0);
                }
            }
            else
                m_pBoardModel->updateAllSquares(); //refresh for currently placed pieces
            }
    }
    settings.endArray();

    if (settings.value("game/IsRunning").toBool() == false) {
        /* if (m_pMoves.last()->PlacedWord.isEmpty())
            m_nPasses++; */
        nextPlayer(true, true); // adds final move first, then triggers doGameEnd() while m_nCurrentPlayer is still accurate
    }
    if (m_bIsRunning)
        m_pMsgModel->addMessage(tr("It's %1's turn.").arg(
                                m_lPlayerNames.at(m_nCurrentPlayer)),
                                static_cast<int>(m_nCurrentPlayer)); // <-- update from m_lPlayerNames.at(m_nCurrentPlayer)

    if (m_pBoard->is3D())
    {
        cubeModel()->updateSquare(); //dropLetter() updates single cell, reset does begin/endResetModel()
        setActiveDimension(settings.value("ActiveDimension").toInt());
        emit activeDimensionChanged();
        setActivePosition(settings.value("ActivePosition").toInt());
        emit activePositionChanged();
    }

    m_bIsHistory = false;
    delete m_pTempBoard;
    m_pTempBoard = nullptr;
    m_pTempLetters.clear();

    m_bIsInitialized = true;
    syncConfigToUI(bIs3D, aRackSize, sCategories); // <-- Syncs loaded game rules to QML ScrConfig

    doSelectedMoveChanged(-1);
    if (m_bIsConnected)
        m_pRackModel->setLocalPlayer(m_lPlayerNames.indexOf(m_pNetwork->localPlayerName()));
    else
        m_pRackModel->setLocalPlayer(m_nCurrentPlayer);
    m_pRackModel->setActivePlayer(m_nCurrentPlayer);

    emit numberOfPlayersChanged();
    emit playerNamesChanged();
    emit currentPlayerChanged();
    emit currentMoveChanged();

    if (m_bIsRunning && (m_pMoves.last()->letterCount() == 0)) {
        if (m_pMoves.count() > 1) {
            emit placedValueChanged(QString::fromStdString((m_pMoves[m_pMoves.count() - 2]->Value()).get_str()));
            emit currentMoveChanged(); // <-- add this to trigger QML state update
        } else {
            emit placedValueChanged("0");
        }
    } else {
        emit placedValueChanged(QString::fromStdString((m_pMoves.last()->Value()).get_str()));
    }

    emit isLocalPlayerChanged();
    emit isAcceptedChanged();
    emit lastErrorChanged();
    emit isRunningChanged();
    emit isInitializedChanged();
    emit statInfoChanged();
    m_bIsComputing = false;
    emit isComputingChanged();
    emit statTotalChanged();

    if (m_bIsRunning) {
        if ((m_eTimeControlType != tcNoLimit) && (m_nTimeLeft == 0))
            nextPlayer();
        else
            m_nTimerID = startTimer(1000);
    }

    if (!bSilent)
        m_pMsgModel->addMessage(tr("Successfully loaded game from %1.").arg(fileName));
}

QString GamePlay::getValidWords(QString aString)
{
    QStringList aList;
    int aTmp;
    // Iterates lazily using lightweight QStringView slices (no heap allocations)
    for (QStringView aWord : qTokenize(aString, u',', Qt::SkipEmptyParts))
    {
        if (m_pDictionary->isWordInDictionary(aWord.toString(), &aTmp) == m_pDictionary->srMatch)
            aList.append(aWord.toString());
    }
    return aList.join(",");
}

void GamePlay::syncConfigToUI(const bool bIs3D, const int aRackSize, const QString &categories)
{
    QVariantMap configData;
    configData["rb3D"] = bIs3D ? "true" : "false";

    QStringList boardStrList;
    for (int i = 0; i < m_pBoard->getFieldSize(); i++)
        boardStrList.append(QString::number(m_pBoard->getFieldtype(i)));
    configData["board"] = boardStrList.join(",");

    configData["sbPieces"] = aRackSize;
    configData["rbTakeback"] = (m_eWordCheckMode == wcAsk) ? "true" : "false";
    configData["rbPoll"] = (m_eWordCheckMode == wcPoll) ? "true" : "false";
    configData["rbChallenge"] = (m_eWordCheckMode == wcChallenge) ? "true" : "false";
    configData["sbPeriod"] = m_nWordCheckPeriod;
    configData["sbPenalty"] = m_nWordCheckPenalty;
    configData["sbBonus"] = m_nWordCheckBonus;
    configData["cbClabbers"] = m_bIsCLABBERS ? "true" : "false";

    configData["rbNoLimit"] = (m_eTimeControlType == tcNoLimit) ? "true" : "false";
    configData["rbPerMove"] = (m_eTimeControlType == tcPerMove) ? "true" : "false";
    configData["rbPerGame"] = (m_eTimeControlType == tcPerGame) ? "true" : "false";

    const int hours = m_nTimeControlValue / 3600;
    const int minutes = (m_nTimeControlValue % 3600) / 60;
    const int seconds = m_nTimeControlValue % 60;
    const QString timeStr = QString("%1:%2:%3")
                                .arg(hours)
                                .arg(minutes, 2, 10, QChar('0'))
                                .arg(seconds, 2, 10, QChar('0'));
    if (m_eTimeControlType == tcPerMove)
        configData["tiPerMove"] = timeStr;
    else if (m_eTimeControlType == tcPerGame)
        configData["tiPerGame"] = timeStr;

    configData["rbGameEnd"] = m_bTimeGameLost ? "true" : "false";
    configData["rbPenalty"] = !m_bTimeGameLost ? "true" : "false";
    configData["sbPenaltyPoints"] = m_nTimePenaltyValue;
    configData["sbPenaltyCount"] = m_nTimePenaltyCount.isEmpty() ? 0 : m_nTimePenaltyCount.first();

    configData["sbPasses"] = (m_nPlayerCount > 0) ? (m_nNumberOfPasses / m_nPlayerCount) : m_nNumberOfPasses;
    configData["sbBingo"] = m_nScrabbleBonus;
    configData["sbGameEnd"] = m_nGameEndBonus;
    configData["sbJokerPenalty"] = m_nJokerPenalty;
    configData["sbLimitedExchange"] = m_nLimitedExchange;
    configData["cbAddLetters"] = m_bAdd ? "true" : "false";
    configData["cbSubtractLetters"] = m_bSubtract ? "true" : "false";
    configData["cbChangeIsPass"] = m_bChangeIsPass ? "true" : "false";
    configData["cbCambioSecco"] = (!m_bCanCambioSecco.isEmpty() && m_bCanCambioSecco.first()) ? "true" : "false";
    configData["cbBackwardWords"] = m_bBackwardWords ? "true" : "false";
    configData["slPerformance"] = 10 - (m_nPerformance > 0 ? m_nPerformance - 1 : 0);
    configData["dictionary"] = m_pDictionary->fileName();

    // Player details and seed for ScrNewGame::setPlayers()
    configData["playerCount"] = m_nPlayerCount;
    // configData["seed"] = m_nSeed;
    for (int i = 0; i < m_lPlayerNames.count(); i++) {
        configData[QString("player%1").arg(i + 1)] = m_lPlayerNames[i];
        if (i > 0)
            configData[QString("comp%1").arg(i + 1)] = (m_lPlayerNames[i] == "Computer") ? "true" : "false";
    }

    configData["dictionary"] = m_pDictionary->fileName();
    configData["categories"] = categories.isEmpty() ? m_pDictionary->getCheckedCategories() : categories;

    if (m_nLetterSet != -2) {
        configData["cbLetterSet"] = m_nLetterSet;
        if (m_nLetterSet == -1 && !m_sLetterSetData.isEmpty())
            configData["cbLetterSetData"] = m_sLetterSetData;
    }

    // if (aRackSize > 0)
    //     configData["sbPieces"] = aRackSize;
    if (m_nNumberOfJokers >= 0)
        configData["sbJokers"] = m_nNumberOfJokers;
    if (m_nNumberOfRandoms >= 0)
        configData["sbRandoms"] = m_nNumberOfRandoms;
    if (m_nReadingDirectionLTR >= 0)
        configData["rbReadingDirectionLTR"] = (m_nReadingDirectionLTR == 1) ? "true" : "false";

    emit applyConfig(configData);
}

int GamePlay::getUnseenTileCount() const
{
    if (!m_bIsInitialized)
        return 0;

    int total = m_lBag.count();
    const int viewerPlayer = m_bIsConnected
                                 ? m_lPlayerNames.indexOf(m_pNetwork->localPlayerName())
                                 : static_cast<int>(m_nCurrentPlayer);

    for (uint p = 0; p < m_nPlayerCount; ++p) {
        if (static_cast<int>(p) == viewerPlayer)
            continue;
        for (int r = 0; r < m_pRackModel->rackSize(); ++r) {
            if (!m_pRackModel->getLetter(r, p).IsEmpty())
                ++total;
        }
    }
    return total;
}

QString GamePlay::getUnseenTiles() const
{
    if (!m_bIsInitialized)
        return QString();

    auto toSubscript = [](unsigned int val) -> QString {
        static const QChar subs[10] = { u'₀', u'₁', u'₂', u'₃', u'₄', u'₅', u'₆', u'₇', u'₈', u'₉' };
        const QString s = QString::number(val);
        QString out;
        out.reserve(s.size());
        for (QChar ch : s)
            out += subs[ch.digitValue()];
        return out;
    };

    QMap<QPair<QString, unsigned int>, int> counts;
    auto addTile = [&counts](const Letter &tile) {
        if (tile.IsEmpty())
            return;
        const QString raw = tile.IsJoker ? JokerChar : tile.What;
        const QString display = replaceLetter.value(raw, raw);
        const unsigned int val = tile.IsJoker ? 0 : tile.Value;
        counts[qMakePair(display, val)] += 1;
    };

    for (const Letter &bagTile : m_lBag)
        addTile(bagTile);

    const int viewerPlayer = m_bIsConnected
                                 ? m_lPlayerNames.indexOf(m_pNetwork->localPlayerName())
                                 : static_cast<int>(m_nCurrentPlayer);

    for (uint p = 0; p < m_nPlayerCount; ++p) {
        if (static_cast<int>(p) == viewerPlayer)
            continue;
        for (int r = 0; r < m_pRackModel->rackSize(); ++r)
            addTile(m_pRackModel->getLetter(r, p));
    }

    QList<QPair<QString, unsigned int>> keys = counts.keys();
    std::sort(keys.begin(), keys.end(), [this](const QPair<QString, unsigned int> &a,
                                               const QPair<QString, unsigned int> &b) {
        if (a.first == JokerChar && b.first != JokerChar) return false;
        if (b.first == JokerChar && a.first != JokerChar) return true;
        if (a.first != b.first) {
            const int idxA = m_lLetterSetOrder.indexOf(a.first);
            const int idxB = m_lLetterSetOrder.indexOf(b.first);
            if (idxA != -1 && idxB != -1)
                return idxA < idxB;
            if (idxA != -1) return true;
            if (idxB != -1) return false;
            return a.first < b.first;
        }
        return a.second < b.second;
    });

    QStringList parts;
    for (const auto &k : std::as_const(keys)) {
        const QString label = (k.first == JokerChar) ? k.first : (k.first + toSubscript(k.second));
        parts.append(QString("%1:%2").arg(label).arg(counts.value(k)));
    }

    return parts.join(", ");
}

void GamePlay::initBoard(const QVariantList &fieldTypeArray, bool is3D)
{
    if (m_bIsInitialized || fieldTypeArray.isEmpty())
        return;
    const int count = fieldTypeArray.count();
    const int dim = is3D ? qRound(std::cbrt(count)) : qRound(std::sqrt(count));
    const int expected = is3D ? (dim * dim * dim) : (dim * dim);
    if (dim < 2 || count != expected)
        return;

    m_pBoard->initialize(fieldTypeArray, is3D);
    m_pBoardModel->reset();
    if (is3D)
        m_pCubeModel->updateSquare();
    emit boardSizeChanged();
    emit is3DChanged();
}

void GamePlay::buildLetterSetOrder(const QString &chars)
{
    const auto ucs4 = chars.toUcs4();
    for (char32_t cp : ucs4) {
        const QString ch = QString::fromUcs4(&cp, 1);
        const QString displayChar = replaceLetter.value(ch, ch);
        if (!m_lLetterSetOrder.contains(displayChar))
            m_lLetterSetOrder.append(displayChar);
    }
}

bool GamePlay::confirmPass()
{
    if ((!m_pMoves.isEmpty() && !m_pMoves.last()->PlacedWord.isEmpty()) || m_pRackModel->exchangeNumber() > 0)
        return true;

    QMessageBox msgBox;
    msgBox.setWindowTitle(tr("Confirmation"));
    msgBox.setText(tr("Do you really want to pass?"));
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msgBox.setDefaultButton(QMessageBox::No);

    QObject::connect(this, &GamePlay::currentPlayerChanged, &msgBox, &QMessageBox::reject);
    QObject::connect(this, &GamePlay::isRunningChanged, &msgBox, &QMessageBox::reject);
    QObject::connect(this, &GamePlay::connectedChanged, &msgBox, &QMessageBox::reject);

    return msgBox.exec() == QMessageBox::Yes;
}
