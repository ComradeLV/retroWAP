#pragma once

#include <QProxyStyle>

namespace retroWap {

class ComboArrowStyle : public QProxyStyle {
  Q_OBJECT

public:
  explicit ComboArrowStyle(QStyle *baseStyle = nullptr);

protected:
  void drawComplexControl(ComplexControl control,
                          const QStyleOptionComplex *option,
                          QPainter *painter,
                          const QWidget *widget = nullptr) const override;
};

} // namespace retroWap
