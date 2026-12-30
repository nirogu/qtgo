#pragma once
#include <QSettings>

void checkBoardCoordinates();
void checkBoardPreview();
void checkAccessibleBoardCursor();
void checkBoardIndicators();

void checkRuleChanges();
void checkSetupSections();
void checkScrollableSetup();
void checkNewGameButtonOrder();
void checkAboutDialog();

void checkHistoryFollowsLatestMove();

void checkSgfSaveLimit();
void checkSgfFileFailures();
void checkStartupFile();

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
