#include "gamewindow.h"
#include <QPainter>
#include <QPainterPath>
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
#include <QHBoxLayout>
#include <QButtonGroup>
#include <QComboBox>
#include <QVariant>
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
const QRectF simButtons[]{QRectF(18,457,145,23),QRectF(168,457,145,23),QRectF(318,457,145,23),QRectF(468,457,145,23),QRectF(618,457,159,23),QRectF(782,457,160,23)};
const QRectF fallButton(18, 510, 137, 22);
const QRectF hitButton(160, 510, 137, 22);
const QRectF ultimateButton(302, 510, 157, 22);
const QRectF winButton(464, 510, 137, 22);
const QRectF loseButton(606, 510, 137, 22);
const QRectF restartButton(748, 510, 194, 22);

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
    loadZukoSprites();
    loadRemSprites();
    loadHud();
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
        "gojoUlti9.png", "gojoUlti10.png", "gojoUlti11.png", "gojoUlti12.png", "gojoWalk4.png", "gojoWalk5.png"};
    static_assert(sizeof(names) / sizeof(names[0]) == GojoAnimation::Walk5 + 1, "Missing frame mapping");
    for (int i = 0; i <= GojoAnimation::Walk5; ++i) {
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
        } else if ((i >= GojoAnimation::Walk1 && i <= GojoAnimation::BackingUp4)
                   || i == GojoAnimation::Walk4 || i == GojoAnimation::Walk5) {
            // Todos los sprites de caminar comparten lienzo, altura y centro.
            sprites[i].scale = 290.0 / std::max(1, bounds.height());
            sprites[i].anchorX = 350.0;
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
        }
        sprites[i].image = QPixmap::fromImage(image.copy(crop));
        // The drawing code derives the crop offset from the stored bounds.
        sprites[i].image.setDevicePixelRatio(1.0);
    }
    {
        QImage image(QStringLiteral(":/sprites/Gojo/gojoInicio.png"));
        if (!image.isNull()) {
            image = image.convertToFormat(QImage::Format_ARGB32);
            auto &intro = sprites[Character::Intro1];
            intro.bounds = solidBounds(image);
            intro.scale = 290.0 / std::max(1,intro.bounds.height());
            intro.anchorX = 590.0;
            intro.image = QPixmap::fromImage(image.copy(intro.bounds.adjusted(-4,-4,4,4).intersected(image.rect())));
        } else sprites[Character::Intro1] = sprites[Character::Idle];
    }
    // Victoria y derrota: mismo lienzo por grupo, pies fijos para que no brinque.
    struct Result { Character::Frame frame; const char *file; double anchor, scale; int foot; };
    const Result results[] = {
        {Character::Win1,"gojoWin1.png",575,.229,1280}, {Character::Win2,"gojoWin2.png",575,.229,1280},
        {Character::Win3,"gojoWin3.png",575,.229,1280}, {Character::Lose1,"gojoLose1.png",480,.226,1358},
        {Character::Lose2,"gojoLose2.png",480,.226,1358}, {Character::Lose3,"gojoLose3.png",480,.226,1358},
        {Character::Lose4,"gojoLose4.png",480,.226,1358}, {Character::Lose5,"gojoLose5.png",480,.226,1358}};
    for (const auto &r : results) {
        QImage image(QStringLiteral(":/sprites/Gojo/") + QString::fromLatin1(r.file));
        if (image.isNull()) { qWarning() << "Missing sprite" << r.file; sprites[r.frame] = sprites[Character::Idle]; continue; }
        image = image.convertToFormat(QImage::Format_ARGB32);
        Sprite &s = sprites[r.frame];
        s.bounds = solidBounds(image);
        s.image = QPixmap::fromImage(image.copy(s.bounds.adjusted(-4,-4,4,4).intersected(image.rect())));
        s.bounds.setBottom(r.foot);
        s.anchorX = r.anchor; s.scale = r.scale;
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

void Arena::loadZukoSprites()
{
    // Per-frame body pivots, in source pixel coordinates. Effects do not determine scale.
    struct Entry { Character::Frame frame; const char *file; double anchor; double scale; int foot; };
    const Entry entries[] = {
        {Character::Idle,"zukoIdle.png",590,.258,1216},
        {Character::Jump1,"zukoCrouchJump.png",540,0.226,1197},
        {Character::Jump2,"zukoJump2.png",535,.242,1243},
        {Character::Jump3,"zukoJump3.png",535,.242,1001},
        {Character::Jump4,"zukoJump4.png",535,.242,1283},
        {Character::Jump5,"zukoJump5.png",570,0.236,1171},
        {Character::Kneel,"zukojCrouchJump2.png",540,0.226,1166},
        {Character::Walk1,"zukoWalk1.png",580,0.246,1199},
        {Character::Walk2,"zukoWalk2.png",565,0.246,1157},
        {Character::Walk3,"zukoWalk3.png",515,0.232,1289},
        {Character::BackingUp1,"zukoBackingUp1.png",560,0.236,1171},
        {Character::BackingUp2,"zukoBackingUp2.png",545,0.236,1173},
        {Character::BackingUp3,"zukoBackingUp3.png",500,0.232,1153},
        {Character::BackingUp4,"zukoBackingUp4.png",505,0.238,1167},
        {Character::BackingUp5,"zukoBackingUp5.png",580,.258,1189},
        {Character::Punch1,"zukoFists1.png",585,0.244,1209},
        {Character::Punch2,"zukoFists2.png",500,0.242,1172},
        {Character::Punch3,"zukoFists3.png",560,0.242,1200},
        {Character::Punch4,"zukoFists4.png",520,0.242,1188},
        {Character::Punch5,"ZukoFists5.png",550,.258,1190},
        {Character::Punch6,"zukoFists6.png",565,.248,1238},
        {Character::Guard1,"zukoFists1.png",585,0.244,1209},
        {Character::Guard2,"zukoFists1.png",585,0.244,1209},
        {Character::Kick1,"zukoKick1.png",500,.242,1285},
        {Character::Kick2,"zukoKick2.png",495,.242,1295},
        {Character::Kick3,"zukoKick3.png",420,.242,1309},
        {Character::Kick4,"zukoKick4.png",420,.242,1284},
        {Character::Kick5,"zukoKick5.png",475,.242,1290},
        {Character::Kick6,"zukoKick6.png",525,.242,1306},
        {Character::Kick7,"zukoKick7.png",525,.242,1290},
        {Character::Special1Frame1,"zukoFireBall1.png",550,0.244,1188},
        {Character::Special1Frame2,"zukoFireBall2.png",405,0.244,1167},
        {Character::Special1Frame3,"zukoFireBall3.png",390,.258,1175},
        {Character::Special2Frame1,"zukoFireWall1.png",450,0.234,1192},
        {Character::Special2Frame2,"zukoFireWall2.png",450,0.234,1178},
        {Character::Special2Frame3,"zukoFireWall3.png",405,0.234,1201},
        {Character::Intro1,"zukoInicio.png",740,0.24,949},
        {Character::Intro2,"zukoInicio2.png",710,0.28,966},
        {Character::Hitted1,"zukoHitted1.png",530,0.23,1355},
        {Character::Hitted2,"zukoHitted2.png",490,0.232,1318},
        {Character::HardHit,"zukoHittedHard1.png",525,.24,1318},
        {Character::Air1,"zukoAir.png",850,.24,845},
        {Character::Air2,"zukoAir2.png",830,.24,802},
        {Character::Ground,"zukoGround1.png",820,.24,848},
        {Character::Ground2,"zukoGround2.png",850,.24,830},
        {Character::GetUp1,"zukoGround3.png",840,.24,852},
        {Character::GetUp2,"zukoGround4.png",840,.24,848},
        {Character::GetUp3,"zukoGround5.png",540,.24,1346},
        {Character::Win1,"zukoWin1.png",585,.258,1227},
        {Character::Win2,"zukoWin2.png",585,.258,1225},
        {Character::Win3,"zukoWin3.png",585,.258,1243},
        {Character::Lose1,"zukoLose1.png",535,.24,1334},
        {Character::Lose2,"zukoLose2.png",535,.24,1331},
        {Character::Lose3,"zukoLose3.png",535,.24,1304},
        {Character::Lose4,"zukoLose4.png",535,.24,1305},
        {Character::Ultimate1,"zukoUlti1.png",580,.258,1171},
        {Character::Ultimate2,"ZukoUlti2.png",580,.258,1238},
        {Character::Ultimate3,"zukoUlti3.png",580,.258,1256},
        {Character::Ultimate4,"zukoUlti4.png",390,.305,970},
        {Character::Ultimate5,"zukoUlti5.png",390,.305,986},
        {Character::Ultimate6,"zukoUlti6.png",390,.305,984},
        {Character::Ultimate7,"zukoUlti7.png",390,.305,987}
    };
    for (const auto &e : entries) {
        QImage img(QStringLiteral(":/sprites/Zuko/") + QString::fromLatin1(e.file));
        if (img.isNull()) { qWarning() << "Missing Zuko sprite" << e.file; continue; }
        img = img.convertToFormat(QImage::Format_ARGB32);
        Sprite &s = zukoSprites[e.frame];
        const QRect bounds = solidBounds(img);
        const QRect crop = bounds.adjusted(-4,-4,4,4).intersected(img.rect());
        s.bounds = bounds;
        s.bounds.setBottom(e.foot); // foot baseline rather than bottom of flames
        s.anchorX = e.anchor; s.scale = e.scale;
        s.image = QPixmap::fromImage(img.copy(crop));
    }
    // Only genuinely unavailable frames fall back to idle.
    for (auto &s : zukoSprites) if (s.image.isNull()) s = zukoSprites[Character::Idle];
    auto effect = [](const char *file) {
        QImage img(QStringLiteral(":/sprites/Zuko/") + QString::fromLatin1(file));
        if (img.isNull()) return QPixmap();
        img = img.convertToFormat(QImage::Format_ARGB32);
        return QPixmap::fromImage(img.copy(solidBounds(img).adjusted(-8,-8,8,8).intersected(img.rect())));
    };
    fireBallSprite = effect("fireBall.png");
    fireImpactSprite = effect("fireImpact.png");
    fireWallSprite = effect("fireWall.png");
    dragonBreathSprite = effect("dragonBreath.png");
    fireUltiImpactSprite = effect("FireUltiImpact.png");
}

void Arena::loadRemSprites()
{
    struct Entry { Character::Frame frame; const char *file; double anchor; };
    const Entry entries[]{
        {Character::Idle,"remIdle.png",450},
        {Character::Walk1,"remWalk1.png",450},{Character::Walk2,"remWalk2.png",450},{Character::Walk3,"remWalk3.png",450},
        {Character::Walk4,"remWalk4.png",450},{Character::Walk5,"remWalk5.png",450},{Character::Walk6,"remWalk6.png",450},
        {Character::BackingUp1,"remBackingUp1.png",450},{Character::BackingUp2,"remBackingup2.png",450},{Character::BackingUp3,"remBackingUp3.png",450},
        {Character::BackingUp4,"remBackingup4.png",450},{Character::BackingUp5,"remBackingup5.png",450},{Character::BackingUp6,"remBackingup6.png",450},
        {Character::Jump1,"remJump1.png",450},{Character::Jump2,"remJump2.png",450},{Character::Jump3,"remJump3.png",450},
        {Character::Jump4,"remJump4.png",450},{Character::Jump5,"remJump5.png",450},{Character::Jump6,"remJump6.png",450},{Character::Jump7,"remJump7.png",450}
    };
    for(const auto &e : entries) {
        QImage img(QStringLiteral(":/sprites/rem/")+QString::fromLatin1(e.file));
        if(img.isNull()) { qWarning()<<"Missing Rem sprite"<<e.file; continue; }
        img=img.convertToFormat(QImage::Format_ARGB32);
        auto &a=remSprites[e.frame]; a.bounds=solidBounds(img);
        a.image=QPixmap::fromImage(img.copy(a.bounds.adjusted(-4,-4,4,4).intersected(img.rect())));
        a.scale=.245; a.anchorX=e.anchor;
    }
    for(auto &a:remSprites) if(a.image.isNull()) a=remSprites[Character::Idle];
}
void Arena::loadHud()
{
    hud[0].health.load(QStringLiteral(":/sprites/Gojo/"),"gojoHealthFrame.png","gojoEmptyHealthBar.png","gojoFullHealthBar.png");
    hud[0].ultimate.load(QStringLiteral(":/sprites/Gojo/"),"gojoUltimateFrame.png","gojoEmptyUltimateBar.png","gojoFullUltimateBar.png");
    hud[1].health.load(QStringLiteral(":/sprites/Zuko/"),"zukoHealthFrame.png","zukoEmptyHealthBar.png","zukoFullHealthBar.png");
    hud[1].ultimate.load(QStringLiteral(":/sprites/Zuko/"),"zukoUltimateFrame.png","zukoUltimateEmpty.png","zukoUltimateFull.png");
    hud[2].health.load(QStringLiteral(":/sprites/rem/"),"remHealthFrame.png","remHealthBarEmpty.png","remHealthBarFull.png");
    hud[2].ultimate.load(QStringLiteral(":/sprites/rem/"),"remUltimateFrame.png","remUltimateBarEmpty.png","remUltimateBarFull.png");
}

void Arena::drawZukoEffects(QPainter &p)
{
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform,true);
    const auto &ball = zuko.fireball();
    if (ball.phase != ProjectilePhase::Inactive) {
        const bool impact = ball.phase == ProjectilePhase::Impact;
        const QPixmap &img = impact ? fireImpactSprite : fireBallSprite;
        if (!img.isNull()) {
            const double t = impact ? std::clamp(ball.age/Zuko::fireballSpec.impactDuration,0.0,1.0) : 0.0;
            const double h = impact ? 120.0+65.0*t : 85.0;
            const double w = h*img.width()/double(img.height());
            p.setOpacity(impact ? 1.0-t : 1.0);
            p.drawPixmap(QRectF(ball.x-w*(impact?0.5:0.78),floorY-160-h/2,w,h),img,QRectF(img.rect()));
            p.setOpacity(1.0);
        }
    }
    const auto &wall = zuko.firewall();
    if (wall.active && zuko.state() != Character::CastingSpecial2 && !fireWallSprite.isNull()) {
        const double h=295.0, w=h*fireWallSprite.width()/double(fireWallSprite.height());
        const double rise=std::clamp(wall.age/FireWall::riseTime,0.0,1.0);
        const double fade=std::clamp((wall.age-FireWall::riseTime-FireWall::holdTime)/FireWall::fadeTime,0.0,1.0);
        p.save();
        p.setClipRect(QRectF(wall.x-w/2,floorY-h*rise,w,h*rise),Qt::IntersectClip);
        p.setOpacity(1.0-fade);
        p.drawPixmap(QRectF(wall.x-w/2,floorY-h,w,h),fireWallSprite,QRectF(fireWallSprite.rect()));
        p.restore();
    }
    const auto &beam = zuko.dragonBeam();
    if (beam.active) {
        const double y = floorY - 174.0;
        const double fade = std::clamp((beam.age-DragonBeam::growTime-DragonBeam::holdTime)/(DragonBeam::impactTime-DragonBeam::holdTime),0.0,1.0);
        const double length = beam.length();
        if (!dragonBreathSprite.isNull() && length > 0) {
            const double fullWidth = std::max(1.0,beam.end-beam.origin);
            const double h = 150.0;
            p.save();
            p.setClipRect(QRectF(beam.origin,y-h/2,length,h),Qt::IntersectClip);
            p.setOpacity(1.0-fade);
            p.drawPixmap(QRectF(beam.origin,y-h/2,fullWidth,h),dragonBreathSprite,QRectF(dragonBreathSprite.rect()));
            p.restore();
        }
        if (beam.impacting() && !fireUltiImpactSprite.isNull()) {
            const double t = std::clamp((beam.age-DragonBeam::growTime)/DragonBeam::impactTime,0.0,1.0);
            const double h = 150.0 + 120.0*t;
            const double w = h*fireUltiImpactSprite.width()/double(fireUltiImpactSprite.height());
            p.setOpacity(1.0-t);
            p.drawPixmap(QRectF(beam.end-w/2,y-h/2,w,h),fireUltiImpactSprite,QRectF(fireUltiImpactSprite.rect()));
            p.setOpacity(1.0);
        }
    }
    p.restore();
}

