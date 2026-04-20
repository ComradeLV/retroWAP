#include "parser_tests.h"
#include "variables_tests.h"

#include <QCoreApplication>
#include <QtTest>

int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);

  ParserTests parserTests;
  VariablesTests variablesTests;

  int status = 0;
  status |= QTest::qExec(&parserTests, argc, argv);
  status |= QTest::qExec(&variablesTests, argc, argv);
  return status;
}
