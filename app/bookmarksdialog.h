#pragma once

#include "bookmarkmanager.h"

#include <QCheckBox>
#include <QDialog>
#include <QLineEdit>

namespace retroWap {

class BookmarksDialog : public QDialog {
  Q_OBJECT

public:
  explicit BookmarksDialog(QWidget *parent = nullptr);

  void setEntry(const BookmarkEntry &entry);
  BookmarkEntry entry() const;

private:
  QLineEdit *m_nameEdit;
  QLineEdit *m_urlEdit;
  QCheckBox *m_homeCheck;
};

} // namespace retroWap
