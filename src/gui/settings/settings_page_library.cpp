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
#include "settings_page_library.hpp"

#include <QCheckBox>
#include <QDialog>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <string>
#include <vector>

#include "track/settings.hpp"
#include "ui_settings_dialog.h"

namespace gui {

namespace {

constexpr qint64 kBytesPerMegabyte = 1024LL * 1024;

}  // namespace

SettingsPageLibrary::SettingsPageLibrary(Ui::SettingsDialog* ui, QDialog* dialog)
    : SettingsPage(ui, dialog) {
  connect(ui_->libraryAddFolderButton, &QPushButton::clicked, this, [this]() {
    const auto folder =
        QFileDialog::getExistingDirectory(dialog_, tr("Select anime folder"), QString{});
    if (folder.isEmpty()) return;

    const auto path = QDir::toNativeSeparators(QDir::cleanPath(folder));
    if (ui_->libraryFoldersList->findItems(path, Qt::MatchFixedString).isEmpty()) {
      ui_->libraryFoldersList->addItem(path);
    }
  });

  connect(ui_->libraryRemoveFolderButton, &QPushButton::clicked, this,
          [this]() { qDeleteAll(ui_->libraryFoldersList->selectedItems()); });

  connect(ui_->libraryFoldersList, &QListWidget::itemSelectionChanged, this, [this]() {
    ui_->libraryRemoveFolderButton->setEnabled(!ui_->libraryFoldersList->selectedItems().isEmpty());
  });

  // Before the spacer
  auto* pageLayout = static_cast<QVBoxLayout*>(ui_->libraryPage->layout());
  {
    auto* groupBox = new QGroupBox(tr("Available episodes"), ui_->libraryPage);
    auto* form = new QFormLayout(groupBox);
    scanOnStartupCheckBox_ = new QCheckBox(tr("Scan folders at startup"), groupBox);
    form->addRow(scanOnStartupCheckBox_);
    watchFoldersCheckBox_ = new QCheckBox(tr("Watch folders for changes"), groupBox);
    watchFoldersCheckBox_->setToolTip(tr("Otherwise, folders are scanned every 30 minutes."));
    form->addRow(watchFoldersCheckBox_);
    minFileSizeSpinBox_ = new QSpinBox(groupBox);
    minFileSizeSpinBox_->setRange(0, 1024);
    minFileSizeSpinBox_->setSuffix(tr(" MB"));
    form->addRow(tr("Ignore files smaller than:"), minFileSizeSpinBox_);
    pageLayout->insertWidget(pageLayout->count() - 1, groupBox);
  }
  {
    auto* groupBox = new QGroupBox(tr("Media player"), ui_->libraryPage);
    auto* layout = new QHBoxLayout(groupBox);
    mediaPlayerLineEdit_ = new QLineEdit(groupBox);
    mediaPlayerLineEdit_->setPlaceholderText(tr("Default application"));
    layout->addWidget(mediaPlayerLineEdit_);
    auto* button = new QPushButton(tr("Browse..."), groupBox);
    layout->addWidget(button);
    connect(button, &QPushButton::clicked, this, [this] {
      const auto path = QFileDialog::getOpenFileName(dialog_, tr("Select media player"),
                                                     mediaPlayerLineEdit_->text());
      if (!path.isEmpty()) mediaPlayerLineEdit_->setText(QDir::toNativeSeparators(path));
    });
    pageLayout->insertWidget(pageLayout->count() - 1, groupBox);
  }
}

void SettingsPageLibrary::load() {
  for (const auto& folder : track::settings::libraryFolders()) {
    ui_->libraryFoldersList->addItem(QDir::toNativeSeparators(QString::fromStdString(folder)));
  }
  scanOnStartupCheckBox_->setChecked(track::settings::libraryScanOnStartup());
  watchFoldersCheckBox_->setChecked(track::settings::libraryWatchFolders());
  minFileSizeSpinBox_->setValue(
      static_cast<int>(track::settings::libraryMinFileSize() / kBytesPerMegabyte));
  mediaPlayerLineEdit_->setText(QString::fromStdString(track::settings::mediaPlayer()));
}

void SettingsPageLibrary::apply() const {
  std::vector<std::string> folders;
  folders.reserve(ui_->libraryFoldersList->count());
  for (int i = 0; i < ui_->libraryFoldersList->count(); ++i) {
    folders.push_back(ui_->libraryFoldersList->item(i)->text().toStdString());
  }
  track::settings::setLibraryFolders(folders);
  track::settings::setLibraryScanOnStartup(scanOnStartupCheckBox_->isChecked());
  track::settings::setLibraryWatchFolders(watchFoldersCheckBox_->isChecked());
  track::settings::setLibraryMinFileSize(minFileSizeSpinBox_->value() * kBytesPerMegabyte);
  track::settings::setMediaPlayer(mediaPlayerLineEdit_->text().trimmed().toStdString());
}

}  // namespace gui
