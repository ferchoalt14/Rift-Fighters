#ifndef GAMEWINDOW_H
#define GAMEWINDOW_H

#include <QWidget>
#include <QPixmap>
#include <QRect>
#include <QTimer>
#include <QElapsedTimer>
#include <array>
#include "gojoanimation.h"
#include "zuko.h"
#include "stage.h"
#include "combatround.h"
#include "hud.h"

class QLabel;
class QComboBox;
class QPushButton;
class QStackedWidget;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QPainter;
class QFocusEvent;

class Arena : public QWidget
{
public:
    explicit Arena(QWidget *parent = nullptr);
    void start(int stageIndex, FighterId selected, FighterId opponent);
    void stop();
protected:
    void paintEvent(QPaintEvent *) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
private:
    struct Sprite {
        QPixmap image;
        QRect bounds;
        double scale = 0.23;
        double anchorX = 590.0;
    };
    std::array<Sprite, Character::FrameCount> sprites, zukoSprites, remSprites, remOniSprites, ellieSprites;
    std::array<FighterHud,4> hud;
    std::array<QPixmap,6> statusIcons;
    struct AbilityIcon { QPixmap color, gray; };
    std::array<std::array<std::array<AbilityIcon,4>,2>,4> abilityIcons;
    void loadAbilityIcons();
    void drawAbilities(QPainter &p,FighterId id,const Character &fighter,bool right);
    MeterDisplay playerMeters, rivalMeters;
    QPixmap remIceSprite, remIceImpactSprite;
    QPixmap fireBallSprite, fireImpactSprite, fireWallSprite, dragonBreathSprite, fireUltiImpactSprite;
    std::array<QPixmap, 4> redSprites;
    std::array<QPixmap, 3> blueSprites, purpleSprites;
    QPixmap stageImage;
    const StageDefinition *stage = &stages[0];
    double worldWidth = Character::worldWidth;
    double floorY = 475.0;
    GojoAnimation gojo;
    Zuko zuko;
    Rem rem;
    Ellie ellie;
    std::array<QPixmap,10> ellieFx;
    void loadEllieSprites();
    void drawEllieEffects(QPainter &p);
    bool isEllie() const {return selectedId==FighterId::Ellie;}
    FighterId selectedId = FighterId::Gojo, opponentId = FighterId::Zuko;
    bool isRem() const { return selectedId == FighterId::Rem; }
    Character *player = &gojo;
    bool isZuko = false;
    CombatRound combat;
    int activeStage = 0;
    double cameraZoom = 1.0;
    QTimer timer;
    QElapsedTimer clock;
    bool leftHeld = false;
    bool rightHeld = false;
    bool rivalLeftHeld = false, rivalRightHeld = false;
    double cameraX = 0.0;
    void loadSprites();
    void loadZukoSprites();
    void loadRemSprites();
    void loadHud();
    void drawZukoEffects(QPainter &p);
    void drawRemEffects(QPainter &p);
    void drawFighter(QPainter &p, const Character &fighter, FighterId id, bool mirrored);
    void drawHealth(QPainter &p);
    void drawStatuses(QPainter &p,const StatusEffects &effects,bool right);
    void tick();
    void drawRed(QPainter &p);
    void drawBlue(QPainter &p);
    void drawPurple(QPainter &p);
};

class GameWindow : public QWidget
{
public:
    explicit GameWindow(QWidget *parent = nullptr);
private:
    QStackedWidget *pages;
    Arena *arena;
    QWidget *selector;
    QWidget *characterSelector;
    QLabel *stageHint;
    QPushButton *mapGojoButton = nullptr;
    QPushButton *mapZukoButton = nullptr;
    QPushButton *mapRemButton = nullptr;
    QPushButton *mapEllieButton = nullptr;
    QComboBox *opponentChoice = nullptr;
    void chooseCharacter(FighterId id);
    FighterId selectedFighter = FighterId::Gojo;
    QPushButton *playButton;
    void play();
    void selectStage(int index);
    void menu();
};

#endif
