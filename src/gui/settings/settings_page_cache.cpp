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

#include "settings_page_cache.hpp"

#include <QDialog>
#include <QDir>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "gui/utils/local_data.hpp"
#include "gui/utils/widgets.hpp"
#include "ui_settings_dialog.h"

namespace gui {

SettingsPageCache::SettingsPageCache(Ui::SettingsDialog* ui, QDialog* dialog)
    : SettingsPage(ui, dialog), page_(new QWidget(ui->stackedWidget)) {
  auto* layout = new QVBoxLayout(page_);
  layout->setContentsMargins(0, 0, 0, 0);
  ui->stackedWidget->addWidget(page_);

  auto* groupBox = new QGroupBox(tr("Files"), page_);
  auto* grid = new QGridLayout(groupBox);
  grid->setColumnStretch(1, 1);

  const auto addRow = [this, groupBox, grid](const QString& name, const QString& question,
                                             const QString& path) {
    const int row = grid->rowCount();
    auto* label = new QLabel(groupBox);
    auto* button = new QPushButton(tr("Clear"), groupBox);
    grid->addWidget(new QLabel(name, groupBox), row, 0);
    grid->addWidget(label, row, 1);
    grid->addWidget(button, row, 2);
    connect(button, &QPushButton::clicked, this, [this, question, path] {
      if (!confirm(dialog_, question, tr("They will be downloaded again when needed."),
                   tr("Clear"))) {
        return;
      }
      QDir{path}.removeRecursively();
      load();
    });
    return label;
  };
  imagesLabel_ = addRow(tr("Images:"), tr("Do you want to delete all images?"), imageCachePath());
  torrentsLabel_ = addRow(tr("Torrent files:"), tr("Do you want to delete all torrent files?"),
                          torrentFilesPath());

  layout->addWidget(groupBox);
  layout->addStretch();
}

QWidget* SettingsPageCache::page() const {
  return page_;
}

void SettingsPageCache::load() {
  imagesLabel_->setText(formatFolderStats(folderStats(imageCachePath())));
  torrentsLabel_->setText(formatFolderStats(folderStats(torrentFilesPath())));
}

void SettingsPageCache::apply() const {}

}  // namespace gui
