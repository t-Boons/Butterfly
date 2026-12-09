#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
    class ReflectionProbe
    {
    public:
        ReflectionProbe()
        {
            TextureDesc desc;
            desc.Width = 512;
            desc.Height = 512;
            desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
            desc.Usage = TextureUsage::Cubemap;
            ColorCubemap = D3D12Device::CreateTexture(desc);
        }

        void GetCubemapViewProjectionMatrices(const glm::vec3 &position, std::array<glm::mat4, 6> &outProjections)
        {
            const glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 100.0f);

            const glm::vec3 &p = position;
            outProjections[0].LightViewProjections[0] = projection * glm::lookAt(p, p + glm::vec3(1, 0, 0), glm::vec3(0, 1, 0));
            outProjections[1].LightViewProjections[1] = projection * glm::lookAt(p, p + glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0));
            outProjections[2].LightViewProjections[2] = projection * glm::lookAt(p, p + glm::vec3(0, 1, 0), glm::vec3(0, 0, -1));
            outProjections[3].LightViewProjections[3] = projection * glm::lookAt(p, p + glm::vec3(0, -1, 0), glm::vec3(0, 0, 1));
            outProjections[4].LightViewProjections[4] = projection * glm::lookAt(p, p + glm::vec3(0, 0, 1), glm::vec3(0, 1, 0));
            outProjections[5].LightViewProjections[5] = projection * glm::lookAt(p, p + glm::vec3(0, 0, -1), glm::vec3(0, 1, 0));
        }


        ScopePtr<Texture> ColorCubemap;
        ScopePtr<Texture> DepthCubemap;
        ScopePtr<Texture> IrradianceCubemap;
        ScopePtr<Texture> PrefilteredCubemap;
    };
}