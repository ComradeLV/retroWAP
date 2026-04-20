#include "debugpanel.h"

#include <QVBoxLayout>

namespace retroWap {

DebugPanel::DebugPanel(QWidget *parent) : QWidget(parent) {
  QVBoxLayout *layout = new QVBoxLayout(this);
  QTabWidget *tabs = new QTabWidget(this);

  m_logView = new QTextEdit;
  m_logView->setReadOnly(true);

  m_responseView = new QTextEdit;
  m_responseView->setReadOnly(true);

  m_warningView = new QTextEdit;
  m_warningView->setReadOnly(true);

  m_deckTree = new QTreeWidget;
  m_deckTree->setHeaderLabels({QStringLiteral("Deck"), QStringLiteral("Details")});

  tabs->addTab(m_logView, QStringLiteral("Logs"));
  tabs->addTab(m_responseView, QStringLiteral("Response"));
  tabs->addTab(m_deckTree, QStringLiteral("Deck"));
  tabs->addTab(m_warningView, QStringLiteral("Warnings"));

  layout->addWidget(tabs);
}

void DebugPanel::appendLog(const QString &message) {
  m_logView->append(message);
}

void DebugPanel::setResponseDetails(const QString &headers, const QString &body) {
  m_responseView->setPlainText(QStringLiteral("%1\n\n%2").arg(headers, body));
}

void DebugPanel::setDeck(const WmlDeck &deck) {
  m_deckTree->clear();
  QTreeWidgetItem *root = new QTreeWidgetItem(m_deckTree, {deck.url.toString(), QStringLiteral("Deck")});
  for (auto it = deck.cards.cbegin(); it != deck.cards.cend(); ++it) {
    const WmlCard &card = it.value();
    QTreeWidgetItem *cardItem = new QTreeWidgetItem(root, {card.id, card.title});
    cardItem->addChild(new QTreeWidgetItem({QStringLiteral("Nodes"), QString::number(card.nodes.size())}));
    cardItem->addChild(new QTreeWidgetItem({QStringLiteral("Actions"), QString::number(card.actions.size())}));
  }
  root->setExpanded(true);
}

void DebugPanel::addWarnings(const QVector<WmlParseWarning> &warnings) {
  for (const auto &warning : warnings) {
    m_warningView->append(warning.message);
  }
}

} // namespace retroWap
