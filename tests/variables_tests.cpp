#include "../core/wmlvariables.h"

#include <QtTest>

using namespace retroWap;

class VariablesTests : public QObject {
  Q_OBJECT

private slots:
  void substitutesVariables();
};

void VariablesTests::substitutesVariables() {
  WmlVariables vars;
  vars.set("name", "retro");
  vars.set("version", "1.0");

  QString result = vars.substitute("Hello $(name) v$(version)");
  QCOMPARE(result, QStringLiteral("Hello retro v1.0"));
}

QTEST_MAIN(VariablesTests)
#include "variables_tests.moc"
