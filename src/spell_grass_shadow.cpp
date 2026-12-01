#include "spell_grass_shadow.h"

#include "d3d_util.h"
#include "ps_spell_grass_caster.h"
#include "vs_spell_grass_caster.h"

#include <algorithm>
#include <cstring>

namespace
{
constexpr D3DRENDERSTATETYPE kMapStates[] = {
    D3DRS_ZENABLE,          D3DRS_ZWRITEENABLE,  D3DRS_ZFUNC,           D3DRS_CULLMODE,
    D3DRS_ALPHABLENDENABLE, D3DRS_ALPHATESTENABLE, D3DRS_COLORWRITEENABLE, D3DRS_SCISSORTESTENABLE,
    D3DRS_STENCILENABLE,    D3DRS_FOGENABLE,     D3DRS_CLIPPLANEENABLE, D3DRS_SRGBWRITEENABLE,
    D3DRS_FILLMODE,         D3DRS_SEPARATEALPHABLENDENABLE,
};
constexpr D3DCOLOR kEmptyMap = 0xFFFFFFFF;
constexpr float kFarthestDepth = 1.0f;
constexpr UINT kFloatsPerVertex = 3;
constexpr UINT kVerticesPerTriangle = 3;

std::vector<float> g_casters;
UINT g_mapSize = kSpellGrassMapSize;
const SpellGrassShadowMap* g_lastDrawn = nullptr;

}

SpellGrassShadowMap::~SpellGrassShadowMap()
{
    Release();
    SafeRelease(m_casterVs);
    SafeRelease(m_casterPs);
    SafeRelease(m_casterDecl);
    if (g_lastDrawn == this)
        g_lastDrawn = nullptr;
}

void SpellGrassShadowMap::Release()
{
    SafeRelease(m_map);
    SafeRelease(m_depth);
    m_size = 0;
    m_valid = false;
}

bool SpellGrassShadowMap::Ensure(IDirect3DDevice9* dev, UINT size)
{
    if (m_map && m_depth && m_size == size)
        return true;
    Release();
    if (FAILED(dev->CreateTexture(size, size, 1, D3DUSAGE_RENDERTARGET, D3DFMT_R32F, D3DPOOL_DEFAULT, &m_map,
                                  nullptr)) ||
        FAILED(dev->CreateDepthStencilSurface(size, size, D3DFMT_D24X8, D3DMULTISAMPLE_NONE, 0, TRUE, &m_depth,
                                              nullptr)))
    {
        Release();
        return false;
    }
    m_size = size;
    return true;
}

bool SpellGrassShadowMap::EnsureCasterPipeline(IDirect3DDevice9* dev)
{
    static const D3DVERTEXELEMENT9 elements[] = {
        {0, 0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
        D3DDECL_END(),
    };
    return (m_casterVs ||
            SUCCEEDED(dev->CreateVertexShader(reinterpret_cast<const DWORD*>(g_vs_spell_grass_caster), &m_casterVs))) &&
           (m_casterPs ||
            SUCCEEDED(dev->CreatePixelShader(reinterpret_cast<const DWORD*>(g_ps_spell_grass_caster), &m_casterPs))) &&
           (m_casterDecl || SUCCEEDED(dev->CreateVertexDeclaration(elements, &m_casterDecl)));
}

void SpellGrassShadowMap::Save(IDirect3DDevice9* dev)
{
    dev->GetRenderTarget(0, &m_savedTarget);
    dev->GetDepthStencilSurface(&m_savedDepth);
    dev->GetViewport(&m_savedViewport);
    for (int i = 0; i < kSavedStates; ++i)
        dev->GetRenderState(kMapStates[i], &m_savedStates[i]);
    dev->GetVertexShader(&m_savedVs);
    dev->GetPixelShader(&m_savedPs);
    dev->GetVertexDeclaration(&m_savedDecl);
    dev->GetVertexShaderConstantF(0, m_savedVsConstants, kCasterRegisters);
    dev->GetPixelShaderConstantF(0, m_savedPsConstants, kCasterRegisters);
}

void SpellGrassShadowMap::Restore(IDirect3DDevice9* dev)
{
    dev->SetRenderTarget(0, m_savedTarget);
    dev->SetDepthStencilSurface(m_savedDepth);
    dev->SetViewport(&m_savedViewport);
    for (int i = 0; i < kSavedStates; ++i)
        dev->SetRenderState(kMapStates[i], m_savedStates[i]);
    dev->SetVertexShader(m_savedVs);
    dev->SetPixelShader(m_savedPs);
    dev->SetVertexDeclaration(m_savedDecl);
    dev->SetVertexShaderConstantF(0, m_savedVsConstants, kCasterRegisters);
    dev->SetPixelShaderConstantF(0, m_savedPsConstants, kCasterRegisters);
    SafeRelease(m_savedTarget);
    SafeRelease(m_savedDepth);
    SafeRelease(m_savedVs);
    SafeRelease(m_savedPs);
    SafeRelease(m_savedDecl);
}

bool SpellGrassShadowMap::Begin(IDirect3DDevice9* dev, const SpellGrassLight& light, unsigned frame)
{
    const bool startsTheFrame = !DrawnOn(frame);
    IDirect3DSurface9* map = nullptr;
    if (m_open || light.reach <= 0.0f || !Ensure(dev, SpellGrassMapSize()) || !EnsureCasterPipeline(dev) ||
        FAILED(m_map->GetSurfaceLevel(0, &map)))
    {
        m_valid = false;
        return false;
    }
    Save(dev);
    m_open = true;
    if (startsTheFrame)
    {
        m_light = light;
        m_frame = frame;
    }
    dev->SetRenderTarget(0, map);
    map->Release();
    dev->SetDepthStencilSurface(m_depth);
    const D3DVIEWPORT9 whole = {0, 0, m_size, m_size, 0.0f, 1.0f};
    dev->SetViewport(&whole);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
    dev->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
    dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    if (startsTheFrame)
        dev->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, kEmptyMap, kFarthestDepth, 0);
    m_valid = true;
    return true;
}

