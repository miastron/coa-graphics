#include "client_light_stay.h"
#include "client_ripple_sprites.h"
#include "config.h"
#include "d3d9_wrap.h"
#include "engine.h"
#include "fog_data.h"
#include "forever_look.h"
#include "frame_copies.h"
#include "grading_renderer.h"
#include "grass_wind.h"
#include "hooks.h"
#include "image_quality.h"
#include "log.h"
#include "noise_volume.h"
#include "overlay.h"
#include "renderer.h"
#include "spell_grass_shadow.h"
#include "spell_lights.h"
#include "texture_tint.h"
#include "transparent_fog.h"
#include "water_data.h"
#include "water_renderer.h"

#include <windows.h>

#include <algorithm>
#include <string>
#include <vector>

extern "C" IDirect3D9* __cdecl vf_test_wrap_direct3d9(Direct3DCreate9Fn realCreate, UINT sdkVersion)
{
    SetRealDirect3DCreate9(realCreate);
    AllowFogOnNewDevices(true);
    return WrappedDirect3DCreate9(sdkVersion);
}

extern "C" void __cdecl vf_test_set_config(const Config* cfg)
{
    GlobalConfig().Override(*cfg);
    LogSetLevel(cfg->logLevel);
}

extern "C" void __cdecl vf_test_get_config(Config* out)
{
    *out = GlobalConfig().Get();
}

extern "C" void __cdecl vf_test_force_depth_write(int force)
{
    ForceDepthWrite(LatestFogDevice(), force != 0);
}

extern "C" int __cdecl vf_test_render(const FrameInputs* in, const char** skipReason)
{
    return RenderFog(LatestFogDevice(), *in, GlobalConfig().Get(), skipReason) ? 1 : 0;
}

extern "C" void __cdecl vf_test_suppress_depth_write(int suppress)
{
    SuppressDepthWrite(LatestFogDevice(), suppress != 0);
}

extern "C" int __cdecl vf_test_adaptive_lighting_history()
{
    return AdaptiveLightingHistory(LatestFogDevice()) ? 1 : 0;
}

extern "C" int __cdecl vf_test_fog_history_valid()
{
    return FogHistoryValid(LatestFogDevice()) ? 1 : 0;
}

extern "C" void __cdecl vf_test_fail_ray_source_copy(int fail)
{
    RefuseRaySourceCopy(fail != 0);
}

extern "C" void __cdecl vf_test_fail_fog_resources(unsigned kinds)
{
    FailFogResourceCreation(kinds);
}

extern "C" unsigned __cdecl vf_test_fog_resource_attempts(unsigned kind)
{
    return FogResourceCreationAttempts(static_cast<FogResourceKind>(kind));
}

extern "C" void __cdecl vf_test_managed_noise(const void** density, const void** authored)
{
    ManagedNoiseTextures(LatestFogDevice(), density, authored);
}

extern "C" void __cdecl vf_test_drawn_fog_shaders(IDirect3DPixelShader9** march, IDirect3DPixelShader9** composite,
                                                   IDirect3DPixelShader9** splitComposite)
{
    DrawnFogShaders(LatestFogDevice(), march, composite, splitComposite);
}

extern "C" int __cdecl vf_test_overlay_visible()
{
    return OverlayVisible() ? 1 : 0;
}

extern "C" void __cdecl vf_test_draw_overlay()
{
    DrawOverlay(RealDevice(LatestFogDevice()));
}

extern "C" int __cdecl vf_test_settings_window(float* rect)
{
    const PanelPlacement placement = OverlayPanelPlacement();
    rect[0] = placement.position[0];
    rect[1] = placement.position[1];
    rect[2] = placement.size[0];
    rect[3] = placement.size[1];
    return placement.known ? 1 : 0;
}

extern "C" int __cdecl vf_test_assign_water_data(const WaterPreset* presets, int presetCount, const WaterFftTile* tiles,
                                                 int tileCount, const WaterMaskView* masks, int maskCount)
{
    return GlobalWaterData().Assign(presets, presetCount, tiles, tileCount, masks, maskCount) ? 1 : 0;
}

extern "C" int __cdecl vf_test_load_water_data(const char* path)
{
    return GlobalWaterData().Load(path) ? 1 : 0;
}

extern "C" int __cdecl vf_test_water_begin(const FrameInputs* in, const WaterInputs* water, const char** skipReason)
{
    return BeginWaterPass(LatestFogDevice(), *in, *water, GlobalConfig().Get(), skipReason) ? 1 : 0;
}

