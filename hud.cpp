#include "hud.h"
#include <QPainter>
#include <QFont>
#include <QImage>
#include <QDebug>
void MeterArt::load(const QString &folder, const char *frameName, const char *emptyName, const char *fillName) {
    frame.load(folder+QString::fromLatin1(frameName));
    empty.load(folder+QString::fromLatin1(emptyName));
    fill.load(folder+QString::fromLatin1(fillName));
    if (frame.isNull() || empty.isNull() || fill.isNull() || frame.size()!=empty.size() || frame.size()!=fill.size()) {
        qWarning()<<"Invalid HUD assets"<<folder<<frameName; return;
    }
    QImage img=fill.toImage().convertToFormat(QImage::Format_ARGB32);
    int left=img.width(), right=-1, top=img.height(), bottom=-1;
    for(int y=0;y<img.height();++y) {
        const auto *row=reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for(int x=0;x<img.width();++x) if(qAlpha(row[x])>100) { left=std::min(left,x); right=std::max(right,x); top=std::min(top,y); bottom=std::max(bottom,y); }
    }
    if(right>=left && bottom>=top) cavity=QRect(QPoint(left,top),QPoint(right,bottom));
}
void MeterArt::draw(QPainter &p, const QRectF &target, double fraction, bool right, bool charged) const {
    if(frame.isNull() || cavity.isEmpty()) return;
    fraction=std::clamp(fraction,0.0,1.0);
    p.save(); p.setRenderHint(QPainter::SmoothPixmapTransform,true);
    p.drawPixmap(target,empty,QRectF(empty.rect()));
    const double sx=target.width()/frame.width(), sy=target.height()/frame.height();
    const double x=target.x()+cavity.x()*sx, y=target.y()+cavity.y()*sy, w=cavity.width()*sx, h=cavity.height()*sy;
    if(fraction>0) {
        p.save(); const double amount=w*fraction;
        p.setClipRect(QRectF(right?x+w-amount:x,y,amount,h),Qt::IntersectClip);
        p.drawPixmap(target,fill,QRectF(fill.rect())); p.restore();
    }
    p.drawPixmap(target,frame,QRectF(frame.rect()));
    if(charged && fraction>=.999) {
        p.setPen(QColor(255,244,210)); QFont f=p.font(); f.setPixelSize(10); f.setBold(true); p.setFont(f);
        p.drawText(QRectF(x,y+h+3,w,14),Qt::AlignCenter,QStringLiteral("ULTIMATE LISTA"));
    }
    p.restore();
}
