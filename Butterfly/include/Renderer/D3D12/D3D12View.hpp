#pragma once
#include "Renderer/D3D12/D3D12Common.hpp"
#include "Renderer/D3D12/D3D12SubresourceRange.hpp"
	
namespace Butterfly
{
	class D3D12Device;
	class D3D12Resource;

	class D3D12View : public NonCopyable
	{
	public:
		D3D12_RESOURCE_STATES GetRequiredState() const { return m_requiredState; }
		bool RequiresTransition() const;
		D3D12SubresourceRange GetSubresourceRange() const { return m_subresourceRange; }
		D3D12Resource& GetResource() const { return m_resource; }
		uint32_t GetViewIndex() const { return m_viewIndex; }

	protected:
		D3D12View(D3D12Device& device, D3D12Resource& resource);
		
		D3D12Device& m_device;
		D3D12Resource& m_resource;
		D3D12_RESOURCE_STATES m_requiredState = D3D12_RESOURCE_STATE_COMMON;
		D3D12SubresourceRange m_subresourceRange;
		uint32_t m_viewIndex = INT_MAX;
	};

	class RenderTargetView : public D3D12View
	{
	public:
		RenderTargetView(D3D12Device& device, D3D12Resource& resource, const D3D12_RENDER_TARGET_VIEW_DESC& desc);
		~RenderTargetView();

		const D3D12_CPU_DESCRIPTOR_HANDLE& GetHandle() const { return m_handle; }

	private:
		D3D12_CPU_DESCRIPTOR_HANDLE m_handle;
		D3D12_RENDER_TARGET_VIEW_DESC m_desc;
	};

	class DepthStencilView : public D3D12View
	{
	public:
		DepthStencilView(D3D12Device& device, D3D12Resource& resource, const D3D12_DEPTH_STENCIL_VIEW_DESC& desc);
		~DepthStencilView();

		const D3D12_CPU_DESCRIPTOR_HANDLE& GetHandle() const { return m_handle; }

	private:
		D3D12_CPU_DESCRIPTOR_HANDLE m_handle;
		D3D12_DEPTH_STENCIL_VIEW_DESC m_desc;
	};

	class ShaderResourceView : public D3D12View
	{
	public:
		ShaderResourceView(D3D12Device& device, D3D12Resource& resource, const D3D12_SHADER_RESOURCE_VIEW_DESC& desc);
		~ShaderResourceView();

	private:
		D3D12_SHADER_RESOURCE_VIEW_DESC m_desc;
	};

	class UniformBufferView : public D3D12View
	{
	public:
		UniformBufferView(D3D12Device& device, D3D12Resource& resource, uint32_t sizeInBytes, uint32_t offset);
		~UniformBufferView();

		uint32_t GetOffset() const { return m_offset; }
		uint32_t GetNumBytes() const { return m_sizeInBytes; }

	private:
		D3D12_CPU_DESCRIPTOR_HANDLE m_handle;
		uint32_t m_sizeInBytes;
		uint32_t m_offset;
	};

	class UnorderedAccessView : public D3D12View
	{
	public:
		UnorderedAccessView(D3D12Device& device, D3D12Resource& resource, const D3D12_UNORDERED_ACCESS_VIEW_DESC& desc);
		~UnorderedAccessView();

	private:
		D3D12_CPU_DESCRIPTOR_HANDLE m_handle;
		D3D12_UNORDERED_ACCESS_VIEW_DESC m_desc;
	};
}
