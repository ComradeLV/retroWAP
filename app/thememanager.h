#pragma once

#include <QVector>
#include <QString>

namespace retroWap {

struct ThemeDefinition {
  QString id;
  QString name;
  QString qss;
};

class ThemeManager {
public:
  static QVector<ThemeDefinition> loadThemes(QString *errorMessage = nullptr);
  static QString themesDir();
};

} // namespace retroWap
