#include <glm/gtc/type_ptr.hpp>

#include <WebGPU/WgpContext.h>
#include <WebGPU/WgpRenderer.h>
#include <WebGPU/WgpDebugRenderer.h>

#include <States/PristineGrid.h>
#include <States/KinematicCharacter.h>

#include "Globals.h"
#include "InputTouch.h"
#include "AnimationCulling.h"

AnimationCulling::AnimationCulling(StateMachine& machine) : State(machine, States::ANIMATION_CULLING){
    float aspect = static_cast<float>(wgpWidth) / static_cast<float>(wgpHeight);
    m_camera.perspective(glm::radians(45.0f), aspect, 0.1f, 1000.0f);
    m_camera.orthographic(-80.0f * aspect, 80.0f * aspect, -80.0f, 80.0f, -1000.0f, 1000.0f);

    m_view = glm::lookAt(glm::vec3(0.0f, 80.0f, 0.0f), glm::vec3(0.0f, 80.0f - 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    m_view = glm::rotate(m_view, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    m_camera.lookAt(glm::vec3(0.0f, 10.0f, 25.0f), glm::vec3(0.0f, 2.0f, 0.0f) + glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    m_camera.setMovingSpeed(5.0f);
    m_camera.setRotationSpeed(0.1f);

    AnimationManager::Get().getAnimation("idle").loadAnimation("models/BetaLowpoly/Beta_Idle.ani", "idle", false);
    AnimationManager::Get().getAnimation("run").loadAnimation("models/BetaLowpoly/Beta_Run.ani", "run", false);
    m_model.loadModelUmd2("models/BetaLowpoly/Beta.mdl");
    m_wgpModel.create(m_model);

    m_uniformBuffer.createBuffer(sizeof(Uniforms), WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform);
    m_uniforms.projection = m_camera.getOrthographicMatrix();
    m_uniforms.view = m_camera.getViewMatrix();
    m_uniforms.env = m_camera.getRotationMatrix();
    m_uniforms.model = glm::mat4(1.0f);
    m_uniforms.normal = Camera::GetNormalMatrix(m_camera.getViewMatrix() * m_uniforms.model);
    m_uniforms.color = { 1.0f, 0.0f, 0.0f, 1.0f };
    m_uniforms.camPosition = m_camera.getPosition();
    m_uniforms.lightVP = glm::mat4(1.0f);
    m_uniforms.shadow = Camera::BIAS *  m_uniforms.lightVP;
    m_uniforms.lightPosition = glm::vec3(50.0f, 100.0f, -100.0f);
    wgpuQueueWriteBuffer(wgpContext.queue, m_uniformBuffer.getBuffer(), 0, &m_uniforms, sizeof(Uniforms));

    wgpContext.setClearColor({ 0.494f, 0.686f, 0.796f, 1.0f });
    wgpContext.OnDraw = std::bind(&AnimationCulling::OnDraw, this, std::placeholders::_1, std::placeholders::_2);
    wgpContext.OnPostDraw = std::bind(&AnimationCulling::OnPostDraw, this);

    WorkQueue::Init(8);
    m_octree = new Octree(m_camera, m_frustum, m_dt);

    AnimatedEntity::InitSkinBuffer(wgpContext.device);

    m_scene = new SceneNode();
    m_scene->setOnChildAdded([this](Node* newNode) {
        if (auto* entity = dynamic_cast<AnimatedEntity*>(newNode)) {
            m_entities.push_back(entity);
        }
    });

    m_scene->setOnChildRemoved([this](Node* removedNode) {
        auto it = std::find(m_entities.begin(), m_entities.end(), removedNode);
        if (it != m_entities.end()) {
            std::iter_swap(it, m_entities.end() - 1);
            m_entities.pop_back();
        }
    });

    AnimatedEntity* entity;

    for (int x = -5; x < 5; x++) {
        for (int z = -5; z < 5; z++) {
            entity = m_scene->addChild<AnimatedEntity>(m_model);
            entity->setSortKey(0);
            entity->setPosition(2.0f * x, 0.0f, 2.0f * z);
            entity->OnOctreeSet(m_octree);
        }
    }

    wgpContext.addSahderModule("ANIMATION", "shader/animation_new.wgsl");
    wgpContext.createRenderPipeline("ANIMATION", "RP_ANIMATION", VL_PTNWJ,
                                    { wgpContext.createBindGroupLayout()
                                              .addUniformBuffer(0u, WGPUShaderStage_Vertex, sizeof(Uniforms))
                                              .addStorageBuffer(1u, WGPUShaderStage_Vertex, sizeof(glm::mat4), true)
                                              .build()
                                    }, 1u);

    m_bindGroup = wgpContext.createRenderBindGroup("RP_ANIMATION")
            .bindBuffer(0u, m_uniformBuffer.getBuffer(), sizeof(Uniforms))
            .bindBuffer(1u, AnimatedEntity::GetSkinBuffer().getBuffer(), wgpuBufferGetSize(AnimatedEntity::GetSkinBuffer().getBuffer()))
            .build();

    WgpDebugRenderer::Get().init();
}

AnimationCulling::~AnimationCulling() {
    m_uniformBuffer.markForDelete();
    delete m_scene;
    delete m_octree;
}

void AnimationCulling::OnCleanSate() {
    if (m_cleanState) {
        AnimationManager::Get().clear();
        WgpDebugRenderer::Get().shutDown();
        WorkQueue::Shutdown();
        AnimatedEntity::DestroySkinBuffer();
        m_cleanState = false;
    }
}

void AnimationCulling::fixedUpdate() {

}

void AnimationCulling::update() {
    bool playerMove = false;
    if(touchStates[0].touchActive){
        for (AnimatedEntity* entity : m_entities) {
            entity->getAnimationController()->fadeAndPlay("run", 0.25f);
        }
        playerMove |= true;
    }

    m_uniforms.projection = m_overview ? m_camera.getOrthographicMatrix() : m_camera.getPerspectiveMatrix();
    m_uniforms.view = m_overview ? m_view : m_camera.getViewMatrix();
    m_uniforms.env = m_camera.getRotationMatrix();
    m_uniforms.model = glm::mat4(1.0f);
    m_uniforms.normal = Camera::GetNormalMatrix(m_camera.getViewMatrix() * m_uniforms.model);
    m_uniforms.color = { 1.0f, 0.0f, 0.0f, 1.0f };
    m_uniforms.camPosition = m_camera.getPosition();
    m_uniforms.lightVP = glm::mat4(1.0f);
    m_uniforms.shadow = Camera::BIAS *  m_uniforms.lightVP;
    m_uniforms.lightPosition = glm::vec3(50.0f, 100.0f, -100.0f);
    wgpuQueueWriteBuffer(wgpContext.queue, m_uniformBuffer.getBuffer(), 0u, &m_uniforms, sizeof(Uniforms));

    if (!playerMove) {
        for (AnimatedEntity* entity : m_entities) {
            entity->getAnimationController()->fadeAndPlay("idle", 0.2f, 0.25f);
        }
    }

    for (Entity* entity : m_entities) {
        entity->update(m_dt);
    }

    m_frustum.updateVertices(m_camera.getPerspectiveMatrix(), m_camera.getViewMatrix());
    m_frustum.updatePlane(m_camera.getPerspectiveMatrix(), m_camera.getViewMatrix());
    m_frustum.m_frustumSATData.calculate(m_frustum);

    m_octree->updateOctree();
}

void AnimationCulling::render() {
    wgpDraw();
}

void AnimationCulling::OnDraw(const WGPUCommandEncoder& commandEncoder, const WGPURenderPassDescriptor& renderPassDescriptor) {
    {
        const auto& batches = m_octree->getOpaqueBatches().m_batches;
        uint32_t visibleCharacters = AnimatedEntity::UploadVisibleSkinMatrices(wgpContext.queue, batches);
        WGPURenderPassEncoder renderPassEncoder = wgpuCommandEncoderBeginRenderPass(commandEncoder, &renderPassDescriptor);

        if (visibleCharacters > 0) {
            wgpuRenderPassEncoderSetPipeline(renderPassEncoder, wgpContext.renderPipelines.at("RP_ANIMATION"));
            wgpuRenderPassEncoderSetBindGroup(renderPassEncoder, 0u, m_bindGroup, 0u, nullptr);
            m_wgpModel.drawRaw(renderPassEncoder, visibleCharacters, 0u);
        }

        wgpuRenderPassEncoderEnd(renderPassEncoder);
        wgpuRenderPassEncoderRelease(renderPassEncoder);
    }

    if (m_debugTree) {
        m_octree->OnDebug(OCTREE_DEBUG_NODES | OCTREE_DEBUG_OCTANTS);
    }

    if (m_overview)
        m_frustum.OnRender({ 1.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 0.25f });


    glm::mat4 viewProjection = m_overview ? m_camera.getOrthographicMatrix() * m_view : m_camera.getPerspectiveMatrix() * m_camera.getViewMatrix();
    const float* src = glm::value_ptr(viewProjection);
    std::copy(src, src + 16, WgpDebugRenderer::Get().getViewProjection());

    WgpDebugRenderer::Get().OnDraw(commandEncoder, renderPassDescriptor);
}

void AnimationCulling::OnPostDraw() {

}

void AnimationCulling::resize(int deltaW, int deltaH) {
    float aspect = static_cast<float>(wgpWidth) / static_cast<float>(wgpHeight);
    m_camera.perspective(glm::radians(45.0f), aspect, 0.1f, 1000.0f);
    m_camera.orthographic(-80.0f * aspect, 80.0f * aspect, -80.0f, 80.0f, -1000.0f, 1000.0f);
}

void AnimationCulling::OnButton(const Event::MouseButtonEvent& event) {
    wgpCleanState();
    m_isRunning = false;

    if(event.button == Event::MouseButtonEvent::BUTTON_LEFT){
        m_cleanState = true;
        m_machine.addStateAtBottom(new PristineGrid(m_machine));
    }

    if(event.button == Event::MouseButtonEvent::BUTTON_RIGHT){
        m_machine.addStateAtBottom(new KinematicCharacter(m_machine));
    }
}