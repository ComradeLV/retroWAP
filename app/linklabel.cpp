#include "linklabel.h"

namespace retroWap {

LinkLabel::LinkLabel(const QString &text, QWidget *parent) : QLabel(text, parent) {
  setCursor(Qt::PointingHandCursor);
  setTextFormat(Qt::RichText);
  setTextInteractionFlags(Qt::TextBrowserInteraction);
  setStyleSheet(QStringLiteral("color: palette(Link);"));
  setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
}

void LinkLabel::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    emit activated();
  }
  QLabel::mouseReleaseEvent(event);
}

} // namespace retroWap