void SpellGrassShadowMap::DrawCasters(IDirect3DDevice9* dev, const std::vector<float>& positions)
{
    const UINT triangles = static_cast<UINT>(positions.size() / (kFloatsPerVertex * kVerticesPerTriangle));
    if (!m_open || triangles == 0)
        return;
    const float inverseReach = 1.0f / m_light.reach;
    const float vertexConstants[kCasterRegisters * 4] = {
        m_light.world[0], m_light.world[1], m_light.world[2], inverseReach,
        -1.0f / m_size,   1.0f / m_size,    0.0f,             0.0f,
    };
    const float pixelConstants[kCasterRegisters * 4] = {inverseReach, m_light.clearYards, 0.0f, 0.0f};
    dev->SetVertexShader(m_casterVs);
    dev->SetPixelShader(m_casterPs);
    dev->SetVertexDeclaration(m_casterDecl);
    dev->SetVertexShaderConstantF(0, vertexConstants, kCasterRegisters);
    dev->SetPixelShaderConstantF(0, pixelConstants, kCasterRegisters);
    dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, triangles, positions.data(), kFloatsPerVertex * sizeof(float));
}

void SpellGrassShadowMap::End(IDirect3DDevice9* dev)
{
    if (!m_open)
        return;
    Restore(dev);
    m_open = false;
    g_lastDrawn = this;
}

bool SpellGrassShadowMap::Read(std::vector<float>& texels) const
{
    IDirect3DDevice9* dev = nullptr;
    IDirect3DSurface9* map = nullptr;
    IDirect3DSurface9* readback = nullptr;
    bool read = m_map && SUCCEEDED(m_map->GetDevice(&dev)) && SUCCEEDED(m_map->GetSurfaceLevel(0, &map)) &&
                SUCCEEDED(dev->CreateOffscreenPlainSurface(m_size, m_size, D3DFMT_R32F, D3DPOOL_SYSTEMMEM, &readback,
                                                           nullptr)) &&
                SUCCEEDED(dev->GetRenderTargetData(map, readback));
    D3DLOCKED_RECT locked = {};
    if (read && SUCCEEDED(readback->LockRect(&locked, nullptr, D3DLOCK_READONLY)))
    {
        texels.resize(static_cast<size_t>(m_size) * m_size);
        for (UINT row = 0; row < m_size; ++row)
            std::memcpy(&texels[static_cast<size_t>(row) * m_size],
                        static_cast<const unsigned char*>(locked.pBits) + static_cast<size_t>(row) * locked.Pitch,
                        m_size * sizeof(float));
        readback->UnlockRect();
    }
    else
        read = false;
    SafeRelease(readback);
    SafeRelease(map);
    SafeRelease(dev);
    return read;
}

const std::vector<float>& SpellGrassCasters()
{
    return g_casters;
}

UINT SpellGrassMapSize()
{
    return g_mapSize;
}

#ifdef VF_TESTING
void UseSpellGrassCasters(const float* positions, unsigned vertexCount)
{
    g_casters.assign(positions, positions + static_cast<size_t>(vertexCount) * kFloatsPerVertex);
}

UINT UseSpellGrassMapSize(UINT size)
{
    const UINT previous = g_mapSize;
    g_mapSize = size;
    return previous;
}

bool ReadLastSpellGrassMap(std::vector<float>& texels, UINT& size)
{
    size = g_lastDrawn ? g_lastDrawn->Size() : 0;
    return g_lastDrawn && g_lastDrawn->Read(texels);
}
#endif
