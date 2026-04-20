#pragma once

#include "../core/wmlmodel.h"
#include "../core/wmlvariables.h"
#include "linklabel.h"

#include <QAbstractScrollArea>
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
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
  void showMessage(const QString &message);

signals:
  void linkActivated(const LinkTarget &target);
  void setVarRequested(const QString &name, const QString &value);

protected:
  void resizeEvent(QResizeEvent *event) override;
  void scrollContentsBy(int dx, int dy) override;
  void showEvent(QShowEvent *event) override;
  bool event(QEvent *event) override;

private slots:
  void rebuildLayout();

private:
  QWidget *createBlock(const WmlNode &node, const WmlVariables &variables);
  QWidget *createInlineWidget(const WmlNode &node, const WmlVariables &variables, bool *lineBreak);
  GoSpec goFromNode(const WmlNode &node, const WmlVariables &variables) const;
  QString nodeToHtml(const WmlNode &node, const WmlVariables &variables) const;
  QString textFromNode(const WmlNode &node, const WmlVariables &variables) const;
  QString inlineHtmlFromNode(const WmlNode &node, const WmlVariables &variables) const;
  void addFormWidget(const QString &name, QWidget *widget, bool multiple);
  void scrollToTop();
  void clearImageRequests();
  void fetchWbmpImage(const QUrl &url, QLabel *label);
  static bool decodeWbmp(const QByteArray &data, QImage *outImage);
  static bool readWbmpInteger(const QByteArray &data, int &offset, int &value);

  QWidget *m_container = nullptr;
  QVBoxLayout *m_layout = nullptr;
  QNetworkAccessManager m_imageManager;
  QVector<QPointer<QNetworkReply>> m_imageReplies;
  QUrl m_baseUrl;

  struct FormEntry {
    QPointer<QWidget> widget;
    bool multiple = false;
  };

  QMap<QString, FormEntry> m_formEntries;
};

} // namespace retroWap
