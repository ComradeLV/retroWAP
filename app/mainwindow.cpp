#include "mainwindow.h"

#include "combostyle.h"

#include <QActionGroup>
#include <algorithm>
#include <QDockWidget>
#include <QFileDialog>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QSaveFile>
#include <QSettings>
#include <QStatusBar>
#include <QStyle>
#include <QStyleFactory>

namespace retroWap {

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
  setWindowTitle(QStringLiteral("retroWAP"));
  resize(980, 720);

  m_toolbar = addToolBar(QStringLiteral("Navigation"));
  m_toolbar->setMovable(false);

  m_backAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_ArrowBack), QStringLiteral("Back"));
  m_forwardAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_ArrowForward), QStringLiteral("Forward"));
  m_refreshAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_BrowserReload), QStringLiteral("Refresh"));
  m_homeAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_DirHomeIcon), QStringLiteral("Home"));
  m_bookmarkAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_DialogSaveButton), QStringLiteral("Bookmark"));

  m_urlEdit = new QLineEdit(this);
  m_urlEdit->setPlaceholderText(QStringLiteral("Enter WML URL"));
  m_urlEdit->setClearButtonEnabled(true);
  m_urlEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  m_toolbar->addWidget(m_urlEdit);

  m_goAction = m_toolbar->addAction(style()->standardIcon(QStyle::SP_ArrowForward), QStringLiteral("Go"));

  m_documentView = new DocumentView(this);
  setCentralWidget(m_documentView);
  if (QStyle *fusion = QStyleFactory::create(QStringLiteral("Fusion"))) {
    auto *comboStyle = new ComboArrowStyle(fusion);
    fusion->setParent(comboStyle);
    comboStyle->setParent(m_documentView);
    m_documentView->setStyle(comboStyle);
  }
  m_defaultFontPointSize = m_documentView->font().pointSize();

  QSettings settings(QStringLiteral("retroWAP"), QStringLiteral("retroWAP"));
  m_currentThemeId = settings.value(QStringLiteral("theme/id"), QStringLiteral("default")).toString();
  m_fontPointSize = settings.value(QStringLiteral("theme/fontPointSize"), m_defaultFontPointSize).toInt();
  applyFontSize(m_fontPointSize);

  m_actionsPanel = new ActionsPanel(this);
  m_actionsDock = new QDockWidget(QStringLiteral("Actions"), this);
  m_actionsDock->setWidget(m_actionsPanel);
  addDockWidget(Qt::RightDockWidgetArea, m_actionsDock);

  m_bookmarksPanel = new BookmarksPanel(this);
  m_bookmarksDock = new QDockWidget(QStringLiteral("Bookmarks"), this);
  m_bookmarksDock->setWidget(m_bookmarksPanel);
  addDockWidget(Qt::RightDockWidgetArea, m_bookmarksDock);
  splitDockWidget(m_actionsDock, m_bookmarksDock, Qt::Vertical);

  m_debugPanel = new DebugPanel(this);
  m_debugDock = new QDockWidget(QStringLiteral("Debug"), this);
  m_debugDock->setWidget(m_debugPanel);
  addDockWidget(Qt::BottomDockWidgetArea, m_debugDock);

  m_statusLabel = new QLabel(QStringLiteral("Ready"));
  statusBar()->addWidget(m_statusLabel, 1);

  QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("File"));
  QAction *savePageAsAction = fileMenu->addAction(QStringLiteral("Save Page As..."));
  connect(savePageAsAction, &QAction::triggered, this, &MainWindow::onSavePageAs);
  QAction *exitAction = fileMenu->addAction(QStringLiteral("Exit"));
  connect(exitAction, &QAction::triggered, this, &QWidget::close);

  QMenu *viewMenu = menuBar()->addMenu(QStringLiteral("View"));
  QAction *actionsToggle = viewMenu->addAction(QStringLiteral("Actions"));
  actionsToggle->setCheckable(true);
  actionsToggle->setChecked(true);
  connect(actionsToggle, &QAction::toggled, m_actionsDock, &QDockWidget::setVisible);
  connect(m_actionsDock, &QDockWidget::visibilityChanged, actionsToggle, &QAction::setChecked);

  QAction *bookmarksToggle = viewMenu->addAction(QStringLiteral("Bookmarks"));
  bookmarksToggle->setCheckable(true);
  bookmarksToggle->setChecked(true);
  connect(bookmarksToggle, &QAction::toggled, m_bookmarksDock, &QDockWidget::setVisible);
  connect(m_bookmarksDock, &QDockWidget::visibilityChanged, bookmarksToggle, &QAction::setChecked);

  QAction *debugToggle = viewMenu->addAction(QStringLiteral("Debug"));
  debugToggle->setCheckable(true);
  debugToggle->setChecked(true);
  connect(debugToggle, &QAction::toggled, m_debugDock, &QDockWidget::setVisible);
  connect(m_debugDock, &QDockWidget::visibilityChanged, debugToggle, &QAction::setChecked);

  QMenu *optionsMenu = menuBar()->addMenu(QStringLiteral("Options"));
  QMenu *themeMenu = optionsMenu->addMenu(QStringLiteral("Theme"));
  QActionGroup *themeGroup = new QActionGroup(this);
  QString themeError;
  m_themes = ThemeManager::loadThemes(&themeError);
  if (m_themes.isEmpty()) {
    themeMenu->addAction(QStringLiteral("No themes found"))->setEnabled(false);
    if (!themeError.isEmpty()) {
      m_statusLabel->setText(themeError);
    }
  } else {
    bool appliedTheme = false;
    for (const auto &theme : m_themes) {
      QAction *action = themeMenu->addAction(theme.name);
      action->setCheckable(true);
      action->setData(theme.id);
      themeGroup->addAction(action);
      connect(action, &QAction::triggered, this, [this, theme]() {
        applyTheme(theme.id);
      });
      if (theme.id == m_currentThemeId) {
        action->setChecked(true);
        applyTheme(theme.id);
        appliedTheme = true;
      }
    }
    if (!appliedTheme && !m_themes.isEmpty()) {
      const int defaultIndex = std::find_if(m_themes.begin(), m_themes.end(),
                                            [](const ThemeDefinition &theme) {
                                              return theme.id == QLatin1String("default");
                                            }) - m_themes.begin();
      const int index = (defaultIndex >= 0 && defaultIndex < m_themes.size()) ? defaultIndex : 0;
      themeGroup->actions().at(index)->setChecked(true);
      applyTheme(m_themes.at(index).id);
    }
  }

  optionsMenu->addSeparator();
  QAction *increaseFont = optionsMenu->addAction(QStringLiteral("Increase Font"));
  QAction *decreaseFont = optionsMenu->addAction(QStringLiteral("Decrease Font"));
  increaseFont->setShortcut(QKeySequence::ZoomIn);
  increaseFont->setShortcutContext(Qt::ApplicationShortcut);
  decreaseFont->setShortcut(QKeySequence::ZoomOut);
  decreaseFont->setShortcutContext(Qt::ApplicationShortcut);
  connect(increaseFont, &QAction::triggered, this, &MainWindow::onIncreaseFontSize);
  connect(decreaseFont, &QAction::triggered, this, &MainWindow::onDecreaseFontSize);

  connect(m_goAction, &QAction::triggered, this, &MainWindow::onGoClicked);
  connect(m_refreshAction, &QAction::triggered, this, &MainWindow::onRefreshClicked);
  connect(m_backAction, &QAction::triggered, this, &MainWindow::onBackClicked);
  connect(m_forwardAction, &QAction::triggered, this, &MainWindow::onForwardClicked);
  connect(m_homeAction, &QAction::triggered, this, &MainWindow::onHomeClicked);
  connect(m_bookmarkAction, &QAction::triggered, this, &MainWindow::onAddBookmark);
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
  connect(m_bookmarksPanel, &BookmarksPanel::bookmarkActivated, this, &MainWindow::onBookmarkActivated);
  connect(m_bookmarksPanel, &BookmarksPanel::editRequested, this, &MainWindow::onBookmarkEditRequested);
  connect(m_bookmarksPanel, &BookmarksPanel::removeRequested, this, &MainWindow::onBookmarkRemoveRequested);
  connect(&m_bookmarkManager, &BookmarkManager::bookmarksChanged, this, &MainWindow::onBookmarksChanged);

  onBookmarksChanged();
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
    QString message;
    if (deck.cards.isEmpty()) {
      message = QStringLiteral("Cannot load site %1.\nNo cards found in deck.").arg(deck.url.toString());
    } else {
      message = QStringLiteral("Cannot load site %1.\nCard not found: %2").arg(deck.url.toString(), cardId);
    }
    m_statusLabel->setText(message);
    m_documentView->showMessage(message);
    return;
  }
  const WmlCard &card = deck.cards.value(cardId);
  applySetVars(deck.templateNodes);
  applySetVars(card.nodes);
  m_currentTitle = card.title;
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
    m_navigator.goToCard(target.href.mid(1), true);
  } else if (!target.href.isEmpty()) {
    m_navigator.loadUrl(QUrl(target.href));
  }
}

