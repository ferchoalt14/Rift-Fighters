#ifndef RIFT_HUD_H
#define RIFT_HUD_H
#include <QPixmap>
#include <QRect>
#include <QString>
#include <algorithm>
#include <cmath>
class QPainter;
struct MeterArt {
    QPixmap frame, empty, fill;
    QRect cavity;
    void load(const QString &folder, const char *frameName, const char *emptyName, const char *fillName);
    void draw(QPainter &p, const QRectF &target, double fraction, bool right, bool charged = false) const;
};
struct FighterHud { MeterArt health, ultimate; };
#include "meterdisplay.h"
#endif
