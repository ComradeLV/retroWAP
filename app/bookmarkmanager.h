#pragma once

#include <QList>
#include <QObject>
#include <QUrl>

namespace retroWap {

struct BookmarkEntry {
  QString name;
  QUrl url;
  bool isHome = false;
};

class BookmarkManager : public QObject {
  Q_OBJECT

public:
  explicit BookmarkManager(QObject *parent = nullptr);

  QList<BookmarkEntry> entries() const;
  void addOrUpdate(const BookmarkEntry &entry);
  void removeAt(int index);
  void setHome(int index);
  int homeIndex() const;
  QUrl homeUrl() const;
  QString storagePath() const;

signals:
  void bookmarksChanged();

private:
  void load();
  void save() const;

  QList<BookmarkEntry> m_entries;
};

} // namespace retroWap
