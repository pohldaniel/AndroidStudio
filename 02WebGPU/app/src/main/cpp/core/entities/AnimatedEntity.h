#pragma once

#include <vector>
#include <WebGPU/WgpBuffer.h>

#include <animation/AnimationController.h>
#include <animation/AnimatedModel.h>
#include <scene/AnimationNode.h>
#include <octree/Batch.h>

#include "Entity.h"

class AnimatedEntity : public AnimationNode, public Entity {
public:
    static constexpr uint32_t MAX_JOINTS = 96u;
    static constexpr uint32_t MAX_ENTITIES = 256u;

    AnimatedEntity(const AnimatedModel& model);
    ~AnimatedEntity() override = default;

    void update(float dt) override;
    void fixedUpdate(float fdt) override {}

    AnimationController* getAnimationController() { return m_animationController; }

    static void InitSkinBuffer(WGPUDevice device);
    static void DestroySkinBuffer();
    static WgpBuffer& GetSkinBuffer();
    static uint32_t UploadVisibleSkinMatrices(WGPUQueue queue, const std::vector<Batch>& batches);

protected:
    AnimationController* m_animationController = nullptr;
    void OnAnimationUpdate(const float dt) override;

private:
    static WgpBuffer SkinBuffer;
    static std::vector<glm::mat4> SkinMatrices;
};