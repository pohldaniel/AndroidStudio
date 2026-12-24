#pragma once

#include <webgpu.h>

#include <WebGPU/WgpData.h>
#include <WebGPU/WgpBuffer.h>
#include <WebGPU/WgpModel.h>

#include <States/StateMachine.h>
#include <Shape/Shape.h>

#include <octree/Octree.h>
#include <animation/AnimatedModel.h>
#include <scene/AnimationNode.h>
#include <entities/AnimatedEntity.h>

#include <core/Camera.h>

class AnimationCulling : public State {

public:

    AnimationCulling(StateMachine& machine);
    ~AnimationCulling() override;

    void fixedUpdate() override;
    void update() override;
    void render() override;
    void OnDraw(const WGPUCommandEncoder& commandEncoder, const WGPURenderPassDescriptor& renderPassDescriptor);
    void OnPostDraw();

    void OnButton(const Event::MouseButtonEvent& event) override;
    void OnCleanSate() override;
    void resize(int deltaW, int deltaH) override;

private:

    bool m_initUi = true;
    bool m_drawUi = true;
    bool m_overview = false;
    bool m_debugTree = true;
    bool m_useCulling = true;

    Camera m_camera;
    Uniforms m_uniforms;

    AnimatedModel m_model;

    SceneNode* m_scene;
    Octree* m_octree;
    Frustum m_frustum;
    glm::mat4 m_view;
    std::vector<AnimatedEntity*> m_entities;

    WgpBuffer m_uniformBuffer;
    WGPUBindGroup m_bindGroup;
    WgpModel m_wgpModel;
};