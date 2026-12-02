/*
 * Painting Drop — KCM Configuration Module
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <KCModule>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QSpinBox;

namespace KWin
{

class PaintingDropConfig final : public KCModule
{
    Q_OBJECT

public:
    explicit PaintingDropConfig(QObject *parent, const KPluginMetaData &data);
    ~PaintingDropConfig() override;

    void load() override;
    void save() override;
    void defaults() override;

private Q_SLOTS:
    void onSettingChanged();

private:
    QSpinBox *m_durationSpin = nullptr;
    QDoubleSpinBox *m_tiltAngleSpin = nullptr;
    QDoubleSpinBox *m_extraSpinSpin = nullptr;
    QSpinBox *m_tiltRatioSpin = nullptr;
    QSpinBox *m_fallDistanceSpin = nullptr;
    QComboBox *m_closeSideCombo = nullptr;
    QCheckBox *m_fadeOutCheck = nullptr;
    QCheckBox *m_animateOpenCheck = nullptr;
};

} // namespace KWin
