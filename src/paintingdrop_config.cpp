/*
 * Painting Drop — KCM Configuration Module
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "paintingdrop_config.h"

#include <KConfigGroup>
#include <KPluginFactory>
#include <KSharedConfig>

#include <QCheckBox>
#include <QComboBox>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

K_PLUGIN_CLASS(KWin::PaintingDropConfig)

namespace KWin
{

namespace
{

constexpr int kDefaultDuration = 0;
constexpr double kDefaultTiltAngle = 18.0;
constexpr double kDefaultExtraSpin = 20.0;
constexpr int kDefaultTiltRatio = 34;
constexpr int kDefaultFallDistance = 0;
constexpr int kDefaultCloseSide = 0;
constexpr bool kDefaultFadeOut = true;
constexpr bool kDefaultAnimateOpen = true;

} // namespace

PaintingDropConfig::PaintingDropConfig(QObject *parent, const KPluginMetaData &data)
    : KCModule(parent, data)
{
    auto *rootLayout = new QVBoxLayout(widget());
    auto *form = new QFormLayout();
    rootLayout->addLayout(form);

    m_durationSpin = new QSpinBox(widget());
    m_durationSpin->setRange(0, 3000);
    m_durationSpin->setSingleStep(50);
    m_durationSpin->setSuffix(QStringLiteral(" ms"));
    m_durationSpin->setSpecialValueText(QStringLiteral("Auto (Global Speed)"));
    form->addRow(QStringLiteral("Total Duration:"), m_durationSpin);

    m_tiltAngleSpin = new QDoubleSpinBox(widget());
    m_tiltAngleSpin->setRange(3.0, 45.0);
    m_tiltAngleSpin->setSingleStep(1.0);
    m_tiltAngleSpin->setDecimals(1);
    m_tiltAngleSpin->setSuffix(QStringLiteral("°"));
    form->addRow(QStringLiteral("Initial Tilt Angle (Unhinge):"), m_tiltAngleSpin);

    m_extraSpinSpin = new QDoubleSpinBox(widget());
    m_extraSpinSpin->setRange(0.0, 60.0);
    m_extraSpinSpin->setSingleStep(1.0);
    m_extraSpinSpin->setDecimals(1);
    m_extraSpinSpin->setSuffix(QStringLiteral("°"));
    form->addRow(QStringLiteral("Extra Rotation While Falling:"), m_extraSpinSpin);

    m_tiltRatioSpin = new QSpinBox(widget());
    m_tiltRatioSpin->setRange(15, 65);
    m_tiltRatioSpin->setSingleStep(2);
    m_tiltRatioSpin->setSuffix(QStringLiteral(" %"));
    form->addRow(QStringLiteral("Tilt Phase Ratio:"), m_tiltRatioSpin);

    m_fallDistanceSpin = new QSpinBox(widget());
    m_fallDistanceSpin->setRange(0, 4000);
    m_fallDistanceSpin->setSingleStep(50);
    m_fallDistanceSpin->setSuffix(QStringLiteral(" px"));
    m_fallDistanceSpin->setSpecialValueText(QStringLiteral("Auto (Off Screen)"));
    form->addRow(QStringLiteral("Fall Distance:"), m_fallDistanceSpin);

    m_closeSideCombo = new QComboBox(widget());
    m_closeSideCombo->addItem(QStringLiteral("Right (KDE Default — pivots around top-left)"));
    m_closeSideCombo->addItem(QStringLiteral("Left (macOS Style — pivots around top-right)"));
    m_closeSideCombo->addItem(QStringLiteral("Random"));
    form->addRow(QStringLiteral("Close Button Side:"), m_closeSideCombo);

    m_fadeOutCheck = new QCheckBox(QStringLiteral("Gently fade out near the bottom edge"), widget());
    form->addRow(QString(), m_fadeOutCheck);

    m_animateOpenCheck = new QCheckBox(QStringLiteral("Animate window open (subtle pop-in)"), widget());
    form->addRow(QString(), m_animateOpenCheck);

    rootLayout->addStretch();

    connect(m_durationSpin, &QSpinBox::valueChanged, this, &PaintingDropConfig::onSettingChanged);
    connect(m_tiltAngleSpin, &QDoubleSpinBox::valueChanged, this, &PaintingDropConfig::onSettingChanged);
    connect(m_extraSpinSpin, &QDoubleSpinBox::valueChanged, this, &PaintingDropConfig::onSettingChanged);
    connect(m_tiltRatioSpin, &QSpinBox::valueChanged, this, &PaintingDropConfig::onSettingChanged);
    connect(m_fallDistanceSpin, &QSpinBox::valueChanged, this, &PaintingDropConfig::onSettingChanged);
    connect(m_closeSideCombo, &QComboBox::currentIndexChanged, this, &PaintingDropConfig::onSettingChanged);
    connect(m_fadeOutCheck, &QCheckBox::toggled, this, &PaintingDropConfig::onSettingChanged);
    connect(m_animateOpenCheck, &QCheckBox::toggled, this, &PaintingDropConfig::onSettingChanged);
}

PaintingDropConfig::~PaintingDropConfig() = default;

void PaintingDropConfig::load()
{
    KCModule::load();

    const KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("kwinrc"));
    const KConfigGroup group = config->group(QStringLiteral("Effect-kwin6_effect_paintingdrop"));

    const QSignalBlocker b1(m_durationSpin);
    const QSignalBlocker b2(m_tiltAngleSpin);
    const QSignalBlocker b3(m_extraSpinSpin);
    const QSignalBlocker b4(m_tiltRatioSpin);
    const QSignalBlocker b5(m_fallDistanceSpin);
    const QSignalBlocker b6(m_closeSideCombo);
    const QSignalBlocker b7(m_fadeOutCheck);
    const QSignalBlocker b8(m_animateOpenCheck);

    m_durationSpin->setValue(group.readEntry(QStringLiteral("Duration"), kDefaultDuration));
    m_tiltAngleSpin->setValue(group.readEntry(QStringLiteral("TiltAngle"), kDefaultTiltAngle));
    m_extraSpinSpin->setValue(group.readEntry(QStringLiteral("ExtraSpin"), kDefaultExtraSpin));
    m_tiltRatioSpin->setValue(group.readEntry(QStringLiteral("TiltRatio"), kDefaultTiltRatio));
    m_fallDistanceSpin->setValue(group.readEntry(QStringLiteral("FallDistance"), kDefaultFallDistance));
    m_closeSideCombo->setCurrentIndex(group.readEntry(QStringLiteral("CloseButtonSide"), kDefaultCloseSide));
    m_fadeOutCheck->setChecked(group.readEntry(QStringLiteral("FadeOut"), kDefaultFadeOut));
    m_animateOpenCheck->setChecked(group.readEntry(QStringLiteral("AnimateOpen"), kDefaultAnimateOpen));

    setNeedsSave(false);
}

void PaintingDropConfig::save()
{
    KCModule::save();

    KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("kwinrc"));
    KConfigGroup group = config->group(QStringLiteral("Effect-kwin6_effect_paintingdrop"));

    group.writeEntry(QStringLiteral("Duration"), m_durationSpin->value());
    group.writeEntry(QStringLiteral("TiltAngle"), m_tiltAngleSpin->value());
    group.writeEntry(QStringLiteral("ExtraSpin"), m_extraSpinSpin->value());
    group.writeEntry(QStringLiteral("TiltRatio"), m_tiltRatioSpin->value());
    group.writeEntry(QStringLiteral("FallDistance"), m_fallDistanceSpin->value());
    group.writeEntry(QStringLiteral("CloseButtonSide"), m_closeSideCombo->currentIndex());
    group.writeEntry(QStringLiteral("FadeOut"), m_fadeOutCheck->isChecked());
    group.writeEntry(QStringLiteral("AnimateOpen"), m_animateOpenCheck->isChecked());
    group.sync();

    QDBusInterface kwinEffects(QStringLiteral("org.kde.KWin"),
                               QStringLiteral("/Effects"),
                               QStringLiteral("org.kde.kwin.Effects"),
                               QDBusConnection::sessionBus());
    kwinEffects.call(QStringLiteral("reconfigureEffect"), QStringLiteral("kwin6_effect_paintingdrop"));

    setNeedsSave(false);
}

void PaintingDropConfig::defaults()
{
    KCModule::defaults();

    m_durationSpin->setValue(kDefaultDuration);
    m_tiltAngleSpin->setValue(kDefaultTiltAngle);
    m_extraSpinSpin->setValue(kDefaultExtraSpin);
    m_tiltRatioSpin->setValue(kDefaultTiltRatio);
    m_fallDistanceSpin->setValue(kDefaultFallDistance);
    m_closeSideCombo->setCurrentIndex(kDefaultCloseSide);
    m_fadeOutCheck->setChecked(kDefaultFadeOut);
    m_animateOpenCheck->setChecked(kDefaultAnimateOpen);

    setNeedsSave(true);
}

void PaintingDropConfig::onSettingChanged()
{
    setNeedsSave(true);
}

} // namespace KWin

#include "paintingdrop_config.moc"
