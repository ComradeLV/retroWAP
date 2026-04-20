#include "navigator.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>

namespace retroWap {

Navigator::Navigator(QObject *parent) : QObject(parent) {}

void Navigator::loadUrl(const QUrl &url) {
  resolveAndNavigate(url, true);
}

void Navigator::reload() {
  if (!m_deck.url.isEmpty()) {
    fetch(m_deck.url, QStringLiteral("get"), QUrlQuery(), false);
  }
}

void Navigator::goToCard(const QString &cardId, bool addHistoryEntryFlag) {
  if (!m_deck.cards.contains(cardId)) {
    emit loadError(m_deck.url, QStringLiteral("Card not found: %1").arg(cardId));
    return;
  }
  if (addHistoryEntryFlag) {
    QUrl cardUrl = m_deck.url;
    cardUrl.setFragment(cardId);
    addHistoryEntry(cardUrl);
  }
  m_currentCardId = cardId;
  emit deckReady(m_deck, m_currentCardId);
}

void Navigator::executeGo(const WmlAction &action, const QMap<QString, QStringList> &formValues) {
  if (action.type == QLatin1String("prev")) {
    back();
    return;
  }
  executeGo(action.go, formValues);
}

void Navigator::executeGo(const GoSpec &go, const QMap<QString, QStringList> &formValues) {
  if (go.href.isEmpty()) {
    return;
  }
  QString resolvedHref = m_variables.evaluateUri(go.href);
  if (resolvedHref.startsWith('#')) {
    goToCard(resolvedHref.mid(1), true);
    return;
  }
  QUrl url = m_deck.url.resolved(QUrl(resolvedHref));
  QUrlQuery query;
  for (auto it = go.postFields.cbegin(); it != go.postFields.cend(); ++it) {
    query.addQueryItem(it.key(), m_variables.evaluate(it.value()));
  }
  for (auto it = formValues.cbegin(); it != formValues.cend(); ++it) {
    for (const auto &value : it.value()) {
      query.addQueryItem(it.key(), value);
    }
  }
  fetch(url, go.method, query, true);
}

bool Navigator::canGoBack() const {
  return m_historyIndex > 0 && m_historyIndex < m_history.size();
}

bool Navigator::canGoForward() const {
  return m_historyIndex >= 0 && m_historyIndex < m_history.size() - 1;
}

void Navigator::back() {
  if (!canGoBack()) {
    return;
  }
  m_historyIndex--;
  if (m_historyIndex < 0 || m_historyIndex >= m_history.size()) {
    return;
  }
  resolveAndNavigate(m_history.at(m_historyIndex), false);
}

void Navigator::forward() {
  if (!canGoForward()) {
    return;
  }
  m_historyIndex++;
  if (m_historyIndex < 0 || m_historyIndex >= m_history.size()) {
    return;
  }
  resolveAndNavigate(m_history.at(m_historyIndex), false);
}

const WmlDeck &Navigator::deck() const {
  return m_deck;
}

const WmlVariables &Navigator::variables() const {
  return m_variables;
}

void Navigator::setVariable(const QString &name, const QString &value) {
  m_variables.set(name, value);
}

void Navigator::fetch(const QUrl &url, const QString &method, const QUrlQuery &query, bool addHistoryEntryFlag) {
  if (m_reply) {
    m_reply->abort();
    m_reply->deleteLater();
  }

  m_pendingUrl = url;
  m_pendingMethod = method.toLower();
  QNetworkRequest request(url);

  emit loadingStarted(url);
  emit logMessage(QStringLiteral("Fetching %1 (%2)").arg(url.toString(), m_pendingMethod));

  if (m_pendingMethod == QLatin1String("post")) {
    QByteArray payload = query.query(QUrl::FullyEncoded).toUtf8();
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    m_reply = m_manager.post(request, payload);
  } else {
    QUrl resolvedUrl = url;
    if (!query.isEmpty()) {
      QUrlQuery mergedQuery(resolvedUrl);
      const auto queryItems = query.queryItems();
      for (const auto &item : queryItems) {
        mergedQuery.addQueryItem(item.first, item.second);
      }
      resolvedUrl.setQuery(mergedQuery);
      request.setUrl(resolvedUrl);
    }
    m_reply = m_manager.get(request);
  }

  if (addHistoryEntryFlag) {
    QUrl historyUrl = url;
    if (m_pendingMethod != QLatin1String("post")) {
      historyUrl = request.url();
    }
    addHistoryEntry(historyUrl);
  }

  connect(m_reply, &QNetworkReply::finished, this, &Navigator::onReplyFinished);
}

void Navigator::resolveAndNavigate(const QUrl &target, bool addHistoryEntryFlag) {
  QUrl url = target;
  if (url.isRelative() && !m_deck.url.isEmpty()) {
    url = m_deck.url.resolved(url);
  }

  const QString fragment = url.fragment();
  if (!fragment.isEmpty() && url.adjusted(QUrl::RemoveFragment) == m_deck.url.adjusted(QUrl::RemoveFragment)) {
    goToCard(fragment, addHistoryEntryFlag);
    return;
  }

  fetch(url.adjusted(QUrl::RemoveFragment), QStringLiteral("get"), QUrlQuery(), addHistoryEntryFlag);
}

void Navigator::addHistoryEntry(const QUrl &url) {
  if (m_historyIndex < m_history.size() - 1) {
    m_history = m_history.mid(0, m_historyIndex + 1);
  }
  m_history.append(url);
  m_historyIndex = m_history.size() - 1;
}

QString Navigator::resolveCardId(const QUrl &url) const {
  QString fragment = url.fragment();
  if (!fragment.isEmpty()) {
    return fragment;
  }
  return m_deck.defaultCardId;
}

void Navigator::onReplyFinished() {
  if (!m_reply) {
    return;
  }
  QNetworkReply *reply = m_reply;
  m_reply = nullptr;

  QByteArray payload = reply->readAll();
  QUrl finalUrl = reply->url();
  QString contentType = reply->header(QNetworkRequest::ContentTypeHeader).toString();

  if (reply->error() != QNetworkReply::NoError) {
    emit loadError(finalUrl, reply->errorString());
    emit loadingFinished(finalUrl);
    reply->deleteLater();
    return;
  }

  QStringList headerLines;
  const auto rawHeaders = reply->rawHeaderList();
  for (const auto &header : rawHeaders) {
    headerLines.append(QStringLiteral("%1: %2").arg(QString::fromUtf8(header), QString::fromUtf8(reply->rawHeader(header))));
  }
  emit responseDetails(headerLines.join('\n'), QString::fromUtf8(payload));

  emit logMessage(QStringLiteral("Response %1 (%2 bytes, %3)").arg(finalUrl.toString()).arg(payload.size()).arg(contentType));

  QVector<WmlParseWarning> warnings;
  WmlParser parser;
  m_deck = parser.parse(payload, finalUrl, &warnings);
  if (!warnings.isEmpty()) {
    emit parseWarnings(warnings);
  }

  m_currentCardId = resolveCardId(finalUrl);
  if (!m_deck.cards.contains(m_currentCardId)) {
    m_currentCardId = m_deck.defaultCardId;
  }

  emit deckReady(m_deck, m_currentCardId);
  emit loadingFinished(finalUrl);

  reply->deleteLater();
}

} // namespace retroWap
