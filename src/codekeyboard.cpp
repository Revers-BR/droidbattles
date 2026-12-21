#include "codekeyboard.h"

#include <QApplication>
#include <QGuiApplication>
#include <QInputMethod>
#include <QInputMethodQueryEvent>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QAbstractSpinBox>
#include <QScreen>
#include <QWindow>
#include <QScrollArea>
#include <QTimer>
#include <QValidator>
#include <QTextEdit>
#include <QComboBox>
#include <QDialog>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMetaObject>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

CodeKeyboard::CodeKeyboard(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::NoFocus);
    m_outer = new QHBoxLayout(this);
    m_outer->setContentsMargins(0, 0, 0, 0);
    m_keys = new QWidget;
    // The global touch style gives buttons a big minimum height and padding; keys
    // have their own size.
    m_keys->setStyleSheet("QPushButton { min-height: 0px; min-width: 0px; padding: 0px; }");
    m_rows = new QVBoxLayout(m_keys);
    m_rows->setContentsMargins(0, 0, 0, 0);
    loadSettings();
    applyLayout();
    rebuild();
}

void CodeKeyboard::showEvent(QShowEvent *e)
{
    QWidget::showEvent(e);
    emit shownChanged(true);
}

void CodeKeyboard::hideEvent(QHideEvent *e)
{
    QWidget::hideEvent(e);
    emit shownChanged(false);
}

void CodeKeyboard::loadSettings()
{
    QSettings s;
    m_keyHeight = qBound(20, s.value("keyboard/keyHeight", m_keyHeight).toInt(), 120);
    m_widthPercent = qBound(40, s.value("keyboard/widthPercent", m_widthPercent).toInt(), 100);
    m_fontSize = qBound(10, s.value("keyboard/fontSize", m_fontSize).toInt(), 40);
    m_spacing = qBound(0, s.value("keyboard/spacing", m_spacing).toInt(), 16);
    m_align = qBound(0, s.value("keyboard/align", m_align).toInt(), 2);
}

void CodeKeyboard::saveSettings() const
{
    QSettings s;
    s.setValue("keyboard/keyHeight", m_keyHeight);
    s.setValue("keyboard/widthPercent", m_widthPercent);
    s.setValue("keyboard/fontSize", m_fontSize);
    s.setValue("keyboard/spacing", m_spacing);
    s.setValue("keyboard/align", m_align);
}

// Places the keys block inside the available width according to width and position.
void CodeKeyboard::applyLayout()
{
    while (m_outer->count()) {
        QLayoutItem *item = m_outer->takeAt(0);
        if (item->widget() != m_keys)
            delete item;
    }
    const int width = m_numeric ? qMin(m_widthPercent, 40) : m_widthPercent;
    const int free = 100 - width;
    const int left = m_align == 0 ? 0 : (m_align == 1 ? free / 2 : free);
    const int right = free - left;
    if (left)
        m_outer->addStretch(left);
    m_outer->addWidget(m_keys, width);
    if (right)
        m_outer->addStretch(right);
}

QPushButton *CodeKeyboard::addKey(QHBoxLayout *row, const QString &label,
                                  std::function<void()> action, int stretch, bool repeat)
{
    QPushButton *key = new QPushButton(label);
    key->setFocusPolicy(Qt::NoFocus);
    key->setFixedHeight(m_keyHeight);
    key->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    QFont f = key->font();
    f.setPixelSize(m_fontSize);
    key->setFont(f);
    if (repeat) {
        key->setAutoRepeat(true);
        key->setAutoRepeatDelay(400);
        key->setAutoRepeatInterval(60);
    }
    connect(key, &QPushButton::clicked, this, action);
    row->addWidget(key, stretch);
    return key;
}

void CodeKeyboard::sendKey(int key, const QString &text)
{
    if (!m_target)
        return;
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, text);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, text);
    QApplication::sendEvent(m_target, &press);
    QApplication::sendEvent(m_target, &release);
}

void CodeKeyboard::typeText(const QString &text)
{
    sendKey(0, text);
}

void CodeKeyboard::setNumeric(bool numeric)
{
    if (numeric == m_numeric)
        return;
    m_numeric = numeric;
    m_shift = false;
    applyLayout();
    rebuild();
}

