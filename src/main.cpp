/*
 * Painting Drop — Native KWin 6 Window Close Animation Effect
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "paintingdrop.h"

namespace KWin
{

KWIN_EFFECT_FACTORY_SUPPORTED(PaintingDropEffect,
                              "metadata.json",
                              return PaintingDropEffect::supported();)

} // namespace KWin

#include "main.moc"
