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

#include "painters.hpp"

#include <QGuiApplication>
#include <QPainter>
#include <QProxyStyle>

#include "base/string.hpp"
#include "gui/common/episode_progress.hpp"
#include "gui/models/anime_list_model.hpp"
#include "gui/settings/settings.hpp"
#include "gui/utils/format.hpp"
#include "gui/utils/painter_state_saver.hpp"
#include "gui/utils/theme.hpp"
#include "media/anime.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_utils.hpp"
#include "track/library.hpp"

namespace gui {

namespace {

void paintProgressButton(QPainter* painter, const QPalette& palette, const QRect& rect,
                         const bool isIncrement) {
  if (rect.isNull()) return;

  painter->fillRect(rect, palette.window());
  painter->setPen(palette.color(QPalette::Mid));
  painter->drawRect(rect.adjusted(0, 0, -1, -1));

  const int margin = rect.width() / 4;
  const QRect inner = rect.adjusted(margin, margin, -margin, -margin);
  const auto color = palette.color(QPalette::WindowText);
  constexpr int kThickness = 2;
  painter->fillRect(inner.left(), rect.center().y(), inner.width(), kThickness, color);
  if (isIncrement) {
    painter->fillRect(inner.center().x(), inner.top() + 1, kThickness, inner.height(), color);
  }
}

}  // namespace

void paintEmptyListText(QAbstractScrollArea* area, const QString& text) {
  QPainter painter(area->viewport());

  painter.setFont([&painter]() {
    auto font = painter.font();
    font.setItalic(true);
    return font;
  }());

  painter.drawText(area->viewport()->rect(), Qt::AlignCenter, text);
}

void paintProgressBar(QPainter* painter, const QStyleOption& option, const Anime* anime,
                      const ListEntry* entry, const bool showButtons) {
  if (!anime || !entry) return;

  const int episodes = anime->episodeCount;
  const int watched = std::clamp(entry->watchedEpisodes, 0,
                                 episodes > 0 ? episodes : std::numeric_limits<int>::max());
  const auto text = u"%1/%2"_s.arg(watched).arg(formatNumber(episodes, "?"));

  QStyleOptionProgressBar styleOption{};
  styleOption.state = option.state | QStyle::State_Horizontal;
  styleOption.direction = option.direction;
  styleOption.rect = option.rect;
  styleOption.palette = option.palette;
  styleOption.palette.setCurrentColorGroup(QPalette::ColorGroup::Active);
  styleOption.palette.setColor(QPalette::ColorRole::Highlight, theme()->colors().progress);
  styleOption.fontMetrics = option.fontMetrics;
  styleOption.maximum = 100;
  styleOption.minimum = 0;
  styleOption.progress = static_cast<int>(anime::list::getProgressRatio(anime, entry) * 100);
  styleOption.text = text;
  styleOption.textAlignment = Qt::AlignCenter;
  styleOption.textVisible = true;

  static const auto proxyStyle{new QProxyStyle{"fusion"}};
  proxyStyle->drawControl(QStyle::CE_ProgressBar, &styleOption, painter);

  const PainterStateSaver painterStateSaver(painter);
  painter->setRenderHint(QPainter::Antialiasing, false);

  const auto segments = progressSegments(option.rect.adjusted(1, 1, -1, -1), *anime, *entry,
                                         track::library()->episodes(anime->id));
  if (gui::settings::listShowAiredEpisodes() && !segments.aired.isNull()) {
    painter->fillRect(segments.aired, theme()->colors().episodesAired);
  }
  if (gui::settings::listShowAvailableEpisodes()) {
    for (const auto& rect : segments.available) {
      painter->fillRect(rect, theme()->colors().episodesAvailable);
    }
  }

  if (showButtons) {
    const auto buttons = progressButtons(option.rect, *anime, entry);
    paintProgressButton(painter, option.palette, buttons.decrement, false);
    paintProgressButton(painter, option.palette, buttons.increment, true);
  }
}

void paintSpinner(QPainter* painter, const QPixmap& pixmap, const QPointF& center, qreal angle) {
  const qreal dpr = pixmap.devicePixelRatio();
  const QPointF halfSize(pixmap.width() / dpr / 2.0, pixmap.height() / dpr / 2.0);

  painter->save();
  painter->setRenderHint(QPainter::SmoothPixmapTransform);
  painter->translate(center);
  painter->rotate(angle);
  painter->drawPixmap(-halfSize, pixmap);
  painter->restore();
}

}  // namespace gui
