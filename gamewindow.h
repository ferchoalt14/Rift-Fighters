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

class QLabel;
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
    void start(int stageIndex, bool useZuko);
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
    std::array<Sprite, Character::FrameCount> sprites, zukoSprites;
    QPixmap fireBallSprite, fireImpactSprite, fireWallSprite, dragonBreathSprite, fireUltiImpactSprite;
    std::array<QPixmap, 4> redSprites;
    std::array<QPixmap, 3> blueSprites, purpleSprites;
    QPixmap stageImage;
    const StageDefinition *stage = &stages[0];
    double worldWidth = Character::worldWidth;
    double floorY = 475.0;
    GojoAnimation gojo;
    Zuko zuko;
    Character *player = &gojo;
    bool isZuko = false;
    QTimer timer;
    QElapsedTimer clock;
    bool leftHeld = false;
    bool rightHeld = false;
    double cameraX = 0.0;
    void loadSprites();
    void loadZukoSprites();
    void drawZukoEffects(QPainter &p);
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
    void chooseCharacter(bool useZuko);
    bool selectedZuko = false;
    QPushButton *playButton;
    void play();
    void selectStage(int index);
    void menu();
};

#endif
