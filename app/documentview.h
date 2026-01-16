#pragma once

#include "../core/wmlmodel.h"
#include "../core/wmlvariables.h"
#include "linklabel.h"

#include <QAbstractScrollArea>
#include <QMap>
#include <QPointer>
#include <QVBoxLayout>

namespace retroWap {

struct LinkTarget {
  GoSpec go;
  QString href;
};

class DocumentView : public QAbstractScrollArea {
  Q_OBJECT

public:
  explicit DocumentView(QWidget *parent = nullptr);

  void renderCard(const WmlDeck &deck, const WmlCard &card, const WmlVariables &variables);
  QMap<QString, QStringList> formValues() const;
  void clear();

signals:
  void linkActivated(const LinkTarget &target);
  void setVarRequested(const QString &name, const QString &value);

protected:
  void resizeEvent(QResizeEvent *event) override;
  void scrollContentsBy(int dx, int dy) override;
  void showEvent(QShowEvent *event) override;
  bool event(QEvent *event) override;

private:
  void rebuildLayout();
  QWidget *createBlock(const WmlNode &node, const WmlVariables &variables);
  QWidget *createInlineWidget(const WmlNode &node, const WmlVariables &variables, bool *lineBreak);
  GoSpec goFromNode(const WmlNode &node, const WmlVariables &variables) const;
  QString nodeToHtml(const WmlNode &node, const WmlVariables &variables) const;
  QString textFromNode(const WmlNode &node, const WmlVariables &variables) const;
  QString inlineHtmlFromNode(const WmlNode &node, const WmlVariables &variables) const;
  void addFormWidget(const QString &name, QWidget *widget, bool multiple);
  void scrollToTop();

  QWidget *m_container = nullptr;
  QVBoxLayout *m_layout = nullptr;

  struct FormEntry {
    QPointer<QWidget> widget;
    bool multiple = false;
  };

  QMap<QString, FormEntry> m_formEntries;
};

} // namespace retroWap
