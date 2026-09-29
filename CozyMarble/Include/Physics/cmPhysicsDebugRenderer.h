#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Renderer/DebugRendererSimple.h>

#include <Graphics/gceDebugDrawService.h>

#include <string_view>

namespace cm
{
    class PhysicsDebugRenderer : public JPH::DebugRendererSimple
    {
        public:
            PhysicsDebugRenderer(gce::DebugDrawService& debugDrawService) : m_DebugDrawService(debugDrawService)
            {
            }

            ~PhysicsDebugRenderer() override = default;

            void DrawLine(JPH::RVec3Arg inFrom, JPH::RVec3Arg inTo, JPH::ColorArg inColor) override
            {
                m_DebugDrawService.DrawLine(ConvertPosition(inFrom), ConvertPosition(inTo), 1.0f, ConvertColor(inColor));
            }

            void DrawTriangle(JPH::RVec3Arg inV1,
                              JPH::RVec3Arg inV2,
                              JPH::RVec3Arg inV3,
                              JPH::ColorArg inColor,
                              ECastShadow /*inCastShadow*/) override
            {
                m_DebugDrawService.BeginTriangles();

                m_DebugDrawService.Vertex(ConvertPosition(inV1), ConvertColor(inColor));
                m_DebugDrawService.Vertex(ConvertPosition(inV2), ConvertColor(inColor));
                m_DebugDrawService.Vertex(ConvertPosition(inV3), ConvertColor(inColor));

                m_DebugDrawService.End();
            }

            void DrawText3D(JPH::RVec3Arg /*inPosition*/,
                            const std::string_view& /*inString*/,
                            JPH::ColorArg /*inColor*/,
                            float /*inHeight*/) override
            {
                // Implement this in as soon as possible.
            }

        private:
            glm::dvec3 ConvertPosition(const JPH::RVec3Arg& inPosition)
            {
                return glm::dvec3(inPosition.GetX(), inPosition.GetY(), inPosition.GetZ());
            }

            glm::vec4 ConvertColor(const JPH::ColorArg& inColor)
            {
                return glm::vec4(inColor.r / 255.0f, inColor.g / 255.0f, inColor.b / 255.0f, inColor.a / 255.0f);
            }

            gce::DebugDrawService& m_DebugDrawService;
    };
}  // namespace cm