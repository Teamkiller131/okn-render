#include <okn/render/rt/rt_blas_tlas.hpp>

#if defined(_WIN32)
#include <d3d12.h>
#endif

namespace okn::render {

RtBlas::RtBlas() = default;
RtBlas::~RtBlas() { shutdown(); }

void RtBlas::initialize(const BlasBuildConfig& config) {
    shutdown();
    config_ = config;
}

void RtBlas::add_geometry(const BlasGeometryDesc& geo) {
    geometries_.push_back(geo);
    built_ = false;
}

void RtBlas::build() {
    if (geometries_.empty()) return;
#if defined(_WIN32)
    if (blas_resource_) {
        blas_resource_->Release();
    }
    blas_resource_ = nullptr;
#endif
    built_ = true;
}

void RtBlas::update(const BlasGeometryDesc& /*geo*/) {
    if (!built_) return;
}

void RtBlas::shutdown() {
    geometries_.clear();
#if defined(_WIN32)
    if (blas_resource_) {
        blas_resource_->Release();
        blas_resource_ = nullptr;
    }
#endif
    built_ = false;
}

auto RtBlas::is_built() const noexcept -> bool { return built_; }
auto RtBlas::geometry_count() const noexcept -> okn::core::u32 { return static_cast<okn::core::u32>(geometries_.size()); }

#if defined(_WIN32)
auto RtBlas::d3d12_resource() const -> ID3D12Resource* { return blas_resource_; }
#endif

RtTlas::RtTlas() = default;
RtTlas::~RtTlas() { shutdown(); }

void RtTlas::initialize(const TlasBuildConfig& config) {
    shutdown();
    config_ = config;
}

void RtTlas::add_instance(const BlasInstance& instance) {
    instances_.push_back(instance);
    built_ = false;
}

void RtTlas::build() {
    if (instances_.empty()) return;
#if defined(_WIN32)
    if (tlas_resource_) {
        tlas_resource_->Release();
    }
    tlas_resource_ = nullptr;
#endif
    built_ = true;
}

void RtTlas::update(const BlasInstance& /*instance*/, okn::core::u32 /*index*/) {
    if (!built_) return;
}

void RtTlas::shutdown() {
    instances_.clear();
#if defined(_WIN32)
    if (tlas_resource_) {
        tlas_resource_->Release();
        tlas_resource_ = nullptr;
    }
#endif
    built_ = false;
}

auto RtTlas::is_built() const noexcept -> bool { return built_; }
auto RtTlas::instance_count() const noexcept -> okn::core::u32 { return static_cast<okn::core::u32>(instances_.size()); }

#if defined(_WIN32)
auto RtTlas::d3d12_resource() const -> ID3D12Resource* { return tlas_resource_; }
#endif

} // namespace okn::render
