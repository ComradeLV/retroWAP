#include "thememanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace retroWap {

namespace {

QString joinQss(const QJsonValue &value) {
  if (value.isArray()) {
    const QJsonArray array = value.toArray();
    QStringList lines;
    lines.reserve(array.size());
    for (const auto &entry : array) {
      if (entry.isString()) {
        lines.append(entry.toString());
      }
    }
    return lines.join('\n');
  }
  return value.toString();
}

QString applyVars(QString qss, const QJsonObject &vars) {
  for (auto it = vars.begin(); it != vars.end(); ++it) {
    const QString key = QStringLiteral("${%1}").arg(it.key());
    qss.replace(key, it.value().toString());
  }
  return qss;
}

QString resolveThemesDir() {
  const QString appDir = QCoreApplication::applicationDirPath();
  const QString direct = QDir(appDir).filePath(QStringLiteral("themes"));
  if (QDir(direct).exists()) {
    return direct;
  }
  const QString upOne = QDir(appDir).filePath(QStringLiteral("../themes"));
  if (QDir(upOne).exists()) {
    return upOne;
  }
  const QString upTwo = QDir(appDir).filePath(QStringLiteral("../../themes"));
  if (QDir(upTwo).exists()) {
    return upTwo;
  }
  const QString cwd = QDir::current().filePath(QStringLiteral("themes"));
  if (QDir(cwd).exists()) {
    return cwd;
  }
  return direct;
}

} // namespace

QVector<ThemeDefinition> ThemeManager::loadThemes(QString *errorMessage) {
  QVector<ThemeDefinition> themes;
  const QString dirPath = resolveThemesDir();
  QDir dir(dirPath);
  if (!dir.exists()) {
    if (errorMessage) {
      *errorMessage = QStringLiteral("Themes directory not found: %1").arg(dirPath);
    }
    return themes;
  }

  const QStringList files = dir.entryList(QStringList() << QStringLiteral("*.json"), QDir::Files);
  for (const auto &fileName : files) {
    QFile file(dir.filePath(fileName));
    if (!file.open(QIODevice::ReadOnly)) {
      continue;
    }
    QJsonParseError error{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
      continue;
    }
    const QJsonObject obj = doc.object();
    ThemeDefinition theme;
    theme.id = QFileInfo(fileName).completeBaseName();
    theme.name = obj.value(QStringLiteral("name")).toString(theme.id);
    QString qss = joinQss(obj.value(QStringLiteral("qss")));
    const QJsonObject vars = obj.value(QStringLiteral("vars")).toObject();
    theme.qss = applyVars(qss, vars);
    themes.append(theme);
  }

  return themes;
}

QString ThemeManager::themesDir() {
  return resolveThemesDir();
}

} // namespace retroWap
