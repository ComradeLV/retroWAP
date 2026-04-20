#include "bookmarksdialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QVBoxLayout>

namespace retroWap {

BookmarksDialog::BookmarksDialog(QWidget *parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("Bookmark"));
  QVBoxLayout *layout = new QVBoxLayout(this);

  m_nameEdit = new QLineEdit(this);
  m_urlEdit = new QLineEdit(this);
  m_homeCheck = new QCheckBox(QStringLiteral("Use as Home page"), this);

  QFormLayout *formLayout = new QFormLayout;
  formLayout->addRow(QStringLiteral("Name"), m_nameEdit);
  formLayout->addRow(QStringLiteral("URL"), m_urlEdit);
  layout->addLayout(formLayout);
  layout->addWidget(m_homeCheck);

  QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  layout->addWidget(buttons);
}

void BookmarksDialog::setEntry(const BookmarkEntry &entry) {
  m_nameEdit->setText(entry.name);
  m_urlEdit->setText(entry.url.toString());
  m_homeCheck->setChecked(entry.isHome);
}

BookmarkEntry BookmarksDialog::entry() const {
  BookmarkEntry entry;
  entry.name = m_nameEdit->text().trimmed();
  entry.url = QUrl::fromUserInput(m_urlEdit->text().trimmed());
  entry.isHome = m_homeCheck->isChecked();
  return entry;
}

} // namespace retroWap
