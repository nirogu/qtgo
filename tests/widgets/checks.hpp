#pragma once
#include <QSettings>
#include <functional>

void expectAnnouncements(const QStringList &expected,
                         const std::function<void()> &action,
                         QWidget *board = nullptr,
                         const QStringList &expectedDescriptions = {});
void checkMoveAnnouncements();
void checkGoCaptureAnnouncements();

void checkBoardCoordinates();
void checkCoordinateFont();
void checkBoardPreview();
void checkPersistentBoardCursor();
void checkAccessibleBoardCursor();
void checkBoardIndicators();

void checkRuleChanges();
void checkSetupSections();
void checkScrollableSetup();
void checkNewGameButtonOrder();
void checkAboutDialog();

void checkHistoryFollowsLatestMove();
void checkLargeHistory();

void checkSgfSaveLimit();
void checkSgfFileFailures();
void checkStartupFile();

void checkGnuGoDiscovery();
void checkGnuGoVersionProbe();
void checkGomokuFallback(QSettings &store);
void checkGnuGoSelection();
void checkCustomGnuGo();
void checkCloseDuringGoMove();
void checkChineseScoreDetails();
void checkCloseDuringScoring();
void checkEngineFailureBeforeFirstMove();
void checkSaveAfterEngineFailure();

void checkFooterLayout(QSettings &store);
void checkPreferencesAcrossWindows(const QString &path);
void checkBoardAppearance(QSettings &store);
void checkRestoreDefaults(QSettings &store, bool resizeAfterReset);
