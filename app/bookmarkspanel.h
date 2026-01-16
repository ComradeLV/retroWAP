#pragma once

#include "bookmarkmanager.h"

#include <QListWidget>
#include <QWidget>

namespace retroWap {

class BookmarksPanel : public QWidget {
  Q_OBJECT

public:
  explicit BookmarksPanel(QWidget *parent = nullptr);

  void setBookmarks(const QList<BookmarkEntry> &entries, const QIcon &homeIcon);
  int currentIndex() const;

signals:
  void bookmarkActivated(int index);
  void editRequested(int index);
  void removeRequested(int index);

private slots:
  void onItemActivated(QListWidgetItem *item);
  void showContextMenu(const QPoint &pos);

private:
  QListWidget *m_list;
};

} // namespace retroWap
