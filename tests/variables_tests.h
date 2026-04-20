#pragma once

#include <QObject>

class VariablesTests : public QObject {
  Q_OBJECT

private slots:
  void substitutesVariables();
};
