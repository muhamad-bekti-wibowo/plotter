#include "UserFonts.h"
#include "TextRender.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHash>
#include <QStandardPaths>

namespace {
const QStringList kOutline = {"ttf", "otf", "ttc"}, kStroke = {"jhf", "svg"};
struct Loaded { int id; QString family; };
QHash<QString, Loaded> loaded;           // path salinan -> font yang terdaftar

// dibaca ke memori supaya file tidak terkunci dan bisa dihapus lagi
bool registerOutline(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > 64 * 1024 * 1024) return false;
    const int id = QFontDatabase::addApplicationFontFromData(f.readAll());
    if (id < 0) return false;
    const QStringList fam = QFontDatabase::applicationFontFamilies(id);
    if (fam.isEmpty()) { QFontDatabase::removeApplicationFont(id); return false; }
    loaded.insert(path, {id, fam.first()});
    return true;
}

QStringList filesWith(const QStringList& ext) {
    QStringList out;
    const auto list = QDir(userFontDir()).entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo& fi : list)
        if (ext.contains(fi.suffix().toLower())) out << fi.absoluteFilePath();
    return out;
}
}

QString userFontDir() {
    const QString d = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/fonts";
    QDir().mkpath(d);
    return d;
}

void loadUserFonts() {
    for (const QString& p : filesWith(kOutline))
        if (!loaded.contains(p)) registerOutline(p);
}

QStringList userStrokeFontFiles() { return filesWith(kStroke); }
QStringList userFontFiles() { return filesWith(kOutline + kStroke); }
QString userFontFamily(const QString& stored) { return loaded.value(stored).family; }

ImportResult importUserFont(const QString& source) {
    ImportResult r;
    const QFileInfo fi(source);
    const QString ext = fi.suffix().toLower(), name = fi.fileName();
    const bool outline = kOutline.contains(ext);
    if (!outline && !kStroke.contains(ext)) { r.error = name + ": jenis file tidak didukung (pakai .ttf .otf .ttc .jhf .svg)."; return r; }
    if (!fi.isFile()) { r.error = name + ": file tidak ditemukan."; return r; }
    if (!outline && !checkStrokeFontFile(fi.absoluteFilePath())) {
        r.error = name + (ext == "svg" ? ": bukan font SVG (harus berisi <font> dan <glyph>; gambar SVG biasa dibuka di tab Gambar / Plot)."
                                       : ": bukan font Hershey .jhf yang bisa dibaca.");
        return r;
    }
    const QString dest = QDir(userFontDir()).absoluteFilePath(name);
    if (QFileInfo(dest) != fi) {
        if (QFile::exists(dest)) {
            removeUserFont(dest);
            if (QFile::exists(dest)) { r.error = name + ": file lama tidak bisa diganti."; return r; }
        }
        if (!QFile::copy(fi.absoluteFilePath(), dest)) { r.error = name + ": gagal menyalin file."; return r; }
        QFile::setPermissions(dest, QFile::permissions(dest) | QFileDevice::WriteOwner | QFileDevice::WriteUser);
    }
    forgetStrokeFont(dest);
    if (outline) {
        if (!loaded.contains(dest) && !registerOutline(dest)) {
            QFile::remove(dest);
            r.error = name + ": font tidak bisa dimuat (file rusak atau formatnya tidak didukung).";
            return r;
        }
        r.family = loaded.value(dest).family;
    }
    r.stored = dest;
    return r;
}

bool removeUserFont(const QString& stored) {
    if (loaded.contains(stored)) QFontDatabase::removeApplicationFont(loaded.take(stored).id);
    forgetStrokeFont(stored);
    return QFile::remove(stored);
}