void Arena::start(int stageIndex, FighterId selected, FighterId opponent)
{
    activeStage = stageIndex;
    selectedId=selected; opponentId=opponent;
    isZuko = selected==FighterId::Zuko;
    stage = &stages.at(static_cast<std::size_t>(stageIndex));
    stageImage.load(QStringLiteral(":/scenarios/") + QString::fromLatin1(stage->image));
    if (stageImage.isNull()) qWarning() << "Falta el mapa:" << stage->image;
    worldWidth = stage->worldWidth(sceneHeight);
    floorY = sceneHeight * stage->groundFraction;
    combat.start(gojo,zuko,rem,selectedId,opponentId,worldWidth);
    player=&combat.player();
    playerMeters.reset(1,0); rivalMeters.reset(1,0);
    leftHeld = rightHeld = false;
    cameraZoom = 1.0;
    cameraX = std::clamp(worldWidth/2.0-sceneWidth/2.0,0.0,worldWidth-sceneWidth);
    clock.start();
    timer.start();
    setFocus(Qt::OtherFocusReason);
    update();
}

void Arena::stop()
{
    timer.stop();
    gojo.reset(); zuko.reset(); rem.reset();
    leftHeld = rightHeld = false;
    cameraX = 0.0;
}

void Arena::tick()
{
    const double dt = std::clamp(clock.restart() / 1000.0, 0.0, 0.05);
    combat.step(dt);
    const auto &ps=combat.playerStats(), &rs=combat.rivalStats();
    playerMeters.step(ps.health/ps.maxHealth,ps.ultimateEnergy/ps.maxUltimateEnergy,dt);
    rivalMeters.step(rs.health/rs.maxHealth,rs.ultimateEnergy/rs.maxUltimateEnergy,dt);
    const double left = player->position(), right = combat.rival().position();
    const double desiredWidth = std::clamp(right-left+360.0,double(sceneWidth),worldWidth);
    const double desiredZoom = sceneWidth/desiredWidth;
    // Zoom out immediately when needed, zoom in smoothly after knockback.
    cameraZoom = std::min(desiredZoom,cameraZoom+(desiredZoom-cameraZoom)*(1-std::exp(-6*dt)));
    const double viewWidth = sceneWidth/cameraZoom;
    const double target = std::clamp((left+right-viewWidth)/2.0,0.0,std::max(0.0,worldWidth-viewWidth));
    cameraX += (target-cameraX)*(1-std::exp(-12*dt));
    // Keep both body centers visible, even during a long launch.
    const double lower = std::max(0.0,right+80.0-viewWidth);
    const double upper = std::min(std::max(0.0,worldWidth-viewWidth),left-80.0);
    cameraX = lower<=upper ? std::clamp(cameraX,lower,upper) : target;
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

void Arena::drawFighter(QPainter &p, const Character &fighter, FighterId id, bool mirrored)
{
    const double playerX = fighter.position();
    const double shadowScale = 1.0 - fighter.height() / 420.0;
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 100));
    p.drawEllipse(QPointF(playerX, floorY + 2), 66 * shadowScale, 9 * shadowScale);

    const Sprite &sprite = (id==FighterId::Rem ? remSprites : id==FighterId::Zuko ? zukoSprites : sprites)[fighter.frame()];
    if (!sprite.image.isNull()) {
        const int cropLeft = std::max(0, sprite.bounds.left()-4);
        const int cropTop = std::max(0, sprite.bounds.top()-4);
        const double x = playerX + (cropLeft - sprite.anchorX) * sprite.scale;
        const double y = floorY - fighter.height() + (cropTop - sprite.bounds.bottom() - 1) * sprite.scale;
        QRectF target(x, y, sprite.image.width()*sprite.scale, sprite.image.height()*sprite.scale);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.save();
        // Frame 4 contains a baked beam. Keep the dragon/body, reveal the separate beam progressively.
        if (id==FighterId::Zuko && !mirrored && fighter.state()==Character::CastingUltimate && fighter.frame()==Character::Ultimate4) {
            QPainterPath keep;
            keep.setFillRule(Qt::WindingFill);
            const double mouthX = zuko.dragonBeam().active ? zuko.dragonBeam().origin : playerX+70.0;
            // Preserve the stance, feet and ground flames; mask only the baked horizontal ray.
            keep.addRect(QRectF(0,0,mouthX,sceneHeight));
            keep.addRect(QRectF(mouthX,floorY-101.0,std::max(0.0,worldWidth-mouthX),sceneHeight-floorY+101.0));
            p.setClipPath(keep,Qt::IntersectClip);
        }
        if (mirrored) { p.translate(2*playerX,0); p.scale(-1,1); }
        p.drawPixmap(target, sprite.image, QRectF(sprite.image.rect()));
        p.restore();
    } else {
        p.setPen(Qt::white);
        p.drawText(QRectF(playerX-140, 250, 280, 40), Qt::AlignCenter, QStringLiteral("Sprite no disponible"));
    }

}

