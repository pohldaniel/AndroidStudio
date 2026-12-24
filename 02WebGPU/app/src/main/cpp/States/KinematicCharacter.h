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
#include <entities/CharacterSkinned.h>

#include <core/Camera.h>
#include <core/MovingPlatform.h>
#include <core/SplinePlatform.h>
#include <core/Lift.h>


class KinematicCharacter : public State {
    enum CharacterType {
        BETA = 0,
        GIRL = 1
    };
public:

    KinematicCharacter(StateMachine& machine);
    ~KinematicCharacter() override;

    void fixedUpdate() override;
    void update() override;
    void render() override;
    void OnDraw(const WGPUCommandEncoder& commandEncoder, const WGPURenderPassDescriptor& renderPassDescriptor);
    void OnPostDraw();

    void OnButton(const Event::MouseButtonEvent& event) override;
    void OnCleanSate() override;
    void resize(int deltaW, int deltaH) override;

private:

    void createShapes();
    void createPhysics();
    void createScene();
    void switchCharacter(CharacterType type);

    bool m_overview = false;
    bool m_debugTree = false;

    float m_rotationSpeed = 0.1f;
    float m_prevFraction = 1.0f;
    float m_distance = 10.0f;

    Camera m_camera;
    Uniforms m_uniforms;

    AnimatedModel m_beta, m_girl;

    Shape m_baseShape, m_upperFloorShape, m_rampShape, m_ramp2Shape, m_ramp3Shape, m_liftShape, m_liftShapeExtend, m_liftExteriorShape, m_liftButtonShape, m_diskShape, m_cylinderShape;
    Shape m_swordShape, m_armorShape, m_dummyShape;

    btCollisionObject* m_kinematicLift;
    btCollisionObject* m_kinematicLiftTrigger;
    btCollisionObject* m_liftButtonTrigger;
    btCollisionObject* m_kinematicPlatform1;
    btCollisionObject* m_kinematicPlatform2;
    btCollisionObject* m_dummyTrigger;

    SceneNode* m_scene;
    Octree* m_octree;
    Frustum m_frustum;
    glm::mat4 m_view;
    std::vector<AnimatedEntity*> m_entities;

    WgpBuffer m_uniformBuffer, m_uniformBufferDummy, m_storageBuffer;
    WgpTexture m_wgpTextureBlue, m_wgpTextureWhite, m_wgpTextureProto, m_wgpTextureGirl;
    WGPUBindGroup m_bindGroup, m_bindGroupArmor, m_bindGroupBlue, m_bindGroupWhite, m_bindGroupShape, m_bindGroupProto, m_bindGroupSword, m_bindGroupDummy;
    WgpModel m_wgpModelBeta, m_wgpModelGirl, m_wgpModelAmor;
    std::vector<WgpModel> m_wgpModels;

    std::vector<glm::mat4> m_instances;
    MovingPlatform* m_movingPlatform;
    SplinePlatform* m_splinePlatform;
    SplinePath* m_splinePath;
    Lift* m_lift;

    CharacterType m_characterType = CharacterType::GIRL;
    Character* m_activeCharacter = nullptr;
};