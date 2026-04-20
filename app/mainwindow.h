#pragma once

#include "../core/navigator.h"
#include "actionspanel.h"
#include "bookmarkmanager.h"
#include "bookmarksdialog.h"
#include "bookmarkspanel.h"
#include "debugpanel.h"
#include "documentview.h"
#include "thememanager.h"

#include <QLineEdit>
#include <QMainWindow>
#include <QToolBar>

class QDockWidget;

namespace retroWap {

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget *parent = nullptr);

private slots:
  void onGoClicked();
  void onRefreshClicked();
  void onBackClicked();
  void onForwardClicked();
  void onDeckReady(const WmlDeck &deck, const QString &cardId);
  void onLinkActivated(const LinkTarget &target);
  void onActionSelected(const WmlAction &action);
  void onLoadStarted(const QUrl &url);
  void onLoadFinished(const QUrl &url);
  void onLoadError(const QUrl &url, const QString &message);
  void onParseWarnings(const QVector<WmlParseWarning> &warnings);
  void onSetVarRequested(const QString &name, const QString &value);
  void onLogMessage(const QString &message);
  void onResponseDetails(const QString &headers, const QString &body);
  void onAddBookmark();
  void onHomeClicked();
  void onBookmarkActivated(int index);
  void onBookmarkEditRequested(int index);
  void onBookmarkRemoveRequested(int index);
  void onBookmarksChanged();
  void onSavePageAs();
  void onIncreaseFontSize();
  void onDecreaseFontSize();

private:
  void updateHistoryButtons();
  QVector<WmlAction> mergedActions(const WmlDeck &deck, const WmlCard &card) const;
  void applySetVars(const QVector<WmlNode> &nodes);
  void applyTheme(const QString &themeId);
  void applyFontSize(int pointSize);
  void savePreferences() const;
  void refreshTheme();

  Navigator m_navigator;
  DocumentView *m_documentView;
  ActionsPanel *m_actionsPanel;
  BookmarksPanel *m_bookmarksPanel;
  DebugPanel *m_debugPanel;
  QDockWidget *m_actionsDock;
  QDockWidget *m_bookmarksDock;
  QDockWidget *m_debugDock;

  QToolBar *m_toolbar;
  QAction *m_backAction;
  QAction *m_forwardAction;
  QAction *m_refreshAction;
  QAction *m_homeAction;
  QAction *m_bookmarkAction;
  QAction *m_goAction;
  QLineEdit *m_urlEdit;
  QLabel *m_statusLabel;

  BookmarkManager m_bookmarkManager;
  QString m_currentTitle;
  QString m_lastResponseBody;
  QVector<ThemeDefinition> m_themes;
  QString m_currentThemeId;
  int m_fontPointSize = 0;
  int m_defaultFontPointSize = 0;
  QString m_baseThemeQss;
};

} // namespace retroWap
