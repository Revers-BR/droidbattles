#ifndef CODEKEYBOARD_H
#define CODEKEYBOARD_H

#include <QMargins>
#include <QPointer>
#include <functional>
#include <QWidget>

class QVBoxLayout;
class QHBoxLayout;
class QPushButton;

// On-screen keyboard for the assembly editor. The system keyboard takes more than
// half of a landscape phone screen; this one is made of the keys code needs and its
// size and position are adjustable (see showSettings()). Keys never take focus, so
// the editor keeps its cursor and selection.
class CodeKeyboard : public QWidget
{
    Q_OBJECT
public:
    explicit CodeKeyboard(QWidget *parent = nullptr);

    // The widget that receives the typed keys.
    void setTarget(QWidget *target) { m_target = target; }
    // Digits only, a narrow block, for number fields
    void setNumeric(bool numeric);

public slots:
    void showSettings();

signals:
    // The keyboard appeared or went away; the editor gives its room back or takes it
    void shownChanged(bool shown);

protected:
    void showEvent(QShowEvent *e) override;
    void hideEvent(QHideEvent *e) override;

private:
    void rebuild();
    void applyLayout();
    void loadSettings();
    void saveSettings() const;
    void sendKey(int key, const QString &text = QString());
    void typeText(const QString &text);
    QPushButton *addKey(QHBoxLayout *row, const QString &label, std::function<void()> action,
                          int stretch = 10, bool repeat = false);

    QPointer<QWidget> m_target;
    QWidget *m_keys;
    QHBoxLayout *m_outer;
    QVBoxLayout *m_rows;
    bool m_symbols = false;
    bool m_shift = false;
    bool m_numeric = false;

    int m_keyHeight = 34;   // px per row
    int m_widthPercent = 100;
    int m_fontSize = 18;
    int m_spacing = 3;
    int m_align = 1;        // 0 left, 1 center, 2 right
};

// Keeps the system keyboard from ever appearing: every text field has its input
// method turned off, and touching one brings up a CodeKeyboard instead (the editor's
// docked one if the field has it, otherwise a shared one along the bottom of the window).
class KeyboardManager : public QObject
{
    Q_OBJECT
public:
    explicit KeyboardManager(QObject *parent = nullptr);
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static bool isTextInput(QWidget *w);
    void focusChanged(QWidget *w);
    void placeOverlay();
    void padScrollArea(QWidget *field);
    void unpadScrollArea();

    QPointer<CodeKeyboard> m_overlay;
    QPointer<QWidget> m_target;
    QPointer<QWidget> m_padded;   // scroll content that got extra room at the bottom
    QMargins m_paddedMargins;
};

#endif