extern "C" void __cdecl vf_test_water_tag(int waterClass)
{
    TagWaterDraw(LatestFogDevice(), static_cast<WaterClass>(waterClass));
}

extern "C" void __cdecl vf_test_water_untag()
{
    UntagWaterDraw(LatestFogDevice());
}

extern "C" int __cdecl vf_test_water_end(const char** skipReason)
{
    const WaterPassEnd end = EndWaterPass(LatestFogDevice());
    if (skipReason)
        *skipReason = end.skipReason;
    return end.shaded ? 1 : 0;
}

extern "C" void __cdecl vf_test_set_water_seconds(double seconds)
{
    OverrideWaterSeconds(seconds);
}

extern "C" void __cdecl vf_test_disable_wave_simulation(int disabled)
{
    DisableWaveSimulation(disabled != 0);
}

extern "C" void __cdecl vf_test_force_packed_water_depth(int forced)
{
    ForcePackedWaterDepth(forced != 0);
}

extern "C" int __cdecl vf_test_transparent_liquids_queued(const void* liquidRenderer)
{
    return engine::TransparentLiquidsQueued(liquidRenderer) ? 1 : 0;
}

extern "C" void __cdecl vf_test_fail_water_in_window(int stage)
{
    InjectWaterFault(static_cast<WaterFaultStage>(stage));
}

extern "C" int __cdecl vf_test_water_data_loaded()
{
    return GlobalWaterData().Loaded() ? 1 : 0;
}

extern "C" unsigned __cdecl vf_test_water_resources_held()
{
    return HeldWaterResources(LatestFogDevice());
}

extern "C" int __cdecl vf_test_water_mask_pool()
{
    return WaterFoamMaskPool(LatestFogDevice());
}

extern "C" void __cdecl vf_test_force_water_summary()
{
    ForceWaterSummary();
}

extern "C" void __cdecl vf_test_water_abort()
{
    AbortWaterPass(LatestFogDevice());
}

extern "C" void __cdecl vf_test_use_water_hook_client(const FrameInputs* in, const WaterInputs* water)
{
    UseTestWaterClient(*in, *water);
}

extern "C" void __cdecl vf_test_hook_water_pass_begin(const void* liquidRenderer)
{
    vf_on_water_pass_begin(liquidRenderer);
}

extern "C" int __cdecl vf_test_hook_water_draw_tag(const void* liquidSettings)
{
    return TagHookedWaterDraw(liquidSettings) ? 1 : 0;
}

extern "C" void __cdecl vf_test_hook_water_draw_untag()
{
    UntagHookedWaterDraw();
}

extern "C" void __cdecl vf_test_hook_water_pass_end()
{
    vf_on_water_pass_end();
}

extern "C" void __cdecl vf_test_hook_frame_end()
{
    vf_on_frame_end();
}

extern "C" void __cdecl vf_test_use_world_hook_client(const FrameInputs* in, int glowScreenEffectRuns)
{
    UseTestWorldClient(*in, glowScreenEffectRuns != 0);
}

extern "C" void __cdecl vf_test_hook_opaque_done()
{
    vf_on_opaque_done();
}

extern "C" void __cdecl vf_test_hook_world_done()
{
    vf_on_world_done();
}

extern "C" void __cdecl vf_test_simulate_fog_hook_failure(int failed)
{
    SimulateFogHookFailure(failed != 0);
}

extern "C" float __cdecl vf_test_drawn_glow_compensation()
{
    return DrawnFogGlowCompensation(LatestFogDevice());
}

extern "C" int __cdecl vf_test_water_armed()
{
    return WaterPassArmed(LatestFogDevice()) ? 1 : 0;
}

extern "C" int __cdecl vf_test_water_status(const char** reason)
{
    const WaterFrameStatus status = LastWaterFrameStatus();
    *reason = status.reason;
    return status.drawn ? 1 : 0;
}

extern "C" const void* __cdecl vf_test_water_pass_thunk(uintptr_t target)
{
    return RetargetWaterPassThunk(target);
}

extern "C" void __cdecl vf_test_particle_render_thunks(uintptr_t target, uintptr_t worldSceneSlot,
                                                       const void** single, const void** batched)
{
    RetargetParticleRenderThunks(target, worldSceneSlot, *single, *batched);
}

extern "C" const void* __cdecl vf_test_grass_thunks(uintptr_t constantsTarget, uintptr_t setupTarget,
                                                    float* destination, const void* inputs, GrassUploadFn upload,
                                                    const void** setupThunk)
{
    return RetargetGrassThunks(constantsTarget, setupTarget, destination, static_cast<const GrassInputs*>(inputs),
                               upload, *setupThunk);
}

