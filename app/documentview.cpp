#include "documentview.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QIntValidator>
#include <QImage>
#include <QListWidget>
#include <QMetaObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QScrollBar>
#include <QEvent>
#include <QShowEvent>
#include <QTextEdit>
#include <QVBoxLayout>

namespace retroWap {

DocumentView::DocumentView(QWidget *parent) : QAbstractScrollArea(parent) {
  m_container = new QWidget(viewport());
  m_layout = new QVBoxLayout(m_container);
  m_layout->setAlignment(Qt::AlignTop);
  m_layout->setSpacing(8);
  m_layout->setContentsMargins(8, 8, 8, 8);
  m_container->setLayout(m_layout);
  setViewportMargins(0, 0, 0, 0);
}

void DocumentView::clear() {
  clearImageRequests();
  while (QLayoutItem *item = m_layout->takeAt(0)) {
    if (QWidget *widget = item->widget()) {
      widget->deleteLater();
    }
    delete item;
  }
  m_formEntries.clear();
}

void DocumentView::showMessage(const QString &message) {
  clear();
  QLabel *label = new QLabel(message);
  label->setWordWrap(true);
  m_layout->addWidget(label);
  rebuildLayout();
  scrollToTop();
}

void DocumentView::renderCard(const WmlDeck &deck, const WmlCard &card, const WmlVariables &variables) {
  clear();
  m_baseUrl = deck.url;

  if (!deck.templateNodes.isEmpty()) {
    for (const auto &node : deck.templateNodes) {
      QWidget *block = createBlock(node, variables);
      if (block) {
        m_layout->addWidget(block);
      }
    }
  }

  for (const auto &node : card.nodes) {
    QWidget *block = createBlock(node, variables);
    if (block) {
      m_layout->addWidget(block);
    }
  }

  rebuildLayout();
  scrollToTop();
  viewport()->updateGeometry();
  QMetaObject::invokeMethod(this, "rebuildLayout", Qt::QueuedConnection);
}

QMap<QString, QStringList> DocumentView::formValues() const {
  QMap<QString, QStringList> values;
  for (auto it = m_formEntries.cbegin(); it != m_formEntries.cend(); ++it) {
    QWidget *widget = it.value().widget;
    if (!widget) {
      continue;
    }

    if (auto lineEdit = qobject_cast<QLineEdit *>(widget)) {
      values[it.key()].append(lineEdit->text());
    } else if (auto combo = qobject_cast<QComboBox *>(widget)) {
      values[it.key()].append(combo->currentData().toString());
    } else if (auto textEdit = qobject_cast<QTextEdit *>(widget)) {
      values[it.key()].append(textEdit->toPlainText());
    } else if (auto list = qobject_cast<QListWidget *>(widget)) {
      QStringList selections;
      for (int row = 0; row < list->count(); ++row) {
        if (list->item(row)->isSelected()) {
          selections.append(list->item(row)->data(Qt::UserRole).toString());
        }
      }
      if (selections.isEmpty() && list->currentItem()) {
        selections.append(list->currentItem()->data(Qt::UserRole).toString());
      }
      values[it.key()] = selections;
    }
  }
  return values;
}

void DocumentView::resizeEvent(QResizeEvent *event) {
  QAbstractScrollArea::resizeEvent(event);
  rebuildLayout();
}

void DocumentView::scrollContentsBy(int dx, int dy) {
  QAbstractScrollArea::scrollContentsBy(dx, dy);
  m_container->move(-horizontalScrollBar()->value(), -verticalScrollBar()->value());
}

void DocumentView::showEvent(QShowEvent *event) {
  QAbstractScrollArea::showEvent(event);
  rebuildLayout();
}

bool DocumentView::event(QEvent *event) {
  if (event->type() == QEvent::LayoutRequest) {
    rebuildLayout();
  }
  return QAbstractScrollArea::event(event);
}

void DocumentView::rebuildLayout() {
  m_container->setFixedWidth(viewport()->width());
  m_container->adjustSize();
  verticalScrollBar()->setRange(0, qMax(0, m_container->height() - viewport()->height()));
}

QWidget *DocumentView::createBlock(const WmlNode &node, const WmlVariables &variables) {
  const QString tag = node.tag.toLower();
  if (tag == QLatin1String("p") || tag == QLatin1String("br")) {
    bool needsWidgetLayout = false;
    for (const auto &child : node.children) {
      QString childTag = child.tag.toLower();
      if (childTag == QLatin1String("input") || childTag == QLatin1String("select")
          || childTag == QLatin1String("textarea") || childTag == QLatin1String("img")) {
        needsWidgetLayout = true;
        break;
      }
      if (childTag == QLatin1String("a") || childTag == QLatin1String("anchor")) {
        for (const auto &linkChild : child.children) {
          if (linkChild.tag.toLower() == QLatin1String("go")) {
            needsWidgetLayout = true;
            break;
          }
        }
        if (needsWidgetLayout) {
          break;
        }
      }
    }

    if (!needsWidgetLayout) {
      QLabel *label = new QLabel(nodeToHtml(node, variables));
      label->setWordWrap(true);
      label->setTextFormat(Qt::RichText);
      label->setTextInteractionFlags(Qt::TextBrowserInteraction);
      label->setOpenExternalLinks(false);
      connect(label, &QLabel::linkActivated, this, [this](const QString &href) {
        LinkTarget target;
        target.href = href;
        emit linkActivated(target);
      });
      return label;
    }

    QWidget *paragraphWidget = new QWidget;
    QVBoxLayout *rows = new QVBoxLayout(paragraphWidget);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->setSpacing(4);

    auto makeRow = [&rows]() {
      QWidget *rowWidget = new QWidget;
      QHBoxLayout *rowLayout = new QHBoxLayout(rowWidget);
      rowLayout->setContentsMargins(0, 0, 0, 0);
      rowLayout->setSpacing(6);
      rowLayout->setAlignment(Qt::AlignLeft | Qt::AlignTop);
      rows->addWidget(rowWidget);
      return rowLayout;
    };

    QHBoxLayout *row = makeRow();
    for (int i = 0; i < node.children.size(); ++i) {
      const auto &child = node.children.at(i);
      bool lineBreak = false;
      QWidget *widget = createInlineWidget(child, variables, &lineBreak);
      if (lineBreak) {
        row = makeRow();
        continue;
      }
      if (widget) {
        bool isLabel = qobject_cast<QLabel *>(widget) != nullptr;
        bool isControl = qobject_cast<QLineEdit *>(widget) || qobject_cast<QComboBox *>(widget)
            || qobject_cast<QListWidget *>(widget) || qobject_cast<QTextEdit *>(widget);
        if (isLabel && i + 1 < node.children.size()) {
          bool nextBreak = false;
          QWidget *nextWidget = createInlineWidget(node.children.at(i + 1), variables, &nextBreak);
          bool nextIsControl = qobject_cast<QLineEdit *>(nextWidget) || qobject_cast<QComboBox *>(nextWidget)
              || qobject_cast<QListWidget *>(nextWidget) || qobject_cast<QTextEdit *>(nextWidget);
          if (nextWidget && nextIsControl && !nextBreak) {
            QWidget *rowWidget = new QWidget;
            QGridLayout *grid = new QGridLayout(rowWidget);
            grid->setContentsMargins(0, 0, 0, 0);
            grid->setHorizontalSpacing(8);
            grid->setVerticalSpacing(4);
            grid->addWidget(widget, 0, 0, Qt::AlignLeft | Qt::AlignTop);
            grid->addWidget(nextWidget, 0, 1, Qt::AlignLeft | Qt::AlignTop);
            grid->setColumnStretch(1, 1);
            rows->addWidget(rowWidget);
            ++i;
            row = makeRow();
            continue;
          } else if (nextWidget) {
            nextWidget->deleteLater();
          }
        }
        if (isControl) {
          row->addWidget(widget, 1, Qt::AlignTop);
        } else {
          row->addWidget(widget, 0, Qt::AlignTop);
        }
      }
    }

    return paragraphWidget;
  }

  if (tag == QLatin1String("pre")) {
    QTextEdit *pre = new QTextEdit;
    pre->setReadOnly(true);
    pre->setPlainText(textFromNode(node, variables));
    pre->setFixedHeight(80);
    return pre;
  }

  if (tag == QLatin1String("a") || tag == QLatin1String("anchor")) {
    QString href = variables.evaluateUri(node.attributes.value(QStringLiteral("href")));
    GoSpec go;
    for (const auto &child : node.children) {
      if (child.tag.toLower() == QLatin1String("go")) {
        LinkLabel *link = new LinkLabel(QStringLiteral("<u>%1</u>").arg(nodeToHtml(node, variables)));
        GoSpec go = goFromNode(child, variables);
        link->setTextFormat(Qt::RichText);
        connect(link, &LinkLabel::activated, this, [this, href, go]() {
          LinkTarget target;
          target.href = href;
          target.go = go;
          emit linkActivated(target);
        });
        return link;
      }
    }

    QString text = nodeToHtml(node, variables);
    if (text.isEmpty()) {
      text = href.toHtmlEscaped();
    }
    LinkLabel *link = new LinkLabel(QStringLiteral("<u>%1</u>").arg(text));
    link->setTextFormat(Qt::RichText);
    connect(link, &LinkLabel::activated, this, [this, href, go]() {
      LinkTarget target;
      target.href = href;
      target.go = go;
      emit linkActivated(target);
    });
    return link;
  }

  if (tag == QLatin1String("input")) {
    QString name = node.attributes.value(QStringLiteral("name"));
    QString type = node.attributes.value(QStringLiteral("type"));
    QString value = variables.evaluate(node.attributes.value(QStringLiteral("value")));
    QLineEdit *edit = new QLineEdit(value);
    edit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    if (type == QLatin1String("password")) {
      edit->setEchoMode(QLineEdit::Password);
    } else if (type == QLatin1String("numeric")) {
      edit->setValidator(new QIntValidator(edit));
    }
    addFormWidget(name, edit, false);
    return edit;
  }

  if (tag == QLatin1String("select")) {
    QString name = node.attributes.value(QStringLiteral("name"));
    bool multiple = node.attributes.value(QStringLiteral("multiple")) == QLatin1String("true");
    if (multiple) {
      QListWidget *list = new QListWidget;
      list->setSelectionMode(QAbstractItemView::ExtendedSelection);
      list->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
      list->setMaximumHeight(110);
      for (const auto &child : node.children) {
        if (child.tag.toLower() == QLatin1String("option")) {
          QListWidgetItem *item = new QListWidgetItem(textFromNode(child, variables));
          item->setData(Qt::UserRole, variables.evaluate(child.attributes.value(QStringLiteral("value"))));
          if (child.attributes.contains(QStringLiteral("selected"))) {
            item->setSelected(true);
          }
          list->addItem(item);
        }
      }
      addFormWidget(name, list, true);
      return list;
    }

    QComboBox *combo = new QComboBox;
    combo->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    for (const auto &child : node.children) {
      if (child.tag.toLower() == QLatin1String("option")) {
        QString value = variables.evaluate(child.attributes.value(QStringLiteral("value")));
        combo->addItem(textFromNode(child, variables), value);
      }
    }
    addFormWidget(name, combo, false);
    return combo;
  }

  if (tag == QLatin1String("textarea")) {
    QString name = node.attributes.value(QStringLiteral("name"));
    QTextEdit *text = new QTextEdit;
    text->setPlainText(textFromNode(node, variables));
    text->setFixedHeight(100);
    text->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
    text->setAutoFillBackground(true);
    addFormWidget(name, text, false);
    return text;
  }

  if (tag == QLatin1String("img")) {
    QLabel *img = new QLabel;
    img->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    const QString alt = node.attributes.value(QStringLiteral("alt"));
    img->setText(alt.isEmpty() ? QStringLiteral("[Image]") : QStringLiteral("[Image: %1]").arg(alt));
    img->setStyleSheet(QStringLiteral("color: gray"));
    const QString src = variables.evaluateUri(node.attributes.value(QStringLiteral("src")));
    if (!src.isEmpty()) {
      QUrl url = m_baseUrl.resolved(QUrl(src));
      fetchWbmpImage(url, img);
    }
    return img;
  }

  if (tag == QLatin1String("ul") || tag == QLatin1String("ol")) {
    QWidget *listWidget = new QWidget;
    QVBoxLayout *listLayout = new QVBoxLayout(listWidget);
    listLayout->setContentsMargins(12, 4, 4, 4);
    int index = 1;
    for (const auto &child : node.children) {
      if (child.tag.toLower() == QLatin1String("li")) {
        QString prefix = tag == QLatin1String("ol") ? QStringLiteral("%1.").arg(index++) : QStringLiteral("•");
        QLabel *item = new QLabel(QStringLiteral("%1 %2").arg(prefix, textFromNode(child, variables)));
        item->setWordWrap(true);
        listLayout->addWidget(item);
      }
    }
    return listWidget;
  }

  if (tag == QLatin1String("table")) {
    QWidget *tableWidget = new QWidget;
    QGridLayout *grid = new QGridLayout(tableWidget);
    int row = 0;
    for (const auto &tr : node.children) {
      if (tr.tag.toLower() != QLatin1String("tr")) {
        continue;
      }
      int col = 0;
      for (const auto &td : tr.children) {
        if (td.tag.toLower() != QLatin1String("td")) {
          continue;
        }
        QLabel *cell = new QLabel(textFromNode(td, variables));
        cell->setWordWrap(true);
        grid->addWidget(cell, row, col++);
      }
      row++;
    }
    return tableWidget;
  }

  if (tag == QLatin1String("setvar")) {
    QString name = node.attributes.value(QStringLiteral("name"));
    QString value = variables.evaluate(node.attributes.value(QStringLiteral("value")));
    emit setVarRequested(name, value);
    return nullptr;
  }

  if (tag == QLatin1String("fieldset") || tag == QLatin1String("label")) {
    QLabel *label = new QLabel(textFromNode(node, variables));
    label->setWordWrap(true);
    return label;
  }

  if (!node.text.isEmpty() || !node.children.isEmpty()) {
    QLabel *label = new QLabel(nodeToHtml(node, variables));
    label->setWordWrap(true);
    label->setTextFormat(Qt::RichText);
    return label;
  }

  return nullptr;
}

QWidget *DocumentView::createInlineWidget(const WmlNode &node, const WmlVariables &variables, bool *lineBreak) {
  const QString tag = node.tag.toLower();
  if (lineBreak) {
    *lineBreak = false;
  }

  if (tag == QLatin1String("br")) {
    if (lineBreak) {
      *lineBreak = true;
    }
    return nullptr;
  }

  if (tag == QLatin1String("input") || tag == QLatin1String("select") || tag == QLatin1String("textarea")
      || tag == QLatin1String("img")) {
    return createBlock(node, variables);
  }

  if (tag == QLatin1String("a") || tag == QLatin1String("anchor")) {
    return createBlock(node, variables);
  }

  if (tag == QLatin1String("#text")) {
    QString text = variables.evaluate(node.text);
    if (text.trimmed().isEmpty()) {
      return nullptr;
    }
    QLabel *label = new QLabel(text);
    label->setWordWrap(true);
    return label;
  }

  if (!node.text.isEmpty() || !node.children.isEmpty()) {
    QLabel *label = new QLabel(nodeToHtml(node, variables));
    label->setTextFormat(Qt::RichText);
    label->setWordWrap(true);
    return label;
  }

  return nullptr;
}

GoSpec DocumentView::goFromNode(const WmlNode &node, const WmlVariables &variables) const {
  GoSpec go;
  go.href = variables.evaluateUri(node.attributes.value(QStringLiteral("href")));
  go.method = node.attributes.value(QStringLiteral("method"));
  if (go.method.isEmpty()) {
    go.method = QStringLiteral("get");
  }
  for (const auto &child : node.children) {
    if (child.tag.toLower() == QLatin1String("postfield")) {
      QString name = child.attributes.value(QStringLiteral("name"));
      QString value = variables.evaluate(child.attributes.value(QStringLiteral("value")));
      if (!name.isEmpty()) {
        go.postFields.insert(name, value);
      }
    }
  }
  return go;
}

QString DocumentView::nodeToHtml(const WmlNode &node, const WmlVariables &variables) const {
  return inlineHtmlFromNode(node, variables);
}

QString DocumentView::textFromNode(const WmlNode &node, const WmlVariables &variables) const {
  if (node.tag == QLatin1String("#text")) {
    return variables.evaluate(node.text);
  }

  QString text;
  if (!node.text.isEmpty() && node.children.isEmpty()) {
    text = variables.evaluate(node.text);
  }
  for (const auto &child : node.children) {
    text.append(textFromNode(child, variables));
  }
  return text.trimmed();
}

QString DocumentView::inlineHtmlFromNode(const WmlNode &node, const WmlVariables &variables) const {
  if (node.tag == QLatin1String("#text")) {
    return variables.evaluate(node.text).toHtmlEscaped();
  }
  QString tag = node.tag.toLower();
  QString content;
  if (!node.text.isEmpty() && node.children.isEmpty()) {
    content = variables.evaluate(node.text);
  }
  for (const auto &child : node.children) {
    content.append(inlineHtmlFromNode(child, variables));
  }

  if (tag == QLatin1String("b") || tag == QLatin1String("strong")) {
    return QStringLiteral("<b>%1</b>").arg(content);
  }
  if (tag == QLatin1String("i") || tag == QLatin1String("em")) {
    return QStringLiteral("<i>%1</i>").arg(content);
  }
  if (tag == QLatin1String("u")) {
    return QStringLiteral("<u>%1</u>").arg(content);
  }
  if (tag == QLatin1String("big")) {
    return QStringLiteral("<span style=\"font-size:14pt;\">%1</span>").arg(content);
  }
  if (tag == QLatin1String("small")) {
    return QStringLiteral("<span style=\"font-size:8pt;\">%1</span>").arg(content);
  }
  if (tag == QLatin1String("br")) {
    return QStringLiteral("<br/>");
  }
  if (tag == QLatin1String("a") || tag == QLatin1String("anchor")) {
    QString href = variables.evaluateUri(node.attributes.value(QStringLiteral("href")));
    if (href.isEmpty()) {
      return content;
    }
    return QStringLiteral("<a href=\"%1\">%2</a>").arg(href.toHtmlEscaped(), content);
  }
  return content;
}

void DocumentView::addFormWidget(const QString &name, QWidget *widget, bool multiple) {
  if (name.isEmpty()) {
    return;
  }
  FormEntry entry;
  entry.widget = widget;
  entry.multiple = multiple;
  m_formEntries.insert(name, entry);
}

void DocumentView::scrollToTop() {
  verticalScrollBar()->setValue(0);
}

void DocumentView::clearImageRequests() {
  for (auto &reply : m_imageReplies) {
    if (reply) {
      reply->abort();
      reply->deleteLater();
    }
  }
  m_imageReplies.clear();
}

void DocumentView::fetchWbmpImage(const QUrl &url, QLabel *label) {
  if (!url.isValid() || url.isEmpty() || !label) {
    return;
  }

  QNetworkRequest request(url);
  QNetworkReply *reply = m_imageManager.get(request);
  m_imageReplies.append(reply);
  QPointer<QLabel> labelGuard(label);

  connect(reply, &QNetworkReply::finished, this, [this, reply, labelGuard]() {
    if (!labelGuard) {
      reply->deleteLater();
      return;
    }
    if (reply->error() != QNetworkReply::NoError) {
      labelGuard->setText(QStringLiteral("[Image load failed]"));
      reply->deleteLater();
      return;
    }
    QByteArray data = reply->readAll();
    QImage image;
    if (!decodeWbmp(data, &image)) {
      labelGuard->setText(QStringLiteral("[Unsupported image]"));
      reply->deleteLater();
      return;
    }
    labelGuard->setPixmap(QPixmap::fromImage(image));
    labelGuard->setStyleSheet(QString());
    reply->deleteLater();
  });
}

bool DocumentView::decodeWbmp(const QByteArray &data, QImage *outImage) {
  if (!outImage || data.size() < 4) {
    return false;
  }
  int offset = 0;
  const auto byteAt = [&data](int idx) -> unsigned char {
    return static_cast<unsigned char>(data.at(idx));
  };

  int type = byteAt(offset++);
  if (type != 0) {
    return false;
  }
  int fixHeader = byteAt(offset++);
  if (fixHeader != 0) {
    return false;
  }

  int width = 0;
  int height = 0;
  if (!readWbmpInteger(data, offset, width) || !readWbmpInteger(data, offset, height)) {
    return false;
  }
  if (width <= 0 || height <= 0) {
    return false;
  }
  const int rowBytes = (width + 7) / 8;
  const int expectedSize = rowBytes * height;
  if (offset + expectedSize > data.size()) {
    return false;
  }

  QImage image(width, height, QImage::Format_ARGB32);
  image.fill(Qt::white);

  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const int byteIndex = offset + y * rowBytes + (x / 8);
      const int bitIndex = 7 - (x % 8);
      const bool isBlack = (byteAt(byteIndex) >> bitIndex) & 0x1;
      if (isBlack) {
        image.setPixel(x, y, qRgb(0, 0, 0));
      }
    }
  }

  *outImage = image;
  return true;
}

bool DocumentView::readWbmpInteger(const QByteArray &data, int &offset, int &value) {
  value = 0;
  int count = 0;
  while (offset < data.size()) {
    unsigned char byte = static_cast<unsigned char>(data.at(offset++));
    value = (value << 7) | (byte & 0x7F);
    count++;
    if ((byte & 0x80) == 0) {
      return true;
    }
    if (count > 5) {
      return false;
    }
  }
  return false;
}

} // namespace retroWap
