#pragma once

#include <QMap>
#include <QString>

namespace retroWap {

class WmlVariables {
public:
  QString substitute(const QString &input) const;
  QString evaluate(const QString &input, const QMap<QString, QString> *eventParams = nullptr) const;
  QString evaluateUri(const QString &input, const QMap<QString, QString> *eventParams = nullptr) const;
  void set(const QString &name, const QString &value);
  QString get(const QString &name) const;
  const QMap<QString, QString> &all() const;

private:
  enum class Conversion { NoEsc, Escape, Unesc };
  QString evaluateInternal(const QString &input, Conversion defaultConversion, const QMap<QString, QString> *eventParams) const;
  QString applyConversion(const QString &value, Conversion conversion) const;

private:
  QMap<QString, QString> m_values;
};

} // namespace retroWap
