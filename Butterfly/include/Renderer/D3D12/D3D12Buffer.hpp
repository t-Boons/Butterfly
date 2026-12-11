#pragma once
#include "Renderer/D3D12/D3D12Common.hpp"

namespace Butterfly
{
	class D3D12Resource;

	class ShaderResourceView;
	class UniformBufferView;

	class D3D12Device;

	enum class HeapType
	{
		Default, Upload
	};

	struct StructuredBufferDesc
	{
		uint32_t NumElements = 0;
		uint32_t Stride = 0;
		void* Data = nullptr;
		HeapType HeapType = HeapType::Default;
		std::string DebugName = "StructuredBuffer";

		bool operator ==(const StructuredBufferDesc& other) const
		{
			return NumElements == other.NumElements &&
				   Stride == other.Stride &&
				   HeapType == other.HeapType &&
				   DebugName == other.DebugName;
		}
	};

	class StructuredBuffer : public NonCopyable
	{
	public:
		~StructuredBuffer();
	
		uint32_t GetNumBytes() const { return m_desc.NumElements * m_desc.Stride; }
		void Write(const void* src, uint32_t numBytes, uint32_t offset = 0);
		uint32_t GetNumElements() const { return m_desc.NumElements; }
		std::string GetDebugName() const;
		
		D3D12Resource& GetResource() const;
		ID3D12Resource2* GetHWResource() const;
		const ShaderResourceView& GetSRV() const;
		
	private:
		StructuredBuffer(D3D12Device& device, const StructuredBufferDesc& bufferDesc);
		void UploadData(const void* data);
		
		friend class D3D12Device;
		friend class GraphTransientResourceCache;
		D3D12Device& m_device;
		ScopePtr<D3D12Resource> m_resource;
		ScopePtr<ShaderResourceView> m_srv;
		StructuredBufferDesc m_desc;
	};

	struct TypedStructuredBufferDesc
	{
		uint32_t NumElements = 0;
		void* Data = nullptr;
		HeapType HeapType = HeapType::Default;
	};

	template <typename T>
	class TypedStructuredBuffer
	{
	public:
		TypedStructuredBuffer(const TypedStructuredBufferDesc& desc)
		{
			StructuredBufferDesc bufferDesc;
			bufferDesc.NumElements = desc.NumElements;
			bufferDesc.Stride = sizeof(T);
			bufferDesc.Data = desc.Data;
			bufferDesc.HeapType = desc.HeapType;
			bufferDesc.DebugName = "TypedStructuredBuffer::" + std::string(typeid(T).name());
			m_buffer = D3D12Device::CreateStructuredBuffer(bufferDesc);
		}

		const ShaderResourceView& GetSRV() const { return m_buffer->GetSRV(); }
		uint32_t GetNumElements() const { return m_buffer->GetNumElements(); }
		uint32_t GetNumWritten() const { return m_numWritten; }

		void Write()
		{
			if(Data.empty())
			{
				return;
			}

			if(Data.size() > m_buffer->GetNumElements())
			{
				BF_CORE_LOG_WARN("%s overflow: %s - Resizing to fit (%u to %u)", typeid(T).name(), m_buffer->GetDebugName().c_str(),
							static_cast<uint32_t>(Data.size()), m_buffer->GetNumElements());

				Data.resize(m_buffer->GetNumElements());
			}

			m_buffer->Write(Data.data(), static_cast<uint32_t>(Data.size() * sizeof(T)), 0);
			m_numWritten = static_cast<uint32_t>(Data.size());
		}

		void Clear()
		{
			Data.clear();
			m_numWritten = 0;
		}

		uint32_t Size() const
		{
			return static_cast<uint32_t>(Data.size());
		}

		std::vector<T> Data;
		
		private:
			uint32_t m_numWritten = 0;
			ScopePtr<StructuredBuffer> m_buffer;
	};

	class ConstantBuffer : public NonCopyable
	{
	public:
		~ConstantBuffer();

		const UniformBufferView &GetCBV() const;
		void Write(const void *src, uint32_t numBytes, uint32_t offset = 0);
		void Write(const std::vector<uint8_t> &data, uint32_t offset = 0);

	private:
		ConstantBuffer(D3D12Device &device, uint32_t numBytes, const std::string &resourceTag);
		friend class D3D12Device;

		D3D12Device& m_device;
		uint32_t m_numBytes;
		ScopePtr<D3D12Resource> m_resource;
		uint8_t *m_mappedData;
		ScopePtr<UniformBufferView> m_cbv;
	};

	template <typename T>
	class TypedConstantBuffer
	{
	public:
		TypedConstantBuffer()
		{
			m_buffer = D3D12Device::CreateConstantBuffer(sizeof(T), "TypedConstantBuffer::" + std::string(typeid(T).name()));
		}

		const UniformBufferView& GetCBV() const { return m_buffer->GetCBV(); }

		void Write()
		{
			m_buffer->Write(&Data, sizeof(T));
		}

		T Data{};

	private:
		ScopePtr<ConstantBuffer> m_buffer;
	};

	class IndexBuffer : private NonCopyable
	{
	public:
		~IndexBuffer();
	
	const uint32_t GetNumElements() const { return m_numElements; }
	const D3D12_INDEX_BUFFER_VIEW& GetIBV() const { return m_view; }
	
	private:
		IndexBuffer(D3D12Device& device, const void* src, uint32_t numElements, DXGI_FORMAT format, const std::string& resourceTag);

		friend class D3D12Device;
		uint32_t m_numElements;
		D3D12Device& m_device;
		D3D12Resource* m_resource = nullptr;
		D3D12_INDEX_BUFFER_VIEW m_view;
	};
}
