#include "bookmarkmanager.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace retroWap {

BookmarkManager::BookmarkManager(QObject *parent) : QObject(parent) {
  load();
}

QList<BookmarkEntry> BookmarkManager::entries() const {
  return m_entries;
}

void BookmarkManager::addOrUpdate(const BookmarkEntry &entry) {
  bool updated = false;
  for (auto &existing : m_entries) {
    if (existing.url == entry.url) {
      existing.name = entry.name;
      existing.isHome = entry.isHome;
      updated = true;
      break;
    }
  }
  if (!updated) {
    m_entries.append(entry);
  }
  if (entry.isHome) {
    for (auto &existing : m_entries) {
      if (existing.url != entry.url) {
        existing.isHome = false;
      }
    }
  }
  save();
  emit bookmarksChanged();
}

void BookmarkManager::removeAt(int index) {
  if (index < 0 || index >= m_entries.size()) {
    return;
  }
  m_entries.removeAt(index);
  save();
  emit bookmarksChanged();
}

void BookmarkManager::setHome(int index) {
  if (index < 0 || index >= m_entries.size()) {
    return;
  }
  for (int i = 0; i < m_entries.size(); ++i) {
    m_entries[i].isHome = (i == index);
  }
  save();
  emit bookmarksChanged();
}

int BookmarkManager::homeIndex() const {
  for (int i = 0; i < m_entries.size(); ++i) {
    if (m_entries.at(i).isHome) {
      return i;
    }
  }
  return -1;
}

QUrl BookmarkManager::homeUrl() const {
  int index = homeIndex();
  if (index >= 0) {
    return m_entries.at(index).url;
  }
  return {};
}

QString BookmarkManager::storagePath() const {
  QString dirPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
  QDir dir(dirPath);
  if (!dir.exists()) {
    dir.mkpath(QStringLiteral("."));
  }
  return dir.filePath(QStringLiteral("bookmarks.json"));
}

void BookmarkManager::load() {
  m_entries.clear();
  QFile file(storagePath());
  if (!file.exists()) {
    return;
  }
  if (!file.open(QIODevice::ReadOnly)) {
    return;
  }
  const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (!doc.isArray()) {
    return;
  }
  const QJsonArray array = doc.array();
  for (const auto &value : array) {
    if (!value.isObject()) {
      continue;
    }
    const QJsonObject obj = value.toObject();
    BookmarkEntry entry;
    entry.name = obj.value(QStringLiteral("name")).toString();
    entry.url = QUrl(obj.value(QStringLiteral("url")).toString());
    entry.isHome = obj.value(QStringLiteral("home")).toBool(false);
    if (!entry.url.isEmpty()) {
      m_entries.append(entry);
    }
  }
}

void BookmarkManager::save() const {
  QJsonArray array;
  for (const auto &entry : m_entries) {
    QJsonObject obj;
    obj.insert(QStringLiteral("name"), entry.name);
    obj.insert(QStringLiteral("url"), entry.url.toString());
    obj.insert(QStringLiteral("home"), entry.isHome);
    array.append(obj);
  }
  QJsonDocument doc(array);
  QFile file(storagePath());
  if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    file.write(doc.toJson(QJsonDocument::Indented));
  }
}

} // namespace retroWap
