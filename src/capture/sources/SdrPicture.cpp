#include "SdrPicture.h"
#include <QtLogging>
#include <iterator>
namespace cf {
namespace {
constexpr char kId[] = "clipforge_sdr_picture";
constexpr char kEffect[] = R"(
uniform float4x4 ViewProj;
uniform texture2d image;
sampler_state picture { Filter = Linear; AddressU = Clamp; AddressV = Clamp; };
struct Point { float4 pos : POSITION; float2 uv : TEXCOORD0; };
Point VSDraw(Point v) {
    Point o;
    o.pos = mul(float4(v.pos.xyz, 1.0), ViewProj);
    o.uv = v.uv;
    return o;
}
float4 PSDraw(Point v) : TARGET { return saturate(image.Sample(picture, v.uv)); }
technique Draw { pass { vertex_shader = VSDraw(v); pixel_shader = PSDraw(v); } }
)";
struct Filter {
    obs_source_t *self;
    gs_effect_t *effect;
};
const char *name(void *) {
    return "ClipForge SDR";
}
void *create(obs_data_t *, obs_source_t *self) {
    obs_enter_graphics();
    char *problem = nullptr;
    auto *effect = gs_effect_create(kEffect, kId, &problem);
    obs_leave_graphics();
    if (!effect)
        qWarning("HDR conversion unavailable: %s", problem ? problem : "unknown");
    bfree(problem);
    return new Filter{self, effect};
}
void destroy(void *data) {
    auto *filter = static_cast<Filter *>(data);
    obs_enter_graphics();
    gs_effect_destroy(filter->effect);
    obs_leave_graphics();
    delete filter;
}
// How the captured picture comes: GS_CS_709_EXTENDED on an HDR screen.
gs_color_space capturedSpace(const Filter *filter) {
    const gs_color_space known[]{GS_CS_SRGB, GS_CS_SRGB_16F, GS_CS_709_EXTENDED};
    return obs_source_get_color_space(obs_filter_get_target(filter->self), std::size(known), known);
}
gs_color_space space(void *data, size_t, const gs_color_space *) {
    const auto from = capturedSpace(static_cast<Filter *>(data));
    return from == GS_CS_709_EXTENDED ? GS_CS_SRGB : from;
}
void render(void *data, gs_effect_t *) {
    const auto *filter = static_cast<Filter *>(data);
    const auto from = capturedSpace(filter);
    if (!filter->effect || from != GS_CS_709_EXTENDED) {
        obs_source_skip_video_filter(filter->self);
        return;
    }
    if (!obs_source_process_filter_begin_with_color_space(filter->self, GS_RGBA16F, from, OBS_NO_DIRECT_RENDERING))
        return;
    gs_blend_state_push();
    gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
    obs_source_process_filter_end(filter->self, filter->effect, 0, 0);
    gs_blend_state_pop();
}
} // namespace
void registerSdrPicture() {
    obs_source_info info{};
    info.id = kId;
    info.type = OBS_SOURCE_TYPE_FILTER;
    info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB | OBS_SOURCE_CAP_DISABLED;
    info.get_name = name;
    info.create = create;
    info.destroy = destroy;
    info.video_render = render;
    info.video_get_color_space = space;
    obs_register_source(&info);
}
void keepSdrPicture(obs_source_t *source) {
    if (auto *filter = obs_source_create_private(kId, "ClipForge SDR", nullptr)) {
        obs_source_filter_add(source, filter);
        obs_source_release(filter);
    }
}
} // namespace cf
