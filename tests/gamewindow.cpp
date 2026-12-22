#include "gamewindow.h"
#include <QPainter>
#include <QLinearGradient>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QShortcut>
#include <QKeySequence>
#include <QFont>
#include <QDebug>
#include <algorithm>

namespace {
constexpr int sceneWidth = 960;
constexpr int sceneHeight = 540;
constexpr double floorY = 425.0;
constexpr double playerX = 350.0;
constexpr double spriteScale = 0.23;
constexpr double sourceAnchorX = 590.0;

void setPainterFont(QPainter &p, int pixels, bool bold = false)
{
    QFont f = p.font();
    f.setPixelSize(pixels);
    f.setBold(bold);
    p.setFont(f);
}

QRect solidBounds(const QImage &image)
{
    int left = image.width(), top = image.height(), right = -1, bottom = -1;
    for (int y = 0; y < image.height(); ++y) {
        const QRgb *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(row[x]) <= 75) continue;
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
    }
    if (right < left || bottom < top) return image.rect();
    return QRect(QPoint(left, top), QPoint(right, bottom));
}

class MenuPage : public QWidget
{
public:
    using QWidget::QWidget;
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient bg(0, 0, width(), height());
        bg.setColorAt(0, QColor("#080b15"));
        bg.setColorAt(0.55, QColor("#18132b"));
        bg.setColorAt(1, QColor("#080b15"));
        p.fillRect(rect(), bg);
        p.setPen(QPen(QColor(106, 84, 180, 30), 1));
        for (int x = -height(); x < width(); x += 48)
            p.drawLine(x, height(), x + height(), 0);
        p.setPen(QPen(QColor("#6250a9"), 2));
        p.drawLine(width()/2 - 100, 65, width()/2 + 100, 65);
        p.drawLine(width()/2 - 100, height()-65, width()/2 + 100, height()-65);
    }
};
}

Arena::Arena(QWidget *parent) : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    loadSprites();
    timer.setTimerType(Qt::PreciseTimer);
    timer.setInterval(16);
    connect(&timer, &QTimer::timeout, this, [this] { tick(); });
}

void Arena::loadSprites()
{
    const char *names[] = {"gojoIdle.png", "gojoJump1.png", "gojoJump2.png",
        "gojoJump3.png", "gojoKneel.png", "gojoPunch1.png", "gojoPunch2.png", "gojoPunch3.png"};
    for (int i = 0; i < GojoAnimation::FrameCount; ++i) {
        const QString path = QStringLiteral(":/sprites/Gojo/") + QString::fromLatin1(names[i]);
        QImage image(path);
        if (image.isNull()) {
            qWarning() << "Missing sprite:" << path;
            continue;
        }
        image = image.convertToFormat(QImage::Format_ARGB32);
        const QRect bounds = solidBounds(image);
        // Suppress very faint alpha specks without changing the source PNG.
        for (int y = 0; y < image.height(); ++y) {
            QRgb *row = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < image.width(); ++x)
                if (qAlpha(row[x]) <= 15) row[x] = 0;
        }
        const QRect crop = bounds.adjusted(-4, -4, 4, 4).intersected(image.rect());
        sprites[i].bounds = bounds;
        sprites[i].image = QPixmap::fromImage(image.copy(crop));
        // The drawing code derives the crop offset from the stored bounds.
        sprites[i].image.setDevicePixelRatio(1.0);
    }
}

void Arena::start()
{
    gojo.reset();
    clock.start();
    timer.start();
    setFocus(Qt::OtherFocusReason);
    update();
}

void Arena::stop()
{
    timer.stop();
    gojo.reset();
}

void Arena::tick()
{
    gojo.step(clock.restart() / 1000.0);
    update();
}

