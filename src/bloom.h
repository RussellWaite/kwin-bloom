#pragma once
#include "effect/offscreeneffect.h"
#include <QSet>
#include <QStringList>
#include <memory>

namespace KWin {
class BloomEffect : public OffscreenEffect
{
    Q_OBJECT
public:
    BloomEffect();
    ~BloomEffect() override;
    bool isActive() const override;
    int requestedEffectChainPosition() const override { return 95; }
    void reconfigure(ReconfigureFlags flags) override;
private:
    void addWindow(EffectWindow *window);
    void removeWindow(EffectWindow *window);
    void damageWindow(EffectWindow *window);
    void clearWindows();
    bool matches(EffectWindow *window) const;
    QSet<EffectWindow *> m_windows;
    QStringList m_classes;
    std::unique_ptr<GLShader> m_shader;
    bool m_updating = false;
    float m_radius = 4.0f;
    float m_strength = 0.8f;
    float m_threshold = 0.1f;
};
}