void CodeKeyboard::rebuild()
{
    // Drop the old rows (a click on one of their keys may be what triggered this)
    while (QLayoutItem *item = m_rows->takeAt(0)) {
        if (QLayout *l = item->layout()) {
            while (QLayoutItem *k = l->takeAt(0)) {
                if (k->widget())
                    k->widget()->deleteLater();
                delete k;
            }
        }
        delete item;
    }
    m_rows->setSpacing(m_spacing);

    auto newRow = [this]() {
        QHBoxLayout *row = new QHBoxLayout;
        row->setSpacing(m_spacing);
        row->setContentsMargins(0, 0, 0, 0);
        m_rows->addLayout(row);
        return row;
    };
    auto chars = [this](QHBoxLayout *row, const QString &list) {
        for (QChar c : list) {
            QString shown = m_shift ? QString(c).toUpper() : QString(c);
            addKey(row, shown, [this, shown]() {
                typeText(shown);
                if (m_shift) {
                    m_shift = false;
                    rebuild();
                }
            });
        }
    };

    if (m_numeric) {
        auto key = [this](QHBoxLayout *row, const QString &t) {
            addKey(row, t, [this, t]() { typeText(t); });
        };
        QHBoxLayout *r = newRow();
        chars(r, "123");
        addKey(r, "<-", [this]() { sendKey(Qt::Key_Backspace); }, 10, true);
        r = newRow();
        chars(r, "456");
        addKey(r, "Hide", [this]() { hide(); }, 10);
        r = newRow();
        chars(r, "789");
        addKey(r, "Enter", [this]() { sendKey(Qt::Key_Return, "\r"); }, 10);
        r = newRow();
        key(r, "-");
        chars(r, "0");
        key(r, ".");
        addKey(r, "Set", [this]() { showSettings(); }, 10);
        return;
    }

    chars(newRow(), "1234567890");
    if (!m_symbols) {
        chars(newRow(), "qwertyuiop");
        QHBoxLayout *r2 = newRow();
        chars(r2, "asdfghjkl");
        addKey(r2, ":", [this]() { typeText(":"); });
        QHBoxLayout *r3 = newRow();
        QPushButton *shift = addKey(r3, "Shift", [this]() { m_shift = !m_shift; rebuild(); }, 15);
        shift->setCheckable(true);
        shift->setChecked(m_shift);
        chars(r3, "zxcvbnm");
        addKey(r3, "<-", [this]() { sendKey(Qt::Key_Backspace); }, 15, true);
    } else {
        chars(newRow(), ":;,@#%+-*/");
        chars(newRow(), "()[]{}=_\"'");
        QHBoxLayout *r3 = newRow();
        addKey(r3, "<", [this]() { sendKey(Qt::Key_Left); }, 20, true);
        addKey(r3, "^", [this]() { sendKey(Qt::Key_Up); }, 20, true);
        addKey(r3, "v", [this]() { sendKey(Qt::Key_Down); }, 20, true);
        addKey(r3, ">", [this]() { sendKey(Qt::Key_Right); }, 20, true);
        addKey(r3, "<-", [this]() { sendKey(Qt::Key_Backspace); }, 20, true);
    }

    QHBoxLayout *r4 = newRow();
    addKey(r4, m_symbols ? "abc" : "#+=", [this]() { m_symbols = !m_symbols; m_shift = false; rebuild(); }, 14);
    addKey(r4, "Set", [this]() { showSettings(); }, 12);
    addKey(r4, ",", [this]() { typeText(","); }, 10);
    addKey(r4, "Space", [this]() { typeText(" "); }, 40, true);
    addKey(r4, ".", [this]() { typeText("."); }, 10);
    addKey(r4, "Enter", [this]() { sendKey(Qt::Key_Return, "\r"); }, 16, true);
    addKey(r4, "Hide", [this]() { hide(); }, 12);
}

