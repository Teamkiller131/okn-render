#include <okn/render/sprite2d/gpu_sprite_renderer.hpp>

#include <unordered_map>
#include <vector>
#include <cstdint>
#include <cstdio>

#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include <sokol_gfx.h>
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace okn::render::sprite2d {
namespace {

// Packed GPU vertex: pos.xy (float2), uv (float2), color (ubyte4 normalized).
struct GpuVertex {
    float x, y;
    float u, v;
    std::uint8_t r, g, b, a;
};

constexpr int kMaxVerts = 1 << 15;     // 32768 verts (8192 sprites) — initial capacity
constexpr int kMaxIndices = 1 << 16;   // 65536 indices — initial capacity

// Double `current` until it can hold `needed` (both > 0). Used to grow the STREAM
// buffers to fit an over-large frame instead of dropping it.
constexpr int grow_capacity(int current, int needed) {
    int cap = current;
    while (cap < needed) { cap *= 2; }
    return cap;
}

// HLSL (D3D11). The dummy/GL backends ignore the source string. The MVP is
// uploaded column-major and HLSL packs cbuffer matrices column-major by default,
// so mul(mvp, v) is the correct transform with okn::math::Mat4's storage.
const char* kVsHlsl =
    "cbuffer params : register(b0) { float4x4 mvp; };\n"
    "struct vs_in { float2 pos: POSITION; float2 uv: TEXCOORD0; float4 color: COLOR0; };\n"
    "struct vs_out { float4 pos: SV_Position; float2 uv: TEXCOORD0; float4 color: COLOR0; };\n"
    "vs_out main(vs_in inp) {\n"
    "  vs_out o;\n"
    "  o.pos = mul(mvp, float4(inp.pos, 0.0, 1.0));\n"
    "  o.uv = inp.uv;\n"
    "  o.color = inp.color;\n"
    "  return o;\n"
    "}\n";

const char* kFsHlsl =
    "Texture2D tex : register(t0);\n"
    "SamplerState smp : register(s0);\n"
    "float4 main(float4 pos: SV_Position, float2 uv: TEXCOORD0, float4 color: COLOR0): SV_Target {\n"
    "  return tex.Sample(smp, uv) * color;\n"
    "}\n";

// GLSL (GLCORE33 desktop / GLES3+WebGL2) — one shared body, only the version
// header differs, so the GLES3 variant can't drift from the exercised 330 one.
// Uniform names match the sg_shader_desc declarations ("mvp"; sampler matches
// the image_sampler_pair glsl_name "tex_smp"); attribute locations match the
// pipeline layout order. The mvp is column-major — GL's native convention.
#define OKN_SPRITE_VS_GLSL_BODY \
    "uniform mat4 mvp;\n" \
    "layout(location=0) in vec2 pos;\n" \
    "layout(location=1) in vec2 uv;\n" \
    "layout(location=2) in vec4 color;\n" \
    "out vec2 v_uv;\n" \
    "out vec4 v_color;\n" \
    "void main() {\n" \
    "  gl_Position = mvp * vec4(pos, 0.0, 1.0);\n" \
    "  v_uv = uv;\n" \
    "  v_color = color;\n" \
    "}\n"

#define OKN_SPRITE_FS_GLSL_BODY \
    "uniform sampler2D tex_smp;\n" \
    "in vec2 v_uv;\n" \
    "in vec4 v_color;\n" \
    "out vec4 frag_color;\n" \
    "void main() { frag_color = texture(tex_smp, v_uv) * v_color; }\n"

const char* kVsGlsl330 = "#version 330\n" OKN_SPRITE_VS_GLSL_BODY;
const char* kFsGlsl330 = "#version 330\n" OKN_SPRITE_FS_GLSL_BODY;
const char* kVsGles3 = "#version 300 es\n" OKN_SPRITE_VS_GLSL_BODY;
const char* kFsGles3 = "#version 300 es\nprecision mediump float;\n" OKN_SPRITE_FS_GLSL_BODY;

} // namespace

struct DrawCall {
    Mat4 mvp;
    sg_image tex;
    int index_offset;
    int count;
};

struct GpuSpriteRenderer::Impl {
    sg_pipeline pip{};
    sg_shader shader{};
    sg_buffer vbuf{};
    sg_buffer ibuf{};
    sg_sampler sampler{};
    sg_image white{};
    std::unordered_map<u32, sg_image> textures;
    std::vector<GpuVertex> vstage;
    std::vector<std::uint32_t> istage;
    std::vector<DrawCall> calls;
    int vcap = kMaxVerts;    // current vertex-buffer capacity (grows to fit)
    int icap = kMaxIndices;  // current index-buffer capacity (grows to fit)
    bool ready = false;
};

GpuSpriteRenderer::GpuSpriteRenderer() : impl_(std::make_unique<Impl>()) {}
GpuSpriteRenderer::~GpuSpriteRenderer() { shutdown(); }

void GpuSpriteRenderer::init() {
    Impl& d = *impl_;
    if (d.ready) { return; }

    sg_buffer_desc vbd{};
    vbd.size = sizeof(GpuVertex) * kMaxVerts;
    vbd.type = SG_BUFFERTYPE_VERTEXBUFFER;
    vbd.usage = SG_USAGE_STREAM;
    d.vbuf = sg_make_buffer(&vbd);

    sg_buffer_desc ibd{};
    ibd.size = sizeof(std::uint32_t) * kMaxIndices;
    ibd.type = SG_BUFFERTYPE_INDEXBUFFER;
    ibd.usage = SG_USAGE_STREAM;
    d.ibuf = sg_make_buffer(&ibd);

    std::uint32_t white_px = 0xFFFFFFFFu;
    sg_image_desc wd{};
    wd.width = 1;
    wd.height = 1;
    wd.pixel_format = SG_PIXELFORMAT_RGBA8;
    wd.data.subimage[0][0] = sg_range{&white_px, sizeof(white_px)};
    d.white = sg_make_image(&wd);

    sg_sampler_desc smpd{};
    smpd.min_filter = SG_FILTER_NEAREST;
    smpd.mag_filter = SG_FILTER_NEAREST;
    smpd.wrap_u = SG_WRAP_CLAMP_TO_EDGE;
    smpd.wrap_v = SG_WRAP_CLAMP_TO_EDGE;
    d.sampler = sg_make_sampler(&smpd);

    sg_shader_desc sd{};
    sd.attrs[0].sem_name = "POSITION"; sd.attrs[0].sem_index = 0;
    sd.attrs[1].sem_name = "TEXCOORD"; sd.attrs[1].sem_index = 0;
    sd.attrs[2].sem_name = "COLOR";    sd.attrs[2].sem_index = 0;
    // Shader source picked by the ACTIVE backend (this TU is shared by every
    // consumer; the impl TU decides D3D11 vs GLCORE33 vs GLES3 at compile time).
    const sg_backend backend = sg_query_backend();
    if (backend == SG_BACKEND_GLCORE33) {
        sd.vs.source = kVsGlsl330;
        sd.fs.source = kFsGlsl330;
    } else if (backend == SG_BACKEND_GLES3) {
        sd.vs.source = kVsGles3;
        sd.fs.source = kFsGles3;
    } else {
        sd.vs.source = kVsHlsl;
        sd.vs.d3d11_target = "vs_4_0";
        sd.fs.source = kFsHlsl;
        sd.fs.d3d11_target = "ps_4_0";
    }
    sd.vs.entry = "main";
    sd.vs.uniform_blocks[0].size = sizeof(float) * 16;
    sd.vs.uniform_blocks[0].uniforms[0].name = "mvp";
    sd.vs.uniform_blocks[0].uniforms[0].type = SG_UNIFORMTYPE_MAT4;
    sd.fs.entry = "main";
    sd.fs.images[0].used = true;
    sd.fs.images[0].image_type = SG_IMAGETYPE_2D;
    sd.fs.images[0].sample_type = SG_IMAGESAMPLETYPE_FLOAT;
    sd.fs.samplers[0].used = true;
    sd.fs.samplers[0].sampler_type = SG_SAMPLERTYPE_SAMPLE;
    sd.fs.image_sampler_pairs[0].used = true;
    sd.fs.image_sampler_pairs[0].image_slot = 0;
    sd.fs.image_sampler_pairs[0].sampler_slot = 0;
    sd.fs.image_sampler_pairs[0].glsl_name = "tex_smp";
    d.shader = sg_make_shader(&sd);

    sg_pipeline_desc pd{};
    pd.shader = d.shader;
    pd.layout.attrs[0].format = SG_VERTEXFORMAT_FLOAT2;   // pos
    pd.layout.attrs[1].format = SG_VERTEXFORMAT_FLOAT2;   // uv
    pd.layout.attrs[2].format = SG_VERTEXFORMAT_UBYTE4N;  // color
    pd.index_type = SG_INDEXTYPE_UINT32;
    pd.primitive_type = SG_PRIMITIVETYPE_TRIANGLES;
    pd.cull_mode = SG_CULLMODE_NONE;
    pd.colors[0].blend.enabled = true;
    pd.colors[0].blend.src_factor_rgb = SG_BLENDFACTOR_SRC_ALPHA;
    pd.colors[0].blend.dst_factor_rgb = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    pd.colors[0].blend.src_factor_alpha = SG_BLENDFACTOR_ONE;
    pd.colors[0].blend.dst_factor_alpha = SG_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    d.pip = sg_make_pipeline(&pd);

    d.ready = true;
}

void GpuSpriteRenderer::shutdown() {
    if (!impl_) { return; }
    Impl& d = *impl_;
    if (!d.ready) { return; }
    for (auto& kv : d.textures) { sg_destroy_image(kv.second); }
    d.textures.clear();
    sg_destroy_image(d.white);
    sg_destroy_sampler(d.sampler);
    sg_destroy_buffer(d.vbuf);
    sg_destroy_buffer(d.ibuf);
    sg_destroy_pipeline(d.pip);
    sg_destroy_shader(d.shader);
    d.ready = false;
}

auto GpuSpriteRenderer::ready() const noexcept -> bool {
    return impl_ && impl_->ready;
}

auto GpuSpriteRenderer::vertex_capacity() const noexcept -> int {
    return impl_ ? impl_->vcap : 0;
}

auto GpuSpriteRenderer::index_capacity() const noexcept -> int {
    return impl_ ? impl_->icap : 0;
}

void GpuSpriteRenderer::upload_texture(u32 texture_id, const Image& img) {
    if (texture_id == 0 || img.width() <= 0 || img.height() <= 0) { return; }
    Impl& d = *impl_;
    auto it = d.textures.find(texture_id);
    if (it != d.textures.end()) {
        sg_destroy_image(it->second);
        d.textures.erase(it);
    }
    sg_image_desc desc{};
    desc.width = img.width();
    desc.height = img.height();
    desc.pixel_format = SG_PIXELFORMAT_RGBA8;
    desc.data.subimage[0][0] = sg_range{img.pixels().data(),
                                        img.pixels().size() * sizeof(Rgba8)};
    d.textures[texture_id] = sg_make_image(&desc);
}

void GpuSpriteRenderer::begin_frame() {
    Impl& d = *impl_;
    d.vstage.clear();
    d.istage.clear();
    d.calls.clear();
}

void GpuSpriteRenderer::add(const Camera2D& cam, const std::vector<DrawGroup>& groups) {
    Impl& d = *impl_;
    if (!d.ready) { return; }
    const Mat4 mvp = cam.view_projection();
    for (const auto& g : groups) {
        if (g.vertices.empty() || g.indices.empty()) { continue; }
        const std::uint32_t voff = static_cast<std::uint32_t>(d.vstage.size());
        for (const auto& v : g.vertices) {
            d.vstage.push_back(GpuVertex{v.pos.x, v.pos.y, v.uv.x, v.uv.y,
                                         v.color.r, v.color.g, v.color.b, v.color.a});
        }
        const int ioff = static_cast<int>(d.istage.size());
        for (auto idx : g.indices) { d.istage.push_back(idx + voff); }

        sg_image tex = d.white;
        if (g.texture_id != 0) {
            auto it = d.textures.find(g.texture_id);
            if (it != d.textures.end()) { tex = it->second; }
        }
        d.calls.push_back(DrawCall{mvp, tex, ioff, static_cast<int>(g.indices.size())});
    }
}

void GpuSpriteRenderer::end_frame() {
    Impl& d = *impl_;
    if (!d.ready || d.vstage.empty()) { return; }

    // Grow the STREAM buffers to fit a large frame instead of silently dropping it.
    // sokol STREAM buffers are fixed-size and can't be partially updated, so an
    // over-capacity frame recreates them at the next power-of-two size and warns.
    const int vneed = static_cast<int>(d.vstage.size());
    const int ineed = static_cast<int>(d.istage.size());
    if (vneed > d.vcap) {
        const int newcap = grow_capacity(d.vcap, vneed);
        std::fprintf(stderr, "[okn-render] sprite vertex buffer grew %d -> %d verts "
                             "(frame staged %d)\n", d.vcap, newcap, vneed);
        d.vcap = newcap;
        sg_destroy_buffer(d.vbuf);
        sg_buffer_desc vbd{};
        vbd.size = sizeof(GpuVertex) * d.vcap;
        vbd.type = SG_BUFFERTYPE_VERTEXBUFFER;
        vbd.usage = SG_USAGE_STREAM;
        d.vbuf = sg_make_buffer(&vbd);
    }
    if (ineed > d.icap) {
        const int newcap = grow_capacity(d.icap, ineed);
        std::fprintf(stderr, "[okn-render] sprite index buffer grew %d -> %d indices "
                             "(frame staged %d)\n", d.icap, newcap, ineed);
        d.icap = newcap;
        sg_destroy_buffer(d.ibuf);
        sg_buffer_desc ibd{};
        ibd.size = sizeof(std::uint32_t) * d.icap;
        ibd.type = SG_BUFFERTYPE_INDEXBUFFER;
        ibd.usage = SG_USAGE_STREAM;
        d.ibuf = sg_make_buffer(&ibd);
    }

    const sg_range vr{d.vstage.data(), d.vstage.size() * sizeof(GpuVertex)};
    const sg_range ir{d.istage.data(), d.istage.size() * sizeof(std::uint32_t)};
    sg_update_buffer(d.vbuf, &vr);   // exactly once per frame
    sg_update_buffer(d.ibuf, &ir);

    sg_apply_pipeline(d.pip);
    for (const auto& c : d.calls) {
        const sg_range ur{c.mvp.data, sizeof(c.mvp.data)};
        sg_apply_uniforms(SG_SHADERSTAGE_VS, 0, &ur);   // per-call MVP (scene vs HUD)
        sg_bindings b{};
        b.vertex_buffers[0] = d.vbuf;
        b.index_buffer = d.ibuf;
        b.fs.images[0] = c.tex;
        b.fs.samplers[0] = d.sampler;
        sg_apply_bindings(&b);
        sg_draw(c.index_offset, c.count, 1);
    }
}

void GpuSpriteRenderer::draw(const Camera2D& cam, const std::vector<DrawGroup>& groups) {
    begin_frame();
    add(cam, groups);
    end_frame();
}

} // namespace okn::render::sprite2d
