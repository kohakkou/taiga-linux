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
#include "settings_page_recognition.hpp"

#include <QCheckBox>
#include <QGroupBox>
#include <QRadioButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <chrono>

#include "gui/settings/settings.hpp"
#include "track/settings.hpp"
#include "track/update_trigger.hpp"
#include "ui_settings_dialog.h"

namespace gui {

SettingsPageRecognition::SettingsPageRecognition(Ui::SettingsDialog* ui, QDialog* dialog)
    : SettingsPage(ui, dialog) {
  ui_->updateDelaySpinBox->setRange(static_cast<int>(track::settings::kUpdateDelayMin.count()),
                                    static_cast<int>(track::settings::kUpdateDelayMax.count()));

  askToConfirmCheckBox_ = new QCheckBox(tr("Ask to confirm"), ui_->updateGroupBox);
  ui_->updateGroupBox->layout()->addWidget(askToConfirmCheckBox_);

  // Before the spacer
  auto* pageLayout = static_cast<QVBoxLayout*>(ui_->recognitionPage->layout());
  auto* groupBox = new QGroupBox(tr("Notifications"), ui_->recognitionPage);
  auto* layout = new QVBoxLayout(groupBox);
  notifyRecognizedCheckBox_ = new QCheckBox(tr("Notify when an episode is recognized"), groupBox);
  layout->addWidget(notifyRecognizedCheckBox_);
  notifyNotRecognizedCheckBox_ =
      new QCheckBox(tr("Notify when an episode isn't recognized"), groupBox);
  layout->addWidget(notifyNotRecognizedCheckBox_);
  pageLayout->insertWidget(pageLayout->count() - 1, groupBox);
}

void SettingsPageRecognition::load() {
  ui_->detectionEnabledCheckBox->setChecked(track::settings::detectionEnabled());

  ui_->updateDelaySpinBox->setValue(static_cast<int>(track::settings::updateDelay().count()));
  const auto onPlayerClose =
      track::settings::updateTrigger() == track::UpdateTrigger::OnPlayerClose;
  (onPlayerClose ? ui_->updateOnPlayerCloseRadioButton : ui_->updateAfterDelayRadioButton)
      ->setChecked(true);
  ui_->updatePauseWhenUnfocusedCheckBox->setChecked(track::settings::updatePauseWhenUnfocused());
  askToConfirmCheckBox_->setChecked(track::settings::updateAskToConfirm());
  notifyNotRecognizedCheckBox_->setChecked(gui::settings::notifyNotRecognized());
  notifyRecognizedCheckBox_->setChecked(gui::settings::notifyRecognized());
  ui_->updateLibraryOnlyCheckBox->setChecked(track::settings::updateLibraryOnly());
}

void SettingsPageRecognition::apply() const {
  using std::chrono::seconds;

  track::settings::setUpdateDelay(seconds{ui_->updateDelaySpinBox->value()});
  track::settings::setUpdateTrigger(ui_->updateOnPlayerCloseRadioButton->isChecked()
                                        ? track::UpdateTrigger::OnPlayerClose
                                        : track::UpdateTrigger::AfterDelay);
  track::settings::setUpdatePauseWhenUnfocused(ui_->updatePauseWhenUnfocusedCheckBox->isChecked());
  track::settings::setUpdateAskToConfirm(askToConfirmCheckBox_->isChecked());
  gui::settings::setNotifyNotRecognized(notifyNotRecognizedCheckBox_->isChecked());
  gui::settings::setNotifyRecognized(notifyRecognizedCheckBox_->isChecked());
  track::settings::setUpdateLibraryOnly(ui_->updateLibraryOnlyCheckBox->isChecked());
  track::settings::setDetectionEnabled(ui_->detectionEnabledCheckBox->isChecked());
}

}  // namespace gui