extern "C" const void* __cdecl vf_test_grass_doodad_thunks(uintptr_t fillTarget, uintptr_t drawTarget,
                                                           uintptr_t passEndTarget, GrassBandsFn bands,
                                                           GrassShadowFn shadow, int modelBend,
                                                           const void** drawThunk, const void** passEndThunk)
{
    return RetargetGrassDoodadThunks(fillTarget, drawTarget, passEndTarget, bands, shadow, modelBend != 0, *drawThunk,
                                     *passEndThunk);
}

extern "C" void __cdecl vf_test_set_grass_density(float multiplier, float radius, float spread)
{
    SetGrassDensityForTest(multiplier, radius, spread);
}

extern "C" void __cdecl vf_test_enable_grass_shaders(int enabled)
{
    GlobalGrassWind().Shaders().Enable(enabled != 0);
}

extern "C" void __cdecl vf_test_model_animate_thunks(uintptr_t full, uintptr_t simple, const float* camera,
                                                     const void** fullThunk, const void** simpleThunk)
{
    RetargetModelAnimateThunks(full, simple, camera, *fullThunk, *simpleThunk);
}

extern "C" const void* __cdecl vf_test_mesh_batch_draw_thunk(uintptr_t target)
{
    return RetargetMeshBatchDrawThunk(target);
}

extern "C" const void* __cdecl vf_test_target_circle_thunk(uintptr_t render, uintptr_t renderFacing)
{
    return RetargetTargetCircleThunk(render, renderFacing);
}

extern "C" int __cdecl vf_test_begin_target_arrow(IDirect3DDevice9* dev)
{
    return BeginTargetArrow(WrapperOrLatestFogDevice(dev)) ? 1 : 0;
}

extern "C" void __cdecl vf_test_end_target_arrow(IDirect3DDevice9* dev)
{
    EndTargetArrow(WrapperOrLatestFogDevice(dev));
}

extern "C" int __cdecl vf_test_texture_tint(uintptr_t texture, int alphaWeighted, float* tint)
{
    return engine::TextureTint(texture, alphaWeighted != 0, tint) ? 1 : 0;
}

extern "C" uint32_t __cdecl vf_test_publish_spell_lights(LocalPointLight* out, uint32_t capacity, float intensity)
{
    SpellLightCollector& lights = GlobalSpellLights();
    lights.Publish();
    uint32_t count = 0;
    for (uint32_t i = 0; i < lights.Count() && count < capacity; ++i)
        count += lights.Light(i, intensity, out[count]) ? 1 : 0;
    return count;
}

extern "C" void __cdecl vf_test_water_pass_begin_reuses_argument_slot(int reuse)
{
    ReuseWaterPassBeginArgumentSlot(reuse != 0);
}

extern "C" void __cdecl vf_test_use_fog_hook_client(const FrameInputs* in)
{
    UseTestFogClient(*in);
}

extern "C" void __cdecl vf_test_hook_stock_fog(engine::StockFog* read, const engine::StockFog* write)
{
    if (write)
        SetTestClientStockFog(*write);
    if (read)
        *read = TestClientStockFog();
}

extern "C" void __cdecl vf_test_hook_frame_begin()
{
    vf_on_frame_begin();
}

extern "C" void __cdecl vf_test_hook_liquid_end()
{
    vf_on_liquid_end();
    vf_on_transparents_begin();
}

extern "C" int __cdecl vf_test_read_m2_model_placement(const void* batch, engine::M2ModelPlacement* placement)
{
    return engine::ReadM2BatchModelPlacement(batch, *placement) ? 1 : 0;
}

extern "C" void __cdecl vf_test_hook_m2_batch_fog(M2BatchFogArgs* args)
{
    vf_on_m2_batch_fog(nullptr, args);
}

extern "C" const void* __cdecl vf_test_m2_batch_fog_thunk(uintptr_t target)
{
    return RetargetM2BatchFogThunk(target);
}

extern "C" const void* __cdecl vf_test_m2_unfogged_batch_thunk(uintptr_t target)
{
    return RetargetM2UnfoggedBatchThunk(target);
}

extern "C" const void* __cdecl vf_test_glare_pass_thunk(uintptr_t target)
{
    return RetargetGlarePassThunk(target);
}

extern "C" const void* __cdecl vf_test_world_text_draw_thunk(uintptr_t target)
{
    return RetargetWorldTextDrawThunk(target);
}