void Arena::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#080a13"));
    const double scale = std::min(width() / double(sceneWidth), height() / double(sceneHeight));
    p.translate((width() - sceneWidth * scale) / 2.0, (height() - sceneHeight * scale) / 2.0);
    p.scale(scale, scale);
    p.setClipRect(0, 0, sceneWidth, sceneHeight);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient sky(0, 0, 0, floorY);
    sky.setColorAt(0, QColor("#101524"));
    sky.setColorAt(1, QColor("#28233b"));
    p.fillRect(QRectF(0, 0, sceneWidth, floorY), sky);
    p.setPen(QPen(QColor(125, 109, 187, 23), 1));
    for (int x = 0; x < sceneWidth; x += 48) p.drawLine(x, 0, x, int(floorY));
    for (int y = 0; y < floorY; y += 48) p.drawLine(0, y, sceneWidth, y);
    p.fillRect(QRectF(0, floorY, sceneWidth, sceneHeight-floorY), QColor("#111521"));
    p.setPen(QPen(QColor("#8170c6"), 2));
    p.drawLine(QPointF(0, floorY), QPointF(sceneWidth, floorY));
    p.setPen(QPen(QColor("#282e43"), 1));
    for (int x = -300; x < sceneWidth + 300; x += 100)
        p.drawLine(QPointF(x, floorY), QPointF(sceneWidth/2.0 + (x-sceneWidth/2.0)*1.5, sceneHeight));
    p.drawLine(0, 460, sceneWidth, 460);
    p.drawLine(0, 500, sceneWidth, 500);

    const double shadowScale = 1.0 - gojo.height() / 420.0;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 100));
    p.drawEllipse(QPointF(playerX, floorY + 2), 66 * shadowScale, 9 * shadowScale);

    const Sprite &sprite = sprites[gojo.frame()];
    if (!sprite.image.isNull()) {
        const int cropLeft = std::max(0, sprite.bounds.left()-4);
        const int cropTop = std::max(0, sprite.bounds.top()-4);
        const double x = playerX + (cropLeft - sourceAnchorX) * spriteScale;
        const double y = floorY - gojo.height() + (cropTop - sprite.bounds.bottom() - 1) * spriteScale;
        QRectF target(x, y, sprite.image.width()*spriteScale, sprite.image.height()*spriteScale);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawPixmap(target, sprite.image, QRectF(sprite.image.rect()));
    } else {
        p.setPen(Qt::white);
        p.drawText(QRectF(playerX-140, 250, 280, 40), Qt::AlignCenter, QStringLiteral("Sprite no disponible"));
    }

    p.setPen(QColor("#dcd8f7"));
    setPainterFont(p, 20, true);
    p.drawText(QRectF(30, 20, 320, 32), Qt::AlignVCenter, QStringLiteral("GOJO  /  PRUEBA VISUAL"));
    p.setPen(QColor("#a59bc9"));
    setPainterFont(p, 13);
    p.drawText(QRectF(600, 22, 330, 28), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("RIFT FIGHTERS  /  PROTOTIPO"));
    p.setPen(QColor("#dedcf2"));
    setPainterFont(p, 15);
    p.drawText(QRectF(0, 477, sceneWidth, 32), Qt::AlignCenter, QStringLiteral("W  Saltar      S  Agacharse      CLICK IZQ.  Golpear      ESC  Menu"));
}

void Arena::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_W || event->key() == Qt::Key_S) {
        if (!event->isAutoRepeat()) {
            if (event->key() == Qt::Key_W) gojo.jump();
            else gojo.setCrouch(true);
            update();
        }
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void Arena::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_S || event->key() == Qt::Key_W) {
        if (!event->isAutoRepeat() && event->key() == Qt::Key_S) gojo.setCrouch(false);
        event->accept();
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void Arena::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        setFocus(Qt::MouseFocusReason);
        gojo.punch();
        update();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void Arena::focusOutEvent(QFocusEvent *event)
{
    gojo.setCrouch(false);
    QWidget::focusOutEvent(event);
}

GameWindow::GameWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("Rift Fighters"));
    setMinimumSize(640, 360);
    pages = new QStackedWidget(this);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(pages);
    auto *menuPage = new MenuPage;
    auto *layout = new QVBoxLayout(menuPage);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(12);
    layout->addStretch(2);
    auto *title = new QLabel(QStringLiteral("RIFT FIGHTERS"), menuPage);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("color: #f3efff; font-size: 48px; font-weight: 900;");
    layout->addWidget(title);
    auto *sub = new QLabel(QStringLiteral("PROTOTIPO  /  01"), menuPage);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("color: #ab9ddd; font-size: 14px; font-weight: 600;");
    layout->addWidget(sub);
    layout->addSpacing(20);
    playButton = new QPushButton(QStringLiteral("JUGAR"), menuPage);
    playButton->setFixedSize(220, 54);
    playButton->setCursor(Qt::PointingHandCursor);
    playButton->setStyleSheet("QPushButton { background: #6852b5; color: white; font-size: 20px; font-weight: bold; border: 1px solid #a795ef; border-radius: 5px; } QPushButton:hover, QPushButton:focus { background: #8068d4; } QPushButton:pressed { background: #503e90; }");
    layout->addWidget(playButton, 0, Qt::AlignHCenter);
    layout->addStretch(3);
    pages->addWidget(menuPage);
    arena = new Arena;
    pages->addWidget(arena);
    connect(playButton, &QPushButton::clicked, this, [this] { play(); });
    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escape, &QShortcut::activated, this, [this] { menu(); });
    pages->setCurrentIndex(0);
    playButton->setFocus();
}

void GameWindow::play()
{
    pages->setCurrentWidget(arena);
    arena->start();
}

void GameWindow::menu()
{
    if (pages->currentWidget() != arena) return;
    arena->stop();
    pages->setCurrentIndex(0);
    playButton->setFocus();
}
