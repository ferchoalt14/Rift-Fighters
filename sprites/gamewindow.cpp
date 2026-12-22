#include "gamewindow.h"
#include <QPainter>
#include <QBrush>
#include <QLinearGradient>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFontMetrics>
#include <QRadialGradient>
#include <QLabel>
#include <QShortcut>
#include <QKeySequence>
#include <QFont>
#include <QDebug>
#include <algorithm>
#include <cmath>

namespace {
constexpr int sceneWidth = 960;
constexpr int sceneHeight = 540;
constexpr double spriteScale = 0.23;
constexpr double sourceAnchorX = 590.0;
constexpr double kneelScale = 0.83;
const QRectF fallButton(735, 58, 195, 32);
const QRectF hitButton(735, 96, 195, 32);
const QRectF ultimateButton(735, 134, 195, 32);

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
        "gojoJump3.png", "gojoKneel.png", "gojoPunch1.png", "gojoPunch2.png", "gojoPunch3.png",
        "gojoWalk1.png", "gojoWalk2.png", "gojoWalk3.png",
        "gojoBackingUp1.png", "gojoBackingUp2.png", "gojoBackingUp3.png", "gojoBackingUp4.png",
        "gojoGuard1.png",
        "gojoGuard2.png",
        "gojoKick1.png",
        "gojoKick2.png",
        "gojoKick3.png",
        "gojoRed1.png",
        "gojoRed2.png",
        "gojoRed3.png",
        "gojoRed4.png",
        "gojoHitted1.png",
        "gojoHitted2.png",
        "gojoAir.png",
        "gojoAir2.png",
        "gojoGround.png",
        "gojoGettingUp.png",
        "gojoGettingUp2.png",
        "gojoGettingUp3.png",
        "gojoBlue1.png", "gojoBlue2.png", "gojoBlue3.png", "gojoBlue4.png",
        "gojoUlti1.png", "gojoUlti2.png", "gojoUlti3.png", "gojoUlti4.png",
        "gojoUlti5.png", "gojoUlti6.png", "gojoUlti7.png", "gojoulti8.png",
        "gojoUlti9.png", "gojoUlti10.png", "gojoUlti11.png", "gojoUlti12.png", "gojoWalk4.png"};
    static_assert(sizeof(names) / sizeof(names[0]) == GojoAnimation::FrameCount, "Missing frame mapping");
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
        sprites[i].scale = spriteScale;
        sprites[i].anchorX = sourceAnchorX;
        if (i == GojoAnimation::Kneel) {
            sprites[i].scale *= kneelScale;
        } else if (i >= GojoAnimation::Walk1 && i <= GojoAnimation::BackingUp4) {
            // Match the standing scale across source images with different canvas sizes.
            constexpr double heights[] = {290, 286, 290, 270, 290, 288, 290};
            constexpr double anchors[] = {540, 535, 520, 420, 540, 520, 530};
            const int j = i - GojoAnimation::Walk1;
            sprites[i].scale = heights[j] / std::max(1, bounds.height());
            sprites[i].anchorX = anchors[j];
        } else if (i >= GojoAnimation::Guard1 && i <= GojoAnimation::GetUp3) {
            // Target heights and body anchors, in the same order as the new frames.
            constexpr double heights[] = {290, 290, 280, 280, 278, 290, 290, 290, 290,
                                          290, 275, 265, 108, 76, 116, 186, 254};
            constexpr double anchors[] = {590, 580, 465, 515, 450, 520, 530, 490, 540,
                                          590, 570, 550, 1050, 1090, 1080, 820, 560};
            static_assert(sizeof(heights)/sizeof(heights[0]) == GojoAnimation::GetUp3-GojoAnimation::Guard1+1, "Missing scale");
            static_assert(sizeof(anchors)/sizeof(anchors[0]) == GojoAnimation::GetUp3-GojoAnimation::Guard1+1, "Missing anchor");
            const int j = i - GojoAnimation::Guard1;
            sprites[i].scale = heights[j] / std::max(1, bounds.height());
            sprites[i].anchorX = anchors[j];
        } else if (i >= GojoAnimation::Blue1 && i <= GojoAnimation::Blue4) {
            constexpr double anchors[] = {540,590,590,590};
            sprites[i].scale = 290.0 / std::max(1,bounds.height());
            sprites[i].anchorX = anchors[i-GojoAnimation::Blue1];
        } else if (i >= GojoAnimation::Ultimate1 && i <= GojoAnimation::Ultimate12) {
            // These 12 images share the same source canvas and foot alignment.
            sprites[i].scale = 0.23;
            sprites[i].anchorX = 590.0;
        } else if (i == GojoAnimation::Walk4) {
            sprites[i].scale = 290.0 / std::max(1,bounds.height());
            sprites[i].anchorX = 530.0;
        }
        sprites[i].image = QPixmap::fromImage(image.copy(crop));
        // The drawing code derives the crop offset from the stored bounds.
        sprites[i].image.setDevicePixelRatio(1.0);
    }
    auto loadEffect = [](const QString &name) {
        QImage image(QStringLiteral(":/sprites/Gojo/") + name);
        if (image.isNull()) { qWarning() << "Missing effect" << name; return QPixmap(); }
        image = image.convertToFormat(QImage::Format_ARGB32);
        return QPixmap::fromImage(image.copy(solidBounds(image).adjusted(-8,-8,8,8).intersected(image.rect())));
    };
    for (int i=0;i<4;++i) redSprites[i]=loadEffect(QStringLiteral("red%1.png").arg(i+1));
    for (int i=0;i<3;++i) {
        blueSprites[i]=loadEffect(QStringLiteral("blue%1.png").arg(i+1));
        purpleSprites[i]=loadEffect(QStringLiteral("hollowPurple%1.png").arg(i+1));
    }
}

