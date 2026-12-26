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
#include "settings_page_application.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSystemTrayIcon>
#include <QVBoxLayout>
#include <algorithm>
#include <string>
#include <vector>

#include "base/string.hpp"
#include "gui/platforms/autostart.hpp"
#include "gui/settings/settings.hpp"
#include "media/anime.hpp"
#include "media/settings.hpp"
#include "sync/settings.hpp"
#include "ui_settings_dialog.h"

namespace gui {

namespace {

QString titleExamples(const anime::TitleLanguage language) {
  switch (language) {
    default:
    case anime::TitleLanguage::Romaji:
      return u"Shingeki no Kyojin"_s;
    case anime::TitleLanguage::English:
      return u"Attack on Titan"_s;
    case anime::TitleLanguage::Native:
      return u"進撃の巨人"_s;
  }
}

}  // namespace

SettingsPageApplication::SettingsPageApplication(Ui::SettingsDialog* ui, QDialog* dialog)
    : SettingsPage(ui, dialog) {
  connect(ui_->titleLanguageComboBox, &QComboBox::currentIndexChanged, this, [this]() {
    const auto language =
        static_cast<anime::TitleLanguage>(ui_->titleLanguageComboBox->currentData().toInt());
    ui_->titleLanguageHintLabel->setText(tr("e.g. %1").arg(titleExamples(language)));
  });

  // Before the spacer
  auto* pageLayout = static_cast<QVBoxLayout*>(ui_->applicationPage->layout());
  {
    auto* groupBox = new QGroupBox(tr("Startup"), ui_->applicationPage);
    auto* layout = new QVBoxLayout(groupBox);
    autostartCheckBox_ = new QCheckBox(tr("Start automatically at login"), groupBox);
    autostartCheckBox_->setEnabled(isAutostartSupported());
    layout->addWidget(autostartCheckBox_);
    syncOnStartupCheckBox_ = new QCheckBox(tr("Synchronize anime list at startup"), groupBox);
    layout->addWidget(syncOnStartupCheckBox_);
    pageLayout->insertWidget(pageLayout->count() - 1, groupBox);
  }
  {
    auto* groupBox = new QGroupBox(tr("External links"), ui_->applicationPage);
    auto* layout = new QVBoxLayout(groupBox);
    externalLinksEdit_ = new QPlainTextEdit(groupBox);
    externalLinksEdit_->setLineWrapMode(QPlainTextEdit::NoWrap);
    externalLinksEdit_->setFixedHeight(120);
    layout->addWidget(externalLinksEdit_);
    auto* hint = new QLabel(
        tr("Shown in the main menu. One link per line, e.g. Name|https://example.com"), groupBox);
    hint->setEnabled(false);
    hint->setWordWrap(true);
    layout->addWidget(hint);
    pageLayout->insertWidget(pageLayout->count() - 1, groupBox);
  }
}

void SettingsPageApplication::load() {
  {
    auto combo = ui_->colorSchemeComboBox;
    combo->addItem(tr("System"), static_cast<int>(Qt::ColorScheme::Unknown));
    combo->addItem(tr("Light"), static_cast<int>(Qt::ColorScheme::Light));
    combo->addItem(tr("Dark"), static_cast<int>(Qt::ColorScheme::Dark));
    combo->setCurrentIndex(
        std::max(0, combo->findData(static_cast<int>(gui::settings::colorScheme()))));
  }
  {
    using anime::TitleLanguage;
    auto combo = ui_->titleLanguageComboBox;
    combo->addItem(tr("Romaji"), static_cast<int>(TitleLanguage::Romaji));
    combo->addItem(tr("English"), static_cast<int>(TitleLanguage::English));
    combo->addItem(tr("Native"), static_cast<int>(TitleLanguage::Native));
    combo->setCurrentIndex(
        std::max(0, combo->findData(static_cast<int>(anime::settings::titleLanguage()))));
  }
  ui_->hideNsfwCheckBox->setChecked(gui::settings::hideNsfw());
  autostartCheckBox_->setChecked(isAutostartEnabled());
  syncOnStartupCheckBox_->setChecked(sync::settings::onStartup());
  externalLinksEdit_->setPlainText(toStringList(gui::settings::externalLinks()).join(u'\n'));
  {
    ui_->closeToTrayCheckBox->setChecked(gui::settings::closeToTray());
    ui_->startInTrayCheckBox->setChecked(gui::settings::startInTray());
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
      ui_->behaviorGroupBox->setDisabled(true);
      ui_->behaviorGroupBox->setToolTip(tr("The system tray is not available."));
    }
  }
}

void SettingsPageApplication::apply() const {
  gui::settings::setColorScheme(
      static_cast<Qt::ColorScheme>(ui_->colorSchemeComboBox->currentData().toInt()));

  anime::settings::setTitleLanguage(
      static_cast<anime::TitleLanguage>(ui_->titleLanguageComboBox->currentData().toInt()));

  gui::settings::setHideNsfw(ui_->hideNsfwCheckBox->isChecked());

  if (autostartCheckBox_->isChecked() != isAutostartEnabled()) {
    setAutostartEnabled(autostartCheckBox_->isChecked());
  }
  sync::settings::setOnStartup(syncOnStartupCheckBox_->isChecked());

  std::vector<std::string> links;
  for (const auto& line : externalLinksEdit_->toPlainText().split(u'\n')) {
    if (!line.trimmed().isEmpty()) links.push_back(line.trimmed().toStdString());
  }
  if (links != gui::settings::externalLinks()) gui::settings::setExternalLinks(links);

  gui::settings::setCloseToTray(ui_->closeToTrayCheckBox->isChecked());
  gui::settings::setStartInTray(ui_->startInTrayCheckBox->isChecked());
}

}  // namespace gui