void Arena::drawHealth(QPainter &p)
{
    auto draw=[&](FighterId id,const CombatStats &stats,const MeterDisplay &shown,bool right) {
        const auto &art=hud[static_cast<int>(id)];
        const QRectF health(right?543:7,0,410,410.0/3.0);
        const QRectF ultimate(right?703:7,132,250,250.0/3.0);
        art.health.draw(p,health,shown.health,right);
        art.ultimate.draw(p,ultimate,shown.ultimate,right,stats.ultimateEnergy>=stats.maxUltimateEnergy);
        setPainterFont(p,11,true); p.setPen(QColor("#ffffff"));
        p.drawText(QRectF(health.x(),120,health.width(),16),right?Qt::AlignRight:Qt::AlignLeft,
            QStringLiteral("%1 / %2 HP").arg(int(stats.health)).arg(int(stats.maxHealth)));
        p.drawText(QRectF(ultimate.x(),216,ultimate.width(),15),right?Qt::AlignRight:Qt::AlignLeft,
            QStringLiteral("%1% ULT").arg(int(100*stats.ultimateEnergy/stats.maxUltimateEnergy)));
    };
    draw(selectedId,combat.playerStats(),playerMeters,false);
    draw(opponentId,combat.rivalStats(),rivalMeters,true);
    setPainterFont(p,18,true); p.setPen(QColor("#f5efff"));
    p.drawText(QRectF(430,22,100,30),Qt::AlignCenter,QStringLiteral("VS"));
}

