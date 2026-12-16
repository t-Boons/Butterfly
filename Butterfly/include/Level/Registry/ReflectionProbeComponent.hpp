#pragma once
#include "Level/Entity.hpp"
#include <cstdint>

namespace Butterfly
{

	enum class ReflectionProbeType : uint32_t
	{
		Baked,
		Realtime
	};

	enum class ReflectionProbeResolution : uint32_t
	{
		Resolution16,
		Resolution32,
		Resolution64,
		Resolution128,
		Resolution256,
		Resolution512,
		Resolution1024
	};

	class ReflectionProbeComponent
	{
	public:
		explicit ReflectionProbeComponent(Entity) {}

		ReflectionProbeType GetType() const { return static_cast<ReflectionProbeType>(m_type); }
		void SetType(ReflectionProbeType type) { SetTypeAsUInt(static_cast<uint32_t>(type)); }

		ReflectionProbeResolution GetResolution() const { return static_cast<ReflectionProbeResolution>(m_resolution); }
		void SetResolution(ReflectionProbeResolution resolution) { SetResolutionAsUInt(static_cast<uint32_t>(resolution)); }

		uint32_t GetResolutionInPixels() const
		{
			switch (m_resolution)
			{
				case static_cast<uint32_t>(ReflectionProbeResolution::Resolution16): return 16;
				case static_cast<uint32_t>(ReflectionProbeResolution::Resolution32): return 32;
				case static_cast<uint32_t>(ReflectionProbeResolution::Resolution64): return 64;
				case static_cast<uint32_t>(ReflectionProbeResolution::Resolution128): return 128;
				case static_cast<uint32_t>(ReflectionProbeResolution::Resolution256): return 256;
				case static_cast<uint32_t>(ReflectionProbeResolution::Resolution512): return 512;
				case static_cast<uint32_t>(ReflectionProbeResolution::Resolution1024): return 1024;
				default: return 512;
			}
		}

	private:
		friend class ComponentRegistry;

		const uint32_t& GetTypeAsUInt() const { return m_type; }
		void SetTypeAsUInt(const uint32_t& type) { m_type = type; }

		const uint32_t& GetResolutionAsUInt() const { return m_resolution; }
		void SetResolutionAsUInt(const uint32_t& resolution) { m_resolution = resolution; }

		uint32_t m_type = static_cast<uint32_t>(ReflectionProbeType::Baked);
		uint32_t m_resolution = static_cast<uint32_t>(ReflectionProbeResolution::Resolution512);
	};
}
