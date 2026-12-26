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

#include "gui/platforms/autostart.hpp"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::Literals::StringLiterals;

class AutostartTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(folder_.isValid());
    qputenv("XDG_CONFIG_HOME", folder_.path().toUtf8());
    qputenv("APPIMAGE", "/home/user/Taiga 1.AppImage");
  }

  void enableAndDisable() {
    QVERIFY(!gui::isAutostartEnabled());
    gui::updateAutostart();
    QVERIFY(!gui::isAutostartEnabled());

    QVERIFY(gui::setAutostartEnabled(true));
    QVERIFY(gui::isAutostartEnabled());
    QVERIFY(content().contains(u"Exec=\"/home/user/Taiga 1.AppImage\"\n"_s));

    // The path changes with the version
    qputenv("APPIMAGE", "/home/user/Taiga 2.AppImage");
    gui::updateAutostart();
    QVERIFY(content().contains(u"Exec=\"/home/user/Taiga 2.AppImage\"\n"_s));

    QVERIFY(gui::setAutostartEnabled(false));
    QVERIFY(!gui::isAutostartEnabled());
    QVERIFY(gui::setAutostartEnabled(false));
  }

  void escaping() {
    const auto entry = gui::autostartEntry(uR"(/a "b" $c 100% \d)"_s);
    QVERIFY2(entry.contains(uR"(Exec="/a \\"b\\" \\$c 100%% \\\\d")"_s), qPrintable(entry));
  }

private:
  QString content() const {
    QFile file{folder_.filePath(u"autostart/moe.taiga.Taiga.desktop"_s)};
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString{};
  }

  QTemporaryDir folder_;
};

QTEST_GUILESS_MAIN(AutostartTest)
#include "autostart_test.moc"