extern "C" void __cdecl vf_test_log_transparent_fog_stats()
{
    LogTransparentFogStatsAtFrameEnd();
}

extern "C" void __cdecl vf_test_clear_transparent_fog_failure()
{
    ClearTransparentFogFailure();
}

extern "C" void __cdecl vf_test_keep_surface_lights_in_target(int keep)
{
    KeepSurfaceLightsInTheTarget(keep != 0);
}

extern "C" void __cdecl vf_test_light_surfaces_over_the_whole_view(int wholeView)
{
    LightSurfacesOverTheWholeView(wholeView != 0);
}

extern "C" void __cdecl vf_test_take_god_rays_from_target(int fromTarget)
{
    TakeGodRaysFromTheTarget(fromTarget != 0);
}

extern "C" float __cdecl vf_test_lift_spell_shadow_trace(float yards)
{
    return LiftSpellShadowTrace(yards);
}

extern "C" void __cdecl vf_test_force_fog_params(const FogParams* fog)
{
    ForceFogParams(fog);
}

extern "C" uint32_t __cdecl vf_test_logged_lights_signature(const AuthoredFog* fog)
{
    return LoggedLightsSignature(*fog);
}

extern "C" void __cdecl vf_test_record_fog_frame(int rendered, int cameraUnderLiquid, const char* skip)
{
    RecordHookedFogFrame(rendered != 0, cameraUnderLiquid != 0, skip);
}

extern "C" void __cdecl vf_test_fail_water_mask_uploads(int count)
{
    FailWaterMaskUploads(count);
}

extern "C" int __cdecl vf_test_water_masks_uploaded(int* required)
{
    *required = RequiredWaterMasks(LatestFogDevice());
    return UploadedWaterMasks(LatestFogDevice());
}

extern "C" void __cdecl vf_test_force_water_shading_variant(int variant)
{
    ForceWaterShadingVariant(variant);
}

extern "C" int __cdecl vf_test_water_shading_variant()
{
    return LastWaterShadingVariant(LatestFogDevice());
}

extern "C" void __cdecl vf_test_override_client_shadow_vector(const float* vector)
{
    engine::OverrideClientShadowVector(vector);
}

extern "C" void __cdecl vf_test_override_world_shadows(const WorldShadowInputs* shadows)
{
    engine::OverrideWorldShadows(shadows);
}

extern "C" void __cdecl vf_test_force_depth_copy_method(int method)
{
    ForceDepthCopyMethod(method);
}

extern "C" int __cdecl vf_test_read_scene_depth(const DepthTexel* texels, int count, float* values)
{
    return ReadSceneDepth(LatestFogDevice(), texels, count, values) ? 1 : 0;
}

extern "C" void __cdecl vf_test_multisampling(MultisamplingStatus* status)
{
    *status = CurrentMultisamplingStatus();
}

extern "C" int __cdecl vf_test_refresh_scene_depth()
{
    return RefreshSceneDepth(LatestFogDevice()) ? 1 : 0;
}

extern "C" void __cdecl vf_test_take_frame_copies(FrameCopyCounts* counts)
{
    *counts = GlobalFrameCopies().Counts();
    GlobalFrameCopies().Reset();
}

extern "C" void __cdecl vf_test_probe_depth_copy(IDirect3D9* d3d, DepthCopyProbe* probe)
{
    *probe = ProbeDepthCopy(d3d, D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL);
}

extern "C" const char* __cdecl vf_test_load_nvapi(LibraryLoader load)
{
    return LoadNvapiThrough(load);
}

extern "C" const char* __cdecl vf_test_log_path()
{
    return LogPath();
}

extern "C" D3DFORMAT __cdecl vf_test_display_format_for(D3DFORMAT backBufferFormat)
{
    return DisplayFormatFor(backBufferFormat);
}

extern "C" void __cdecl vf_test_water_ripple_stats(WaterRippleStats* out)
{
    ReadWaterRippleStats(LatestFogDevice(), *out);
}

extern "C" void __cdecl vf_test_water_ripple_shading(WaterRippleShading* out)
{
    ReadWaterRippleShading(LatestFogDevice(), *out);
}

extern "C" unsigned __cdecl vf_test_water_contact_reads()
{
    return TestWaterContactReads();
}

extern "C" void __cdecl vf_test_refuse_water_contacts(int refused)
{
    RefuseTestWaterContacts(refused != 0);
}

extern "C" int __cdecl vf_test_fog_data_loaded()
{
    return GlobalFogData().Loaded() ? 1 : 0;
}

