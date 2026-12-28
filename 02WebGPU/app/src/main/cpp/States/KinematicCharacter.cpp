#include <glm/gtc/type_ptr.hpp>

#include <WebGPU/WgpContext.h>
#include <WebGPU/WgpRenderer.h>

#include <States/AnimationCulling.h>
#include <States/Collada.h>

#include "Globals.h"
#include "InputTouch.h"
#include "KinematicCharacter.h"
#include "BinaryIO.h"
#include "GamePad.h"

KinematicCharacter::KinematicCharacter(StateMachine& machine) : State(machine, States::KINEMATIC_CHARACTER){
    float aspect = static_cast<float>(wgpWidth) / static_cast<float>(wgpHeight);
    m_camera.perspective(glm::radians(45.0f), aspect, 0.1f, 1000.0f);
    m_camera.orthographic(-80.0f * aspect, 80.0f * aspect, -80.0f, 80.0f, 1000.0f, -1000.0f);
    m_camera.lookAt(glm::vec3(0.0f, 5.0f, -60.0f) + glm::vec3(0.0f, 0.0f, m_distance), glm::vec3(0.0f, 5.0f, -60.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    m_camera.setRotationSpeed(m_rotationSpeed);
    m_camera.setMovingSpeed(15.0f);
    m_camera.setDistance(m_distance);

    m_view = glm::lookAt(glm::vec3(0.0f, 80.0f, 0.0f), glm::vec3(0.0f, 80.0f - 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
    m_view = glm::rotate(m_view, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));

    AnimationManager::Get().getAnimation("beta_idle").loadAnimation("models/BetaLowpoly/Beta_Idle.ani", "beta_idle", false);
    AnimationManager::Get().getAnimation("beta_run").loadAnimation("models/BetaLowpoly/Beta_Run.ani", "beta_run", false);
    AnimationManager::Get().getAnimation("beta_jump_start").loadAnimation("models/BetaLowpoly/Beta_JumpStart.ani", "beta_jump_start", false);
    AnimationManager::Get().getAnimation("beta_jump_loop").loadAnimation("models/BetaLowpoly/Beta_JumpLoop.ani", "beta_jump_loop", false);

    AnimationManager::Get().getAnimation("girl_idle").loadAnimation("models/Girlbot/Girlbot_Idle.ani", "girl_idle", false);
    AnimationManager::Get().getAnimation("girl_run").loadAnimation("models/Girlbot/Girlbot_Run.ani", "girl_run", false);
    AnimationManager::Get().getAnimation("girl_jump_start").loadAnimation("models/Girlbot/Girlbot_JumpStart.ani", "girl_jump_start", false);
    AnimationManager::Get().getAnimation("girl_jump_loop").loadAnimation("models/Girlbot/Girlbot_JumpLoop.ani", "girl_jump_loop", false);
    AnimationManager::Get().getAnimation("girl_equiped_idle").loadAnimation("models/Girlbot/Girlbot_EquipIdleLY.ani", "girl_equiped_idle", false);
    AnimationManager::Get().getAnimation("girl_slash_1").loadAnimation("models/Girlbot/Girlbot_SlashCombo1.ani", "girl_slash_1", false);
    AnimationManager::Get().getAnimation("girl_slash_2").loadAnimation("models/Girlbot/Girlbot_SlashCombo2.ani", "girl_slash_2", false);
    AnimationManager::Get().getAnimation("girl_slash_3").loadAnimation("models/Girlbot/Girlbot_SlashCombo3.ani", "girl_slash_3", false);
    AnimationManager::Get().getAnimation("girl_sheath").loadAnimation("models/Girlbot/Girlbot_SheathLY.ani", "girl_sheath", false);
    AnimationManager::Get().getAnimation("girl_unsheath").loadAnimation("models/Girlbot/Girlbot_UnSheathLY.ani", "girl_unsheath", false);

    m_beta.loadModelUmd2("models/BetaLowpoly/Beta.mdl");
    m_girl.loadModelUmd2("models/Girlbot/Girlbot.mdl");

    std::vector<float> vertexBuffer;
    std::vector<unsigned int> indexBuffer;
    std::vector<std::vector<Utils::GeometryDesc>> geomDescs;
    std::vector<std::array<unsigned int, 4>> boneIds;
    std::vector<std::array<float, 4>> weights;
    std::vector<std::string> boneList;
    std::vector<BoneDescription> meshBones;
    BoundingBox box;

    Utils::MdlIO mdlConverter;
    mdlConverter.mdlToBuffer("models/Girlbot/Armor.mdl", 1.0f, vertexBuffer, indexBuffer, weights, boneIds, geomDescs, meshBones, box);
    m_armorShape.fromBuffer(vertexBuffer, indexBuffer, 8, weights, boneIds);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit(); weights.clear(); weights.shrink_to_fit(); boneIds.clear(); boneIds.shrink_to_fit();

    m_wgpTextureProto.loadFromFile("textures/ProtoWhite256.jpg");
    m_wgpTextureGirl.loadFromFile("models/Girlbot/Textures/maria_diffuse.png", true);

    m_wgpTextureBlue.createEmpty(1u, 1u, 1u, WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst, WGPUTextureFormat_RGBA8Unorm);
    m_wgpTextureBlue.fillLayer({ 0.371822f, 0.75123f, 0.9091f, 1.0f });

    m_wgpTextureWhite.createEmpty(1u, 1u, 1u, WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst, WGPUTextureFormat_RGBA8Unorm);
    m_wgpTextureWhite.fillLayer({ 1.0f, 1.0f, 1.0f, 1.0f });

    m_wgpModelBeta.create(m_beta);
    m_wgpModelGirl.create(m_girl);
    m_wgpModelAmor.create(m_armorShape);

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
    m_uniforms.color = {1.0f, 1.0f, 1.0f, 1.0f};
    wgpuQueueWriteBuffer(wgpContext.queue, m_uniformBuffer.getBuffer(), 0, &m_uniforms, sizeof(Uniforms));

    m_uniformBufferDummy.createBuffer(sizeof(Uniforms), WGPUBufferUsage_CopyDst | WGPUBufferUsage_Uniform);
    wgpuQueueWriteBuffer(wgpContext.queue, m_uniformBufferDummy.getBuffer(), 0, &m_uniforms, sizeof(Uniforms));

    m_storageBuffer.createBuffer(200u * sizeof(glm::mat4), WGPUBufferUsage_Storage | WGPUBufferUsage_CopyDst);
    AnimatedEntity::InitSkinBuffer(wgpContext.device);

    wgpContext.setClearColor({ 0.494f, 0.686f, 0.796f, 1.0f });
    wgpContext.OnDraw = std::bind(&KinematicCharacter::OnDraw, this, std::placeholders::_1, std::placeholders::_2);
    wgpContext.OnPostDraw = std::bind(&KinematicCharacter::OnPostDraw, this);

    WorkQueue::Init(8);
    m_octree = new Octree(m_camera, m_frustum, m_dt);

    createShapes();
    createPhysics();
    createScene();

    m_wgpModels.resize(12u);
    m_wgpModels[0].create(m_baseShape);
    m_wgpModels[1].create(m_upperFloorShape);
    m_wgpModels[2].create(m_rampShape);
    m_wgpModels[3].create(m_ramp2Shape);
    m_wgpModels[4].create(m_ramp3Shape);
    m_wgpModels[5].create(m_liftShape);
    m_wgpModels[6].create(m_liftExteriorShape);
    m_wgpModels[7].create(m_liftButtonShape);
    m_wgpModels[8].create(m_diskShape);
    m_wgpModels[9].create(m_cylinderShape);
    m_wgpModels[10].create(m_dummyShape);
    m_wgpModels[11].create(m_swordShape);

    switchCharacter(GIRL);
    m_activeCharacter->setPosition(glm::vec3(28.0f, 8.84f, -4.0f));

    wgpContext.addSahderModule("ANIMATION", "shader/kinematic_animation.wgsl");
    wgpContext.createRenderPipeline("ANIMATION", "RP_ANIMATION", VL_PTNWJ,
                                    { wgpContext.createBindGroupLayout()
                                              .addUniformBuffer(0u, WGPUShaderStage_Vertex, sizeof(Uniforms))
                                              .addStorageBuffer(1u, WGPUShaderStage_Vertex, 16 * sizeof(float), true)
                                              .build(),
                                      wgpContext.createBindGroupLayout()
                                              .addSampler(0u, WGPUShaderStage_Fragment)
                                              .addTexture2D(1u, WGPUShaderStage_Fragment)
                                              .build()
                                    }
    );

    m_bindGroup = wgpContext.createRenderBindGroup("RP_ANIMATION", 0u)
            .bindBuffer(0u, m_uniformBuffer.getBuffer(), sizeof(Uniforms))
            .bindBuffer(1u, AnimatedEntity::GetSkinBuffer().getBuffer(), wgpuBufferGetSize(AnimatedEntity::GetSkinBuffer().getBuffer()))
            .build();

    m_bindGroupArmor = wgpContext.createRenderBindGroup("RP_ANIMATION", 1u)
            .bindSampler(0u, wgpContext.getSampler(SS_LINEAR_REPEAT))
            .bindTextureView(1u, m_wgpTextureGirl.getTextureView())
            .build();

    m_bindGroupBlue = wgpContext.createRenderBindGroup("RP_ANIMATION", 1u)
            .bindSampler(0u, wgpContext.getSampler(SS_LINEAR_CLAMP))
            .bindTextureView(1u, m_wgpTextureBlue.getTextureView())
            .build();

    wgpContext.addSahderModule("SHAPE", "shader/kinematic_shape.wgsl");
    wgpContext.createRenderPipeline("SHAPE", "RP_SHAPE", VL_PTN,
                                    { wgpContext.createBindGroupLayout()
                                              .addUniformBuffer(0u, WGPUShaderStage_Vertex, sizeof(Uniforms))
                                              .addStorageBuffer(1u, WGPUShaderStage_Vertex, sizeof(glm::mat4), true)
                                              .build(),
                                      wgpContext.createBindGroupLayout()
                                              .addSampler(0u, WGPUShaderStage_Fragment)
                                              .addTexture2D(1u, WGPUShaderStage_Fragment)
                                              .build()
                                    }
    );

    m_bindGroupShape = wgpContext.createRenderBindGroup("RP_SHAPE", 0u)
            .bindBuffer(0u, m_uniformBuffer.getBuffer(), sizeof(Uniforms))
            .bindBuffer(1u, m_storageBuffer.getBuffer(), wgpuBufferGetSize(m_storageBuffer.getBuffer()))
            .build();

    m_bindGroupProto = wgpContext.createRenderBindGroup("RP_SHAPE", 1u)
            .bindSampler(0u, wgpContext.getSampler(SS_LINEAR_REPEAT))
            .bindTextureView(1u, m_wgpTextureProto.getTextureView())
            .build();

    m_bindGroupSword = wgpContext.createRenderBindGroup("RP_SHAPE", 1u)
            .bindSampler(0u, wgpContext.getSampler(SS_LINEAR_REPEAT))
            .bindTextureView(1u, m_wgpTextureGirl.getTextureView())
            .build();

    m_bindGroupWhite = wgpContext.createRenderBindGroup("RP_SHAPE", 1u)
            .bindSampler(0u, wgpContext.getSampler(SS_LINEAR_CLAMP))
            .bindTextureView(1u, m_wgpTextureWhite.getTextureView())
            .build();

    m_bindGroupDummy = wgpContext.createRenderBindGroup("RP_SHAPE", 0u)
            .bindBuffer(0u, m_uniformBufferDummy.getBuffer(), sizeof(Uniforms))
            .bindBuffer(1u, m_storageBuffer.getBuffer(), wgpuBufferGetSize(m_storageBuffer.getBuffer()))
            .build();
}

KinematicCharacter::~KinematicCharacter() {
    wgpuBindGroupRelease(m_bindGroup);
    m_bindGroup = nullptr;

    wgpuBindGroupRelease(m_bindGroupArmor);
    m_bindGroupArmor = nullptr;

    wgpuBindGroupRelease(m_bindGroupBlue);
    m_bindGroupBlue = nullptr;

    wgpuBindGroupRelease(m_bindGroupWhite);
    m_bindGroupWhite = nullptr;

    wgpuBindGroupRelease(m_bindGroupShape);
    m_bindGroupShape = nullptr;

    wgpuBindGroupRelease(m_bindGroupProto);
    m_bindGroupProto = nullptr;

    wgpuBindGroupRelease(m_bindGroupSword);
    m_bindGroupSword = nullptr;

    wgpuBindGroupRelease(m_bindGroupDummy);
    m_bindGroupDummy = nullptr;

    m_uniformBuffer.markForDelete();
    m_uniformBufferDummy.markForDelete();
    m_storageBuffer.markForDelete();

    m_wgpTextureProto.markForDelete();
    m_wgpTextureGirl.markForDelete();
    m_wgpTextureBlue.markForDelete();
    m_wgpTextureWhite.markForDelete();

    delete m_scene;
    delete m_octree;

    delete m_movingPlatform;
    delete m_splinePlatform;
    delete m_splinePath;
    delete m_lift;

    bltDeleteCollisionObjects();
}

void KinematicCharacter::OnCleanSate() {
    if (m_cleanState) {
        AnimationManager::Get().clear();
        WorkQueue::Shutdown();
        AnimatedEntity::DestroySkinBuffer();
        m_cleanState = false;
    }
}

void KinematicCharacter::fixedUpdate() {
    m_activeCharacter->processCollision();

    m_activeCharacter->fixedUpdate(m_fdt);
    m_movingPlatform->fixedUpdate(m_fdt);
    m_splinePlatform->fixedUpdate(m_fdt);
    m_lift->fixedUpdate(m_fdt);

    m_activeCharacter->handleCollision(m_kinematicPlatform1);
    m_activeCharacter->handleCollision(m_kinematicPlatform2);
    m_activeCharacter->handleCollision(m_kinematicLiftTrigger);

    m_activeCharacter->handleCollisionButton(m_liftButtonTrigger);
    m_activeCharacter->handleCollisionWeapon(m_dummyTrigger);
    m_activeCharacter->beginCollision();
    m_activeCharacter->endCollision();

    m_activeCharacter->fixedPostUpdate(m_fdt);
    bltStepSimulation(m_fdt);
}

void KinematicCharacter::update() {
    IGamePad* gamePad = AndroidGamepad::GetPlayer();
    CharacterInput input;
    float dx = 0.0f;
    float dy = 0.0f;

    if (gamePad) {
        float leftX = gamePad->getLeftStickX();
        float leftY = gamePad->getLeftStickY();
        float rightX = gamePad->getRightStickX();
        float rightY = -gamePad->getRightStickY();

        input.moveDir = glm::vec3(rightX, 0.0f, rightY);
        input.jumpPressed = gamePad->buttonDown(GAMEPAD_A);

        input.equipPressed = gamePad->buttonPressed(GAMEPAD_Y);
        input.attackPressed = gamePad->buttonPressed(GAMEPAD_X);

        const float STICK_ROTATION_SPEED = 7.5f;
        dx = -leftX * STICK_ROTATION_SPEED ;
        dy = leftY * STICK_ROTATION_SPEED;
    }

    m_activeCharacter->setInput(input);

    glm::vec3 pos = m_activeCharacter->getWorldPosition();
    m_camera.setTarget(pos);

    if (dx != 0.0f || dy != 0.0f) {
        if (dx != 0.0f || dy != 0.0f) {
            m_camera.rotate(dx, dy, pos);
            m_activeCharacter->rotate(0.0f, dx * m_rotationSpeed, 0.0f);
        }
    }

    btVector3 postion = m_activeCharacter->getBtPosition();
    btVector3 cameraPosition = BltContext::VectorFrom(m_camera.getPosition());

    float fraction = bltContext.sweepSphere(postion, cameraPosition, 0.2f, BltContext::CollisionTypes::CAMERA, BltContext::CollisionTypes::FLOOR);
    if (m_prevFraction < fraction) {
        m_prevFraction += 0.85f * m_dt;
        if (m_prevFraction > fraction) m_prevFraction = fraction;
    } else {
        m_prevFraction = fraction;
    }

    cameraPosition.setInterpolate3(postion, cameraPosition, m_prevFraction);
    m_camera.setPosition({ cameraPosition[0], cameraPosition[1],cameraPosition[2] });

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
    m_uniforms.color = {1.0f, 1.0f, 1.0f, 1.0f};
    wgpuQueueWriteBuffer(wgpContext.queue, m_uniformBuffer.getBuffer(), 0u, &m_uniforms, sizeof(Uniforms));

    const glm::vec4& color = static_cast<CharacterSkinned*>(m_activeCharacter)->getDummyColor();
    m_uniforms.color = {color[0], color[1], color[2], color[3]} ;
    wgpuQueueWriteBuffer(wgpContext.queue, m_uniformBufferDummy.getBuffer(), 0u, &m_uniforms, sizeof(Uniforms));

    for (Entity* entity : m_entities) {
        entity->update(m_dt);
    }

    m_frustum.updateVertices(m_camera.getPerspectiveMatrix(), m_camera.getViewMatrix());
    m_frustum.updatePlane(m_camera.getPerspectiveMatrix(), m_camera.getViewMatrix());
    m_frustum.m_frustumSATData.calculate(m_frustum);

    m_octree->updateOctree();
}

void KinematicCharacter::render() {
    wgpDraw();
}

void KinematicCharacter::OnDraw(const WGPUCommandEncoder& commandEncoder, const WGPURenderPassDescriptor& renderPassDescriptor) {
    const auto& batches = m_octree->getOpaqueBatches().m_batches;
    uint32_t visibleCharacters = AnimatedEntity::UploadVisibleSkinMatrices(wgpContext.queue, batches);
    m_instances.clear();
    for (const Batch& batch : batches) {
        if (batch.sortKey > 0) {
            m_instances.push_back(batch.octreeNode->getWorldTransformation());
        }
    }

    if (!m_instances.empty()) {
        wgpuQueueWriteBuffer(wgpContext.queue, m_storageBuffer.getBuffer(), 0u, m_instances.data(), m_instances.size() * sizeof(glm::mat4));
    }

    WGPURenderPassEncoder renderPassEncoder = wgpuCommandEncoderBeginRenderPass(commandEncoder, &renderPassDescriptor);
    if (visibleCharacters > 0) {
        wgpuRenderPassEncoderSetPipeline(renderPassEncoder, wgpContext.renderPipelines.at("RP_ANIMATION"));
        wgpuRenderPassEncoderSetBindGroup(renderPassEncoder, 0u, m_bindGroup, 0u, nullptr);
        wgpuRenderPassEncoderSetBindGroup(renderPassEncoder, 1u, m_bindGroupBlue, 0u, nullptr);
        if(m_characterType == BETA)
            m_wgpModelBeta.drawRaw(renderPassEncoder, visibleCharacters, 0u);
        else {
            m_wgpModelGirl.drawRaw(renderPassEncoder, visibleCharacters, 0u);

            wgpuRenderPassEncoderSetBindGroup(renderPassEncoder, 1u, m_bindGroupArmor, 0u, nullptr);
            m_wgpModelAmor.drawRaw(renderPassEncoder, visibleCharacters, 0u);
        }
    }

    if (!m_instances.empty()) {
        wgpuRenderPassEncoderSetPipeline(renderPassEncoder, wgpContext.renderPipelines.at("RP_SHAPE"));


        uint32_t firstInstance = 0;
        size_t batchIdx = visibleCharacters;
        while (batchIdx < batches.size()) {
            int currentModelIdx = batches[batchIdx].sortKey;
            uint32_t instanceCount = 1;
            while (batchIdx + instanceCount < batches.size() &&
                   batches[batchIdx + instanceCount].sortKey == currentModelIdx) {
                ++instanceCount;
            }
            WGPUBindGroup texGroup1 = (currentModelIdx - 1 == 10) ? m_bindGroupDummy : m_bindGroupShape;
            wgpuRenderPassEncoderSetBindGroup(renderPassEncoder, 0u, texGroup1, 0u, nullptr);

            WGPUBindGroup texGroup2 = (currentModelIdx - 1 == 11) ? m_bindGroupSword : (currentModelIdx - 1 == 10) ? m_bindGroupWhite : m_bindGroupProto;
            wgpuRenderPassEncoderSetBindGroup(renderPassEncoder, 1u, texGroup2, 0u, nullptr);
            m_wgpModels[currentModelIdx - 1].drawRaw(renderPassEncoder, instanceCount, firstInstance);
            firstInstance += instanceCount;
            batchIdx += instanceCount;
        }
    }

    wgpuRenderPassEncoderEnd(renderPassEncoder);
    wgpuRenderPassEncoderRelease(renderPassEncoder);

    if (m_debugTree) {
        m_octree->OnDebug(OCTREE_DEBUG_NODES | OCTREE_DEBUG_OCTANTS);
    }

    if (m_overview)
        m_frustum.OnRender({ 1.0f, 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f, 0.25f });
}

void KinematicCharacter::OnPostDraw() {

}

void KinematicCharacter::resize(int deltaW, int deltaH) {
    float aspect = static_cast<float>(wgpWidth) / static_cast<float>(wgpHeight);
    m_camera.perspective(glm::radians(45.0f), aspect, 0.1f, 1000.0f);
    m_camera.orthographic(-80.0f * aspect, 80.0f * aspect, -80.0f, 80.0f, 1000.0f, -1000.0f);
}

void KinematicCharacter::OnButton(const Event::MouseButtonEvent& event) {
    wgpCleanState();
    m_isRunning = false;

    if(event.button == Event::MouseButtonEvent::BUTTON_LEFT){
        m_machine.addStateAtBottom(new AnimationCulling(m_machine));
    }

    if(event.button == Event::MouseButtonEvent::BUTTON_RIGHT){
        m_cleanState = true;
        m_machine.addStateAtBottom(new Collada(m_machine));
    }
}

void KinematicCharacter::createShapes() {
    Utils::MdlIO mdlConverter;
    std::vector<float> vertexBuffer;
    std::vector<unsigned int> indexBuffer;

    mdlConverter.mdlToBuffer("models/mdls/base.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_baseShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/upperFloor.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_upperFloorShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/ramp.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_rampShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/ramp2.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_ramp2Shape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/ramp3.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_ramp3Shape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/Lift.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_liftShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/Lift.mdl", { 0.01f, 0.03f, 0.01f }, vertexBuffer, indexBuffer);
    m_liftShapeExtend.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/liftExterior.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_liftExteriorShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/disk.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_diskShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/Cylinder.mdl", { 6.0f, 0.7f, 6.0f }, vertexBuffer, indexBuffer);
    m_cylinderShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/LiftButton.mdl", 0.01f, vertexBuffer, indexBuffer);
    m_liftButtonShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/Girlbot/Sword.mdl", 100.0f, vertexBuffer, indexBuffer);
    m_swordShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();

    mdlConverter.mdlToBuffer("models/mdls/Dummy.mdl", 1.2f, vertexBuffer, indexBuffer);
    m_dummyShape.fromBuffer(vertexBuffer, indexBuffer, 8);
    vertexBuffer.clear(); vertexBuffer.shrink_to_fit(); indexBuffer.clear(); indexBuffer.shrink_to_fit();
}

void KinematicCharacter::createPhysics() {

    bltContext.addStaticObject(BltContext::BtTransform(btVector3(0.0f, -0.05f, 0.0f)),
                               new btConvexHullShape(
                                       reinterpret_cast<const btScalar*>(m_baseShape.getVertexBuffer().data()),
                                       static_cast<int>(m_baseShape.getVertexBuffer().size() / m_baseShape.getStride()),
                                       static_cast<int>(m_baseShape.getStride() * sizeof(float))
                               ),
                               BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);

    bltContext.addStaticObject(BltContext::BtTransform(btVector3(30.16f, 6.98797f, 10.0099f)), bltContext.createCollisionShape(&m_upperFloorShape, btVector3(1.0f, 1.0f, 1.0f)), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);

    bltContext.addStaticObject(BltContext::BtTransform(btVector3(13.5771f, 6.23965f, 10.9272f)), bltContext.createCollisionShape(&m_rampShape, btVector3(1.0f, 1.0f, 1.0f)), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);

    bltContext.addStaticObject(BltContext::BtTransform(btVector3(-22.8933f, 2.63165f, -23.6786f)),
                               new btConvexHullShape(
                                       reinterpret_cast<const btScalar*>(m_ramp2Shape.getVertexBuffer().data()),
                                       static_cast<int>(m_ramp2Shape.getVertexBuffer().size() / m_ramp2Shape.getStride()),
                                       static_cast<int>(m_ramp2Shape.getStride() * sizeof(float))
                               ),
                               BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);

    bltContext.addStaticObject(BltContext::BtTransform(btVector3(-15.2665f, 1.9782f, -43.135f)),
                               new btConvexHullShape(
                                       reinterpret_cast<const btScalar*>(m_ramp3Shape.getVertexBuffer().data()),
                                       static_cast<int>(m_ramp3Shape.getVertexBuffer().size() / m_ramp3Shape.getStride()),
                                       static_cast<int>(m_ramp3Shape.getStride() * sizeof(float))
                               ),
                               BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);

    bltContext.addStaticObject(BltContext::BtTransform(btVector3(35.6211f, 7.66765f, 10.4388f)), bltContext.createCollisionShape(&m_liftExteriorShape, btVector3(1.0f, 1.0f, 1.0f)), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);

    m_kinematicLift = bltContext.addKinematicObject(BltContext::BtTransform(btVector3(35.5938f, 0.350185f, 10.4836f)), bltContext.createCollisionShape(&m_liftShape, btVector3(1.0f, 1.0f, 1.0f)), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);
    m_kinematicLiftTrigger = bltContext.addKinematicTrigger(BltContext::BtTransform(btVector3(35.5938f, 0.350185f, 10.4836f)), bltContext.createCollisionShape(&m_liftShape, btVector3(1.0f, 3.0f, 1.0f)), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER);
    m_liftButtonTrigger = bltContext.addKinematicTrigger(BltContext::BtTransform(btVector3(35.5938f, 0.412104f, 10.4836f)), new btCylinderShape(btVector3(50.0f, 50.0f, 40.0f) * 0.01f), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER);
    m_dummyTrigger = bltContext.addStaticObject(BltContext::BtTransform(btVector3(0.0f, 1.5f, 0.0f)), new btCapsuleShape(0.3f, 1.2f), BltContext::CollisionTypes::FLOOR | BltContext::CollisionTypes::DUMMY, BltContext::CollisionTypes::SWORD | BltContext::CollisionTypes::CHARACTER);

    m_kinematicPlatform1 = bltContext.addKinematicObject(BltContext::BtTransform(btVector3(26.1357f, 7.00645f, -34.7563f)), bltContext.createCollisionShape(&m_diskShape, btVector3(1.0f, 1.0f, 1.0f)), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);
    m_kinematicPlatform2 = bltContext.addKinematicObject(BltContext::BtTransform(btVector3(-0.294956f, 3.46579f, 28.3161f)), bltContext.createCollisionShape(&m_cylinderShape, btVector3(1.0f, 1.0f, 1.0f)), BltContext::CollisionTypes::FLOOR, BltContext::CollisionTypes::CHARACTER | BltContext::CollisionTypes::RAY | BltContext::CollisionTypes::CAMERA);
}

void KinematicCharacter::createScene() {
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

    ShapeNode* shapeNode;
    shapeNode = m_scene->addChild<ShapeNode>(m_baseShape);
    shapeNode->setSortKey(1);
    shapeNode->setPosition(0.0f, 0.0f, 0.0f);
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_upperFloorShape);
    shapeNode->setSortKey(2);
    shapeNode->setPosition(30.16f, 6.98797f, 10.0099f);
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_rampShape);
    shapeNode->setSortKey(3);
    shapeNode->setPosition(13.5771f, 6.23965f, 10.9272f);
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_ramp2Shape);
    shapeNode->setSortKey(4);
    shapeNode->setPosition(-22.8933f, 2.63165f, -23.6786f);
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_ramp3Shape);
    shapeNode->setSortKey(5);
    shapeNode->setPosition(-15.2665f, 1.9782f, -43.135f);
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_liftShape);
    shapeNode->setSortKey(6);
    shapeNode->setPosition(35.5938f, 0.350185f, 10.4836f);
    shapeNode->setName("lift");
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_liftExteriorShape);
    shapeNode->setSortKey(7);
    shapeNode->setPosition(35.6211f, 7.66765f, 10.4388f);
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_liftButtonShape);
    shapeNode->setSortKey(8);
    shapeNode->setPosition(glm::vec3(35.5938f, 0.350185f, 10.4836f) + glm::vec3(0.0f, 0.0619186f, 0.0f));
    shapeNode->setName("button");
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->findChild<ShapeNode>("lift");
    m_lift = new Lift();
    m_lift->initialize(shapeNode, m_kinematicLift, shapeNode->getWorldPosition() + glm::vec3(0, 6.8f, 0), m_scene->findChild<ShapeNode>("button"), m_liftButtonTrigger, m_kinematicLiftTrigger);
    m_kinematicLift->setUserPointer(shapeNode);
    m_kinematicLiftTrigger->setUserPointer(shapeNode);
    m_liftButtonTrigger->setUserPointer(m_lift);

    shapeNode = m_scene->addChild<ShapeNode>(m_diskShape);
    shapeNode->setSortKey(9);
    shapeNode->setPosition(26.1357f, 7.00645f, -34.7563f);
    shapeNode->setName("disk");
    shapeNode->OnOctreeSet(m_octree);

    m_movingPlatform = new MovingPlatform();
    m_movingPlatform->initialize(shapeNode, m_kinematicPlatform1, shapeNode->getWorldPosition() + glm::vec3(0.0f, 0.0f, 20.0f));
    m_kinematicPlatform1->setUserPointer(m_scene->findChild<ShapeNode>("disk"));

    shapeNode = m_scene->addChild<ShapeNode>(m_cylinderShape);
    shapeNode->setSortKey(10);
    shapeNode->setPosition(-0.294956f, 3.46579f, 28.3161f);
    shapeNode->setName("cylinder");
    shapeNode->OnOctreeSet(m_octree);

    shapeNode = m_scene->addChild<ShapeNode>(m_dummyShape);
    shapeNode->setSortKey(11);
    shapeNode->setPosition(0.0f, 0.5f, 0.0f);
    shapeNode->setName("dummy");
    shapeNode->OnOctreeSet(m_octree);

    SceneNode* sceneNode;
    m_splinePath = new SplinePath();
    glm::vec3 offset = glm::vec3(4.14317f, 0.5f, 35.1134f);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-1.85441f, 7.34028f, 7.73154f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 0);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(12.3533f, 7.34028f, -1.41246f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 1);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(6.71511f, 7.34028f, -7.44203f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 2);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-7.30396f, 7.34028f, -7.44203f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 3);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-22.6731f, 7.34028f, -11.7417f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 4);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-31.6409f, 7.34028f, -21.8727f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 5);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-35.8832f, 4.98511f, -47.866f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 6);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-45.9073f, 5.92764f, -52.7658f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 7);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-50.1447f, 6.74262f, -41.1805f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 8);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-50.1447f, 7.34028f, -21.4852f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 9);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-48.1308f, 7.34028f, 1.13441f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 10);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-23.4324f, 7.34028f, 11.1794f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 11);

    sceneNode = m_scene->addChild<SceneNode>();
    sceneNode->setPosition(glm::vec3(-1.85441f, 7.34028f, 7.73154f) + offset);
    m_splinePath->AddControlPoint(sceneNode, 12);

    m_splinePath->SetControlledNode(m_scene->findChild<ShapeNode>("cylinder"));
    m_splinePath->SetInterpolationMode(CATMULL_ROM_FULL_CURVE);
    m_splinePath->SetSpeed(6.0f);

    m_splinePlatform = new SplinePlatform();
    m_splinePlatform->initialize(m_splinePath, m_kinematicPlatform2);
    m_kinematicPlatform2->setUserPointer(m_scene->findChild<ShapeNode>("cylinder"));
}

void KinematicCharacter::switchCharacter(CharacterType type) {
    glm::vec3 spawnPos = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::quat spawnRot = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

    if (m_activeCharacter) {
        spawnPos = m_activeCharacter->getWorldPosition();
        spawnRot = m_activeCharacter->getOrientation();
        m_activeCharacter->OnOctreeSet(nullptr);
        m_scene->eraseChild(m_activeCharacter);
        m_activeCharacter = nullptr;
    }

    if (type == CharacterType::BETA) {
        m_activeCharacter = m_scene->addChild<Character>(m_beta, m_lift, m_camera);
        m_activeCharacter->setSortKey(0);
    }else {
        m_activeCharacter = m_scene->addChild<CharacterSkinned>(m_girl, m_swordShape, m_lift, m_camera);
        m_activeCharacter->setSortKey(-1);
    }

    m_activeCharacter->setPosition(spawnPos);
    m_activeCharacter->setOrientation(spawnRot);
    m_activeCharacter->OnOctreeSet(m_octree);
    m_characterType = type;
}