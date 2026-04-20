#pragma once

#include "wmlmodel.h"
#include "wmlparser.h"
#include "wmlvariables.h"

#include <QObject>
#include <QNetworkAccessManager>
#include <QUrlQuery>

namespace retroWap {

class Navigator : public QObject {
  Q_OBJECT

public:
  explicit Navigator(QObject *parent = nullptr);

  void loadUrl(const QUrl &url);
  void reload();
  void goToCard(const QString &cardId, bool addHistoryEntryFlag = false);
  void executeGo(const WmlAction &action, const QMap<QString, QStringList> &formValues);
  void executeGo(const GoSpec &go, const QMap<QString, QStringList> &formValues);

  bool canGoBack() const;
  bool canGoForward() const;
  void back();
  void forward();

  const WmlDeck &deck() const;
  const WmlVariables &variables() const;
  void setVariable(const QString &name, const QString &value);

signals:
  void loadingStarted(const QUrl &url);
  void loadingFinished(const QUrl &url);
  void loadError(const QUrl &url, const QString &message);
  void deckReady(const WmlDeck &deck, const QString &cardId);
  void parseWarnings(const QVector<WmlParseWarning> &warnings);
  void logMessage(const QString &message);
  void responseDetails(const QString &headers, const QString &body);

private slots:
  void onReplyFinished();

private:
  void fetch(const QUrl &url, const QString &method, const QUrlQuery &query, bool addHistoryEntryFlag);
  void resolveAndNavigate(const QUrl &target, bool addHistoryEntryFlag);
  QString resolveCardId(const QUrl &url) const;
  void addHistoryEntry(const QUrl &url);

  QNetworkAccessManager m_manager;
  QNetworkReply *m_reply = nullptr;
  WmlDeck m_deck;
  QString m_currentCardId;
  QVector<QUrl> m_history;
  int m_historyIndex = -1;
  WmlVariables m_variables;
  QUrl m_pendingUrl;
  QString m_pendingMethod;
};

} // namespace retroWap
