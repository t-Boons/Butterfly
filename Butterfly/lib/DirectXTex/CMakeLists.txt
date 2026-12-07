add_library(DirectXTex STATIC
    DirectXTex/BC.cpp
    DirectXTex/BC5.cpp
    DirectXTex/BC7.cpp
    DirectXTex/DirectXTexCompress.cpp
    DirectXTex/DirectXTexConvert.cpp
    DirectXTex/DirectXTexDDS.cpp
    DirectXTex/DirectXTexImage.cpp
    DirectXTex/DirectXTexUtil.cpp
)

target_include_directories(DirectXTex PUBLIC DirectXTex)
target_compile_features(DirectXTex PRIVATE cxx_std_20)
target_compile_definitions(DirectXTex PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