void Arena::start(int stageIndex)
{
    stage = &stages.at(static_cast<std::size_t>(stageIndex));
    // The stitched panorama already contains the aligned, deduplicated overlap.
    // Manor deliberately retains its original two-image rendering path.
    if (stage->panorama) {
        stageA.load(QStringLiteral(":/scenarios/") + QString::fromLatin1(stage->panorama));
        stageB = QPixmap();
        worldWidth = stage->worldWidth(sceneHeight);
        partAWidth = worldWidth;
        if (stageA.isNull()) qWarning() << "Missing panorama:" << stage->panorama;
    } else {
        stageA.load(QStringLiteral(":/scenarios/") + QString::fromLatin1(stage->partA));
        stageB.load(QStringLiteral(":/scenarios/") + QString::fromLatin1(stage->partB));
        partAWidth = stage->displayWidthA(sceneHeight);
        worldWidth = stage->worldWidth(sceneHeight);
    }
    floorY = sceneHeight * stage->groundFraction;
    gojo.setArenaWidth(worldWidth);
    gojo.reset();
    leftHeld = rightHeld = false;
    cameraX = gojo.cameraTarget();
    clock.start();
    timer.start();
    setFocus(Qt::OtherFocusReason);
    update();
}

void Arena::stop()
{
    timer.stop();
    gojo.reset();
    leftHeld = rightHeld = false;
    cameraX = 0.0;
}

void Arena::tick()
{
    const double dt = std::clamp(clock.restart() / 1000.0, 0.0, 0.05);
    gojo.step(dt);
    double target = gojo.cameraTarget();
    if (gojo.redState() != GojoAnimation::RedInactive)
        target = std::clamp(std::max(target, gojo.redX() - 780.0), 0.0, worldWidth - sceneWidth);
    const auto &blue = gojo.blueProjectile();
    const auto &purple = gojo.purpleProjectile();
    if (blue.phase != ProjectilePhase::Inactive)
        target = std::max(target, blue.x - 780.0);
    // Temporarily track the ultimate when it leaves the player view, then return.
    if (purple.phase != ProjectilePhase::Inactive)
        target = std::max(target, purple.x - 680.0);
    target = std::clamp(target, 0.0, worldWidth - sceneWidth);
    cameraX += (target - cameraX) * (1.0 - std::exp(-10.0 * dt));
    if (std::abs(target - cameraX) < 0.15) cameraX = target;
    cameraX = std::clamp(cameraX, 0.0, worldWidth - sceneWidth);
    update();
}

