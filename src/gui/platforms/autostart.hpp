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

#pragma once

#include <QString>

namespace gui {

// Starts the application when the user logs in, with a desktop entry in the XDG autostart folder.
// The entry itself is the setting, as desktops let users remove it too.
bool isAutostartSupported();
bool isAutostartEnabled();
bool setAutostartEnabled(bool enabled);

// Points the entry to the current executable, if there's an entry. The path of an AppImage changes
// with its version.
void updateAutostart();

QString autostartEntry(const QString& executable);

}  // namespace gui
