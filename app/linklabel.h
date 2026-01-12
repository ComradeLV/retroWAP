#pragma once

#include <QLabel>
#include <QMouseEvent>

namespace retroWap {

class LinkLabel : public QLabel {
  Q_OBJECT

public:
  explicit LinkLabel(const QString &text, QWidget *parent = nullptr);

signals:
  void activated();

protected:
  void mouseReleaseEvent(QMouseEvent *event) override;
};

} // namespace retroWap