void Arena::drawRed(QPainter &p)
{
    if (gojo.redState() == GojoAnimation::RedInactive) return;
    const double x = gojo.redX();
    const double y = floorY - 190.0;
    const double age = gojo.redAge();
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    if (gojo.redState() == GojoAnimation::RedFlying) {
        const int index = age < 0.08 ? 0 : (age < 0.23 ? 1 : 2);
        const double widths[] = {43, 94, 148};
        const QPixmap &image = redSprites[index];
        if (!image.isNull()) {
            const double w = widths[index];
            const double h = w * image.height() / double(image.width());
            const double anchor = index == 0 ? 0.5 : 0.78;
            p.drawPixmap(QRectF(x-w*anchor, y-h/2, w, h), image, QRectF(image.rect()));
        }
    } else {
        const double t = std::clamp(age / 0.48, 0.0, 1.0);
        const QPixmap &image = redSprites[3];
        const double w = 90.0 + 150.0 * t;
        if (!image.isNull()) {
            const double h = w * image.height() / double(image.width());
            p.setOpacity(1.0-t);
            p.drawPixmap(QRectF(x-w/2, y-h/2, w, h), image, QRectF(image.rect()));
            p.setOpacity(1.0);
        }
        p.setBrush(Qt::NoBrush);
        for (int i = 0; i < 2; ++i) {
            const double phase = t - i * 0.14;
            if (phase < 0.0) continue;
            const double r = 18.0 + 118.0 * phase;
            p.setPen(QPen(QColor(255, 76, 96, int(210*(1.0-t))), 3.0*(1.0-t)+0.5));
            p.drawEllipse(QPointF(x,y), r, r);
        }
        p.setPen(QPen(QColor(255, 156, 166, int(235*(1.0-t))), 2.0));
        for (int i = 0; i < 14; ++i) {
            const double a = i * 6.28318530718 / 14.0;
            const double r = 20.0 + (65.0 + (i%3)*22.0)*t;
            p.drawLine(QPointF(x+std::cos(a)*r, y+std::sin(a)*r),
                       QPointF(x+std::cos(a)*(r+15.0*(1.0-t)), y+std::sin(a)*(r+15.0*(1.0-t))));
        }
    }
    p.restore();
}

void Arena::drawBlue(QPainter &p)
{
    const Projectile &b = gojo.blueProjectile();
    if (b.phase == ProjectilePhase::Inactive) return;
    const bool impact = b.phase == ProjectilePhase::Impact;
    const int i = impact ? 2 : (b.age < 0.13 ? 0 : 1);
    const QPixmap &img = blueSprites[i];
    if (img.isNull()) return;
    const double t = std::clamp(b.age / GojoAnimation::blueSpec.impactDuration,0.0,1.0);
    const double h = impact ? 160.0 + 40.0*t : (i==0 ? 82.0 : 92.0);
    const double w = h*img.width()/double(img.height());
    const double y = floorY - 190.0;
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform,true);
    if (impact) p.setOpacity(1.0-t);
    const double anchor = i==1 ? 0.82 : 0.5;
    p.drawPixmap(QRectF(b.x-w*anchor,y-h/2,w,h),img,QRectF(img.rect()));
    if (impact) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(110,185,255,int(180*(1-t))),2));
        const double radius=110.0*(1-t)+12.0;
        p.drawEllipse(QPointF(b.x,y),radius,radius);
    }
    p.restore();
}