void MainWindow::onActionSelected(const WmlAction &action) {
  m_navigator.executeGo(action, m_documentView->formValues());
}

void MainWindow::onLoadStarted(const QUrl &url) {
  m_statusLabel->setText(QStringLiteral("Loading %1 ...").arg(url.toString()));
  m_documentView->showMessage(QStringLiteral("Loading %1 ...").arg(url.toString()));
}

void MainWindow::onLoadFinished(const QUrl &url) {
  m_statusLabel->setText(QStringLiteral("Loaded %1").arg(url.toString()));
}

void MainWindow::onLoadError(const QUrl &url, const QString &message) {
  m_statusLabel->setText(QStringLiteral("Error loading %1: %2").arg(url.toString(), message));
  m_debugPanel->appendLog(QStringLiteral("Error: %1").arg(message));
  m_documentView->showMessage(QStringLiteral("Cannot load site %1.\n%2").arg(url.toString(), message));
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
  m_lastResponseBody = body;
}

void MainWindow::onAddBookmark() {
  QUrl currentUrl = QUrl::fromUserInput(m_urlEdit->text().trimmed());
  if (!currentUrl.isValid() || currentUrl.isEmpty()) {
    m_statusLabel->setText(QStringLiteral("No valid URL to bookmark."));
    return;
  }

  BookmarksDialog dialog(this);
  BookmarkEntry entry;
  entry.url = currentUrl;
  entry.name = m_currentTitle.isEmpty() ? currentUrl.toString() : m_currentTitle;
  dialog.setEntry(entry);
  if (dialog.exec() == QDialog::Accepted) {
    BookmarkEntry result = dialog.entry();
    if (result.name.isEmpty()) {
      result.name = result.url.toString();
    }
    if (result.url.isValid() && !result.url.isEmpty()) {
      m_bookmarkManager.addOrUpdate(result);
    }
  }
}

