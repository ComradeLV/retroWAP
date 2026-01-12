#pragma once

#include "../core/navigator.h"
#include "actionspanel.h"
#include "debugpanel.h"
#include "documentview.h"

#include <QLineEdit>
#include <QMainWindow>
#include <QToolBar>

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

private:
  void updateHistoryButtons();
  QVector<WmlAction> mergedActions(const WmlDeck &deck, const WmlCard &card) const;
  void applySetVars(const QVector<WmlNode> &nodes);

  Navigator m_navigator;
  DocumentView *m_documentView;
  ActionsPanel *m_actionsPanel;
  DebugPanel *m_debugPanel;

  QToolBar *m_toolbar;
  QAction *m_backAction;
  QAction *m_forwardAction;
  QAction *m_refreshAction;
  QAction *m_goAction;
  QLineEdit *m_urlEdit;
  QLabel *m_statusLabel;
};

} // namespace retroWap
