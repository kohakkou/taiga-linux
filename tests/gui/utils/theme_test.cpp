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

#include "gui/utils/theme.hpp"

#include <QApplication>
#include <QPalette>
#include <QTest>

#include "gui/settings/settings.hpp"
#include "utils/data_folder.hpp"

class ThemeTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    gui::theme()->initStyle();
  }

  void usesFusionByDefault() {
    QVERIFY(gui::theme()->isFusion());
    QVERIFY(!qApp->styleSheet().isEmpty());
  }

  void colorScheme() {
    const auto systemPalette = QApplication::palette();
    const auto systemStylesheet = qApp->styleSheet();
    const auto lightness = [] { return QApplication::palette().window().color().lightness(); };

    gui::settings::setColorScheme(Qt::ColorScheme::Dark);
    QTRY_VERIFY(gui::theme()->isDark());
    QCOMPARE_LT(lightness(), 128);
    const auto darkStylesheet = qApp->styleSheet();

    gui::settings::setColorScheme(Qt::ColorScheme::Light);
    QTRY_VERIFY(!gui::theme()->isDark());
    QCOMPARE_GT(lightness(), 128);
    QCOMPARE_NE(qApp->styleSheet(), darkStylesheet);

    gui::settings::setColorScheme(Qt::ColorScheme::Unknown);
    QTRY_COMPARE(QApplication::palette().window(), systemPalette.window());
    QCOMPARE(qApp->styleSheet(), systemStylesheet);
  }

private:
  const test::DataFolder dataFolder_;
};

QTEST_MAIN(ThemeTest)
#include "theme_test.moc"
