#include "../core/wmlvariables.h"
#include "variables_tests.h"

#include <QtTest>

using namespace retroWap;

void VariablesTests::substitutesVariables() {
  WmlVariables vars;
  vars.set("name", "retro");
  vars.set("version", "1.0");

  QString result = vars.substitute("Hello $(name) v$(version)");
  QCOMPARE(result, QStringLiteral("Hello retro v1.0"));
}
