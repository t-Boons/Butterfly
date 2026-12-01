#pragma once

#ifdef _DEBUG
#define BUTTERFLY_DEBUG
#endif

#ifdef NDEBUG
#define BUTTERFLY_RELEASE
#endif

#include <windows.h>
#include <memory>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <filesystem>
#include <fstream>
#include <vector>
#include <sstream>
#include <array>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <string>
#include <any>
#include <exception>
#include <numeric>
#include <condition_variable>
#include <thread>

#include "glm/glm.hpp"
#include "glm/gtx/quaternion.hpp"
#include "glm/gtx/matrix_decompose.hpp"
#include "entt/entt.hpp"
#include "yaml-cpp/yaml.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "imguizmo/imguizmo.h"

#include "Core/Log.hpp"
#include "Utils/Utils.hpp"
#include "Utils/Profiler.hpp"

// Supress warning macros
#define BF_WARNING_PUSH(x) __pragma(warning(push, x))
#define BF_WARNING_POP     __pragma(warning(pop))

#define BF_BIND_FUNC_PARAM(name) std::bind(name, this, std::placeholders::_1)
#define BF_BIND_FUNC(name) std::bind(name, this)

#define BF_CONCAT_IMPL(a, b) a##b
#define BF_CONCAT(a, b) BF_CONCAT_IMPL(a, b)

#define FREE(p)         \
    {if (p) {           \
        delete p;       \
        p = nullptr;    \
    }}

#define NUM_RENDER_BUFFERS 2
#define MAX_CASCADES 4
#define CUBEMAP_SLICES 6
#define MAX_LIGHTS 8
#define MAX_SHADOW_MAPS MAX_LIGHTS

namespace Butterfly
{
    template <typename T>
    using RefPtr = std::shared_ptr<T>;
    template <typename T>
    using ScopePtr = std::unique_ptr<T>;
    template <typename T>
    using WeakPtr = std::weak_ptr<T>;

    template <typename T, typename... Args>
    inline RefPtr<T> MakeRef(Args&&... args)
    {
        return std::make_shared<T>(std::forward<Args>(args)...);
    }

    template <typename T, typename... Args>
    inline ScopePtr<T> MakeScope(Args&&... args)
    {
        return std::make_unique<T>(std::forward<Args>(args)...);
    }

    template <typename T, typename... Args>
    inline WeakPtr<T> MakeWeak(Args&&... args)
    {
        return std::make_unique<T>(std::forward<Args>(args)...);
    }

    inline uint32_t Align256(uint32_t size)
    {
        return (size + 255) & ~255u;
    }

    template <typename T, typename... Args>
    inline RefPtr<T> StaticCastRef(Args&&... args)
    {
        return std::static_pointer_cast<T>(std::forward<Args>(args)...);
    }

    template <typename T, typename... Args>
    inline RefPtr<T> DynamicCastRef(Args&&... args)
    {
        return std::dynamic_pointer_cast<T>(std::forward<Args>(args)...);
    }

    template <typename T>
    class PerFrame
    {
    public:
        T& Get(uint32_t index)
        {
            BF_CORE_ASSERT(index < NUM_RENDER_BUFFERS, "Index out of bounds");
            return data[index];
        }

        const T& Get(uint32_t index) const
        {
            BF_CORE_ASSERT(index < NUM_RENDER_BUFFERS, "Index out of bounds");
            return data[index];
        }

    private:
        T data[NUM_RENDER_BUFFERS];
    };

    template<typename T, typename... Args>
    PerFrame<T> MakePerFrame(const Args&... args)
    {
        PerFrame<T> perFrame;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            perFrame.Get(i) = T(args...);
        }
        
        return perFrame;
    }
}