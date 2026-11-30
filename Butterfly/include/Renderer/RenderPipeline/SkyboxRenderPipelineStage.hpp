#pragma once
#include "Renderer/D3D12Texture.hpp"
#include "Level/Registry/SkyboxComponent.hpp"
#include "Renderer/D3D12/D3D12GraphicsCommands.hpp"
#include "Renderer/D3D12/D3D12Shader.hpp"
#include "Renderer/RenderPipeline/RenderPipeline.hpp"
#include "Renderer/Renderer.hpp"


namespace Butterfly
{
	class Texture;

	struct EnviromentMap
	{
		RefPtr<Texture> Enviroment;
		RefPtr<Texture> Irradiance;
		RefPtr<Texture> Prefiltered;
	};

	struct SkyboxPassParams
	{
		Texture* SkyboxTexture;
		Texture* IrradianceTexture;
		Texture* PrefilterTexture;
	};


	class ViewportRenderEvent;
	class SkyboxRenderPipelineStage : public IRenderPipelineStage
	{
	public:
		virtual void OnRecordPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData) override;

		void Update(const SkyboxComponent* component);
	private:
		void LoadSkybox(const SkyboxComponent& component);
		void UnloadSkybox();
		bool IsSkyboxLoaded() const { return m_skyboxTexture != nullptr; }
		RefPtr<Texture> m_skyboxTexture;
		RefPtr<Texture> m_irradianceTexture;
		RefPtr<Texture> m_prefilterTexture;
		int m_skyboxVersion = -1;
	};
}
