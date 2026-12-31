#include "helpers.hpp"
#include "widgets/checks.hpp"
#include "widgets/window.hpp"
#include <QApplication>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <cassert>

int main(int argc, char **argv) {
  QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  QApplication app(argc, argv);
  gnugo::fallbackDirectories.clear();
  checkGnuGoDiscovery();
  checkBoardCoordinates();
  checkCoordinateFont();
  checkBoardPreview();
  checkPersistentBoardCursor();
  checkAccessibleBoardCursor();
  checkBoardIndicators();
  checkHistoryFollowsLatestMove();
  checkLargeHistory();
  checkRuleChanges();
  checkSetupSections();
  checkNewGameButtonOrder();
  checkScrollableSetup();
  // Qt's offscreen plugin cannot propagate dialog size changes.
  static QtMessageHandler previous;
  const bool offscreen = QApplication::platformName() == "offscreen";
  if (offscreen)
    previous = qInstallMessageHandler([](QtMsgType type,
                                         const QMessageLogContext &context,
                                         const QString &message) {
      if (type != QtWarningMsg ||
          message != "This plugin does not support propagateSizeHints()")
        previous(type, context, message);
    });
  QTemporaryDir directory;
  assert(directory.isValid());
  QSettings store(directory.filePath("qtgo.ini"), QSettings::IniFormat);
  checkMoveAnnouncements();
  checkStartupFile();
  checkSgfSaveLimit();
  checkSgfFileFailures();
  checkAboutDialog();
  checkCloseDuringGoMove();
  checkChineseScoreDetails();
  checkCloseDuringScoring();
  checkEngineFailureBeforeFirstMove();
  checkSaveAfterEngineFailure();
  checkGnuGoVersionProbe();
  checkGnuGoSelection();
  checkCustomGnuGo();
  checkFooterLayout(store);
  checkGomokuFallback(store);
  store.clear();
  WindowTest(store).checkUserManual();
  store.clear();
  WindowTest(store).checkMenus();
  store.clear();
  if (!QStandardPaths::findExecutable("gnugo").isEmpty()) {
    checkGoCaptureAnnouncements();
    WindowTest(store).checkGoMoveLimit();
    WindowTest(store).checkGoActions();
    WindowTest(store).checkScoreMarks();
  }
  WindowTest(store).checkGomokuActions();
  store.clear();
  WindowTest(store).checkHistory();
  WindowTest(store).checkResumeFromHistory();
  WindowTest(store).checkInvalidSgfFiles();
  WindowTest(store).checkGomokuSaveAndLoad(store);
  WindowTest(store).checkGoSaveAndLoad();
  store.clear();
  WindowTest(store).checkSaveBeforeLeaving(store);
  WindowTest(store).checkSaveDuringReply();
  WindowTest(store).checkSaveDuringWinningReply();
  WindowTest(store).checkCloseAfterResignation();
  WindowTest(store).checkSaveOverLoad();
  WindowTest(store).checkComputerOpeningPrompt();
  checkPreferencesAcrossWindows(directory.filePath("reopen.ini"));
  checkBoardAppearance(store);
  checkRestoreDefaults(store, false);
  {
    ScopedPath missing("/nonexistent");
    checkRestoreDefaults(store, true);
  }
  if (offscreen)
    qInstallMessageHandler(previous);
}
