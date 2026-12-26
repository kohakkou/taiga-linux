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

#include "track/recognition_relations.hpp"

#include <QTest>
#include <utility>

#include "sync/settings.hpp"
#include "utils/data_folder.hpp"

class RecognitionRelationsTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    sync::settings::setService("anilist");
  }

  // There's no file in the data folder, so this uses the bundled data
  void findRedirection() {
    const auto redirection = track::recognition::findRedirection(21355, {78, 78});
    if (!redirection) QFAIL("No redirection");
    QCOMPARE(redirection->id, 189046);
    QCOMPARE(redirection->episodeRange, std::make_pair(12, 12));

    QVERIFY(!track::recognition::findRedirection(21355, {12, 12}));
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(RecognitionRelationsTest)
#include "recognition_relations_test.moc"
