#pragma once

#include <QMap>
#include <QUrl>
#include <QVector>
#include <QString>

namespace retroWap {

struct GoSpec {
  QString href;
  QString method;
  QMap<QString, QString> postFields;
};

struct WmlAction {
  QString type;
  QString label;
  GoSpec go;
};

struct WmlNode {
  QString tag;
  QString text;
  QMap<QString, QString> attributes;
  QVector<WmlNode> children;
};

struct WmlCard {
  QString id;
  QString title;
  QVector<WmlNode> nodes;
  QVector<WmlAction> actions;
  QMap<QString, QString> variables;
  GoSpec onEnterForward;
};

struct WmlDeck {
  QUrl url;
  QMap<QString, WmlCard> cards;
  QString defaultCardId;
  QVector<WmlNode> templateNodes;
  QVector<WmlAction> templateActions;
};

} // namespace retroWap
