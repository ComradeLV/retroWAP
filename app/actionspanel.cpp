#include "actionspanel.h"

#include <QVBoxLayout>

namespace retroWap {

ActionsPanel::ActionsPanel(QWidget *parent) : QWidget(parent) {
  QVBoxLayout *layout = new QVBoxLayout(this);
  m_list = new QListWidget(this);
  layout->addWidget(m_list);
  connect(m_list, &QListWidget::itemActivated, this, &ActionsPanel::onItemActivated);
}

void ActionsPanel::setActions(const QVector<WmlAction> &actions) {
  m_actions = actions;
  m_list->clear();
  for (const auto &action : actions) {
    QListWidgetItem *item = new QListWidgetItem(action.label, m_list);
    item->setData(Qt::UserRole, action.type);
  }
}

void ActionsPanel::onItemActivated(QListWidgetItem *item) {
  int index = m_list->row(item);
  if (index >= 0 && index < m_actions.size()) {
    emit actionSelected(m_actions.at(index));
  }
}

} // namespace retroWap