constexpr int kRefuseFogDepthTexture = 1;
constexpr int kRefuseAnyDepth = 2;

extern "C" void __cdecl vf_test_refuse_fog_depth(int mode)
{
    RefuseFogDepthCreation(mode >= kRefuseFogDepthTexture, mode >= kRefuseAnyDepth);
}

extern "C" void __cdecl vf_test_inject_fog_pass_fault(int faulting)
{
    Renderer::InjectPassFault(faulting != 0);
}

extern "C" void __cdecl vf_test_inject_water_ripple_fault(int fault)
{
    InjectWaterRippleFault(static_cast<WaterRippleFault>(fault));
}

extern "C" int __cdecl vf_test_bind_client_ripple_gate(volatile int32_t* gate, uintptr_t codeBase,
                                                       const unsigned char* code, size_t codeSize)
{
    return GlobalClientRippleSprites().Bind(gate, {codeBase, code, codeSize}) ? 1 : 0;
}

extern "C" void __cdecl vf_test_update_client_ripple_sprites(int allowed, int shaded, double seconds)
{
    GlobalClientRippleSprites().Update(allowed != 0, shaded != 0, seconds);
}

extern "C" void __cdecl vf_test_use_forever_look_frame(const ForeverLookFrame* frame)
{
    UseTestForeverLookFrame(*frame);
}

extern "C" void __cdecl vf_test_forever_look_world_done()
{
    ForeverLookAtWorldDone();
}

extern "C" int __cdecl vf_test_delivered_glow(float* amount)
{
    return DeliveredGlowThisFrame(*amount) ? 1 : 0;
}

extern "C" void __cdecl vf_test_fail_grading_scene_copies(int count)
{
    FailGradingSceneCopies(count);
}

extern "C" void __cdecl vf_test_fail_grading_pass(int fail)
{
    InjectGradingFault(fail != 0);
}

extern "C" void __cdecl vf_test_grading_stats(GradingStats* stats)
{
    *stats = GradingStatsOf(LatestFogDevice());
}

extern "C" void __cdecl vf_test_fail_image_pass(int fail)
{
    InjectImageFault(fail != 0);
}

extern "C" void __cdecl vf_test_image_stats(ImageStats* stats)
{
    *stats = ImageStatsOf(LatestFogDevice());
}

extern "C" void __cdecl vf_test_image_status(ImageQualityStatus* status)
{
    *status = LastImageQualityStatus();
}

extern "C" void __cdecl vf_test_image_world_done()
{
    ImageQualityAtWorldDone();
}

extern "C" unsigned __cdecl vf_test_surface_light_draws()
{
    return SurfaceLightDraws(LatestFogDevice());
}

extern "C" float __cdecl vf_test_drawn_surface_light_share()
{
    return DrawnSurfaceLightShare(LatestFogDevice());
}

extern "C" void __cdecl vf_test_composite_in_one_pass(int onePass)
{
    Renderer::DrawCompositeInOnePass(onePass != 0);
}

extern "C" unsigned __cdecl vf_test_composite_passes()
{
    return CompositePasses(LatestFogDevice());
}

extern "C" void __cdecl vf_test_take_fog_pass_times(FogPassTimes* times)
{
    *times = TakeFogPassTimes(LatestFogDevice());
}

extern "C" int __cdecl vf_test_forever_look_guards(engine::CodeRange* ranges, int capacity)
{
    return engine::ForeverLookGuardRanges(ranges, capacity);
}

extern "C" void __cdecl vf_test_forever_look_status(ForeverLookStatus* status)
{
    *status = LastForeverLookStatus();
}

extern "C" void __cdecl vf_test_spell_grass_casters(const float* positions, unsigned vertexCount)
{
    UseSpellGrassCasters(positions, vertexCount);
}

extern "C" unsigned __cdecl vf_test_spell_grass_map_size(unsigned size)
{
    return UseSpellGrassMapSize(size);
}

extern "C" unsigned __cdecl vf_test_read_spell_grass_map(float* texels, unsigned capacity)
{
    std::vector<float> read;
    UINT size = 0;
    if (!ReadLastSpellGrassMap(read, size) || read.size() > capacity)
        return 0;
    std::copy(read.begin(), read.end(), texels);
    return size;
}

extern "C" void __cdecl vf_test_hook_spell_shadow_units(const WaterContact* units, unsigned count)
{
    UseTestSpellShadowUnits(units, count);
}

extern "C" unsigned __cdecl vf_test_hook_spell_shadow_unit_reads()
{
    return TestSpellShadowUnitReads();
}