void CodeKeyboard::showSettings()
{
    // Compact bar along the top of the window, so the keyboard stays in view and
    // shows the change while a slider moves.
    QDialog dlg(window(), Qt::Dialog | Qt::FramelessWindowHint);
    dlg.setStyleSheet("QDialog { background: #f2f1ea; border-bottom: 2px solid #888; }");
    QGridLayout *grid = new QGridLayout(&dlg);
    // Two groups (name, slider, value) side by side with a gap column between them
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(5, 1);
    grid->setColumnMinimumWidth(3, 40);
    grid->setHorizontalSpacing(12);

    auto addSlider = [&](const QString &name, int min, int max, int value, const QString &unit,
                         int row, int col, std::function<void(int)> apply) {
        QSlider *slider = new QSlider(Qt::Horizontal);
        slider->setRange(min, max);
        slider->setValue(value);
        QLabel *label = new QLabel(QString::number(value) + unit);
        label->setMinimumWidth(90);
        QLabel *title = new QLabel(name);
        title->setMinimumWidth(110);
        const int c = col * 4;
        grid->addWidget(title, row, c);
        grid->addWidget(slider, row, c + 1);
        grid->addWidget(label, row, c + 2);
        connect(slider, &QSlider::valueChanged, this, [=](int v) {
            label->setText(QString::number(v) + unit);
            apply(v);
            saveSettings();
        });
        return slider;
    };

    QSlider *h = addSlider("Height", 20, 120, m_keyHeight, " px", 0, 0, [this](int v) { m_keyHeight = v; rebuild(); });
    QSlider *w = addSlider("Width", 40, 100, m_widthPercent, " %", 0, 1, [this](int v) { m_widthPercent = v; applyLayout(); });
    QSlider *f = addSlider("Text", 10, 40, m_fontSize, " px", 1, 0, [this](int v) { m_fontSize = v; rebuild(); });
    QSlider *s = addSlider("Spacing", 0, 16, m_spacing, " px", 1, 1, [this](int v) { m_spacing = v; rebuild(); });

    QComboBox *align = new QComboBox;
    align->addItems({"Left", "Center", "Right"});
    align->setCurrentIndex(m_align);
    grid->addWidget(new QLabel("Position"), 2, 0);
    grid->addWidget(align, 2, 1, 1, 2);
    connect(align, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int i) {
        m_align = i;
        applyLayout();
        saveSettings();
    });

    QPushButton *reset = new QPushButton("Reset");
    QPushButton *close = new QPushButton("Close");
    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->setSpacing(12);
    buttons->addWidget(reset, 1);
    buttons->addWidget(close, 1);
    grid->addLayout(buttons, 2, 4, 1, 3);
    connect(reset, &QPushButton::clicked, this, [=]() {
        h->setValue(34);
        w->setValue(100);
        f->setValue(18);
        s->setValue(3);
        align->setCurrentIndex(1);
    });
    connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);

    dlg.setFixedWidth(window()->width());
    dlg.adjustSize();
    dlg.move(window()->mapToGlobal(QPoint(0, 0)));
    dlg.exec();
}

KeyboardManager::KeyboardManager(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
}

bool KeyboardManager::isTextInput(QWidget *w)
{
    if (auto *e = qobject_cast<QLineEdit *>(w))
        return !e->isReadOnly();
    if (auto *e = qobject_cast<QTextEdit *>(w))
        return !e->isReadOnly();
    if (auto *e = qobject_cast<QPlainTextEdit *>(w))
        return !e->isReadOnly();
    return false;
}

// The widget that really edits text: the field itself, or the text edit whose viewport
// received the event (scroll areas deliver mouse events to their viewport).
static QWidget *textOwner(QWidget *w)
{
    if (qobject_cast<QLineEdit *>(w) || qobject_cast<QTextEdit *>(w) || qobject_cast<QPlainTextEdit *>(w))
        return w;
    QWidget *p = w->parentWidget();
    if (auto *e = qobject_cast<QTextEdit *>(p))
        return e->viewport() == w ? p : nullptr;
    if (auto *e = qobject_cast<QPlainTextEdit *>(p))
        return e->viewport() == w ? p : nullptr;
    return nullptr;
}

bool KeyboardManager::eventFilter(QObject *watched, QEvent *event)
{
    QWidget *w = qobject_cast<QWidget *>(watched);
    if (!w)
        return false;
    switch (event->type()) {
    case QEvent::Polish:
        // File dialogs are a small window in the middle; make them use the screen
        if (qobject_cast<QFileDialog *>(w))
            w->setWindowState(w->windowState() | Qt::WindowMaximized);
        Q_FALLTHROUGH();
    case QEvent::FocusIn:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease: {
        QWidget *owner = textOwner(w);
        if (owner) {
            // Qt turns this back on by itself now and then, and the touch itself asks
            // for the keyboard, so it is switched off again before every one of those.
            owner->setAttribute(Qt::WA_InputMethodEnabled, false);
            if (event->type() == QEvent::FocusIn || event->type() == QEvent::MouseButtonRelease)
                focusChanged(owner);
        } else if (event->type() == QEvent::FocusIn) {
            focusChanged(w);
        }
        break;
    }
    case QEvent::InputMethodQuery:
        // What Android asks before it opens its keyboard. Answering "not enabled" here
        // does not depend on a widget attribute that Qt may reset behind our back.
        if (textOwner(w)) {
            static_cast<QInputMethodQueryEvent *>(event)->setValue(Qt::ImEnabled, false);
            return true;
        }
        break;
    case QEvent::Resize:
    case QEvent::LayoutRequest:
        if (m_overlay && m_overlay->isVisible() && (w == m_overlay || w == m_overlay->parentWidget()))
            placeOverlay();
        break;
    default:
        break;
    }
    return false;
}

