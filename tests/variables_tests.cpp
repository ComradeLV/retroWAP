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

  QString escaped = vars.evaluateUri("https://example.com?q=$(name)");
  QCOMPARE(escaped, QStringLiteral("https://example.com?q=retro"));

  vars.set("raw", "a b");
  QString encoded = vars.evaluateUri("q=$raw");
  QCOMPARE(encoded, QStringLiteral("q=a%20b"));
  QString decoded = vars.evaluate("$(raw:unesc)");
  QCOMPARE(decoded, QStringLiteral("a b"));

  QString literal = vars.evaluate("Price $$5");
  QCOMPARE(literal, QStringLiteral("Price $5"));
}
