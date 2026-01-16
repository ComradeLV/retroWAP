#include "wmlparser.h"

#include <QXmlStreamReader>

namespace retroWap {

static QString attrValue(const QXmlStreamAttributes &attrs, const QString &name) {
  return attrs.hasAttribute(name) ? attrs.value(name).toString() : QString();
}

static QByteArray sanitizedPayload(const QByteArray &data, QVector<WmlParseWarning> *warnings) {
  QByteArray payload = data;
  QByteArray lower = payload.toLower();
  const QByteArray marker("<wml");
  int index = lower.indexOf(marker);
  if (index > 0) {
    payload = payload.mid(index);
    if (warnings) {
      warnings->append({QStringLiteral("Trimmed content before <wml> root element for tolerant parsing.")});
    }
  }
  return payload;
}

WmlDeck WmlParser::parse(const QByteArray &data, const QUrl &baseUrl, QVector<WmlParseWarning> *warnings) {
  WmlDeck deck;
  deck.url = baseUrl;
  QByteArray payload = sanitizedPayload(data, warnings);
  QXmlStreamReader reader(payload);

  while (!reader.atEnd()) {
    reader.readNext();
    if (reader.isStartElement()) {
      if (reader.name() == QLatin1String("wml")) {
        break;
      }
    }
  }

  while (!reader.atEnd()) {
    reader.readNext();
    if (reader.isStartElement()) {
      const QString tag = reader.name().toString();
      if (tag == QLatin1String("card")) {
        WmlCard card;
        card.id = attrValue(reader.attributes(), QLatin1String("id"));
        card.title = attrValue(reader.attributes(), QLatin1String("title"));
        if (deck.defaultCardId.isEmpty()) {
          deck.defaultCardId = card.id;
        }

        while (!reader.atEnd()) {
          reader.readNext();
          if (reader.isStartElement()) {
            const QString innerTag = reader.name().toString();
            if (innerTag == QLatin1String("do")) {
              card.actions.append(parseDo(reader, warnings));
            } else if (innerTag == QLatin1String("onevent")) {
              QString type = attrValue(reader.attributes(), QLatin1String("type"));
              if (type == QLatin1String("onenterforward")) {
                while (!reader.atEnd()) {
                  reader.readNext();
                  if (reader.isStartElement() && reader.name() == QLatin1String("go")) {
                    card.onEnterForward = parseGo(reader, warnings);
                  } else if (reader.isEndElement() && reader.name() == QLatin1String("onevent")) {
                    break;
                  }
                }
              } else {
                readToEnd(reader, QLatin1String("onevent"), warnings);
              }
            } else {
              card.nodes.append(parseNode(reader, warnings));
            }
          } else if (reader.isEndElement() && reader.name() == QLatin1String("card")) {
            break;
          }
        }

        if (card.id.isEmpty()) {
          card.id = QString::number(deck.cards.size() + 1);
        }
        deck.cards.insert(card.id, card);
      } else if (tag == QLatin1String("template")) {
        while (!reader.atEnd()) {
          reader.readNext();
          if (reader.isStartElement()) {
            if (reader.name() == QLatin1String("do")) {
              deck.templateActions.append(parseDo(reader, warnings));
            } else {
              deck.templateNodes.append(parseNode(reader, warnings));
            }
          } else if (reader.isEndElement() && reader.name() == QLatin1String("template")) {
            break;
          }
        }
      } else if (tag == QLatin1String("head")) {
        readToEnd(reader, QLatin1String("head"), warnings);
      } else {
        if (warnings) {
          warnings->append({QStringLiteral("Unsupported top-level tag: %1").arg(tag)});
        }
        readToEnd(reader, tag, warnings);
      }
    }
  }

  if (reader.hasError() && warnings) {
    warnings->append({QStringLiteral("Parse error: %1").arg(reader.errorString())});
  }

  return deck;
}

WmlNode WmlParser::parseNode(QXmlStreamReader &reader, QVector<WmlParseWarning> *warnings) {
  WmlNode node;
  node.tag = reader.name().toString();
  for (const auto &attr : reader.attributes()) {
    node.attributes.insert(attr.name().toString(), attr.value().toString());
  }

  while (!reader.atEnd()) {
    reader.readNext();
    if (reader.isStartElement()) {
      node.children.append(parseNode(reader, warnings));
    } else if (reader.isCharacters() && !reader.isWhitespace()) {
      WmlNode textNode;
      textNode.tag = QStringLiteral("#text");
      textNode.text = reader.text().toString();
      node.children.append(textNode);
    } else if (reader.isEndElement() && reader.name() == node.tag) {
      break;
    }
  }

  return node;
}

QVector<WmlNode> WmlParser::parseChildren(QXmlStreamReader &reader, const QString &untilTag, QVector<WmlParseWarning> *warnings) {
  QVector<WmlNode> nodes;
  while (!reader.atEnd()) {
    reader.readNext();
    if (reader.isStartElement()) {
      nodes.append(parseNode(reader, warnings));
    } else if (reader.isEndElement() && reader.name() == untilTag) {
      break;
    }
  }
  return nodes;
}

WmlAction WmlParser::parseDo(QXmlStreamReader &reader, QVector<WmlParseWarning> *warnings) {
  WmlAction action;
  action.type = attrValue(reader.attributes(), QLatin1String("type"));
  action.label = attrValue(reader.attributes(), QLatin1String("label"));

  while (!reader.atEnd()) {
    reader.readNext();
    if (reader.isStartElement() && reader.name() == QLatin1String("go")) {
      action.go = parseGo(reader, warnings);
    } else if (reader.isEndElement() && reader.name() == QLatin1String("do")) {
      break;
    }
  }

  if (action.label.isEmpty()) {
    action.label = action.type.isEmpty() ? QStringLiteral("Action") : action.type;
  }

  return action;
}

GoSpec WmlParser::parseGo(QXmlStreamReader &reader, QVector<WmlParseWarning> *warnings) {
  GoSpec go;
  go.href = attrValue(reader.attributes(), QLatin1String("href"));
  go.method = attrValue(reader.attributes(), QLatin1String("method"));
  if (go.method.isEmpty()) {
    go.method = QStringLiteral("get");
  }

  while (!reader.atEnd()) {
    reader.readNext();
    if (reader.isStartElement()) {
      if (reader.name() == QLatin1String("postfield")) {
        const QString name = attrValue(reader.attributes(), QLatin1String("name"));
        const QString value = attrValue(reader.attributes(), QLatin1String("value"));
        if (!name.isEmpty()) {
          go.postFields.insert(name, value);
        }
        readToEnd(reader, QLatin1String("postfield"), warnings);
      } else {
        readToEnd(reader, reader.name().toString(), warnings);
      }
    } else if (reader.isEndElement() && reader.name() == QLatin1String("go")) {
      break;
    }
  }

  return go;
}

void WmlParser::readToEnd(QXmlStreamReader &reader, const QString &tagName, QVector<WmlParseWarning> *warnings) {
  while (!reader.atEnd()) {
    reader.readNext();
    if (reader.isEndElement() && reader.name() == tagName) {
      break;
    }
  }
  if (reader.hasError() && warnings) {
    warnings->append({QStringLiteral("Parse error: %1").arg(reader.errorString())});
  }
}

} // namespace retroWap
