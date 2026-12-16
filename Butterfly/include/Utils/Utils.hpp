#pragma once
#include <numeric>
#include <filesystem>
#include <random>
#include <algorithm>
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"

#define HASH(str) HashString(str)

namespace Butterfly
{
	namespace
	{
		inline uint32_t MaxMips(uint32_t width, uint32_t height)
		{
			return 1 + static_cast<uint32_t>(std::floor(std::log2(std::max(width, height))));
		}

		inline std::wstring StringToWString(const std::string& str)
		{
			return std::filesystem::path(str).wstring();
		}

		inline uint32_t Align256(uint32_t size)
		{
			return (size + 255) & ~255u;
		}

		inline uint64_t RandomUint64()
		{
			static std::random_device rd;
			static std::mt19937_64 generator(rd());

			return generator();
		}

		inline uint32_t RandomUint32()
		{
			static std::random_device rd;
			static std::mt19937 generator(rd());

			return generator();
		}

		template<typename Type>
		inline bool IsArrayPtrValid(uint32_t numElements, Type* ptr)
		{
			for (uint32_t i = 0; i < numElements; ++i)
			{
				if (ptr[i] == nullptr)
				{
					return false;
				}
			}

			return true;
		}

		inline std::string IterateDuplicateName(const std::string& name)
		{
			const size_t pos = name.find_last_of(' ');

			if (pos != std::string::npos)
			{
				std::string suffix = name.substr(pos + 1);

				if (!suffix.empty() && std::all_of(suffix.begin(), suffix.end(), ::isdigit))
				{
					int number = std::stoi(suffix);
					return name.substr(0, pos) + " " + std::to_string(number + 1);
				}
			}

			return name + " 1";
		}

		template<typename T>
		inline bool HasFlag(T value, T flag)
		{
			return (value & flag) == flag;
		}

		// Function is taken from this stackoverflow question about variadic templates for hash combining:
		// https://stackoverflow.com/questions/2590677/how-do-i-combine-hash-values-in-c0x
		template <typename...> struct Hasher;

		template<typename T>
		struct Hasher<T>
			: public std::hash<T>
		{
			using std::hash<T>::hash;
		};


		template <typename T, typename... Rest>
		struct Hasher<T, Rest...>
		{
			inline std::size_t operator()(const T& v, const Rest&... rest) {
				std::size_t seed = Hasher<Rest...>{}(rest...);
				seed ^= Hasher<T>{}(v)+0x9e3779b9 + (seed << 6) + (seed >> 2);
				return seed;
			}
		};

		constexpr Hasher<uint64_t> g_hasher;
		constexpr Hasher<uint32_t> g_i32hasher;

		inline uint64_t Hash(uint64_t val)
		{
			return g_hasher(val);
		}

		inline void SumHash(uint64_t& in, uint64_t val)
		{
    		in ^= g_hasher(val) + 0x9e3779b97f4a7c15ull + (in << 6) + (in >> 2);
		}

		consteval uint32_t HashString(std::string_view str)
		{
			uint32_t hash = 2166136261u;

			for (char c : str)
			{
				hash = (hash ^ static_cast<uint8_t>(c)) * 16777619u;
			}

			return hash;
		}

		inline glm::mat4 GetCubemapProjectionMatrix(float nearPlane = 0.1f, float farPlane = 100.0f)
		{
			return glm::perspective(glm::radians(90.0f), 1.0f, nearPlane, farPlane);
		}

		inline glm::mat4 GetInverseCubemapProjectionMatrix(float nearPlane = 0.1f, float farPlane = 100.0f)
		{
			return glm::inverse(glm::perspective(glm::radians(90.0f), 1.0f, nearPlane, farPlane));
		}

		inline void GetCubemapViewMatrices(const glm::vec3 &position, std::array<glm::mat4, 6> &outMatrices, float nearPlane = 0.1f, float farPlane = 100.0f)
		{
			const glm::vec3 &p = position;
            outMatrices[0] = glm::lookAt(p, p + glm::vec3(1, 0, 0), glm::vec3(0, 1, 0));
            outMatrices[1] = glm::lookAt(p, p + glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0));
            outMatrices[2] = glm::lookAt(p, p + glm::vec3(0, 1, 0), glm::vec3(0, 0, -1));
            outMatrices[3] = glm::lookAt(p, p + glm::vec3(0, -1, 0), glm::vec3(0, 0, 1));
            outMatrices[4] = glm::lookAt(p, p + glm::vec3(0, 0, 1), glm::vec3(0, 1, 0));
            outMatrices[5] = glm::lookAt(p, p + glm::vec3(0, 0, -1), glm::vec3(0, 1, 0));
		}

		inline void GetInverseCubemapViewMatrices(const glm::vec3 &position, std::array<glm::mat4, 6> &outInverseProjections, float nearPlane = 0.1f, float farPlane = 100.0f)
		{
			std::array<glm::mat4, 6> viewMatrices;
			GetCubemapViewMatrices(position, viewMatrices, nearPlane, farPlane);
			for (int i = 0; i < 6; i++)
			{
				outInverseProjections[i] = glm::inverse(viewMatrices[i]);
			}
		}
	}

	class NonCopyableNonMoveable
	{
	protected:
		NonCopyableNonMoveable() = default;
		~NonCopyableNonMoveable() = default;

		NonCopyableNonMoveable(const NonCopyableNonMoveable&) = delete;
		NonCopyableNonMoveable& operator=(const NonCopyableNonMoveable&) = delete;

		NonCopyableNonMoveable(NonCopyableNonMoveable&&) = delete;
		NonCopyableNonMoveable& operator=(NonCopyableNonMoveable&&) = delete;
	};

	class NonMoveable
	{
	protected:
		NonMoveable() = default;
		~NonMoveable() = default;

		NonMoveable(const NonMoveable&) = default;
		NonMoveable& operator=(const NonMoveable&) = default;

		NonMoveable(NonMoveable&&) = delete;
		NonMoveable& operator=(NonMoveable&&) = delete;
	};

	class NonCopyable
	{
	protected:
		NonCopyable() = default;
		~NonCopyable() = default;

		NonCopyable(const NonCopyable&) = delete;
		NonCopyable& operator=(const NonCopyable&) = delete;

		NonCopyable(NonCopyable&&) noexcept = default;
		NonCopyable& operator=(NonCopyable&&) noexcept = default;
	};
}