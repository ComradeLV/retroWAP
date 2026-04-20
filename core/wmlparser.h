#pragma once

#include "wmlmodel.h"
#include <QByteArray>
#include <QVector>
#include <QXmlStreamReader>

namespace retroWap {

struct WmlParseWarning {
  QString message;
};

class WmlParser {
public:
  WmlDeck parse(const QByteArray &data, const QUrl &baseUrl, QVector<WmlParseWarning> *warnings = nullptr);

private:
  WmlNode parseNode(QXmlStreamReader &reader, QVector<WmlParseWarning> *warnings);
  QVector<WmlNode> parseChildren(QXmlStreamReader &reader, const QString &untilTag, QVector<WmlParseWarning> *warnings);
  WmlAction parseDo(QXmlStreamReader &reader, QVector<WmlParseWarning> *warnings);
  GoSpec parseGo(QXmlStreamReader &reader, QVector<WmlParseWarning> *warnings);
  void readToEnd(QXmlStreamReader &reader, const QString &tagName, QVector<WmlParseWarning> *warnings);
};

} // namespace retroWap