void Arena::drawPurple(QPainter &p)
{
    const Projectile &u = gojo.purpleProjectile();
    if (u.phase == ProjectilePhase::Inactive) return;
    const bool impact = u.phase == ProjectilePhase::Impact;
    const int index = impact ? 0 : (u.age < 0.12 ? 0 : (u.age < 0.29 ? 1 : 2));
    const double t = impact ? std::clamp(u.age/GojoAnimation::purpleSpec.impactDuration,0.0,1.0) : 0.0;
    const double h = impact ? 300.0+95.0*t : std::min(310.0,200.0+u.age*370.0);
    const QPixmap &img = purpleSprites[index];
    const double y = floorY-190.0;
    p.save();
    p.setRenderHint(QPainter::Antialiasing,true);
    p.setRenderHint(QPainter::SmoothPixmapTransform,true);
    QRadialGradient halo(QPointF(u.x,y),h*0.72);
    halo.setColorAt(0,QColor(240,170,255,impact?int(110*(1-t)):110));
    halo.setColorAt(1,QColor(120,25,220,0));
    p.setPen(Qt::NoPen); p.setBrush(QBrush(halo));
    p.drawEllipse(QPointF(u.x,y),h*0.72,h*0.72);
    if (!img.isNull()) {
        const double w=h*img.width()/double(img.height());
        const double anchor=index==0 ? 0.5 : (index==1 ? 0.76 : 0.84);
        p.setOpacity(impact ? 1.0-t : 1.0);
        p.drawPixmap(QRectF(u.x-w*anchor,y-h/2,w,h),img,QRectF(img.rect()));
        p.setOpacity(1.0);
    }
    if (impact) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(222,150,255,int(215*(1-t))),4));
        p.drawEllipse(QPointF(u.x,y),80+210*t,80+210*t);
    }
    p.restore();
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
    p.save();
    p.translate(-cameraX, 0);
    const double playerX = gojo.position();
    // Draw the entire panorama at its native aspect ratio; only the camera clips it.
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.fillRect(QRectF(0,0,worldWidth,sceneHeight), QColor("#171723"));
    if (!stageA.isNull()) p.drawPixmap(QRectF(0,0,partAWidth,sceneHeight),stageA,QRectF(stageA.rect()));
    if (!stageB.isNull()) p.drawPixmap(QRectF(partAWidth,0,worldWidth-partAWidth,sceneHeight),stageB,QRectF(stageB.rect()));
    // Only the camera viewport is clipped, not the map assets.
    if (gojo.state() == GojoAnimation::CastingUltimate)
        p.fillRect(QRectF(cameraX,0,sceneWidth,sceneHeight), QColor(30,5,50,42));

    const double shadowScale = 1.0 - gojo.height() / 420.0;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 100));
    p.drawEllipse(QPointF(playerX, floorY + 2), 66 * shadowScale, 9 * shadowScale);

    const Sprite &sprite = sprites[gojo.frame()];
    if (!sprite.image.isNull()) {
        const int cropLeft = std::max(0, sprite.bounds.left()-4);
        const int cropTop = std::max(0, sprite.bounds.top()-4);
        const double x = playerX + (cropLeft - sprite.anchorX) * sprite.scale;
        const double y = floorY - gojo.height() + (cropTop - sprite.bounds.bottom() - 1) * sprite.scale;
        QRectF target(x, y, sprite.image.width()*sprite.scale, sprite.image.height()*sprite.scale);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawPixmap(target, sprite.image, QRectF(sprite.image.rect()));
    } else {
        p.setPen(Qt::white);
        p.drawText(QRectF(playerX-140, 250, 280, 40), Qt::AlignCenter, QStringLiteral("Sprite no disponible"));
    }

    drawRed(p);
    drawBlue(p);
    drawPurple(p);
    p.restore();
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(7,9,18,180));
    p.drawRoundedRect(QRectF(15,10,930,38),5,5);
    p.setPen(QColor("#dcd8f7"));
    setPainterFont(p, 15, true);
    p.drawText(QRectF(30, 11, 320, 36), Qt::AlignVCenter, QStringLiteral("GOJO  /  ") + QString::fromUtf8(stage->name));
    p.setPen(QColor("#a59bc9"));
    setPainterFont(p, 13);
    p.drawText(QRectF(600, 11, 330, 36), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("RIFT FIGHTERS  /  PROTOTIPO"));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(7, 9, 18, 180));
    p.drawRoundedRect(QRectF(15, 492, 930, 43), 5, 5);
    p.setPen(QColor("#dedcf2"));
    setPainterFont(p, 12);
    p.drawText(QRectF(20, 493, 920, 20), Qt::AlignCenter,
        QStringLiteral("A  Retroceder    D  Caminar    W  Saltar    S  Agacharse    Q  Guardia    E  Rojo    R  Azul    F  Hollow Purple"));
    p.drawText(QRectF(20, 513, 920, 20), Qt::AlignCenter,
        QStringLiteral("CLICK IZQ.  Golpe    CLICK DER.  Patada    T  Caida    H  Reaccion    ESC  Mapas"));
    p.setBrush(QColor("#2c2442"));
    p.setPen(QPen(QColor("#8271c6"), 1));
    p.drawRoundedRect(fallButton, 5, 5);
    p.drawRoundedRect(hitButton, 5, 5);
    p.drawRoundedRect(ultimateButton, 5, 5);
    p.setPen(QColor("#f3efff"));
    setPainterFont(p, 13, true);
    p.drawText(fallButton, Qt::AlignCenter, QStringLiteral("PROBAR CAIDA [T]"));
    p.drawText(hitButton, Qt::AlignCenter, QStringLiteral("PROBAR REACCION [H]"));
    p.drawText(ultimateButton, Qt::AlignCenter, QStringLiteral("HOLLOW PURPLE [F]"));
    // Fixed HUD: miniature indicator of the visible part of the arena.
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#36334e"));
    p.drawRoundedRect(QRectF(390, 24, 180, 8), 4, 4);
    p.setBrush(QColor("#8170c6"));
    p.drawRoundedRect(QRectF(390 + cameraX/worldWidth*180, 24, sceneWidth/worldWidth*180, 8), 4, 4);
    p.setBrush(QColor("#f3efff"));
    p.drawEllipse(QPointF(390 + playerX/worldWidth*180, 28), 3, 3);
}