void KeyboardManager::focusChanged(QWidget *w)
{
    if (m_overlay && (w == m_overlay || m_overlay->isAncestorOf(w)))
        return;
    QGuiApplication::inputMethod()->hide();

    if (!isTextInput(w)) {
        if (m_overlay)
            m_overlay->hide();
        unpadScrollArea();
        return;
    }
    if (auto *docked = qobject_cast<CodeKeyboard *>(w->property("codeKeyboard").value<QObject *>())) {
        if (m_overlay)
            m_overlay->hide();
        unpadScrollArea();
        docked->setTarget(w);   // the same keyboard types into whichever field has the focus
        docked->show();
        return;
    }
    if (!m_overlay)
        m_overlay = new CodeKeyboard;
        connect(m_overlay, &CodeKeyboard::shownChanged, this, [this](bool shown) {
            if (!shown)
                unpadScrollArea();
        });
    m_target = w;
    unpadScrollArea();
    auto *line = qobject_cast<QLineEdit *>(w);
    const bool numeric = line && (qobject_cast<QAbstractSpinBox *>(line->parentWidget())
                                  || qobject_cast<const QIntValidator *>(line->validator())
                                  || qobject_cast<const QDoubleValidator *>(line->validator()));
    m_overlay->setNumeric(numeric);
    m_overlay->setTarget(w);
    m_overlay->setParent(w->window());
    m_overlay->show();
    m_overlay->raise();
    placeOverlay();
    padScrollArea(w);
}

// A field near the end of a scroll area cannot be scrolled above the keyboard, as
// there is nothing below it to scroll over. Give the content room for the keyboard.
static int hiddenBelowScreen(QWidget *win);

void KeyboardManager::padScrollArea(QWidget *field)
{
    QScrollArea *area = nullptr;
    for (QWidget *p = field->parentWidget(); p && !area; p = p->parentWidget())
        area = qobject_cast<QScrollArea *>(p);

    // Without a scroll area the window's own content is squeezed above the keyboard
    QWidget *content = area ? area->widget() : field->window();
    if (content && content->layout()) {
        m_padded = content;
        m_paddedMargins = content->layout()->contentsMargins();
        QMargins m = m_paddedMargins;
        m.setBottom(m.bottom() + m_overlay->height() + hiddenBelowScreen(field->window()));
        content->layout()->setContentsMargins(m);
    }
    if (area) {
        QPointer<QWidget> f = field;
        QTimer::singleShot(50, area, [area, f]() {
            if (f)
                area->ensureWidgetVisible(f, 0, 30);
        });
    }
}

void KeyboardManager::unpadScrollArea()
{
    if (m_padded && m_padded->layout())
        m_padded->layout()->setContentsMargins(m_paddedMargins);
    m_padded = nullptr;
}

// How far the bottom of the window reaches below what the screen shows (a dialog
// that was maximized can run under the navigation bar)
static int hiddenBelowScreen(QWidget *win)
{
    QWindow *handle = win->window()->windowHandle();
    QScreen *screen = handle ? handle->screen() : QGuiApplication::primaryScreen();
    if (!screen)
        return 0;
    const int windowBottom = win->mapToGlobal(QPoint(0, win->height())).y();
    return qMax(0, windowBottom - (screen->availableGeometry().bottom() + 1));
}

void KeyboardManager::placeOverlay()
{
    QWidget *win = m_overlay ? m_overlay->parentWidget() : nullptr;
    if (!win)
        return;
    const int h = m_overlay->sizeHint().height();
    m_overlay->setGeometry(0, win->height() - hiddenBelowScreen(win) - h, win->width(), h);
}
