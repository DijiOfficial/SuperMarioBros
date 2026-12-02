#pragma once
#include "Engine/Components/Render.h"

namespace superMarioBros
{
    class CustomBackgroundRenderer final : public diji::Render
    {
    public:
        explicit CustomBackgroundRenderer(diji::GameObject* ownerPtr, diji::Transform* playerTransform) : Render(ownerPtr), m_PlayerTransformPtr{ playerTransform } {}
        ~CustomBackgroundRenderer() noexcept override = default;
        
        CustomBackgroundRenderer(const CustomBackgroundRenderer& other) = delete;
        CustomBackgroundRenderer(CustomBackgroundRenderer&& other) = delete;
        CustomBackgroundRenderer& operator=(const CustomBackgroundRenderer& other) = delete;
        CustomBackgroundRenderer& operator=(CustomBackgroundRenderer&& other) = delete;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}
        
        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}
        
        void RenderFrame() const override;
        void SetBackgroundTexture(const std::string& filename);
        void SetFollowTransform(diji::Transform* followTransform) { m_PlayerTransformPtr = followTransform; }
        void SetVerticalOffset(const float verticalOffset) { m_VerticalOffset = verticalOffset; }

    private:
        const diji::GameObject* m_OwnerPtr = nullptr;
        diji::TextureComp* m_TextureCompPtr = nullptr;
        diji::Transform* m_PlayerTransformPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::TextureHandle m_TextureHandle;

        float m_Width = 0.0f;
        float m_WidthCenter = 0.0f;
        float m_VerticalOffset = 0.0f;
    };
}
