#include "CanvasView.h"
#include <QPainter>
#include <QPaintEvent>
#include <cmath>

CanvasView::CanvasView(QWidget* parent) : QWidget(parent) { setMinimumSize(300, 300); }

void CanvasView::setArea(double w, double h) { w_ = std::max(1.0, w); h_ = std::max(1.0, h); update(); }

void CanvasView::setPaths(const Paths& p) {
    paths_ = p;
    totalPts_ = 0;
    for (const auto& l : p) totalPts_ += l.size();
    progress_ = 0;
    update();
}

void CanvasView::setGantry(double x, double y, bool pen, bool valid) {
    gx_ = x; gy_ = y; pen_ = pen; gvalid_ = valid;
    update();
}

void CanvasView::setProgress(double f) { progress_ = std::clamp(f, 0.0, 1.0); update(); }

void CanvasView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), palette().window());
    const double m = 20;
    double s = std::min((width() - 2 * m) / w_, (height() - 2 * m) / h_);
    if (s <= 0) return;
    double ox = (width() - w_ * s) / 2, oy = (height() + h_ * s) / 2;   // y mesin ke atas
    auto map = [&](double x, double y) { return QPointF(ox + x * s, oy - y * s); };

    p.setPen(QPen(QColor(120, 120, 120), 1));
    p.setBrush(Qt::white);
    p.drawRect(QRectF(map(0, h_), map(w_, 0)));
    if (grid_ && gridCm_ > 0) {
        const double g = gridCm_ * 10;                                  // cm -> mm
        if (g * s > 0) {
            const int major = g < 10 ? std::max(1, int(std::lround(10 / g))) : 5;   // garis tebal: tiap 1 cm (langkah < 1 cm) atau tiap 5 kotak
            // terlalu rapat di layar (< 4 piksel): jarangkan garis tipis, grid tetap tampil
            int skip = 1;
            while (skip < major && (g * s * skip < 4 || major % skip)) skip++;
            while (g * s * skip < 4) skip += major;
            for (int i = skip; i * g < w_ - 1e-6; i += skip) { p.setPen(i % major ? QColor(232, 232, 232) : QColor(190, 190, 190)); p.drawLine(map(i * g, 0), map(i * g, h_)); }
            for (int i = skip; i * g < h_ - 1e-6; i += skip) { p.setPen(i % major ? QColor(232, 232, 232) : QColor(190, 190, 190)); p.drawLine(map(0, i * g), map(w_, i * g)); }
            const double G = g * major;
            int every = 1;
            while (G * s * every < 45) every++;                        // label tidak bertumpuk
            p.setPen(QColor(140, 140, 140));
            QFont f = p.font(); f.setPointSizeF(7.5); p.setFont(f);
            for (double x = G * every; x < w_ - 1e-6; x += G * every) p.drawText(map(x, 0) + QPointF(2, -3), QString::number(x / 10) + " cm");
            for (double y = G * every; y < h_ - 1e-6; y += G * every) p.drawText(map(0, y) + QPointF(2, -2), QString::number(y / 10) + " cm");
            f.setPointSizeF(9); p.setFont(f);
        }
    }

    int done = int(progress_ * totalPts_), seen = 0;
    for (const Polyline& l : paths_) {
        QPolygonF poly;
        for (const QPointF& q : l) poly << map(q.x(), q.y());
        bool finished = (seen + l.size()) <= done;
        p.setPen(QPen(finished ? QColor(30, 140, 60) : QColor(20, 20, 20), 1.2));
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(poly);
        seen += l.size();
    }
    p.setPen(QColor(90, 90, 90));
    p.drawText(QPointF(ox, oy + 14), QString("0,0"));
    p.drawText(QPointF(ox + w_ * s - 60, oy + 14), QString("%1 x %2 mm").arg(w_).arg(h_));

    if (gvalid_) {
        QPointF g = map(gx_, gy_);
        p.setPen(QPen(pen_ ? QColor(220, 30, 30) : QColor(30, 90, 220), 2));
        p.drawLine(g + QPointF(-8, 0), g + QPointF(8, 0));
        p.drawLine(g + QPointF(0, -8), g + QPointF(0, 8));
        p.drawEllipse(g, 5, 5);
    }
}

void CanvasView::setGrid(bool on, double stepCm) {
    grid_ = on;
    gridCm_ = stepCm;
    update();
}
