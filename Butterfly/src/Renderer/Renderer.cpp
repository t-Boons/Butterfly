#include "Renderer/Renderer.hpp"
#include "Core/Application.hpp"
#include "Core/Window.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/DebugRenderer.hpp"
#include "Renderer/ForwardRenderer.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/Graph/GraphTransientResourceCache.hpp"
#include "Renderer/ImGUIRenderer.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
	Renderer::Renderer()
	{
		m_imGUIRenderer = MakeScope<ImGUIRenderer>();
		m_debugRenderer = MakeScope<DebugRenderer>();
		m_forwardRenderer = MakeScope<ForwardRenderer>();

		for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
		{
			m_commandLists.Get(i) = D3D12Device::CreateCommandList();
			m_graphResources.Get(i) = MakeScope<GraphTransientResourceCache>();
		}
	}

	void Renderer::Render()
	{
		BF_PROFILE_FRAME("Renderer::Render");

		const uint64_t fenceValue = m_fenceValues.Get(m_frameIndex);

		D3D12Device::Get().GetQueue(QueueType::Direct).AwaitValue(fenceValue);

		ValidateOutputTexture();

		GraphTransientResourceCache& graphResources = *m_graphResources.Get(m_frameIndex);

		GraphBuilder builder(graphResources);

		UploadStagingBuffers(builder);

		m_forwardRenderer->Render(builder, m_frameIndex, fenceValue);
		
		m_imGUIRenderer->Render(builder, *m_outputTexture);

		CopyToBackBuffer(builder);

		const Graph *graph = builder.Compile();

		D3D12CommandList& commandList = *m_commandLists.Get(m_frameIndex);
		commandList.Reset();
		graph->Execute(commandList);
		commandList.Close();

		D3D12Device::Get().GetQueue(QueueType::Direct).Execute(commandList);
		m_fenceValues.Get(m_frameIndex) = D3D12Device::Get().GetQueue(QueueType::Direct).Signal();

		graphResources.ResetUsage();
		delete graph;

		Application::Get().GetGraphicsContext().Present();
		m_imGUIRenderer->UpdatePresentWindow();

		m_frameIndex = (m_frameIndex + 1) % NUM_RENDER_BUFFERS;
	}

	bool Renderer::ValidateOutputTexture()
	{
		const uint32_t width = Application::Get().GetWindow().GetWidth();
		const uint32_t height = Application::Get().GetWindow().GetHeight();

		if (!m_outputTexture || m_outputTexture->GetWidth() != width || m_outputTexture->GetHeight() != height)
		{
			TextureDesc desc;
			desc.Width = width;
			desc.Height = height;
			desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
			desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource;
			m_outputTexture = D3D12Device::CreateTexture(desc);

			Application::Get().GetGraphicsContext().ResizeBackBuffers(width, height);
		}
		return true;
	}

	void Renderer::UploadStagingBuffers(GraphBuilder& builder)
	{
		builder.AddPass("UploadStagingBuffers", [](D3D12CommandList& list)
		{
			D3D12Device::UploadStagingBuffers(list);
		});
	}

	void Renderer::CopyToBackBuffer(GraphBuilder& builder)
	{
		builder.AddPass("Copy to Back Buffer", [this](D3D12CommandList& list)
		{
			Application::Get().GetGraphicsContext().RecordCopyToBackBuffer(*m_outputTexture, list);
		});
	}

	Renderer::~Renderer()
	{
		D3D12Device::Get().GetQueue(QueueType::Direct).FlushQueue();
		m_forwardRenderer.reset();
		m_debugRenderer.reset();
		m_imGUIRenderer.reset();
	}
}
