#include "combostyle.h"

#include <QPainter>
#include <QStyleOptionComboBox>

namespace retroWap {

ComboArrowStyle::ComboArrowStyle(QStyle *baseStyle)
    : QProxyStyle(baseStyle) {}

void ComboArrowStyle::drawComplexControl(ComplexControl control,
                                         const QStyleOptionComplex *option,
                                         QPainter *painter,
                                         const QWidget *widget) const {
  QProxyStyle::drawComplexControl(control, option, painter, widget);

  if (control != CC_ComboBox) {
    return;
  }

  const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
  if (!combo) {
    return;
  }

  const QRect arrowRect = subControlRect(control, option, SC_ComboBoxArrow, widget);
  if (!arrowRect.isValid()) {
    return;
  }

  const int maxSize = qMin(arrowRect.width(), arrowRect.height());
  const int triW = qMax(7, maxSize - 6);
  const int triH = qMax(4, triW / 2);
  const QPoint center = arrowRect.center();

  QPolygon triangle;
  triangle << QPoint(center.x() - triW / 2, center.y() - triH / 2)
           << QPoint(center.x() + triW / 2, center.y() - triH / 2)
           << QPoint(center.x(), center.y() + triH / 2);

  QColor arrowColor = option->palette.color(QPalette::Text);
  if (!(option->state & State_Enabled)) {
    arrowColor = option->palette.color(QPalette::Disabled, QPalette::Text);
  }

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, false);
  painter->setPen(Qt::NoPen);
  painter->setBrush(arrowColor);
  painter->drawPolygon(triangle);
  painter->restore();
}

} // namespace retroWap
