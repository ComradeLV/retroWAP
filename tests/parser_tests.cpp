#include "../core/wmlparser.h"

#include <QtTest>

using namespace retroWap;

class ParserTests : public QObject {
  Q_OBJECT

private slots:
  void parsesCardsAndActions();
};

void ParserTests::parsesCardsAndActions() {
  QByteArray data = R"(
<wml>
  <card id="card1" title="Title">
    <p>Hello</p>
    <do type="accept" label="Go">
      <go href="next.wml" method="post">
        <postfield name="q" value="hello"/>
      </go>
    </do>
  </card>
</wml>
)";

  WmlParser parser;
  QVector<WmlParseWarning> warnings;
  WmlDeck deck = parser.parse(data, QUrl("http://example.com/test.wml"), &warnings);

  QCOMPARE(deck.cards.size(), 1);
  QVERIFY(deck.cards.contains("card1"));
  const WmlCard &card = deck.cards.value("card1");
  QCOMPARE(card.actions.size(), 1);
  QCOMPARE(card.actions.first().go.method, QStringLiteral("post"));
  QCOMPARE(card.actions.first().go.postFields.value("q"), QStringLiteral("hello"));
}

QTEST_MAIN(ParserTests)
#include "parser_tests.moc"
