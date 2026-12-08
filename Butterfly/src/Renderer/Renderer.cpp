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

		GraphTransientResourceCache& graphResources = *m_graphResources.Get(m_frameIndex);

		GraphBuilder builder(graphResources);

		UploadStagingBuffers(builder);

		m_forwardRenderer->Render(builder, m_frameIndex, fenceValue);
		
		ValidateOutputTexture();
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

	void Renderer::ValidateOutputTexture()
	{
		if (!m_outputTexture || m_outputTexture->Width() != Application::Get().GetWindow().Width() || m_outputTexture->Height() != Application::Get().GetWindow().Height())
		{
			TextureDesc desc;
			desc.Width = Application::Get().GetWindow().Width();
			desc.Height = Application::Get().GetWindow().Height();
			desc.Format = DXGI_FORMAT_R10G10B10A2_UNORM;
			desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource;
			m_outputTexture = D3D12Device::CreateTexture(desc);
		}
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
