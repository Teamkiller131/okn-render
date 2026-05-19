#include <okn/render/renderer.hpp>
namespace okn::render {
Renderer::Renderer()=default;Renderer::~Renderer()=default;
auto Renderer::initialize(void*hwnd,u32 w,u32 h)->bool{(void)hwnd;width_=w;height_=h;return device_.initialize(true);}
void Renderer::shutdown(){}
void Renderer::render(float dt){(void)dt;}
auto Renderer::get_device()->D3D12Device*{return &device_;}
}