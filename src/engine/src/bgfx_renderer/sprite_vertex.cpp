// sprite_vertex.cpp -- the sprite batch's vertex layouts, and a vertex buffer that grows. See sprite_vertex.h.
#include "sprite_vertex.h"

namespace toms::next {

bgfx::VertexLayout& f_SpriteLayout() {
    static bgfx::VertexLayout l_oLayout;
    static bool l_bReady = false;
    if (!l_bReady) {
        l_oLayout.begin()
            .add(bgfx::Attrib::Position,  2, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,    4, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord1, 1, bgfx::AttribType::Float)
            .end();
        l_bReady = true;
    }
    return l_oLayout;
}

bgfx::VertexLayout& f_CsInLayout() {
    static bgfx::VertexLayout l_oLayout;
    static bool l_bReady = false;
    if (!l_bReady) {
        l_oLayout.begin().add(bgfx::Attrib::TexCoord0, 4, bgfx::AttribType::Float).end();   // one vec4 element
        l_bReady = true;
    }
    return l_oLayout;
}

bgfx::VertexLayout& f_CsOutLayout() {
    static bgfx::VertexLayout l_oLayout;
    static bool l_bReady = false;
    if (!l_bReady) {
        l_oLayout.begin()
            .add(bgfx::Attrib::TexCoord2, 4, bgfx::AttribType::Float)   // x, y, u, v
            .add(bgfx::Attrib::Color1,    4, bgfx::AttribType::Float)   // tint
            .add(bgfx::Attrib::TexCoord3, 4, bgfx::AttribType::Float)   // solid, 0, 0, 0
            .end();
        l_bReady = true;
    }
    return l_oLayout;
}

bgfx::VertexLayout& f_InstanceLayout() {
    static bgfx::VertexLayout l_oLayout;
    static bool l_bReady = false;
    if (!l_bReady) {
        l_oLayout.begin()
            .add(bgfx::Attrib::TexCoord4, 4, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord5, 4, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord6, 4, bgfx::AttribType::Float)
            .add(bgfx::Attrib::TexCoord7, 4, bgfx::AttribType::Float)
            .end();
        l_bReady = true;
    }
    return l_oLayout;
}

bgfx::VertexLayout& f_UnitQuadLayout() {
    static bgfx::VertexLayout l_oLayout;
    static bool l_bReady = false;
    if (!l_bReady) {
        l_oLayout.begin().add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float).end();
        l_bReady = true;
    }
    return l_oLayout;
}

bool f_EnsureBuffer(uint16_t& l_u16Handle, uint32_t& l_uCapacity, uint32_t l_uNeed, const bgfx::VertexLayout& l_oLayout, uint16_t l_u16Flags) {
    constexpr uint16_t l_u16Invalid = UINT16_MAX;
    if (l_uNeed <= l_uCapacity && l_u16Handle != l_u16Invalid) return true;
    uint32_t l_uCap = 1024;
    while (l_uCap < l_uNeed) l_uCap *= 2;
    if (l_u16Handle != l_u16Invalid) bgfx::destroy(bgfx::DynamicVertexBufferHandle{l_u16Handle});
    l_u16Handle = bgfx::createDynamicVertexBuffer(l_uCap, l_oLayout, l_u16Flags).idx;
    l_uCapacity = l_u16Handle == l_u16Invalid ? 0 : l_uCap;
    return l_u16Handle != l_u16Invalid;
}

}  // namespace toms::next
