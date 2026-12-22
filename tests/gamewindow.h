#ifndef GAMEWINDOW_H
#define GAMEWINDOW_H

#include <QWidget>
#include <QPixmap>
#include <QRect>
#include <QTimer>
#include <QElapsedTimer>
#include <array>
#include "gojoanimation.h"

class QPushButton;
class QStackedWidget;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QFocusEvent;

class Arena : public QWidget
{
public:
    explicit Arena(QWidget *parent = nullptr);
    void start();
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
    };
    std::array<Sprite, GojoAnimation::FrameCount> sprites;
    GojoAnimation gojo;
    QTimer timer;
    QElapsedTimer clock;
    void loadSprites();
    void tick();
};

class GameWindow : public QWidget
{
public:
    explicit GameWindow(QWidget *parent = nullptr);
private:
    QStackedWidget *pages;
    Arena *arena;
    QPushButton *playButton;
    void play();
    void menu();
};

#endif
