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

class WgpDebugRenderer {

    struct DebugVertex {
        float x, y, z;
        float r, g, b, a;
    };

    uint64_t m_maxLineVertices = 1000000u;
    uint64_t m_maxTriangleVertices = 1000000u;

public:

    WgpDebugRenderer();
    ~WgpDebugRenderer();

    void OnDraw(const WGPUCommandEncoder& commandEncoder, const WGPURenderPassDescriptor& renderPassDescriptor);
    void shutDown();

    void init();
    float(&getViewProjection())[16];

    void OnBoundingBox(const std::array<float, 3>& min, const std::array<float, 3>& max, const std::array<float, 4>& color);
    void addLine(const std::array<float, 3>& from, const std::array<float, 3>& to, const std::array<float, 4>& color);
    void addTriangle(const std::array<float, 3>& a, const std::array<float, 3>& b, const std::array<float, 3>& c, const std::array<float, 4>& color);

    template <typename V, typename = IsVec3Like<V>>
    void addLine(const V& from, const V& to, const std::array<float, 4>& color) {
        addLine({from.x, from.y, from.z}, {to.x, to.y, to.z}, color);
    }

    template <typename V, typename C, typename = IsVec3Like<V>, typename = IsVec4Like<C>>
    void addLine(const V& from, const V& to, const C& color) {
        addLine({from.x, from.y, from.z}, {to.x, to.y, to.z}, {color.x, color.y, color.z, color.w});
    }

    template <typename V, typename = IsVec3Like<V>>
    void addTriangle(const V& a, const V& b, const V& c, const std::array<float, 4>& color) {
        addTriangle({a.x, a.y, a.z}, {b.x, b.y, b.z}, {c.x, c.y, c.z}, color);
    }

    template <typename V, typename C, typename = IsVec3Like<V>, typename = IsVec4Like<C>>
    void OnBoundingBox(const V& min, const V& max, const C& color) {
        OnBoundingBox({min.x, min.y, min.z}, {max.x, max.y, max.z}, {color.x, color.y, color.z, color.w});
    }

    static WgpDebugRenderer& Get();

private:

    void initPipelines();
    
    std::vector<DebugVertex> m_lineVertices;
    std::vector<DebugVertex> m_triangleVertices;

    WGPURenderPipeline m_linePipeline = nullptr;
    WGPURenderPipeline m_trianglePipeline = nullptr;
    WGPUBindGroup m_bindGroup = nullptr;
    WGPUBuffer m_lineBuffer = nullptr;
    WGPUBuffer m_triangleBuffer = nullptr;
    WGPUBuffer m_unifromBuffer = nullptr;
    float m_viewProjection[16];

    static WgpDebugRenderer Instance;
};