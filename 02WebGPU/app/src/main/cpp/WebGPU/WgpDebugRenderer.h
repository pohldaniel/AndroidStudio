#pragma once

#include <vector>
#include <type_traits>
#include <webgpu.h>

template <typename V>
using IsVec3Like = std::void_t<
        decltype(std::declval<V>().x),
        decltype(std::declval<V>().y),
        decltype(std::declval<V>().z)
>;

template <typename C>
using IsVec4Like = std::void_t<
        decltype(std::declval<C>().x),
        decltype(std::declval<C>().y),
        decltype(std::declval<C>().z),
        decltype(std::declval<C>().w)
>;

extern "C" {
    void wgpDebugRendererInit();
    void wgpDebugRendererShutDown();
    void wgpDebugRendererOnDraw(const WGPUCommandEncoder& commandEncoder, const WGPURenderPassDescriptor& renderPassDescriptor);
    void wgpDebugRendererAddLine(const std::array<float, 3>& from, const std::array<float, 3>& to, const std::array<float, 4>& color);
    void wgpDebugRendererAddTriangle(const std::array<float, 3>& a, const std::array<float, 3>& b, const std::array<float, 3>& c, const std::array<float, 4>& color);
    void wgpDebugRendererAddCube(const std::array<float, 3>& min, const std::array<float, 3>& max, const std::array<float, 4>& color);
    void wgpDebugRendererAddSphere(const std::array<float, 3>& center, float radius, const std::array<float, 4>& color);
    void wgpDebugRendererAddCylinder(const std::array<float, 3>& position, float radius, float height, const std::array<float, 4>& color);
}

template <typename V, typename = IsVec3Like<V>>
inline void wgpDebugRendererAddLine(const V& from, const V& to, const std::array<float, 4>& color) {
    wgpDebugRendererAddLine({from.x, from.y, from.z}, {to.x, to.y, to.z}, color);
}

template <typename V, typename C, typename = IsVec3Like<V>, typename = IsVec4Like<C>>
void wgpDebugRendererAddLine(const V& from, const V& to, const C& color) {
    wgpDebugRendererAddLine({from.x, from.y, from.z}, {to.x, to.y, to.z}, {color.x, color.y, color.z, color.w});
}

template <typename V, typename = IsVec3Like<V>>
void wgpDebugRendererAddTriangle(const V& a, const V& b, const V& c, const std::array<float, 4>& color) {
    wgpDebugRendererAddTriangle({a.x, a.y, a.z}, {b.x, b.y, b.z}, {c.x, c.y, c.z}, color);
}

template <typename V, typename C, typename = IsVec3Like<V>, typename = IsVec4Like<C>>
void wgpDebugRendererAddCube(const V& min, const V& max, const C& color) {
    wgpDebugRendererAddCube({min.x, min.y, min.z}, {max.x, max.y, max.z}, {color.x, color.y, color.z, color.w});
}

template <typename V, typename C, typename = IsVec3Like<V>, typename = IsVec4Like<C>>
void wgpDebugRendererAddSphere(const V& center, float radius, const C& color) {
    wgpDebugRendererAddSphere({center.x, center.y, center.z}, radius, {color.x, color.y, color.z, color.w});
}

template <typename V, typename C, typename = IsVec3Like<V>, typename = IsVec4Like<C>>
void wgpDebugRendererAddCylinder(const V& position, float radius, float height, const C& color) {
    wgpDebugRendererAddCylinder({position.x, position.y, position.z}, radius, height, {color.x, color.y, color.z, color.w});
}

class WgpDebugRenderer {

    struct DebugVertex {
        float x, y, z;
        float r, g, b, a;
    };

    uint64_t m_maxLineVertices = 1000000u;
    uint64_t m_maxTriangleVertices = 1000000u;

public:

    WgpDebugRenderer();
    virtual ~WgpDebugRenderer();

    void OnDraw(const WGPUCommandEncoder& commandEncoder, const WGPURenderPassDescriptor& renderPassDescriptor);
    void shutDown();

    void init();
    float(&getViewProjection())[16];
    bool isInitialized() const;

    
    void addLine(const std::array<float, 3>& from, const std::array<float, 3>& to, const std::array<float, 4>& color);
    void addTriangle(const std::array<float, 3>& a, const std::array<float, 3>& b, const std::array<float, 3>& c, const std::array<float, 4>& color);
    void addCube(const std::array<float, 3>& min, const std::array<float, 3>& max, const std::array<float, 4>& color);
    void addSphere(const std::array<float, 3>& center, float radius, const std::array<float, 4>& color);
    void addCylinder(const std::array<float, 3>& position, float radius, float height, const std::array<float, 4>& color);

private:

    void initPipelines();

    bool m_initialized;

    std::vector<DebugVertex> m_lineVertices;
    std::vector<DebugVertex> m_triangleVertices;

    WGPURenderPipeline m_linePipeline;
    WGPURenderPipeline m_trianglePipeline;
    WGPUBindGroup m_bindGroup;
    WGPUBuffer m_lineBuffer;
    WGPUBuffer m_triangleBuffer;
    WGPUBuffer m_uniformBuffer;
    float m_viewProjection[16];
};