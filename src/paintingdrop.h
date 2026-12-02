/*
 * Painting Drop — Native KWin 6 Window Close Animation Effect
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <effect/effectwindow.h>
#include <effect/offscreeneffect.h>

#include <QHash>
#include <QSet>

#include <chrono>

namespace KWin
{

class PaintingDropEffect final : public OffscreenEffect
{
    Q_OBJECT

public:
    PaintingDropEffect();
    ~PaintingDropEffect() override;

    void reconfigure(ReconfigureFlags flags) override;
    void prePaintScreen(ScreenPrePaintData &data) override;
    void prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data) override;
    [[nodiscard]] bool paintWindow(const RenderTarget &renderTarget,
                                   const RenderViewport &viewport,
                                   EffectWindow *w,
                                   int mask,
                                   const Region &deviceRegion,
                                   WindowPaintData &data) override;
    void postPaintScreen() override;
    bool isActive() const override;

    static bool supported();

protected:
    void apply(EffectWindow *window,
               int mask,
               WindowPaintData &data,
               WindowQuadList &quads) override;

private Q_SLOTS:
    void slotWindowAdded(KWin::EffectWindow *w);
    void slotWindowClosed(KWin::EffectWindow *w);
    void slotWindowDeleted(KWin::EffectWindow *w);
    void slotWindowDataChanged(KWin::EffectWindow *w, int role);

private:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    struct CloseAnim {
        EffectWindowDeletedRef deletedRef;
        TimePoint startTime{};
        bool started = false;
        bool finished = false;
        double durationSec = 0.72;
        double tiltRatio = 0.34;
        double tiltAngle = 18.0;
        double extraSpin = 20.0;
        double dropDistance = 900.0;
        double driftX = 42.0;
        int direction = 1; // +1: close button top-right (pivot top-left), -1: close button top-left
        bool fadeOut = true;
    };

    struct OpenAnim {
        TimePoint startTime{};
        bool started = false;
        double durationSec = 0.19;
    };

    static bool isAnimatedWindow(EffectWindow *w);
    void loadConfig();
    void stopCloseAnim(EffectWindow *w);

    TimePoint m_frameTime{};
    QHash<EffectWindow *, CloseAnim> m_closeAnims;
    QHash<EffectWindow *, OpenAnim> m_openAnims;
    QSet<EffectWindow *> m_hiddenAfterClose;

    // Config values
    int m_durationMs = 0;      // 0 = Auto (calibrated physics + gentle global speed scaling)
    double m_tiltAngle = 18.0; // Degrees for phase 1 screw-pop tilt
    double m_extraSpin = 20.0; // Additional degrees accumulated during fall
    int m_tiltRatioPct = 34;   // Percentage of total duration spent tilting
    int m_fallDistancePx = 0;  // 0 = Auto (falls cleanly past bottom edge)
    int m_closeButtonSide = 0; // 0: Right, 1: Left, 2: Random
    bool m_fadeOut = true;
    bool m_animateOpen = true;
};

} // namespace KWin
