#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
    class Texture;
    class D3D12Device;

    class SharedRenderResources
    {
    public:
        SharedRenderResources(D3D12Device& device);
        ~SharedRenderResources();

        Texture& GetWhiteTexture() const {return *m_whiteTexture;};
        Texture& GetBRDFLUT() const {return *m_brdfLUT;};

        static SharedRenderResources& Get();
    private:
        ScopePtr<Texture> m_whiteTexture;
        RefPtr<Texture> m_brdfLUT;
    };
}