/*
 * Painting Drop — Native KWin 6 Window Close Animation Effect
 * Makes closing windows unhinge from the close-button corner like a wall
 * painting losing a screw, tilt around the opposite top corner, and drop down
 * at the display's full VSync refresh rate using a single cached GPU texture.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "paintingdrop.h"

#include <core/renderbackend.h>
#include <effect/effecthandler.h>

#include <KConfigGroup>
#include <KSharedConfig>

#include <QRandomGenerator>

#include <algorithm>
#include <cmath>

namespace KWin
{

namespace
{

constexpr double kPi = 3.14159265358979323846;
constexpr double kDegToRad = kPi / 180.0;

// Smooth pendulum swing with a gentle, realistic settle on the remaining top nail.
// u in [0, 1] -> f(0)=0, f(1)=1, slight natural overshoot (~1.04) around u=0.68.
double easePendulumSwing(double u)
{
    constexpr double s = 0.85;
    const double t = u - 1.0;
    return 1.0 + (s + 1.0) * t * t * t + s * t * t;
}

double easeOutCubic(double u)
{
    const double t = 1.0 - u;
    return 1.0 - t * t * t;
}

double smoothstep(double edge0, double edge1, double x)
{
    const double t = std::clamp((x - edge0) / (edge1 - edge0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

} // namespace

PaintingDropEffect::PaintingDropEffect()
{
    // Disable integer pixel-grid snapping so sub-pixel rotation and slow
    // initial drop velocity interpolate with silky GPU bilinear filtering.
    setVertexSnappingMode(RenderGeometry::VertexSnappingMode::None);

    m_frameTime = Clock::now();
    loadConfig();

    connect(effects, &EffectsHandler::windowAdded, this, &PaintingDropEffect::slotWindowAdded);
    connect(effects, &EffectsHandler::windowClosed, this, &PaintingDropEffect::slotWindowClosed);
    connect(effects, &EffectsHandler::windowDeleted, this, &PaintingDropEffect::slotWindowDeleted);
    connect(effects, &EffectsHandler::windowDataChanged, this, &PaintingDropEffect::slotWindowDataChanged);
}

PaintingDropEffect::~PaintingDropEffect()
{
    const auto windows = m_closeAnims.keys();
    for (EffectWindow *w : windows) {
        unredirect(w);
    }
    m_closeAnims.clear();
    m_openAnims.clear();
    m_hiddenAfterClose.clear();
}

bool PaintingDropEffect::supported()
{
    return OffscreenEffect::supported();
}

void PaintingDropEffect::reconfigure(ReconfigureFlags flags)
{
    Q_UNUSED(flags);
    loadConfig();
}

void PaintingDropEffect::loadConfig()
{
    const KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("kwinrc"));
    const KConfigGroup group = config->group(QStringLiteral("Effect-kwin6_effect_paintingdrop"));

    m_durationMs = std::clamp(group.readEntry(QStringLiteral("Duration"), 0), 0, 3000);
    m_tiltAngle = std::clamp(group.readEntry(QStringLiteral("TiltAngle"), 18.0), 3.0, 45.0);
    m_extraSpin = std::clamp(group.readEntry(QStringLiteral("ExtraSpin"), 20.0), 0.0, 60.0);
    m_tiltRatioPct = std::clamp(group.readEntry(QStringLiteral("TiltRatio"), 34), 15, 65);
    m_fallDistancePx = std::clamp(group.readEntry(QStringLiteral("FallDistance"), 0), 0, 4000);
    m_closeButtonSide = std::clamp(group.readEntry(QStringLiteral("CloseButtonSide"), 0), 0, 2);
    m_fadeOut = group.readEntry(QStringLiteral("FadeOut"), true);
    m_animateOpen = group.readEntry(QStringLiteral("AnimateOpen"), true);
}

bool PaintingDropEffect::isAnimatedWindow(EffectWindow *w)
{
    if (!w || !w->isManaged()) {
        return false;
    }

    if (w->isPopupWindow() || w->isLockScreen() || w->isOutline() || w->isDock() || w->isDesktop()) {
        return false;
    }

    const QString cls = w->windowClass();
    if (cls == QLatin1String("ksmserver ksmserver")
        || cls == QLatin1String("ksmserver-logout-greeter ksmserver-logout-greeter")
        || cls == QLatin1String("ksplashqml ksplashqml")
        || cls == QLatin1String("krunner krunner")
        || cls == QLatin1String("spectacle spectacle")
        || cls == QLatin1String("yakuake yakuake")) {
        return false;
    }

    if (cls == QLatin1String("plasmashell plasmashell")
        || cls == QLatin1String("plasmashell org.kde.plasmashell")) {
        return w->hasDecoration();
    }

    if (w->hasDecoration()) {
        return true;
    }

    return w->isNormalWindow() || w->isDialog();
}

void PaintingDropEffect::stopCloseAnim(EffectWindow *w)
{
    if (m_closeAnims.contains(w)) {
        unredirect(w);
        m_closeAnims.remove(w);
    }
}

void PaintingDropEffect::slotWindowAdded(EffectWindow *w)
{
    if (!m_animateOpen || effects->hasActiveFullScreenEffect()) {
        return;
    }
    if (!isAnimatedWindow(w) || !w->isVisible()) {
        return;
    }

    const double factor = effects->animationTimeFactor();
    if (factor <= 0.0 && m_durationMs == 0) {
        return;
    }

    const QVariant existingGrab = w->data(WindowAddedGrabRole);
    if (existingGrab.isValid() && existingGrab.value<void *>() != this) {
        return;
    }
    w->setData(WindowAddedGrabRole, QVariant::fromValue(static_cast<void *>(this)));

    const double durMs = m_durationMs > 0
        ? std::clamp(m_durationMs * 0.25, 130.0, 280.0)
        : std::clamp(220.0 * std::sqrt(factor), 140.0, 320.0);

    OpenAnim anim;
    anim.started = false;
    anim.durationSec = durMs / 1000.0;

    m_openAnims.insert(w, anim);
    effects->addRepaintFull();
}

void PaintingDropEffect::slotWindowClosed(EffectWindow *w)
{
    if (effects->hasActiveFullScreenEffect()) {
        return;
    }
    if (!isAnimatedWindow(w) || !w->isVisible() || w->skipsCloseAnimation()) {
        return;
    }

    const double factor = effects->animationTimeFactor();
    if (factor <= 0.0 && m_durationMs == 0) {
        return;
    }

    const QVariant existingGrab = w->data(WindowClosedGrabRole);
    if (existingGrab.isValid() && existingGrab.value<void *>() != this) {
        return;
    }
    w->setData(WindowClosedGrabRole, QVariant::fromValue(static_cast<void *>(this)));

    m_openAnims.remove(w);

    // Ensure BlurEffect does not spend GPU cycles re-blurring behind the falling snapshot
    w->setData(WindowForceBlurRole, QVariant());
    w->setData(WindowForceBackgroundContrastRole, QVariant());

    int dir = 1;
    if (m_closeButtonSide == 1) {
        dir = -1;
    } else if (m_closeButtonSide == 2) {
        dir = QRandomGenerator::global()->bounded(2) == 0 ? 1 : -1;
    }

    const RectF geo = w->frameGeometry();
    const Rect screenGeo = effects->virtualScreenGeometry();

    double dropDist = static_cast<double>(m_fallDistancePx);
    if (dropDist <= 0.0) {
        const double screenBottom = static_cast<double>(screenGeo.y() + screenGeo.height());
        const double remainingToBottom = std::max(0.0, screenBottom - geo.y());
        // Drop cleanly past the bottom edge even when tilted
        dropDist = remainingToBottom + std::min(geo.height() * 0.35, 220.0) + 90.0;
    }

    double totalMs;
    const double tiltRatio = static_cast<double>(m_tiltRatioPct) / 100.0;
    if (m_durationMs > 0) {
        totalMs = static_cast<double>(m_durationMs);
    } else {
        // Compute natural gravity fall duration t = sqrt(2*d/g) so peak per-frame
        // pixel velocity stays silky-smooth at 60 Hz even when KDE global speed is 0.5x.
        constexpr double kGravityPxPerSec2 = 5200.0;
        const double speedScale = std::sqrt(std::clamp(factor, 0.25, 3.0));
        const double fallSec = std::clamp(std::sqrt(2.0 * dropDist / kGravityPxPerSec2), 0.44, 0.62) * speedScale;
        const double fallMs = std::clamp(fallSec * 1000.0, 400.0, 950.0);
        totalMs = fallMs / std::max(1.0 - tiltRatio, 0.30);
    }

    CloseAnim anim;
    anim.deletedRef = EffectWindowDeletedRef(w);
    anim.started = false;
    anim.durationSec = totalMs / 1000.0;
    anim.tiltRatio = tiltRatio;
    anim.tiltAngle = m_tiltAngle;
    anim.extraSpin = m_extraSpin;
    anim.dropDistance = dropDist;
    anim.driftX = std::min(geo.width() * 0.07, 50.0);
    anim.direction = dir;
    anim.fadeOut = m_fadeOut;

    m_closeAnims.insert(w, std::move(anim));

    // Snapshot the closed window once into an offscreen GPU texture.
    // Closed windows never get damaged again, so every subsequent frame draws
    // a single hardware-filtered textured quad in <0.1 ms.
    redirect(w);
    effects->addRepaintFull();
}

void PaintingDropEffect::slotWindowDeleted(EffectWindow *w)
{
    m_openAnims.remove(w);
    stopCloseAnim(w);
    m_hiddenAfterClose.remove(w);
}

void PaintingDropEffect::slotWindowDataChanged(EffectWindow *w, int role)
{
    if (role == WindowAddedGrabRole && m_openAnims.contains(w)) {
        const QVariant data = w->data(role);
        if (data.isValid() && data.value<void *>() != this) {
            m_openAnims.remove(w);
        }
    } else if (role == WindowClosedGrabRole && m_closeAnims.contains(w)) {
        const QVariant data = w->data(role);
        if (data.isValid() && data.value<void *>() != this) {
            stopCloseAnim(w);
        }
    }
}

void PaintingDropEffect::prePaintScreen(ScreenPrePaintData &data)
{
    // Lock animation time to the display's exact VSync pageflip timestamp so
    // frame spacing is uniform (identical to macOS CoreAnimation / CADisplayLink).
    TimePoint now = Clock::now();
    if (data.frame) {
        const TimePoint pageflip = data.frame->targetPageflipTime();
        if (pageflip != TimePoint{}) {
            now = pageflip;
        }
    }
    m_frameTime = now;

    for (auto it = m_openAnims.begin(); it != m_openAnims.end();) {
        if (!it->started) {
            it->startTime = m_frameTime;
            it->started = true;
            ++it;
            continue;
        }
        const double elapsed = std::chrono::duration<double>(m_frameTime - it->startTime).count();
        if (elapsed >= it->durationSec) {
            it = m_openAnims.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = m_closeAnims.begin(); it != m_closeAnims.end(); ++it) {
        if (!it->started) {
            it->startTime = m_frameTime;
            it->started = true;
            continue;
        }
        const double elapsed = std::chrono::duration<double>(m_frameTime - it->startTime).count();
        if (elapsed >= it->durationSec) {
            // Keep the window redirected and hidden (opacity = 0) through this
            // paint pass; release deletedRef in postPaintScreen() to prevent a
            // 1-frame flash of the un-transformed window before deletion.
            it->finished = true;
        }
    }

    if (!m_openAnims.isEmpty() || !m_closeAnims.isEmpty()) {
        data.mask |= PAINT_SCREEN_WITH_TRANSFORMED_WINDOWS;
    }

    effects->prePaintScreen(data);
}

void PaintingDropEffect::prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data)
{
    if (m_hiddenAfterClose.contains(w)) {
        data.setTranslucent();
    } else if (m_closeAnims.contains(w) || m_openAnims.contains(w)) {
        data.setTransformed();
        data.setTranslucent();
    }

    effects->prePaintWindow(view, w, data);
}

bool PaintingDropEffect::paintWindow(const RenderTarget &renderTarget,
                                     const RenderViewport &viewport,
                                     EffectWindow *w,
                                     int mask,
                                     const Region &deviceRegion,
                                     WindowPaintData &data)
{
    // Suppress painting completely once the close animation has finished so the
    // window can never flash at its original position while waiting for deletion.
    if (m_hiddenAfterClose.contains(w)) {
        return true;
    }
    if (const auto it = m_closeAnims.constFind(w); it != m_closeAnims.constEnd()) {
        if (it->finished) {
            return true;
        }
    }

    if (const auto it = m_openAnims.constFind(w); it != m_openAnims.constEnd()) {
        const OpenAnim &anim = it.value();
        const double elapsed = anim.started
            ? std::chrono::duration<double>(m_frameTime - anim.startTime).count()
            : 0.0;
        const double p = std::clamp(elapsed / anim.durationSec, 0.0, 1.0);
        const double e = easeOutCubic(p);

        const double scale = 0.94 + 0.06 * e;
        const RectF geo = w->frameGeometry();

        data.setXScale(scale);
        data.setYScale(scale);
        data.translate(geo.width() * (1.0 - scale) * 0.5,
                       geo.height() * (1.0 - scale) * 0.5);
        data.multiplyOpacity(e);
    }

    return effects->paintWindow(renderTarget, viewport, w, mask, deviceRegion, data);
}

void PaintingDropEffect::apply(EffectWindow *w,
                               int mask,
                               WindowPaintData &data,
                               WindowQuadList &quads)
{
    Q_UNUSED(mask);

    const auto it = m_closeAnims.constFind(w);
    if (it == m_closeAnims.constEnd()) {
        return;
    }

    const CloseAnim &anim = it.value();
    if (anim.finished) {
        data.multiplyOpacity(0.0);
        return;
    }

    const double elapsed = anim.started
        ? std::chrono::duration<double>(m_frameTime - anim.startTime).count()
        : 0.0;
    const double p = std::clamp(elapsed / anim.durationSec, 0.0, 1.0);
    if (p >= 1.0) {
        data.multiplyOpacity(0.0);
        return;
    }
    const double r = anim.tiltRatio;

    constexpr double kSlipPx = 5.0;

    double angleDeg = 0.0;
    double dx = 0.0;
    double dy = 0.0;
    double scale = 1.0;
    double opacity = 1.0;

    if (p < r) {
        // Phase 1: Close-button screw pops loose; painting swings around opposite top corner
        const double u = p / r;
        angleDeg = anim.direction * anim.tiltAngle * easePendulumSwing(u);
        // Subtle 5px slip at the very end of the tilt for seamless C1 continuity into the drop
        dy = kSlipPx * smoothstep(0.78, 1.0, u);
    } else {
        // Phase 2: Detaches from remaining nail and accelerates smoothly under gravity
        const double v = (p - r) / (1.0 - r);
        const double grav = v * v;

        angleDeg = anim.direction * (anim.tiltAngle + anim.extraSpin * grav);
        dx = anim.direction * anim.driftX * grav;
        dy = kSlipPx + (anim.dropDistance - kSlipPx) * grav;
        scale = 1.0 - 0.04 * grav;

        if (anim.fadeOut && v > 0.58) {
            const double f = (v - 0.58) / 0.42;
            opacity = std::clamp(1.0 - f * f * (3.0 - 2.0 * f), 0.0, 1.0);
        }
    }

    const RectF geo = w->frameGeometry();
    // Window-local pivot at opposite top corner: (0, 0) for top-left, (width, 0) for top-right
    const double pivotX = anim.direction > 0 ? 0.0 : geo.width();
    const double pivotY = 0.0;

    const double theta = angleDeg * kDegToRad;
    const double cosA = std::cos(theta);
    const double sinA = std::sin(theta);

    for (WindowQuad &quad : quads) {
        for (int i = 0; i < 4; ++i) {
            WindowVertex &vtx = quad[i];
            const double rx = vtx.x() - pivotX;
            const double ry = vtx.y() - pivotY;
            const double nx = pivotX + (rx * cosA - ry * sinA) * scale + dx;
            const double ny = pivotY + (rx * sinA + ry * cosA) * scale + dy;
            vtx.move(nx, ny);
        }
    }

    if (opacity < 1.0) {
        data.multiplyOpacity(opacity);
    }
}

void PaintingDropEffect::postPaintScreen()
{
    effects->postPaintScreen();

    bool removedAny = false;
    for (auto it = m_closeAnims.begin(); it != m_closeAnims.end();) {
        if (it->finished) {
            EffectWindow *finishedWindow = it.key();
            m_hiddenAfterClose.insert(finishedWindow);
            unredirect(finishedWindow);
            it = m_closeAnims.erase(it);
            removedAny = true;
        } else {
            ++it;
        }
    }

    if (removedAny || !m_openAnims.isEmpty() || !m_closeAnims.isEmpty()) {
        effects->addRepaintFull();
    }
}

bool PaintingDropEffect::isActive() const
{
    return !m_openAnims.isEmpty() || !m_closeAnims.isEmpty() || !m_hiddenAfterClose.isEmpty();
}

} // namespace KWin
