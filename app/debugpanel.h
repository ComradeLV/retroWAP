#pragma once

#include "../core/wmlmodel.h"
#include "../core/wmlparser.h"

#include <QTabWidget>
#include <QTextEdit>
#include <QTreeWidget>

namespace retroWap {

class DebugPanel : public QWidget {
  Q_OBJECT

public:
  explicit DebugPanel(QWidget *parent = nullptr);

  void appendLog(const QString &message);
  void setResponseDetails(const QString &headers, const QString &body);
  void setDeck(const WmlDeck &deck);
  void addWarnings(const QVector<WmlParseWarning> &warnings);

private:
  QTextEdit *m_logView;
  QTextEdit *m_responseView;
  QTextEdit *m_warningView;
  QTreeWidget *m_deckTree;
};

} // namespace retroWap
