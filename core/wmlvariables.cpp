#include "wmlvariables.h"

#include <QUrl>

namespace retroWap {

QString WmlVariables::substitute(const QString &input) const {
  return evaluateInternal(input, Conversion::NoEsc, nullptr);
}

QString WmlVariables::evaluate(const QString &input, const QMap<QString, QString> *eventParams) const {
  return evaluateInternal(input, Conversion::NoEsc, eventParams);
}

QString WmlVariables::evaluateUri(const QString &input, const QMap<QString, QString> *eventParams) const {
  return evaluateInternal(input, Conversion::Escape, eventParams);
}

void WmlVariables::set(const QString &name, const QString &value) {
  m_values.insert(name, value);
}

QString WmlVariables::get(const QString &name) const {
  return m_values.value(name);
}

const QMap<QString, QString> &WmlVariables::all() const {
  return m_values;
}

QString WmlVariables::evaluateInternal(const QString &input, Conversion defaultConversion, const QMap<QString, QString> *eventParams) const {
  QString result;
  result.reserve(input.size());

  for (int i = 0; i < input.size(); ++i) {
    const QChar ch = input.at(i);
    if (ch != QLatin1Char('$')) {
      result.append(ch);
      continue;
    }

    if (i + 1 < input.size() && input.at(i + 1) == QLatin1Char('$')) {
      result.append(QLatin1Char('$'));
      ++i;
      continue;
    }

    if (i + 1 < input.size() && input.at(i + 1) == QLatin1Char('(')) {
      int end = input.indexOf(QLatin1Char(')'), i + 2);
      if (end == -1) {
        result.append(ch);
        continue;
      }
      QString body = input.mid(i + 2, end - (i + 2));
      QString name = body;
      QString conversionToken;
      int colonIndex = body.indexOf(QLatin1Char(':'));
      if (colonIndex != -1) {
        name = body.left(colonIndex);
        conversionToken = body.mid(colonIndex + 1);
      }

      Conversion conversion = defaultConversion;
      if (!conversionToken.isEmpty()) {
        if (conversionToken == QLatin1String("noesc")) {
          conversion = Conversion::NoEsc;
        } else if (conversionToken == QLatin1String("escape")) {
          conversion = Conversion::Escape;
        } else if (conversionToken == QLatin1String("unesc")) {
          conversion = Conversion::Unesc;
        }
      }

      QString value;
      if (eventParams && name.size() == 1 && name.at(0).isDigit()) {
        value = eventParams->value(name);
      } else {
        value = m_values.value(name);
      }
      result.append(applyConversion(value, conversion));
      i = end;
      continue;
    }

    int nameStart = i + 1;
    int nameEnd = nameStart;
    while (nameEnd < input.size() && (input.at(nameEnd).isLetterOrNumber() || input.at(nameEnd) == QLatin1Char('_'))) {
      ++nameEnd;
    }
    if (nameEnd == nameStart) {
      result.append(ch);
      continue;
    }
    QString name = input.mid(nameStart, nameEnd - nameStart);
    QString value;
    if (eventParams && name.size() == 1 && name.at(0).isDigit()) {
      value = eventParams->value(name);
    } else {
      value = m_values.value(name);
    }
    result.append(applyConversion(value, defaultConversion));
    i = nameEnd - 1;
  }

  return result;
}

QString WmlVariables::applyConversion(const QString &value, Conversion conversion) const {
  switch (conversion) {
    case Conversion::Escape:
      return QString::fromUtf8(QUrl::toPercentEncoding(value));
    case Conversion::Unesc:
      return QUrl::fromPercentEncoding(value.toUtf8());
    case Conversion::NoEsc:
    default:
      return value;
  }
}

} // namespace retroWap
