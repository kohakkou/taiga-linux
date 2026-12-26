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

#include "orange.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#ifdef Q_OS_WINDOWS
#include <windows.h>
#else
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QtEndian>
#include <numbers>

#include "base/string.hpp"
#endif

namespace {

// clang-format off
constexpr std::array<std::pair<int, float>, 32> kNotes{{
  {84, 1/2.f}, {84, 1/4.f}, {86, 1/8.f}, {84, 1/4.f},
  {82, 1/4.f}, {81, 1/4.f}, {77, 1/8.f}, {79, 1/8.f},
  {72, 1/8.f}, {77, 1/2.f}, {76, 1/8.f}, {77, 1/8.f},
  {79, 1/8.f}, {81, 1/4.f}, {79, 1/4.f}, {77, 1/4.f},
  {79, 1/4.f}, {81, 1/8.f}, {84, 1/2.f}, {84, 1/4.f},
  {86, 1/8.f}, {84, 1/4.f}, {82, 1/4.f}, {81, 1/4.f},
  {77, 1/8.f}, {79, 1/8.f}, {72, 1/8.f}, {77, 1/2.f},
  {76, 1/8.f}, {77, 1/8.f}, {76, 1/8.f}, {74, 1/2.f},
}};
// clang-format on

constexpr float getFrequency(const int note) {
  if (note < 0 || note > 119) return -1.0f;
  return 440.0f * std::pow(2.0f, static_cast<float>(note - 57) / 12.0f);
};

constexpr float getDuration(const float duration) {
  return 1600 * duration;
};

#ifndef Q_OS_WINDOWS
// Returns the notes as a WAV file (16-bit mono), since there is no equivalent of Beep.
QByteArray getWave() {
  constexpr int kSampleRate = 44100;
  constexpr int kFadeSamples = 200;  // avoids clicks between notes
  constexpr float kVolume = 0.2f;

  QByteArray samples;
  for (const auto& [note, duration] : kNotes) {
    const auto count = static_cast<int>(kSampleRate * getDuration(duration) / 1000);
    const auto step = 2 * std::numbers::pi_v<float> * getFrequency(note) / kSampleRate;
    for (int i = 0; i < count; ++i) {
      const auto fade = std::min({1.0f, static_cast<float>(i) / kFadeSamples,
                                  static_cast<float>(count - i) / kFadeSamples});
      const auto value = std::sin(step * static_cast<float>(i)) * kVolume * fade;
      const auto sample = qToLittleEndian(static_cast<qint16>(value * 32767));
      samples.append(reinterpret_cast<const char*>(&sample), sizeof(sample));
    }
  }

  const auto number = [](const auto value) {
    const auto data = qToLittleEndian(value);
    return QByteArray{reinterpret_cast<const char*>(&data), sizeof(data)};
  };
  const auto size = static_cast<quint32>(samples.size());

  QByteArray header;
  header += "RIFF" + number(size + 36) + "WAVE";
  header += "fmt " + number(quint32{16}) + number(quint16{1}) + number(quint16{1}) +
            number(quint32{kSampleRate}) + number(quint32{kSampleRate * 2}) + number(quint16{2}) +
            number(quint16{16});
  header += "data" + number(size);
  return header + samples;
}

// Command-line players of PipeWire, PulseAudio and ALSA
QString findAudioPlayer() {
  for (const auto& name : {u"pw-play"_s, u"paplay"_s, u"aplay"_s}) {
    if (const auto path = QStandardPaths::findExecutable(name); !path.isEmpty()) return path;
  }
  return {};
}
#endif

}  // namespace

namespace gui {

Orange::Orange(QObject* parent) : QThread(parent) {}

Orange::~Orange() {
  requestInterruption();
  wait();
}

void Orange::run() {
#ifdef Q_OS_WINDOWS
  for (const auto& [note, duration] : kNotes) {
    if (isInterruptionRequested()) break;
    ::Beep(static_cast<DWORD>(getFrequency(note)), static_cast<DWORD>(getDuration(duration)));
  }
#else
  const auto player = findAudioPlayer();
  if (player.isEmpty()) return;

  QTemporaryFile file;
  if (!file.open()) return;
  file.write(getWave());
  file.close();

  QProcess process;
  process.start(player, {file.fileName()});
  while (!process.waitForFinished(100) && process.state() != QProcess::NotRunning) {
    if (!isInterruptionRequested()) continue;
    process.kill();
    process.waitForFinished();
  }
#endif
}

}  // namespace gui
