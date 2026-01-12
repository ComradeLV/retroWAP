#pragma once

#include "../core/wmlmodel.h"

#include <QListWidget>
#include <QWidget>

namespace retroWap {

class ActionsPanel : public QWidget {
  Q_OBJECT

public:
  explicit ActionsPanel(QWidget *parent = nullptr);
  void setActions(const QVector<WmlAction> &actions);

signals:
  void actionSelected(const WmlAction &action);

private slots:
  void onItemActivated(QListWidgetItem *item);

private:
  QListWidget *m_list;
  QVector<WmlAction> m_actions;
};

} // namespace retroWap