void Arena::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#080a13"));
    if (!combat.ready()) return;
    const double scale = std::min(width() / double(sceneWidth), height() / double(sceneHeight));
    p.translate((width() - sceneWidth * scale) / 2.0, (height() - sceneHeight * scale) / 2.0);
    p.scale(scale, scale);
    p.setClipRect(0, 0, sceneWidth, sceneHeight);
    p.setRenderHint(QPainter::Antialiasing);
    p.save();
    p.translate(0,(sceneHeight-sceneHeight*cameraZoom)/2.0);
    p.scale(cameraZoom,cameraZoom);
    p.translate(-cameraX, 0);
    p.fillRect(QRectF(0,0,worldWidth,sceneHeight), QColor("#171723"));
    if (!stageImage.isNull()) p.drawPixmap(QRectF(0,0,worldWidth,sceneHeight),stageImage,QRectF(stageImage.rect()));
    // Only the camera viewport is clipped, not the map assets.
    if (player->state() == GojoAnimation::CastingUltimate)
        p.fillRect(QRectF(cameraX,0,sceneWidth/cameraZoom,sceneHeight), isZuko ? QColor(68,20,3,42) : QColor(30,5,50,42));

    drawFighter(p,*player,selectedId,false);
    drawFighter(p,combat.rival(),opponentId,true);
    if (combat.damageFlash()>0) {
        p.setPen(QColor(255,220,130,int(255*std::min(1.0,combat.damageFlash()*4))));
        setPainterFont(p,25,true);
        p.drawText(QRectF(combat.rival().position()-90,floorY-combat.rival().height()-340,180,36),Qt::AlignCenter,
                   QStringLiteral("-%1").arg(int(combat.lastDamage())));
    }

    if (isZuko) drawZukoEffects(p);
    else if (!isRem()) { drawRed(p); drawBlue(p); drawPurple(p); }
    p.restore();
    drawHealth(p);
    p.setPen(QColor("#dcd8f7")); setPainterFont(p,11,true);
    p.drawText(QRectF(300,73,360,18),Qt::AlignCenter,QString::fromUtf8(stage->name)+QStringLiteral("  /  ENTRENAMIENTO"));
    if (combat.resultsShown()) {
        p.setPen(Qt::NoPen); p.setBrush(QColor(12,9,25,205)); p.drawRoundedRect(QRectF(245,195,470,93),6,6);
        p.setPen(QColor("#f1da9b")); setPainterFont(p,32,true);
        p.drawText(QRectF(250,201,460,47),Qt::AlignCenter,QStringLiteral("VICTORIA"));
        setPainterFont(p,14); p.setPen(Qt::white);
        p.drawText(QRectF(250,250,460,25),Qt::AlignCenter,QStringLiteral("N / REINICIAR RONDA"));
    }
    p.setPen(Qt::NoPen); p.setBrush(QColor(7,9,18,200)); p.drawRoundedRect(QRectF(12,484,936,52),5,5);
    p.setPen(QColor("#dedcf2")); setPainterFont(p,11);
    p.drawText(QRectF(20,485,920,21),Qt::AlignCenter,
        isRem() ? QStringLiteral("A/D Mover  W Saltar  ESC Mapas  |  Rem: acciones en desarrollo") : isZuko ? QStringLiteral("A/D Mover  W Saltar  S Agachar  Q Guardia  Click izq/der Golpes  E Bola  R Muro  F Dragon  ESC Mapas") : QStringLiteral("A/D Mover  W Saltar  S Agachar  Q Guardia  Click izq/der Golpes  E Rojo  R Azul  F Morado  ESC Mapas"));
    const QRectF controls[]{fallButton,hitButton,ultimateButton,winButton,loseButton,restartButton};
    const QString labels[]{QStringLiteral("CAIDA [T]"),QStringLiteral("REACCION [H]"),isRem()?QStringLiteral("ULT PENDIENTE"):isZuko?QStringLiteral("DRAGON [F]"):QStringLiteral("MORADO [F]"),QStringLiteral("VICTORIA [V]"),QStringLiteral("DERROTA [B]"),QStringLiteral("REINICIAR [N]")};
    const QString simLabels[]{QStringLiteral("P1 HP -100"),QStringLiteral("P1 HP +100"),QStringLiteral("P1 ULT -25"),QStringLiteral("P1 ULT +25"),QStringLiteral("RIVAL ULT -25"),QStringLiteral("RIVAL ULT +25")};
    for(int i=0;i<6;++i) {
        p.setBrush(QColor("#29233d")); p.setPen(QPen(QColor("#7664ac"),1)); p.drawRoundedRect(simButtons[i],3,3);
        p.setPen(QColor("#f3efff")); setPainterFont(p,10,true); p.drawText(simButtons[i],Qt::AlignCenter,simLabels[i]);
    }
    for(int i=0;i<6;++i) {
        p.setBrush(QColor(isRem() && i<5 ? "#181723" : "#29233d")); p.setPen(QPen(QColor("#7664ac"),1)); p.drawRoundedRect(controls[i],3,3);
        p.setPen(QColor("#f3efff")); setPainterFont(p,10,true); p.drawText(controls[i],Qt::AlignCenter,labels[i]);
    }
}

