// Uji font sistem (butuh QGuiApplication): QT_QPA_PLATFORM=offscreen
#include <QGuiApplication>
#include <QFontDatabase>
#include <QImage>
#include <QPainter>
#include <cstdio>
#include "../src/PathPlanner.h"
#include "../src/TextRender.h"
#include "../src/UserFonts.h"
#include <QStandardPaths>
#include <algorithm>
int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    QFontDatabase::addApplicationFont("C:/Windows/Fonts/arial.ttf");   // platform offscreen tidak punya font sistem
    TextOptions o;
    o.singleStroke = false;
    o.text = "HO";
    o.height = 20;
    Paths p = renderText(o);
    QRectF b = boundsOf(p);
    std::printf("kontur: %d jalur, %.1f x %.1f mm\n", int(p.size()), b.width(), b.height());
    bool ok = !p.isEmpty() && b.height() > 17 && b.height() < 23;
    o.hatch = true;
    Paths q = renderText(o);
    std::printf("arsir: %d jalur (kontur %d)\n", int(q.size()), int(p.size()));
    ok = ok && q.size() > p.size() + 10;
    o.rotation = 90;
    QRectF r = boundsOf(renderText(o));
    std::printf("putar 90: %.1f x %.1f\n", r.width(), r.height());
    ok = ok && r.height() > r.width() * 0.4 && r.height() > 30;
    if (argc > 1) {                      // gambar contoh untuk dilihat: kontur, arsir, goresan
        QImage img(900, 520, QImage::Format_RGB32);
        img.fill(Qt::white);
        QPainter pt(&img);
        pt.setPen(QPen(Qt::black, 1.2));
        auto draw = [&](const Paths& ps, double ox, double oy) {
            for (const Polyline& l : ps) for (int i = 1; i < l.size(); i++) pt.drawLine(QPointF(ox + l[i - 1].x() * 4, oy + l[i - 1].y() * 4), QPointF(ox + l[i].x() * 4, oy + l[i].y() * 4));
        };
        TextOptions a;
        a.singleStroke = false; a.text = "Plotter 123"; a.height = 20; a.family = "Arial";
        draw(renderText(a), 10, 10);
        a.hatch = true; a.hatchSpacing = 0.8;
        draw(renderText(a), 10, 120);
        TextOptions b;
        b.strokeFont = "scripts"; b.height = 16; b.align = 1;
        b.text = "Plotter 123\nHalo dunia";
        draw(renderText(b), 10, 230);
        b.strokeFont = "futural"; b.align = 0; b.strokePasses = 2;
        draw(renderText(b), 450, 230);
        pt.end();
        img.save(argv[1]);
    }
    {                                    // import TTF dari luar: terdaftar, bisa dirender, bisa dihapus
        QStandardPaths::setTestModeEnabled(true);
        const ImportResult r = importUserFont("C:/Windows/Fonts/comic.ttf");
        std::printf("import ttf: '%s' %s\n", qPrintable(r.family), qPrintable(r.error));
        TextOptions t;
        t.singleStroke = false;
        t.family = r.family;
        t.text = "Abc";
        t.height = 20;
        const Paths comic = renderText(t);
        t.family = "Arial";
        const bool differs = comic != renderText(t);
        loadUserFonts();                 // dipanggil lagi tidak boleh mendaftar dobel / rusak
        const bool listed = userFontFiles().contains(r.stored) && userFontFamily(r.stored) == r.family;
        const bool removed = removeUserFont(r.stored) && userFontFiles().isEmpty();
        std::printf("beda dari Arial=%d terdaftar=%d terhapus=%d\n", differs, listed, removed);
        ok = ok && r.error.isEmpty() && !comic.isEmpty() && differs && listed && removed;
    }
    if (argc > 2) {                      // lembar contoh semua font goresan bawaan
        const auto fonts = strokeFonts();
        const int rows = (fonts.size() + 1) / 2;
        QImage img(1300, rows * 70 + 10, QImage::Format_RGB32);
        img.fill(Qt::white);
        QPainter pt(&img);
        pt.setRenderHint(QPainter::Antialiasing);
        for (int n = 0; n < fonts.size(); n++) {
            const int cx = (n / rows) * 650 + 10, cy = (n % rows) * 70 + 5;
            pt.setPen(QColor(0, 90, 200));
            pt.drawText(cx, cy + 12, fonts[n].id + "  -  " + fonts[n].label);
            TextOptions a;
            a.strokeFont = fonts[n].id;
            a.text = "ABCDE abcde 12345";
            a.height = 10;
            const Paths ps = renderText(a);
            const QRectF bb = boundsOf(ps);
            if (ps.isEmpty()) { ok = false; continue; }
            const double s = std::min({620 / bb.width(), 44 / bb.height(), 3.0});
            pt.setPen(QPen(Qt::black, 1.1));
            for (const Polyline& l : ps)
                for (int i = 1; i < l.size(); i++) pt.drawLine((l[i - 1] - bb.topLeft()) * s + QPointF(cx, cy + 20), (l[i] - bb.topLeft()) * s + QPointF(cx, cy + 20));
        }
        pt.end();
        img.save(argv[2]);
    }
    std::puts(ok ? "TEKS OK" : "TEKS GAGAL");
    return ok ? 0 : 1;
}
