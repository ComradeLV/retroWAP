#include "bookmarkspanel.h"

#include <QMenu>
#include <QVBoxLayout>

namespace retroWap {

BookmarksPanel::BookmarksPanel(QWidget *parent) : QWidget(parent) {
  QVBoxLayout *layout = new QVBoxLayout(this);
  m_list = new QListWidget(this);
  m_list->setSelectionMode(QAbstractItemView::SingleSelection);
  layout->addWidget(m_list);

  connect(m_list, &QListWidget::itemActivated, this, &BookmarksPanel::onItemActivated);
  m_list->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_list, &QListWidget::customContextMenuRequested, this, &BookmarksPanel::showContextMenu);
}

void BookmarksPanel::setBookmarks(const QList<BookmarkEntry> &entries, const QIcon &homeIcon) {
  m_list->clear();
  for (const auto &entry : entries) {
    QListWidgetItem *item = new QListWidgetItem(entry.name, m_list);
    item->setData(Qt::UserRole, entry.url.toString());
    item->setToolTip(entry.url.toString());
    if (entry.isHome && !homeIcon.isNull()) {
      item->setIcon(homeIcon);
    }
  }
}

int BookmarksPanel::currentIndex() const {
  return m_list->currentRow();
}

void BookmarksPanel::onItemActivated(QListWidgetItem *item) {
  int index = m_list->row(item);
  if (index >= 0) {
    emit bookmarkActivated(index);
  }
}

void BookmarksPanel::showContextMenu(const QPoint &pos) {
  QListWidgetItem *item = m_list->itemAt(pos);
  if (!item) {
    return;
  }
  int index = m_list->row(item);
  QMenu menu(this);
  QAction *editAction = menu.addAction(QStringLiteral("Edit"));
  QAction *removeAction = menu.addAction(QStringLiteral("Remove"));
  QAction *chosen = menu.exec(m_list->viewport()->mapToGlobal(pos));
  if (chosen == editAction) {
    emit editRequested(index);
  } else if (chosen == removeAction) {
    emit removeRequested(index);
  }
}

} // namespace retroWap
