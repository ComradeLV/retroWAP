#include "mainwindow.h"

#include <QDockWidget>
#include <QLabel>
#include <QStatusBar>
#include <QStyle>

namespace retroWap {

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
  setWindowTitle(QStringLiteral("retroWAP"));
  resize(980, 720);

  m_toolbar = addToolBar(QStringLiteral("Navigation"));
  m_toolbar->setMovable(false);

  m_backAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_ArrowBack), QStringLiteral("Back"));
  m_forwardAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_ArrowForward), QStringLiteral("Forward"));
  m_refreshAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_BrowserReload), QStringLiteral("Refresh"));

  m_urlEdit = new QLineEdit(this);
  m_urlEdit->setPlaceholderText(QStringLiteral("Enter WML URL"));
  m_urlEdit->setClearButtonEnabled(true);
  m_urlEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  m_toolbar->addWidget(m_urlEdit);

  m_goAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_ArrowForward), QStringLiteral("Go"));

  m_documentView = new DocumentView(this);
  setCentralWidget(m_documentView);

  m_actionsPanel = new ActionsPanel(this);
  QDockWidget *actionsDock = new QDockWidget(QStringLiteral("Actions"), this);
  actionsDock->setWidget(m_actionsPanel);
  addDockWidget(Qt::RightDockWidgetArea, actionsDock);

  m_debugPanel = new DebugPanel(this);
  QDockWidget *debugDock = new QDockWidget(QStringLiteral("Debug"), this);
  debugDock->setWidget(m_debugPanel);
  addDockWidget(Qt::BottomDockWidgetArea, debugDock);

  m_statusLabel = new QLabel(QStringLiteral("Ready"));
  statusBar()->addWidget(m_statusLabel, 1);

  connect(m_goAction, &QAction::triggered, this, &MainWindow::onGoClicked);
  connect(m_refreshAction, &QAction::triggered, this, &MainWindow::onRefreshClicked);
  connect(m_backAction, &QAction::triggered, this, &MainWindow::onBackClicked);
  connect(m_forwardAction, &QAction::triggered, this, &MainWindow::onForwardClicked);
  connect(m_urlEdit, &QLineEdit::returnPressed, this, &MainWindow::onGoClicked);

  connect(&m_navigator, &Navigator::deckReady, this, &MainWindow::onDeckReady);
  connect(&m_navigator, &Navigator::loadingStarted, this, &MainWindow::onLoadStarted);
  connect(&m_navigator, &Navigator::loadingFinished, this, &MainWindow::onLoadFinished);
  connect(&m_navigator, &Navigator::loadError, this, &MainWindow::onLoadError);
  connect(&m_navigator, &Navigator::parseWarnings, this, &MainWindow::onParseWarnings);
  connect(&m_navigator, &Navigator::logMessage, this, &MainWindow::onLogMessage);
  connect(&m_navigator, &Navigator::responseDetails, this, &MainWindow::onResponseDetails);

  connect(m_documentView, &DocumentView::linkActivated, this, &MainWindow::onLinkActivated);
  connect(m_documentView, &DocumentView::setVarRequested, this, &MainWindow::onSetVarRequested);
  connect(m_actionsPanel, &ActionsPanel::actionSelected, this, &MainWindow::onActionSelected);

  updateHistoryButtons();
}

void MainWindow::onGoClicked() {
  QUrl url = QUrl::fromUserInput(m_urlEdit->text().trimmed());
  if (!url.isValid()) {
    m_statusLabel->setText(QStringLiteral("Invalid URL"));
    return;
  }
  m_navigator.loadUrl(url);
}

void MainWindow::onRefreshClicked() {
  m_navigator.reload();
}

void MainWindow::onBackClicked() {
  m_navigator.back();
  updateHistoryButtons();
}

void MainWindow::onForwardClicked() {
  m_navigator.forward();
  updateHistoryButtons();
}

void MainWindow::onDeckReady(const WmlDeck &deck, const QString &cardId) {
  if (!deck.cards.contains(cardId)) {
    return;
  }
  const WmlCard &card = deck.cards.value(cardId);
  applySetVars(deck.templateNodes);
  applySetVars(card.nodes);
  m_documentView->renderCard(deck, card, m_navigator.variables());
  m_actionsPanel->setActions(mergedActions(deck, card));
  m_debugPanel->setDeck(deck);

  if (!card.onEnterForward.href.isEmpty()) {
    m_navigator.executeGo(card.onEnterForward, m_documentView->formValues());
  }

  m_urlEdit->setText(deck.url.toString());
  updateHistoryButtons();
}

void MainWindow::onLinkActivated(const LinkTarget &target) {
  if (!target.go.href.isEmpty()) {
    m_navigator.executeGo(target.go, m_documentView->formValues());
    return;
  }

  if (target.href.startsWith('#')) {
    m_navigator.goToCard(target.href.mid(1));
  } else if (!target.href.isEmpty()) {
    m_navigator.loadUrl(QUrl(target.href));
  }
}

void MainWindow::onActionSelected(const WmlAction &action) {
  m_navigator.executeGo(action, m_documentView->formValues());
}

void MainWindow::onLoadStarted(const QUrl &url) {
  m_statusLabel->setText(QStringLiteral("Loading %1 ...").arg(url.toString()));
}

void MainWindow::onLoadFinished(const QUrl &url) {
  m_statusLabel->setText(QStringLiteral("Loaded %1").arg(url.toString()));
}

void MainWindow::onLoadError(const QUrl &url, const QString &message) {
  m_statusLabel->setText(QStringLiteral("Error loading %1: %2").arg(url.toString(), message));
  m_debugPanel->appendLog(QStringLiteral("Error: %1").arg(message));
}

void MainWindow::onParseWarnings(const QVector<WmlParseWarning> &warnings) {
  m_debugPanel->addWarnings(warnings);
}

void MainWindow::onSetVarRequested(const QString &name, const QString &value) {
  if (!name.isEmpty()) {
    m_navigator.setVariable(name, value);
  }
}

void MainWindow::onLogMessage(const QString &message) {
  m_debugPanel->appendLog(message);
}

void MainWindow::onResponseDetails(const QString &headers, const QString &body) {
  m_debugPanel->setResponseDetails(headers, body);
}

void MainWindow::updateHistoryButtons() {
  m_backAction->setEnabled(m_navigator.canGoBack());
  m_forwardAction->setEnabled(m_navigator.canGoForward());
}

QVector<WmlAction> MainWindow::mergedActions(const WmlDeck &deck, const WmlCard &card) const {
  QVector<WmlAction> actions = deck.templateActions;
  actions += card.actions;
  return actions;
}

void MainWindow::applySetVars(const QVector<WmlNode> &nodes) {
  for (const auto &node : nodes) {
    if (node.tag.toLower() == QLatin1String("setvar")) {
      QString name = node.attributes.value(QStringLiteral("name"));
      QString value = m_navigator.variables().substitute(node.attributes.value(QStringLiteral("value")));
      if (!name.isEmpty()) {
        m_navigator.setVariable(name, value);
      }
    }
    if (!node.children.isEmpty()) {
      applySetVars(node.children);
    }
  }
}

} // namespace retroWap
