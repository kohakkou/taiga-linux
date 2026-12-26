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

#include "profile_widget.hpp"

#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>
#include <chrono>

#include "gui/profile/score_chart.hpp"
#include "gui/utils/format.hpp"
#include "gui/utils/local_data.hpp"
#include "media/anime_db.hpp"
#include "media/anime_stats.hpp"

namespace gui {

ProfileWidget::ProfileWidget(QWidget* parent)
    : QScrollArea(parent), refreshTimer_(new QTimer(this)) {
  setFrameShape(QFrame::Shape::NoFrame);
  setWidgetResizable(true);

  auto* content = new QWidget(this);
  auto* layout = new QVBoxLayout(content);
  layout->setContentsMargins(16, 16, 16, 16);
  layout->setSpacing(12);

  const auto addForm = [content, layout](const QString& title) {
    auto* groupBox = new QGroupBox(title, content);
    layout->addWidget(groupBox);
    return new QFormLayout(groupBox);
  };
  const auto addLabel = [content](QFormLayout* form, const QString& text) {
    auto* label = new QLabel(content);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    form->addRow(text, label);
    return label;
  };

  {
    auto* form = addForm(tr("Anime list"));
    animeCountLabel_ = addLabel(form, tr("Anime count:"));
    episodeCountLabel_ = addLabel(form, tr("Episode count:"));
    timeSpentLabel_ = addLabel(form, tr("Life spent watching:"));
    timePlannedLabel_ = addLabel(form, tr("Life planned to watch:"));
    meanScoreLabel_ = addLabel(form, tr("Mean score:"));
    scoreDeviationLabel_ = addLabel(form, tr("Score deviation:"));
  }
  {
    auto* groupBox = new QGroupBox(tr("Score distribution"), content);
    auto* groupLayout = new QVBoxLayout(groupBox);
    scoreChart_ = new ScoreChart(groupBox);
    groupLayout->addWidget(scoreChart_);
    layout->addWidget(groupBox);
  }
  {
    auto* form = addForm(tr("Local data"));
    imagesLabel_ = addLabel(form, tr("Images:"));
    torrentsLabel_ = addLabel(form, tr("Torrent files:"));
  }
  layout->addStretch();

  setWidget(content);

  // Many entries can change at once.
  refreshTimer_->setSingleShot(true);
  refreshTimer_->setInterval(std::chrono::milliseconds{500});
  connect(refreshTimer_, &QTimer::timeout, this, &ProfileWidget::refresh);
  const auto refreshLater = [this] {
    if (isVisible()) refreshTimer_->start();
  };
  connect(anime::db(), &anime::Database::entryUpdated, this, refreshLater);
  connect(anime::db(), &anime::Database::entryDeleted, this, refreshLater);
}

void ProfileWidget::showEvent(QShowEvent* event) {
  refresh();
  QScrollArea::showEvent(event);
}

void ProfileWidget::refresh() {
  const auto stats = anime::calculateStats();

  animeCountLabel_->setText(QString::number(stats.animeCount));
  episodeCountLabel_->setText(QString::number(stats.episodeCount));
  timeSpentLabel_->setText(formatLongDuration(stats.timeSpent));
  timePlannedLabel_->setText(formatLongDuration(stats.timePlanned));
  meanScoreLabel_->setText(QString::number(stats.meanScore / 10.0, 'f', 2));
  scoreDeviationLabel_->setText(QString::number(stats.scoreDeviation / 10.0, 'f', 2));
  scoreChart_->setCounts(stats.scoreCounts);

  imagesLabel_->setText(formatFolderStats(folderStats(imageCachePath())));
  torrentsLabel_->setText(formatFolderStats(folderStats(torrentFilesPath())));
}

}  // namespace gui
