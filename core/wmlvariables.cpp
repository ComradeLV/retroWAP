#include "wmlvariables.h"

namespace retroWap {

QString WmlVariables::substitute(const QString &input) const {
  QString result = input;
  int start = 0;
  while ((start = result.indexOf("$(", start)) != -1) {
    int end = result.indexOf(')', start + 2);
    if (end == -1) {
      break;
    }
    QString key = result.mid(start + 2, end - (start + 2));
    QString value = m_values.value(key);
    result.replace(start, end - start + 1, value);
    start += value.size();
  }
  return result;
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

} // namespace retroWap