void MainWindow::onHomeClicked() {
  QUrl homeUrl = m_bookmarkManager.homeUrl();
  if (!homeUrl.isEmpty()) {
    m_navigator.loadUrl(homeUrl);
  } else {
    m_statusLabel->setText(QStringLiteral("No Home page set."));
  }
}

void MainWindow::onBookmarkActivated(int index) {
  const QList<BookmarkEntry> entries = m_bookmarkManager.entries();
  if (index < 0 || index >= entries.size()) {
    return;
  }
  m_navigator.loadUrl(entries.at(index).url);
}

void MainWindow::onBookmarkEditRequested(int index) {
  QList<BookmarkEntry> entries = m_bookmarkManager.entries();
  if (index < 0 || index >= entries.size()) {
    return;
  }
  BookmarksDialog dialog(this);
  dialog.setEntry(entries.at(index));
  if (dialog.exec() == QDialog::Accepted) {
    BookmarkEntry result = dialog.entry();
    if (result.name.isEmpty()) {
      result.name = result.url.toString();
    }
    if (result.url.isValid() && !result.url.isEmpty()) {
      m_bookmarkManager.addOrUpdate(result);
    }
  }
}

void MainWindow::onBookmarkRemoveRequested(int index) {
  m_bookmarkManager.removeAt(index);
}

void MainWindow::onBookmarksChanged() {
  const QIcon homeIcon = style()->standardIcon(QStyle::SP_DirHomeIcon);
  m_bookmarksPanel->setBookmarks(m_bookmarkManager.entries(), homeIcon);
}

void MainWindow::onIncreaseFontSize() {
  applyFontSize(m_fontPointSize + 1);
}

void MainWindow::onDecreaseFontSize() {
  applyFontSize(m_fontPointSize - 1);
}

void MainWindow::onSavePageAs() {
  if (m_lastResponseBody.isEmpty()) {
    m_statusLabel->setText(QStringLiteral("No page data to save."));
    return;
  }

  QString defaultName = m_navigator.deck().url.fileName();
  if (defaultName.isEmpty()) {
    defaultName = QStringLiteral("page.wml");
  }

  QString path = QFileDialog::getSaveFileName(
      this,
      QStringLiteral("Save Page As"),
      defaultName,
      QStringLiteral("WML Files (*.wml);;All Files (*)"));

  if (path.isEmpty()) {
    return;
  }

  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    m_statusLabel->setText(QStringLiteral("Failed to open file for writing."));
    return;
  }

  file.write(m_lastResponseBody.toUtf8());
  if (!file.commit()) {
    m_statusLabel->setText(QStringLiteral("Failed to save file."));
    return;
  }
  m_statusLabel->setText(QStringLiteral("Saved %1").arg(path));
}

void MainWindow::applyTheme(const QString &themeId) {
  if (!m_documentView) {
    return;
  }
  for (const auto &theme : m_themes) {
    if (theme.id == themeId) {
      m_baseThemeQss = theme.qss;
      refreshTheme();
      m_currentThemeId = themeId;
      savePreferences();
      return;
    }
  }
}

void MainWindow::applyFontSize(int pointSize) {
  if (!m_documentView) {
    return;
  }
  const int minSize = 9;
  const int maxSize = 24;
  int clamped = qBound(minSize, pointSize, maxSize);
  if (clamped <= 0) {
    clamped = m_defaultFontPointSize > 0 ? m_defaultFontPointSize : 12;
  }
  m_fontPointSize = clamped;

  refreshTheme();
  savePreferences();
}

void MainWindow::refreshTheme() {
  if (!m_documentView) {
    return;
  }
  QString qss = m_baseThemeQss;
  if (m_fontPointSize > 0) {
    qss.append(QStringLiteral("\n* { font-size: %1pt; }").arg(m_fontPointSize));
  }
  m_documentView->setStyleSheet(qss);
}

void MainWindow::savePreferences() const {
  QSettings settings(QStringLiteral("retroWAP"), QStringLiteral("retroWAP"));
  settings.setValue(QStringLiteral("theme/id"), m_currentThemeId);
  settings.setValue(QStringLiteral("theme/fontPointSize"), m_fontPointSize);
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
