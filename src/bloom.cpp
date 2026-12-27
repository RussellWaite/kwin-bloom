#include "bloom.h"
#include "effect/effecthandler.h"
#include "effect/effectwindow.h"
#include "opengl/glutils.h"
#include <KConfigGroup>
#include <KSharedConfig>
#include <QDebug>
#include <QColor>
#include <QVector3D>
#include <QList>
#include <QByteArray>
#include <algorithm>

namespace KWin {
BloomEffect::BloomEffect()
{
    connect(effects, &EffectsHandler::windowAdded, this, &BloomEffect::addWindow);
    connect(effects, &EffectsHandler::windowClosed, this, &BloomEffect::removeWindow);
    connect(effects, &EffectsHandler::windowDeleted, this, &BloomEffect::removeWindow);
    reconfigure(ReconfigureAll);
}
BloomEffect::~BloomEffect()
{
    clearWindows();
    effects->makeOpenGLContextCurrent();
    m_shader.reset();
}
bool BloomEffect::isActive() const { return m_shader && !m_windows.isEmpty(); }

void BloomEffect::clearWindows()
{
    const auto windows = m_windows;
    for (auto *w : windows) removeWindow(w);
}
void BloomEffect::reconfigure(ReconfigureFlags)
{
    if (!effects->makeOpenGLContextCurrent()) return;
    auto config = KSharedConfig::openConfig(QStringLiteral("kwinrc"));
    config->reparseConfiguration();
    const KConfigGroup group(config, QStringLiteral("Effect-kwin_bloom"));
    m_classes = group.readEntry("WindowClasses", QStringList{QStringLiteral("emacs")});
    m_radius = std::clamp(group.readEntry("Radius", 4.0), 0.5, 8.0);
    m_strength = std::clamp(group.readEntry("Strength", 0.8), 0.0, 2.0);
    m_threshold = std::clamp(group.readEntry("Threshold", 0.1), 0.0, 0.95);
    const float innerRadius = std::clamp(group.readEntry("InnerRadius", 1.5), 0.5, 12.0);
    const float outerRadius = std::clamp(group.readEntry("OuterRadius", double(m_radius) * 1.5), 0.5, 24.0);
    const float innerStrength = std::clamp(group.readEntry("InnerStrength", 0.35), 0.0, 2.0);
    const float outerStrength = std::clamp(group.readEntry("OuterStrength", 0.65), 0.0, 2.0);
    const float chroma = std::clamp(group.readEntry("ChromaThreshold", 0.05), 0.0, 0.9);
    const float tolerance = std::clamp(group.readEntry("ColourTolerance", 0.08), 0.001, 1.0);
    const bool preserve = group.readEntry("PreserveHighlights", true);
    const bool protectEdges = group.readEntry("NeutralEdgeProtection", false);
    const QString renderer = group.readEntry("RenderingMode", QStringLiteral("Legacy")).trimmed().toLower();
    bool gaussian = renderer == QStringLiteral("gaussian");
    if (!gaussian && renderer != QStringLiteral("legacy")) {
        qWarning() << "kwin_bloom: unknown RenderingMode" << renderer << "using Legacy";
    }
    // Bound the single-pass convolution cost on software renderers.
    if (gaussian && ((innerStrength > 0 && innerRadius > 6) || (outerStrength > 0 && outerRadius > 6))) {
        qWarning() << "kwin_bloom: Gaussian supports active radii up to 6 pixels, using Legacy";
        gaussian = false;
    }
    // Indices correspond to the debugMode constants in bloom.frag.
    static const QStringList debugModes = {
        QStringLiteral("normal"), QStringLiteral("original"), QStringLiteral("mask"),
        QStringLiteral("emission"), QStringLiteral("innerhalo"), QStringLiteral("outerhalo"),
        QStringLiteral("glowonly")
    };
    const QString debugName = group.readEntry("DebugMode", QStringLiteral("Normal")).trimmed().toLower();
    int debugMode = debugModes.indexOf(debugName);
    if (debugMode < 0) {
        qWarning() << "kwin_bloom: unknown DebugMode" << debugName << "using Normal";
        debugMode = 0;
    }
    const QString modeName = group.readEntry("ColourMode", QStringLiteral("Chromatic")).trimmed().toLower();
    int mode = 1;
    if (modeName == QStringLiteral("all")) mode = 0;
    else if (modeName == QStringLiteral("include")) mode = 2;
    else if (modeName == QStringLiteral("exclude")) mode = 3;
    else if (modeName != QStringLiteral("chromatic")) qWarning() << "kwin_bloom: unknown ColourMode, using Chromatic";
    QList<QVector3D> palette;
    if (mode == 2 || mode == 3) {
        const auto entries = group.readEntry(mode == 2 ? "IncludedColours" : "ExcludedColours", QStringList{});
        for (const auto &entry : entries) {
            const QColor c(entry.trimmed());
            if (!c.isValid()) { qWarning() << "kwin_bloom: invalid colour" << entry; continue; }
            if (palette.size() == 16) { qWarning() << "kwin_bloom: palette limited to 16 colours"; break; }
            palette.append(QVector3D(c.redF(), c.greenF(), c.blueF()));
        }
    }
    if (m_strength == 0 || m_classes.isEmpty()) {
        clearWindows();
        m_shader.reset();
        return;
    }
    if (!m_shader) {
        m_shader = ShaderManager::instance()->generateShaderFromFile(
            ShaderTrait::MapTexture, QString(), QStringLiteral(":/kwin_bloom/0.3/bloom.frag"));
        if (!m_shader) {
            qWarning() << "kwin_bloom: shader compilation failed; effect disabled";
            return;
        }
    }
    {
        ShaderBinder binder(m_shader.get());
        m_shader->setUniform("innerRadius", innerRadius);
        m_shader->setUniform("outerRadius", outerRadius);
        m_shader->setUniform("innerStrength", innerStrength);
        m_shader->setUniform("outerStrength", outerStrength);
        m_shader->setUniform("chromaThreshold", chroma);
        m_shader->setUniform("colourTolerance", tolerance);
        m_shader->setUniform("colourMode", mode);
        const bool debugSet = m_shader->setUniform("debugMode", debugMode);
        const bool gaussianSet = m_shader->setUniform("useGaussian", int(gaussian));
        const bool edgesSet = m_shader->setUniform("protectEdges", int(protectEdges));
        if (!debugSet || !gaussianSet || !edgesSet) {
            qWarning() << "kwin_bloom: missing shader controls, check for an older loaded shader resource";
        }
        m_shader->setUniform("preserveHighlights", int(preserve));
        m_shader->setUniform("paletteCount", int(palette.size()));
        for (int i = 0; i < palette.size(); ++i) {
            const QByteArray name = "palette[" + QByteArray::number(i) + "]";
            m_shader->setUniform(name.constData(), palette.at(i));
        }
        m_shader->setUniform("bloomStrength", m_strength);
        m_shader->setUniform("bloomThreshold", m_threshold);
    }
    // Keep the existing redirection and damage connection for unchanged matches.
    const auto windows = m_windows;
    for (auto *w : windows) {
        if (matches(w)) w->addRepaintFull();
        else removeWindow(w);
    }
    for (auto *w : effects->stackingOrder()) addWindow(w);
}
bool BloomEffect::matches(EffectWindow *w) const
{
    if (!w->isNormalWindow()) return false;
    const auto parts = w->windowClass().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const auto &name : m_classes) {
        if (parts.contains(name.trimmed(), Qt::CaseInsensitive)) return true;
    }
    return false;
}
void BloomEffect::addWindow(EffectWindow *w)
{
    if (!m_shader || m_windows.contains(w) || !matches(w)) return;
    redirect(w);
    setShader(w, m_shader.get());
    m_windows.insert(w);
    connect(w, &EffectWindow::windowDamaged, this, &BloomEffect::damageWindow);
    w->addRepaintFull();
}
void BloomEffect::removeWindow(EffectWindow *w)
{
    if (!m_windows.remove(w)) return;
    disconnect(w, &EffectWindow::windowDamaged, this, &BloomEffect::damageWindow);
    unredirect(w);
    effects->addRepaintFull();
}
void BloomEffect::damageWindow(EffectWindow *w)
{
    // Bloom extends beyond the damaged glyph. Repaint the whole window for v0.2.
    if (m_updating || !m_windows.contains(w)) return;
    m_updating = true;
    w->addRepaintFull();
    m_updating = false;
}
}
