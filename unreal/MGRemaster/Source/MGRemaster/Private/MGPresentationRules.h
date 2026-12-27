#pragma once

// Portable presentation policy. Never use this to derive an AI/gameplay state.
namespace MGPresentation
{
struct Profile
{
    float Bloom, Vignette, Saturation, Contrast, ShadowWarmth, ShadowCoolness;
    float ReflectionIntensity, ReflectionQuality, ReflectionMaxRoughness, FogDensity;
};

constexpr int Tier(int Value) { return Value<0?0:Value>3?3:Value; }

constexpr Profile Evaluate(int Post, int Reflections, int Shadows, int Effects,
                           bool bNearPractical, bool bOpen, bool bClarity)
{
    const int P=Tier(Post), R=Tier(Reflections);
    const float Blooms[]={0.f,.18f,.27f,.34f};
    const float Reflect[]={0.f,25.f,40.f,55.f};
    const float ReflectQuality[]={0.f,35.f,50.f,65.f};
    // A cautious visual baseline with warm sources and slightly cooler shadows.
    // Action never gains obscuring atmosphere or stronger contrast.
    return {bClarity?Blooms[P]*.35f:Blooms[P],
            bClarity?0.f:.055f, bClarity?1.f:.94f, bClarity?1.f:1.025f,
            bClarity?1.f:.965f, bClarity?1.f:1.025f,
            bClarity?Reflect[R]*.65f:Reflect[R], ReflectQuality[R], .60f,
            !bClarity && bNearPractical && bOpen && Tier(Shadows)>=2 && Tier(Effects)>=2
                ? (Tier(Shadows)==3 && Tier(Effects)==3?.007f:.0045f):0.f};
}

constexpr float PracticalScattering=.48f;
constexpr float BloomThreshold=1.4f;
constexpr float PracticalEmission=3.5f;
constexpr float FogDistance=1800.f;
constexpr float PracticalRange=1200.f;
}
