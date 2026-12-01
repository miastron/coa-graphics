#pragma once

#include <d3d9.h>

#include <vector>

constexpr UINT kSpellGrassMapSize = 1024;
constexpr DWORD kSpellGrassMapStage = 9;
constexpr UINT kSpellGrassMapLightRegister = 107;
constexpr UINT kSpellGrassMapRegister = 108;

struct SpellGrassLight
{
    float world[3];
    float reach;
    float clearYards;
};

class SpellGrassShadowMap
{
public:
    ~SpellGrassShadowMap();

    void Release();
    bool Begin(IDirect3DDevice9* dev, const SpellGrassLight& light, unsigned frame);
    void DrawCasters(IDirect3DDevice9* dev, const std::vector<float>& positions);
    void End(IDirect3DDevice9* dev);

    bool DrawnOn(unsigned frame) const { return m_valid && m_frame == frame; }
    IDirect3DTexture9* Texture() const { return m_map; }
    const SpellGrassLight& Light() const { return m_light; }
    UINT Size() const { return m_size; }
    bool Read(std::vector<float>& texels) const;

private:
    static constexpr int kSavedStates = 14;
    static constexpr UINT kCasterRegisters = 2;

    bool Ensure(IDirect3DDevice9* dev, UINT size);
    bool EnsureCasterPipeline(IDirect3DDevice9* dev);
    void Save(IDirect3DDevice9* dev);
    void Restore(IDirect3DDevice9* dev);

    IDirect3DTexture9* m_map = nullptr;
    IDirect3DSurface9* m_depth = nullptr;
    IDirect3DVertexShader9* m_casterVs = nullptr;
    IDirect3DPixelShader9* m_casterPs = nullptr;
    IDirect3DVertexDeclaration9* m_casterDecl = nullptr;
    UINT m_size = 0;
    SpellGrassLight m_light = {};
    unsigned m_frame = 0;
    bool m_valid = false;
    bool m_open = false;

    IDirect3DSurface9* m_savedTarget = nullptr;
    IDirect3DSurface9* m_savedDepth = nullptr;
    D3DVIEWPORT9 m_savedViewport = {};
    DWORD m_savedStates[kSavedStates] = {};
    IDirect3DVertexShader9* m_savedVs = nullptr;
    IDirect3DPixelShader9* m_savedPs = nullptr;
    IDirect3DVertexDeclaration9* m_savedDecl = nullptr;
    float m_savedVsConstants[kCasterRegisters * 4] = {};
    float m_savedPsConstants[kCasterRegisters * 4] = {};
};

const std::vector<float>& SpellGrassCasters();
UINT SpellGrassMapSize();

#ifdef VF_TESTING
void UseSpellGrassCasters(const float* positions, unsigned vertexCount);
UINT UseSpellGrassMapSize(UINT size);
bool ReadLastSpellGrassMap(std::vector<float>& texels, UINT& size);
#endif
