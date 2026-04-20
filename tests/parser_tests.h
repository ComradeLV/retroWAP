#pragma once

#include <QObject>

class ParserTests : public QObject {
  Q_OBJECT

private slots:
  void parsesCardsAndActions();
};
