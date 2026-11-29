// Font impor: disalin ke folder data aplikasi supaya tetap ada walau file asalnya dipindah.
#pragma once
#include <QString>
#include <QStringList>

struct ImportResult {
    QString error;      // kosong = berhasil
    QString stored;     // path salinan di folder font aplikasi
    QString family;     // diisi untuk TTF/OTF (nama keluarga font); kosong = font goresan
};

QString userFontDir();
void loadUserFonts();                    // daftarkan semua TTF/OTF impor; panggil sekali saat mulai
QStringList userStrokeFontFiles();       // path lengkap .jhf / .svg impor
QStringList userFontFiles();             // semua file font impor
QString userFontFamily(const QString& stored);
ImportResult importUserFont(const QString& source);
bool removeUserFont(const QString& stored);