void Arena::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (key == Qt::Key_Q || key == Qt::Key_E || key == Qt::Key_R || key == Qt::Key_F || key == Qt::Key_T || key == Qt::Key_H) {
        if (!event->isAutoRepeat()) {
            if (key == Qt::Key_Q) gojo.setGuard(true);
            else if (key == Qt::Key_E) gojo.special1();
            else if (key == Qt::Key_R) gojo.special2();
            else if (key == Qt::Key_F) gojo.ultimate();
            else gojo.testHit(key == Qt::Key_T);
            update();
        }
        event->accept();
        return;
    }
    if (key == Qt::Key_A || key == Qt::Key_D || key == Qt::Key_W || key == Qt::Key_S) {
        if (!event->isAutoRepeat()) {
            if (key == Qt::Key_A) leftHeld = true;
            else if (key == Qt::Key_D) rightHeld = true;
            else if (key == Qt::Key_W) gojo.jump();
            else gojo.setCrouch(true);
            gojo.setMovement(leftHeld, rightHeld);
            update();
        }
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void Arena::keyReleaseEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (key == Qt::Key_Q || key == Qt::Key_E || key == Qt::Key_R || key == Qt::Key_F || key == Qt::Key_T || key == Qt::Key_H) {
        if (key == Qt::Key_Q && !event->isAutoRepeat()) gojo.setGuard(false);
        event->accept();
        update();
        return;
    }
    if (key == Qt::Key_A || key == Qt::Key_D || key == Qt::Key_W || key == Qt::Key_S) {
        if (!event->isAutoRepeat()) {
            if (key == Qt::Key_A) leftHeld = false;
            else if (key == Qt::Key_D) rightHeld = false;
            else if (key == Qt::Key_S) gojo.setCrouch(false);
            gojo.setMovement(leftHeld, rightHeld);
            update();
        }
        event->accept();
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void Arena::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton || event->button() == Qt::RightButton) {
        setFocus(Qt::MouseFocusReason);
        if (event->button() == Qt::LeftButton) {
            const double scale = std::min(width()/double(sceneWidth), height()/double(sceneHeight));
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            const QPointF point = event->position();
#else
            const QPointF point = event->localPos();
#endif
            const QPointF local((point.x() - (width()-sceneWidth*scale)/2.0)/scale,
                                (point.y() - (height()-sceneHeight*scale)/2.0)/scale);
            if (fallButton.contains(local)) gojo.testHit(true);
            else if (hitButton.contains(local)) gojo.testHit(false);
            else if (ultimateButton.contains(local)) gojo.ultimate();
            else gojo.punch();
        } else gojo.kick();
        update();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void Arena::focusOutEvent(QFocusEvent *event)
{
    leftHeld = rightHeld = false;
    gojo.setMovement(false, false);
    gojo.setCrouch(false);
    gojo.setGuard(false);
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
    auto *sub = new QLabel(QStringLiteral("PROTOTIPO  /  04"), menuPage);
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
    selector = new MenuPage;
    auto *selectionLayout = new QVBoxLayout(selector);
    selectionLayout->setContentsMargins(34,24,34,24);
    auto *selectionTitle = new QLabel(QStringLiteral("SELECCIONA EL ESCENARIO"),selector);
    selectionTitle->setAlignment(Qt::AlignCenter);
    selectionTitle->setStyleSheet("color:#f3efff;font-size:26px;font-weight:bold;");
    selectionLayout->addWidget(selectionTitle);
    auto *hint = new QLabel(QStringLiteral("GOJO  /  PRUEBA DE MAPAS"),selector);
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("color:#ab9ddd;font-size:13px;");
    selectionLayout->addWidget(hint);
    auto *grid = new QGridLayout;
    grid->setSpacing(9);
    for (int i=0;i<static_cast<int>(stages.size());++i) {
        auto *button = new QPushButton(QString::fromUtf8(stages[i].name),selector);
        button->setMinimumHeight(39);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet("QPushButton{background:#27223e;color:#f3efff;border:1px solid #7966b4;border-radius:5px;font-size:15px;padding:5px;} QPushButton:hover,QPushButton:focus{background:#6852b5;}");
        grid->addWidget(button,i/3,i%3);
        connect(button,&QPushButton::clicked,this,[this,i]{selectStage(i);});
    }
    selectionLayout->addLayout(grid);
    auto *back = new QPushButton(QStringLiteral("VOLVER [ESC]"),selector);
    back->setStyleSheet("QPushButton{background:#27223e;color:white;padding:8px;border:1px solid #7966b4;border-radius:4px;}");
    selectionLayout->addWidget(back,0,Qt::AlignHCenter);
    connect(back,&QPushButton::clicked,this,[this]{menu();});
    selectionLayout->addStretch();
    pages->addWidget(selector);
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
    pages->setCurrentWidget(selector);
}

void GameWindow::selectStage(int index)
{
    pages->setCurrentWidget(arena);
    arena->start(index);
}

void GameWindow::menu()
{
    if (pages->currentWidget() == arena) {
        arena->stop();
        pages->setCurrentWidget(selector);
    } else if (pages->currentWidget() == selector) {
        pages->setCurrentIndex(0);
        playButton->setFocus();
    }
}
