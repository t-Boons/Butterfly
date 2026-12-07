//-------------------------------------------------------------------------------------
// DirectXTex.h
//
// DirectX Texture Library
//
// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.
//
// https://go.microsoft.com/fwlink/?LinkId=248926
//-------------------------------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>


#include <Windows.h>
#include <dxgiformat.h>
#include <DirectXMath.h>

#define DIRECTX_TEX_VERSION 211

#if defined(_WIN32) && defined(DIRECTX_TEX_EXPORT)
#ifdef __GNUC__
#define DIRECTX_TEX_API __attribute__((dllexport))
#else
#define DIRECTX_TEX_API __declspec(dllexport)
#endif
#elif defined(_WIN32) && defined(DIRECTX_TEX_IMPORT)
#ifdef __GNUC__
#define DIRECTX_TEX_API __attribute__((dllimport))
#else
#define DIRECTX_TEX_API __declspec(dllimport)
#endif
#else
#define DIRECTX_TEX_API
#endif

namespace DirectX
{

    //---------------------------------------------------------------------------------
    // DXGI Format Utilities
    DIRECTX_TEX_API constexpr bool __cdecl IsValid(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsCompressed(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsPacked(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsVideo(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsPlanar(_In_ DXGI_FORMAT fmt, _In_ bool isd3d12 = false) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsPalettized(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsDepthStencil(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsSRGB(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsBGR(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API bool __cdecl           IsTypeless(_In_ DXGI_FORMAT fmt, _In_ bool partialTypeless = true) noexcept;

    DIRECTX_TEX_API bool __cdecl HasAlpha(_In_ DXGI_FORMAT fmt) noexcept;

    DIRECTX_TEX_API size_t __cdecl BitsPerPixel(_In_ DXGI_FORMAT fmt) noexcept;

    DIRECTX_TEX_API size_t __cdecl BitsPerColor(_In_ DXGI_FORMAT fmt) noexcept;

    DIRECTX_TEX_API size_t __cdecl BytesPerBlock(_In_ DXGI_FORMAT fmt) noexcept;

    enum FORMAT_TYPE : uint32_t
    {
        FORMAT_TYPE_TYPELESS,
        FORMAT_TYPE_FLOAT,
        FORMAT_TYPE_UNORM,
        FORMAT_TYPE_SNORM,
        FORMAT_TYPE_UINT,
        FORMAT_TYPE_SINT,
    };

    DIRECTX_TEX_API FORMAT_TYPE __cdecl FormatDataType(_In_ DXGI_FORMAT fmt) noexcept;

    enum CP_FLAGS : uint32_t
    {
        CP_FLAGS_NONE = 0,
        // Normal operation

        CP_FLAGS_LEGACY_DWORD = 0x1,
        // Assume pitch is DWORD aligned instead of BYTE aligned

        CP_FLAGS_PARAGRAPH = 0x2,
        // Assume pitch is 16-byte aligned instead of BYTE aligned

        CP_FLAGS_YMM = 0x4,
        // Assume pitch is 32-byte aligned instead of BYTE aligned

        CP_FLAGS_ZMM = 0x8,
        // Assume pitch is 64-byte aligned instead of BYTE aligned

        CP_FLAGS_PAGE4K = 0x200,
        // Assume pitch is 4096-byte aligned instead of BYTE aligned

        CP_FLAGS_BAD_DXTN_TAILS = 0x1000,
        // BC formats with malformed mipchain blocks smaller than 4x4

        CP_FLAGS_24BPP = 0x10000,
        // Override with a legacy 24 bits-per-pixel format size

        CP_FLAGS_16BPP = 0x20000,
        // Override with a legacy 16 bits-per-pixel format size

        CP_FLAGS_8BPP = 0x40000,
        // Override with a legacy 8 bits-per-pixel format size

        CP_FLAGS_LIMIT_4GB = 0x10000000,
        // Don't allow pixel allocations in excess of 4GB (always true for 32-bit)
    };

    DIRECTX_TEX_API HRESULT __cdecl ComputePitch(_In_ DXGI_FORMAT fmt,
        _In_ size_t                                               width,
        _In_ size_t                                               height,
        _Out_ size_t&                                             rowPitch,
        _Out_ size_t&                                             slicePitch,
        _In_ CP_FLAGS                                             flags = CP_FLAGS_NONE) noexcept;

    DIRECTX_TEX_API size_t __cdecl ComputeScanlines(_In_ DXGI_FORMAT fmt, _In_ size_t height) noexcept;

    DIRECTX_TEX_API bool __cdecl CalculateMipLevels(_In_ size_t width, _In_ size_t height, _Inout_ size_t& mipLevels) noexcept;
    DIRECTX_TEX_API bool __cdecl
    CalculateMipLevels3D(_In_ size_t width, _In_ size_t height, _In_ size_t depth, _Inout_ size_t& mipLevels) noexcept;

    DIRECTX_TEX_API DXGI_FORMAT __cdecl MakeSRGB(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API DXGI_FORMAT __cdecl MakeLinear(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API DXGI_FORMAT __cdecl MakeTypeless(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API DXGI_FORMAT __cdecl MakeTypelessUNORM(_In_ DXGI_FORMAT fmt) noexcept;
    DIRECTX_TEX_API DXGI_FORMAT __cdecl MakeTypelessFLOAT(_In_ DXGI_FORMAT fmt) noexcept;

    //---------------------------------------------------------------------------------
    // Texture metadata
    enum TEX_DIMENSION : uint32_t
    // Subset here matches D3D10_RESOURCE_DIMENSION and D3D11_RESOURCE_DIMENSION
    {
        TEX_DIMENSION_TEXTURE1D = 2,
        TEX_DIMENSION_TEXTURE2D = 3,
        TEX_DIMENSION_TEXTURE3D = 4,
    };

    enum TEX_MISC_FLAG : uint32_t
    // Subset here matches D3D10_RESOURCE_MISC_FLAG and D3D11_RESOURCE_MISC_FLAG
    {
        TEX_MISC_TEXTURECUBE = 0x4L,
    };

    enum TEX_MISC_FLAG2 : uint32_t
    {
        TEX_MISC2_ALPHA_MODE_MASK = 0x7L,
    };

    enum TEX_ALPHA_MODE : uint32_t
    // Matches DDS_ALPHA_MODE, encoded in MISC_FLAGS2
    {
        TEX_ALPHA_MODE_UNKNOWN       = 0,
        TEX_ALPHA_MODE_STRAIGHT      = 1,
        TEX_ALPHA_MODE_PREMULTIPLIED = 2,
        TEX_ALPHA_MODE_OPAQUE        = 3,
        TEX_ALPHA_MODE_CUSTOM        = 4,
    };

    struct DIRECTX_TEX_API TexMetadata
    {
        size_t        width;
        size_t        height;    // Should be 1 for 1D textures
        size_t        depth;     // Should be 1 for 1D or 2D textures
        size_t        arraySize; // For cubemap, this is a multiple of 6
        size_t        mipLevels;
        uint32_t      miscFlags;
        uint32_t      miscFlags2;
        DXGI_FORMAT   format;
        TEX_DIMENSION dimension;

        size_t __cdecl ComputeIndex(size_t mip, size_t item, size_t slice) const noexcept;
        // Returns size_t(-1) to indicate an out-of-range error

        bool __cdecl IsCubemap() const noexcept { return (miscFlags & TEX_MISC_TEXTURECUBE) != 0; }
        // Helper for miscFlags

        bool __cdecl IsPMAlpha() const noexcept { return ((miscFlags2 & TEX_MISC2_ALPHA_MODE_MASK) == TEX_ALPHA_MODE_PREMULTIPLIED) != 0; }
        void __cdecl SetAlphaMode(TEX_ALPHA_MODE mode) noexcept
        {
            miscFlags2 = (miscFlags2 & ~static_cast<uint32_t>(TEX_MISC2_ALPHA_MODE_MASK)) | static_cast<uint32_t>(mode);
        }
        TEX_ALPHA_MODE __cdecl GetAlphaMode() const noexcept { return static_cast<TEX_ALPHA_MODE>(miscFlags2 & TEX_MISC2_ALPHA_MODE_MASK); }
        // Helpers for miscFlags2

        bool __cdecl IsVolumemap() const noexcept { return (dimension == TEX_DIMENSION_TEXTURE3D); }
        // Helper for dimension

        uint32_t __cdecl CalculateSubresource(size_t mip, size_t item) const noexcept;
        uint32_t __cdecl CalculateSubresource(size_t mip, size_t item, size_t plane) const noexcept;
        // Returns size_t(-1) to indicate an out-of-range error
    };

    struct DIRECTX_TEX_API DDSMetaData
    {
        uint32_t size;        // DDPIXELFORMAT.dwSize
        uint32_t flags;       // DDPIXELFORMAT.dwFlags
        uint32_t fourCC;      // DDPIXELFORMAT.dwFourCC
        uint32_t RGBBitCount; // DDPIXELFORMAT.dwRGBBitCount/dwYUVBitCount/dwAlphaBitDepth/dwLuminanceBitCount/dwBumpBitCount
        uint32_t RBitMask;    // DDPIXELFORMAT.dwRBitMask/dwYBitMask/dwLuminanceBitMask/dwBumpDuBitMask
        uint32_t GBitMask;    // DDPIXELFORMAT.dwGBitMask/dwUBitMask/dwBumpDvBitMask
        uint32_t BBitMask;    // DDPIXELFORMAT.dwBBitMask/dwVBitMask/dwBumpLuminanceBitMask
        uint32_t ABitMask;    // DDPIXELFORMAT.dwRGBAlphaBitMask/dwYUVAlphaBitMask/dwLuminanceAlphaBitMask

        bool __cdecl IsDX10() const noexcept { return (fourCC == 0x30315844); }
    };

    enum DDS_FLAGS : uint32_t
    {
        DDS_FLAGS_NONE = 0,

        DDS_FLAGS_LEGACY_DWORD = 0x1,
        // Assume pitch is DWORD aligned instead of BYTE aligned (used by some legacy DDS files)

        DDS_FLAGS_NO_LEGACY_EXPANSION = 0x2,
        // Do not implicitly convert legacy formats that result in larger pixel sizes (24 bpp, 3:3:2, A8L8, A4L4, P8, A8P8)

        DDS_FLAGS_NO_R10B10G10A2_FIXUP = 0x4,
        // Do not use work-around for long-standing D3DX DDS file format issue which reversed the 10:10:10:2 color order masks

        DDS_FLAGS_FORCE_RGB = 0x8,
        // Convert DXGI 1.1 BGR formats to DXGI_FORMAT_R8G8B8A8_UNORM to avoid use of optional WDDM 1.1 formats

        DDS_FLAGS_NO_16BPP = 0x10,
        // Conversions avoid use of 565, 5551, and 4444 formats and instead expand to 8888 to avoid use of optional WDDM 1.2 formats

        DDS_FLAGS_EXPAND_LUMINANCE = 0x20,
        // When loading legacy luminance formats expand replicating the color channels rather than leaving them packed (L8, L16, A8L8)

        DDS_FLAGS_BAD_DXTN_TAILS = 0x40,
        // Some older DXTn DDS files incorrectly handle mipchain tails for blocks smaller than 4x4

        DDS_FLAGS_PERMISSIVE = 0x80,
        // Allow some file variants due to common bugs in the header written by various leagcy DDS writers

        DDS_FLAGS_IGNORE_MIPS = 0x100,
        // Allow some files to be read that have incorrect mipcount values in the header by only reading the top-level mip

        DDS_FLAGS_FORCE_DX10_EXT = 0x10000,
        // Always use the 'DX10' header extension for DDS writer (i.e. don't try to write DX9 compatible DDS files)

        DDS_FLAGS_FORCE_DX10_EXT_MISC2 = 0x20000,
        // DDS_FLAGS_FORCE_DX10_EXT including miscFlags2 information (result may not be compatible with D3DX10 or D3DX11)

        DDS_FLAGS_FORCE_DX9_LEGACY = 0x40000,
        // Force use of legacy header for DDS writer (will fail if unable to write as such)

        DDS_FLAGS_FORCE_DXT5_RXGB = 0x80000,
        // Force use of 'RXGB' instead of 'DXT5' for DDS write of BC3_UNORM data

        DDS_FLAGS_FORCE_24BPP_RGB = 0x100000,
        // Force use of 'RGB' 24bpp legacy Direct3D 9 format for DDS write of B8G8R8X8_UNORM data

        DDS_FLAGS_ALLOW_LARGE_FILES = 0x1000000,
        // Enables the loader to read large dimension .dds files (i.e. greater than known hardware requirements)
    };

    DIRECTX_TEX_API HRESULT __cdecl GetMetadataFromDDSMemory(_In_reads_bytes_(size) const uint8_t* pSource,
        _In_ size_t                                                                                size,
        _In_ DDS_FLAGS                                                                             flags,
        _Out_ TexMetadata&                                                                         metadata) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl
    GetMetadataFromDDSFile(_In_z_ const wchar_t* szFile, _In_ DDS_FLAGS flags, _Out_ TexMetadata& metadata) noexcept;

    DIRECTX_TEX_API HRESULT __cdecl GetMetadataFromDDSMemoryEx(_In_reads_bytes_(size) const uint8_t* pSource,
        _In_ size_t                                                                                  size,
        _In_ DDS_FLAGS                                                                               flags,
        _Out_ TexMetadata&                                                                           metadata,
        _Out_opt_ DDSMetaData*                                                                       ddPixelFormat) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl GetMetadataFromDDSFileEx(_In_z_ const wchar_t* szFile,
        _In_ DDS_FLAGS                                                             flags,
        _Out_ TexMetadata&                                                         metadata,
        _Out_opt_ DDSMetaData*                                                     ddPixelFormat) noexcept;

#ifdef __cpp_lib_byte
    DIRECTX_TEX_API HRESULT __cdecl GetMetadataFromDDSMemory(_In_reads_bytes_(size) const std::byte* pSource,
        _In_ size_t                                                                                  size,
        _In_ DDS_FLAGS                                                                               flags,
        _Out_ TexMetadata&                                                                           metadata) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl GetMetadataFromDDSMemoryEx(_In_reads_bytes_(size) const std::byte* pSource,
        _In_ size_t                                                                                    size,
        _In_ DDS_FLAGS                                                                                 flags,
        _Out_ TexMetadata&                                                                             metadata,
        _Out_opt_ DDSMetaData*                                                                         ddPixelFormat) noexcept;
#endif // __cpp_lib_byte

    //---------------------------------------------------------------------------------
    // Bitmap image container
    struct Image
    {
        size_t      width;
        size_t      height;
        DXGI_FORMAT format;
        size_t      rowPitch;
        size_t      slicePitch;
        uint8_t*    pixels;
    };

    class DIRECTX_TEX_API ScratchImage
    {
    public:
        ScratchImage() noexcept
            : m_nimages(0),
              m_size(0),
              m_metadata{},
              m_image(nullptr),
              m_memory(nullptr)
        {}
        ScratchImage(ScratchImage&& moveFrom) noexcept
            : m_nimages(0),
              m_size(0),
              m_metadata{},
              m_image(nullptr),
              m_memory(nullptr)
        {
            *this = std::move(moveFrom);
        }
        ~ScratchImage() { Release(); }

        ScratchImage& __cdecl operator=(ScratchImage&& moveFrom) noexcept;

        ScratchImage(const ScratchImage&)            = delete;
        ScratchImage& operator=(const ScratchImage&) = delete;

        HRESULT __cdecl Initialize(_In_ const TexMetadata& mdata, _In_ CP_FLAGS flags = CP_FLAGS_NONE) noexcept;

        HRESULT __cdecl Initialize1D(_In_ DXGI_FORMAT fmt,
            _In_ size_t                               length,
            _In_ size_t                               arraySize,
            _In_ size_t                               mipLevels,
            _In_ CP_FLAGS                             flags = CP_FLAGS_NONE) noexcept;
        HRESULT __cdecl Initialize2D(_In_ DXGI_FORMAT fmt,
            _In_ size_t                               width,
            _In_ size_t                               height,
            _In_ size_t                               arraySize,
            _In_ size_t                               mipLevels,
            _In_ CP_FLAGS                             flags = CP_FLAGS_NONE) noexcept;
        HRESULT __cdecl Initialize3D(_In_ DXGI_FORMAT fmt,
            _In_ size_t                               width,
            _In_ size_t                               height,
            _In_ size_t                               depth,
            _In_ size_t                               mipLevels,
            _In_ CP_FLAGS                             flags = CP_FLAGS_NONE) noexcept;
        HRESULT __cdecl InitializeCube(_In_ DXGI_FORMAT fmt,
            _In_ size_t                                 width,
            _In_ size_t                                 height,
            _In_ size_t                                 nCubes,
            _In_ size_t                                 mipLevels,
            _In_ CP_FLAGS                               flags = CP_FLAGS_NONE) noexcept;

        HRESULT __cdecl
        InitializeFromImage(_In_ const Image& srcImage, _In_ bool allow1D = false, _In_ CP_FLAGS flags = CP_FLAGS_NONE) noexcept;
        HRESULT __cdecl InitializeArrayFromImages(_In_reads_(nImages) const Image* images,
            _In_ size_t                                                            nImages,
            _In_ bool                                                              allow1D = false,
            _In_ CP_FLAGS                                                          flags   = CP_FLAGS_NONE) noexcept;
        HRESULT __cdecl InitializeCubeFromImages(_In_reads_(nImages) const Image* images,
            _In_ size_t                                                           nImages,
            _In_ CP_FLAGS                                                         flags = CP_FLAGS_NONE) noexcept;
        HRESULT __cdecl
        Initialize3DFromImages(_In_reads_(depth) const Image* images, _In_ size_t depth, _In_ CP_FLAGS flags = CP_FLAGS_NONE) noexcept;

        void __cdecl Release() noexcept;

        bool __cdecl OverrideFormat(_In_ DXGI_FORMAT f) noexcept;

        const TexMetadata& __cdecl GetMetadata() const noexcept { return m_metadata; }
        const Image* __cdecl       GetImage(_In_ size_t mip, _In_ size_t item, _In_ size_t slice) const noexcept;

        const Image* __cdecl GetImages() const noexcept { return m_image; }
        size_t __cdecl       GetImageCount() const noexcept { return m_nimages; }

        uint8_t* __cdecl GetPixels() const noexcept { return m_memory; }
        size_t __cdecl   GetPixelsSize() const noexcept { return m_size; }

        bool __cdecl IsAlphaAllOpaque() const noexcept;

    private:
        size_t      m_nimages;
        size_t      m_size;
        TexMetadata m_metadata;
        Image*      m_image;
        uint8_t*    m_memory;
    };

    //---------------------------------------------------------------------------------
    // Memory blob (allocated buffer pointer is always 16-byte aligned)
    class DIRECTX_TEX_API Blob
    {
    public:
        Blob() noexcept
            : m_buffer(nullptr),
              m_size(0)
        {}
        Blob(Blob&& moveFrom) noexcept
            : m_buffer(nullptr),
              m_size(0)
        {
            *this = std::move(moveFrom);
        }
        ~Blob() { Release(); }

        Blob& __cdecl operator=(Blob&& moveFrom) noexcept;

        Blob(const Blob&)            = delete;
        Blob& operator=(const Blob&) = delete;

        HRESULT __cdecl Initialize(_In_ size_t size) noexcept;

        void __cdecl Release() noexcept;

        uint8_t* __cdecl GetBufferPointer() const noexcept { return m_buffer; }

        const uint8_t* __cdecl GetConstBufferPointer() const noexcept { return m_buffer; }

        size_t __cdecl GetBufferSize() const noexcept { return m_size; }

        HRESULT __cdecl Resize(size_t size) noexcept;
        // Reallocate for a new size

        HRESULT __cdecl Trim(size_t size) noexcept;
        // Shorten size without reallocation

    private:
        uint8_t* m_buffer;
        size_t   m_size;
    };

    //---------------------------------------------------------------------------------
    // Image I/O

    // DDS operations
    DIRECTX_TEX_API HRESULT __cdecl LoadFromDDSMemory(_In_reads_bytes_(size) const uint8_t* pSource,
        _In_ size_t                                                                         size,
        _In_ DDS_FLAGS                                                                      flags,
        _Out_opt_ TexMetadata*                                                              metadata,
        _Out_ ScratchImage&                                                                 image) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl LoadFromDDSFile(_In_z_ const wchar_t* szFile,
        _In_ DDS_FLAGS                                                    flags,
        _Out_opt_ TexMetadata*                                            metadata,
        _Out_ ScratchImage&                                               image) noexcept;

    DIRECTX_TEX_API HRESULT __cdecl LoadFromDDSMemoryEx(_In_reads_bytes_(size) const uint8_t* pSource,
        _In_ size_t                                                                           size,
        _In_ DDS_FLAGS                                                                        flags,
        _Out_opt_ TexMetadata*                                                                metadata,
        _Out_opt_ DDSMetaData*                                                                ddPixelFormat,
        _Out_ ScratchImage&                                                                   image) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl LoadFromDDSFileEx(_In_z_ const wchar_t* szFile,
        _In_ DDS_FLAGS                                                      flags,
        _Out_opt_ TexMetadata*                                              metadata,
        _Out_opt_ DDSMetaData*                                              ddPixelFormat,
        _Out_ ScratchImage&                                                 image) noexcept;

    DIRECTX_TEX_API HRESULT __cdecl SaveToDDSMemory(_In_ const Image& image, _In_ DDS_FLAGS flags, _Out_ Blob& blob) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl SaveToDDSMemory(_In_reads_(nimages) const Image* images,
        _In_ size_t                                                                  nimages,
        _In_ const TexMetadata&                                                      metadata,
        _In_ DDS_FLAGS                                                               flags,
        _Out_ Blob&                                                                  blob) noexcept;

    DIRECTX_TEX_API HRESULT __cdecl SaveToDDSFile(_In_ const Image& image, _In_ DDS_FLAGS flags, _In_z_ const wchar_t* szFile) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl SaveToDDSFile(_In_reads_(nimages) const Image* images,
        _In_ size_t                                                                nimages,
        _In_ const TexMetadata&                                                    metadata,
        _In_ DDS_FLAGS                                                             flags,
        _In_z_ const wchar_t*                                                      szFile) noexcept;

#ifdef __cpp_lib_byte
    DIRECTX_TEX_API HRESULT __cdecl LoadFromDDSMemory(_In_reads_bytes_(size) const std::byte* pSource,
        _In_ size_t                                                                           size,
        _In_ DDS_FLAGS                                                                        flags,
        _Out_opt_ TexMetadata*                                                                metadata,
        _Out_ ScratchImage&                                                                   image) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl LoadFromDDSMemoryEx(_In_reads_bytes_(size) const std::byte* pSource,
        _In_ size_t                                                                             size,
        _In_ DDS_FLAGS                                                                          flags,
        _Out_opt_ TexMetadata*                                                                  metadata,
        _Out_opt_ DDSMetaData*                                                                  ddPixelFormat,
        _Out_ ScratchImage&                                                                     image) noexcept;
#endif // __cpp_lib_byte

    //---------------------------------------------------------------------------------
    // CPU block compression

    enum TEX_FILTER_FLAGS : uint32_t
    {
        TEX_FILTER_DEFAULT = 0,

        TEX_FILTER_WRAP_U   = 0x1,
        TEX_FILTER_WRAP_V   = 0x2,
        TEX_FILTER_WRAP_W   = 0x4,
        TEX_FILTER_WRAP     = (TEX_FILTER_WRAP_U | TEX_FILTER_WRAP_V | TEX_FILTER_WRAP_W),
        TEX_FILTER_MIRROR_U = 0x10,
        TEX_FILTER_MIRROR_V = 0x20,
        TEX_FILTER_MIRROR_W = 0x40,
        TEX_FILTER_MIRROR   = (TEX_FILTER_MIRROR_U | TEX_FILTER_MIRROR_V | TEX_FILTER_MIRROR_W),
        // Wrap vs. Mirror vs. Clamp filtering options

        TEX_FILTER_SEPARATE_ALPHA = 0x100,
        // Resize color and alpha channel independently

        TEX_FILTER_FLOAT_X2BIAS = 0x200,
        // Enable *2 - 1 conversion cases for unorm<->float and positive-only float formats

        TEX_FILTER_RGB_COPY_RED   = 0x1000,
        TEX_FILTER_RGB_COPY_GREEN = 0x2000,
        TEX_FILTER_RGB_COPY_BLUE  = 0x4000,
        TEX_FILTER_RGB_COPY_ALPHA = 0x8000,
        // When converting RGB(A) to R, defaults to using grayscale. These flags indicate copying a specific channel instead
        // When converting RGB(A) to RG, defaults to copying RED | GREEN. These flags control which channels are selected instead.

        TEX_FILTER_DITHER = 0x10000,
        // Use ordered 4x4 dithering for any required conversions
        TEX_FILTER_DITHER_DIFFUSION = 0x20000,
        // Use error-diffusion dithering for any required conversions

        TEX_FILTER_POINT    = 0x100000,
        TEX_FILTER_LINEAR   = 0x200000,
        TEX_FILTER_CUBIC    = 0x300000,
        TEX_FILTER_BOX      = 0x400000,
        TEX_FILTER_FANT     = 0x400000, // Equiv to Box filtering for mipmap generation
        TEX_FILTER_TRIANGLE = 0x500000,
        // Filtering mode to use for any required image resizing

        TEX_FILTER_SRGB_IN  = 0x1000000,
        TEX_FILTER_SRGB_OUT = 0x2000000,
        TEX_FILTER_SRGB     = (TEX_FILTER_SRGB_IN | TEX_FILTER_SRGB_OUT),
        // sRGB <-> RGB for use in conversion operations
        // if the input format type is IsSRGB(), then SRGB_IN is on by default
        // if the output format type is IsSRGB(), then SRGB_OUT is on by default

        TEX_FILTER_FORCE_NON_WIC = 0x10000000,
        // Forces use of the non-WIC path when both are an option

        TEX_FILTER_FORCE_WIC = 0x20000000,
        // Forces use of the WIC path even when logic would have picked a non-WIC path when both are an option
    };

    constexpr uint32_t TEX_FILTER_DITHER_MASK = 0xF0000;
    constexpr uint32_t TEX_FILTER_MODE_MASK   = 0xF00000;
    constexpr uint32_t TEX_FILTER_SRGB_MASK   = 0xF000000;

    constexpr float TEX_THRESHOLD_DEFAULT = 0.5f;
    // Retained for compatibility with the DirectXTex CPU compression signatures
    enum TEX_COMPRESS_FLAGS : uint32_t
    {
        TEX_COMPRESS_DEFAULT = 0,

        TEX_COMPRESS_RGB_DITHER = 0x10000,
        // Enables dithering RGB colors for BC3 compression

        TEX_COMPRESS_A_DITHER = 0x20000,
        // Enables dithering alpha for BC3 compression

        TEX_COMPRESS_DITHER = 0x30000,
        // Enables both RGB and alpha dithering for BC3 compression

        TEX_COMPRESS_UNIFORM = 0x40000,
        // Uniform color weighting for BC3 compression; by default uses perceptual weighting

        TEX_COMPRESS_BC7_USE_3SUBSETS = 0x80000,
        // Enables exhaustive search for BC7 compress for mode 0 and 2; by default skips trying these modes

        TEX_COMPRESS_BC7_QUICK = 0x100000,
        // Minimal modes (usually mode 6) for BC7 compression

        TEX_COMPRESS_SRGB_IN  = 0x1000000,
        TEX_COMPRESS_SRGB_OUT = 0x2000000,
        TEX_COMPRESS_SRGB     = (TEX_COMPRESS_SRGB_IN | TEX_COMPRESS_SRGB_OUT),
        // if the input format type is IsSRGB(), then SRGB_IN is on by default
        // if the output format type is IsSRGB(), then SRGB_OUT is on by default

        TEX_COMPRESS_PARALLEL = 0x10000000,
        // Compress is free to use multithreading to improve performance (by default it does not use multithreading)
    };

    constexpr float TEX_ALPHA_WEIGHT_DEFAULT = 1.0f;
    // Default value for alpha weight used for GPU BC7 compression

    struct CompressOptions
    {
        TEX_COMPRESS_FLAGS flags;
        float              threshold;
        float              alphaWeight;
    };

    DIRECTX_TEX_API HRESULT __cdecl Compress(_In_ const Image& srcImage,
        _In_ DXGI_FORMAT                                       format,
        _In_ TEX_COMPRESS_FLAGS                                compress,
        _In_ float                                             threshold,
        _Out_ ScratchImage&                                    cImage) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl Compress(_In_reads_(nimages) const Image* srcImages,
        _In_ size_t                                                           nimages,
        _In_ const TexMetadata&                                               metadata,
        _In_ DXGI_FORMAT                                                      format,
        _In_ TEX_COMPRESS_FLAGS                                               compress,
        _In_ float                                                            threshold,
        _Out_ ScratchImage&                                                   cImages) noexcept;
    // The threshold and alphaWeight arguments are unused by these CPU codecs

    DIRECTX_TEX_API HRESULT __cdecl CompressEx(_In_ const Image& srcImage,
        _In_ DXGI_FORMAT                                         format,
        _In_ const CompressOptions&                              options,
        _Out_ ScratchImage&                                      cImage,
        _In_ std::function<bool __cdecl(size_t, size_t)> statusCallBack = nullptr);
    DIRECTX_TEX_API HRESULT __cdecl CompressEx(_In_reads_(nimages) const Image* srcImages,
        _In_ size_t                                                             nimages,
        _In_ const TexMetadata&                                                 metadata,
        _In_ DXGI_FORMAT                                                        format,
        _In_ const CompressOptions&                                             options,
        _Out_ ScratchImage&                                                     cImages,
        _In_ std::function<bool __cdecl(size_t, size_t)> statusCallBack = nullptr);

    DIRECTX_TEX_API HRESULT __cdecl Decompress(_In_ const Image& cImage, _In_ DXGI_FORMAT format, _Out_ ScratchImage& image) noexcept;
    DIRECTX_TEX_API HRESULT __cdecl Decompress(_In_reads_(nimages) const Image* cImages,
        _In_ size_t                                                             nimages,
        _In_ const TexMetadata&                                                 metadata,
        _In_ DXGI_FORMAT                                                        format,
        _Out_ ScratchImage&                                                     images) noexcept;

    //---------------------------------------------------------------------------------
    // DDS helper functions
    DIRECTX_TEX_API HRESULT __cdecl EncodeDDSHeader(_In_ const TexMetadata& metadata,
        DDS_FLAGS                                                           flags,
        _Out_writes_bytes_to_opt_(maxsize, required) uint8_t*               pDestination,
        _In_ size_t                                                         maxsize,
        _Out_ size_t&                                                       required) noexcept;

#ifdef __cpp_lib_byte
    DIRECTX_TEX_API HRESULT __cdecl EncodeDDSHeader(_In_ const TexMetadata& metadata,
        DDS_FLAGS                                                           flags,
        _Out_writes_bytes_to_opt_(maxsize, required) std::byte*             pDestination,
        _In_ size_t                                                         maxsize,
        _Out_ size_t&                                                       required) noexcept;

    DIRECTX_TEX_API HRESULT __cdecl EncodeDDSHeader(_In_ const TexMetadata& metadata,
        DDS_FLAGS                                                           flags,
        _Reserved_                                                          std::nullptr_t,
        _In_ size_t                                                         maxsize,
        _Out_ size_t&                                                       required) noexcept;
#endif


#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wcovered-switch-default"
#pragma clang diagnostic ignored "-Wdeprecated-dynamic-exception-spec"
#pragma clang diagnostic ignored "-Wswitch-enum"
#endif

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4619 4616 4061)
#endif

#include "DirectXTex.inl"

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#ifdef __clang__
#pragma clang diagnostic pop
#endif

} // namespace DirectX