void Arena::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (key==Qt::Key_N && !event->isAutoRepeat()) { start(activeStage,selectedId,opponentId); event->accept(); return; }
    if (!combat.ready() || combat.ended() || combat.introducing()) { QWidget::keyPressEvent(event); return; }
    if (isRem() && key!=Qt::Key_A && key!=Qt::Key_D && key!=Qt::Key_W) { event->accept(); return; }
    if (key == Qt::Key_Q || key == Qt::Key_E || key == Qt::Key_R || key == Qt::Key_F || key == Qt::Key_T || key == Qt::Key_H || key == Qt::Key_V || key == Qt::Key_B) {
        if (!event->isAutoRepeat()) {
            if (key == Qt::Key_Q) player->setGuard(true);
            else if (key == Qt::Key_E) player->special1();
            else if (key == Qt::Key_R) player->special2();
            else if (key == Qt::Key_F) player->ultimate();
            else if (key == Qt::Key_T || key == Qt::Key_H) player->testHit(key == Qt::Key_T);
            else player->testResult(key == Qt::Key_V);
            update();
        }
        event->accept();
        return;
    }
    if (key == Qt::Key_A || key == Qt::Key_D || key == Qt::Key_W || key == Qt::Key_S) {
        if (!event->isAutoRepeat()) {
            if (key == Qt::Key_A) leftHeld = true;
            else if (key == Qt::Key_D) rightHeld = true;
            else if (key == Qt::Key_W) player->jump();
            else player->setCrouch(true);
            player->setMovement(leftHeld, rightHeld);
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
    if (key == Qt::Key_Q || key == Qt::Key_E || key == Qt::Key_R || key == Qt::Key_F || key == Qt::Key_T || key == Qt::Key_H || key == Qt::Key_V || key == Qt::Key_B) {
        if (key == Qt::Key_Q && !event->isAutoRepeat()) player->setGuard(false);
        event->accept();
        update();
        return;
    }
    if (key == Qt::Key_A || key == Qt::Key_D || key == Qt::Key_W || key == Qt::Key_S) {
        if (!event->isAutoRepeat()) {
            if (key == Qt::Key_A) leftHeld = false;
            else if (key == Qt::Key_D) rightHeld = false;
            else if (key == Qt::Key_S) player->setCrouch(false);
            player->setMovement(leftHeld, rightHeld);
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
            if (restartButton.contains(local)) { start(activeStage,selectedId,opponentId); event->accept(); return; }
            if (combat.ready()) {
                for(int i=0;i<6;++i) if(simButtons[i].contains(local)) {
                    if(i<2) combat.simulateHealth(i==0?-100:100);
                    else combat.simulateUltimate(i>=4,i%2==0?-25:25);
                    update(); event->accept(); return;
                }
            }
            if (!combat.ready() || combat.ended() || combat.introducing() || isRem()) { event->accept(); return; }
            if (fallButton.contains(local)) player->testHit(true);
            else if (hitButton.contains(local)) player->testHit(false);
            else if (ultimateButton.contains(local)) player->ultimate();
            else if (winButton.contains(local)) player->testResult(true);
            else if (loseButton.contains(local)) player->testResult(false);
            else player->punch();
        } else if (combat.ready() && !combat.ended() && !combat.introducing() && !isRem()) player->kick();
        update();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void Arena::focusOutEvent(QFocusEvent *event)
{
    leftHeld = rightHeld = false;
    player->setMovement(false, false);
    player->setCrouch(false);
    player->setGuard(false);
    QWidget::focusOutEvent(event);
}

GameWindow::GameWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle(QStringLiteral("Rift Fighters - P08 HUD y Rem"));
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
    auto *sub = new QLabel(QStringLiteral("PROTOTIPO 08 / HUD Y REM"), menuPage);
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
    characterSelector = new MenuPage;
    auto *characterLayout = new QVBoxLayout(characterSelector);
    characterLayout->addStretch();
    auto *characterTitle = new QLabel(QStringLiteral("SELECCIONA TU PERSONAJE"), characterSelector);
    characterTitle->setAlignment(Qt::AlignCenter);
    characterTitle->setStyleSheet("color:#f3efff;font-size:28px;font-weight:bold;");
    characterLayout->addWidget(characterTitle);
    for (int i=0; i<3; ++i) {
        auto *button = new QPushButton(i == 0 ? QStringLiteral("SATORU GOJO") : i==1 ? QStringLiteral("ZUKO") : QStringLiteral("REM"), characterSelector);
        button->setFixedSize(250,56);
        button->setStyleSheet("QPushButton{background:#27223e;color:white;border:1px solid #7966b4;border-radius:5px;font-size:20px;} QPushButton:hover,QPushButton:focus{background:#6852b5;}");
        characterLayout->addWidget(button,0,Qt::AlignHCenter);
        connect(button,&QPushButton::clicked,this,[this,i] {
            chooseCharacter(static_cast<FighterId>(i));
            pages->setCurrentWidget(selector);
        });
    }
    auto *characterBack = new QPushButton(QStringLiteral("VOLVER [ESC]"), characterSelector);
    characterLayout->addWidget(characterBack,0,Qt::AlignHCenter);
    connect(characterBack,&QPushButton::clicked,this,[this]{menu();});
    characterLayout->addStretch();
    pages->addWidget(characterSelector);
    selector = new MenuPage;
    auto *selectionLayout = new QVBoxLayout(selector);
    selectionLayout->setContentsMargins(34,24,34,24);
    auto *selectionTitle = new QLabel(QStringLiteral("SELECCIONA EL ESCENARIO"),selector);
    selectionTitle->setAlignment(Qt::AlignCenter);
    selectionTitle->setStyleSheet("color:#f3efff;font-size:26px;font-weight:bold;");
    selectionLayout->addWidget(selectionTitle);
    stageHint = new QLabel(QStringLiteral("GOJO  /  PRUEBA DE MAPAS"),selector);
    stageHint->setAlignment(Qt::AlignCenter);
    stageHint->setStyleSheet("color:#ab9ddd;font-size:13px;");
    selectionLayout->addWidget(stageHint);
    auto *fighters = new QHBoxLayout;
    auto *fighterGroup = new QButtonGroup(selector);
    fighterGroup->setExclusive(true);
    mapGojoButton = new QPushButton(QStringLiteral("GOJO"), selector);
    mapZukoButton = new QPushButton(QStringLiteral("ZUKO"), selector);
    mapRemButton = new QPushButton(QStringLiteral("REM"), selector);
    const QString fighterStyle = QStringLiteral("QPushButton {background:#27223e;color:white;border:1px solid #7966b4;border-radius:5px;padding:8px;font-size:16px;font-weight:bold;} QPushButton:checked {background:#6852b5;border:2px solid #e0d4ff;} QPushButton:hover {background:#4a397c;}");
    for (auto *button : {mapGojoButton, mapZukoButton, mapRemButton}) {
        button->setCheckable(true);
        button->setMinimumHeight(36);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(fighterStyle);
        fighterGroup->addButton(button);
        fighters->addWidget(button);
    }
    connect(mapGojoButton, &QPushButton::clicked, this, [this]{chooseCharacter(FighterId::Gojo);});
    connect(mapZukoButton, &QPushButton::clicked, this, [this]{chooseCharacter(FighterId::Zuko);});
    connect(mapRemButton, &QPushButton::clicked, this, [this]{chooseCharacter(FighterId::Rem);});
    selectionLayout->addLayout(fighters);
    opponentChoice=new QComboBox(selector);
    opponentChoice->setStyleSheet("QComboBox{background:#27223e;color:white;padding:5px;} QAbstractItemView{background:#27223e;color:white;}");
    selectionLayout->addWidget(opponentChoice);
    chooseCharacter(FighterId::Gojo);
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
    pages->setCurrentWidget(characterSelector);
}

void GameWindow::chooseCharacter(FighterId id)
{
    selectedFighter=id;
    mapGojoButton->setChecked(id==FighterId::Gojo);
    mapZukoButton->setChecked(id==FighterId::Zuko);
    mapRemButton->setChecked(id==FighterId::Rem);
    const QString names[]{QStringLiteral("GOJO"),QStringLiteral("ZUKO"),QStringLiteral("REM")};
    stageHint->setText(QStringLiteral("P1: ")+names[static_cast<int>(id)]+QStringLiteral(" / ELIGE RIVAL Y MAPA"));
    opponentChoice->clear();
    for(int i=0;i<3;++i) if(i!=static_cast<int>(id)) opponentChoice->addItem(QStringLiteral("RIVAL: ")+names[i],i);
}

void GameWindow::selectStage(int index)
{
    arena->start(index,selectedFighter,static_cast<FighterId>(opponentChoice->currentData().toInt()));
    pages->setCurrentWidget(arena);
    arena->setFocus(Qt::OtherFocusReason);
}

void GameWindow::menu()
{
    if (pages->currentWidget() == arena) {
        arena->stop();
        pages->setCurrentWidget(selector);
    } else if (pages->currentWidget() == selector) {
        pages->setCurrentWidget(characterSelector);
    } else if (pages->currentWidget() == characterSelector) {
        pages->setCurrentIndex(0);
        playButton->setFocus();
    }
}
