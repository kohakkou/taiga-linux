/**
 * Taiga
 * Copyright (C) 2010-2026, Eren Okka
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "gui/main/orange.hpp"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>
#include <QtEndian>

using namespace Qt::Literals::StringLiterals;

class OrangeTest : public QObject {
  Q_OBJECT

private slots:
  void playsWave() {
    // Stands in for the real audio player, and keeps a copy of what it's given
    const QTemporaryDir dir;
    QFile script{dir.filePath(u"pw-play"_s)};
    QVERIFY(script.open(QIODevice::WriteOnly));
    script.write("#!/bin/sh\nexec cp \"$1\" \"$(dirname \"$0\")/output.wav\"\n");
    script.close();
    QVERIFY(script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    qputenv("PATH", dir.path().toUtf8() + ":" + qgetenv("PATH"));

    gui::Orange orange{nullptr};
    orange.start();
    QVERIFY(orange.wait(10'000));

    QFile file{dir.filePath(u"output.wav"_s)};
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto data = file.readAll();
    QCOMPARE_GT(data.size(), 44);
    QCOMPARE(data.first(4), "RIFF");
    QCOMPARE(data.sliced(8, 8), "WAVEfmt ");
    QCOMPARE(data.sliced(36, 4), "data");
    QCOMPARE(qFromLittleEndian<quint32>(data.constData() + 4), data.size() - 8);
    QCOMPARE(qFromLittleEndian<quint32>(data.constData() + 40), data.size() - 44);
  }
};

QTEST_GUILESS_MAIN(OrangeTest)
#include "orange_test.moc"
