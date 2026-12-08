add_executable(ButterflyEditor
    src/Main.cpp
    src/Core/EditorApplication.cpp
    src/EditorViewport/SpectatorCamera.cpp
    src/EditorViewport/EditorViewport.cpp
    src/EditorViewport/LevelViewport.cpp
    src/EditorViewport/GameViewport.cpp
    src/EditorViewport/LevelHierarchy.cpp
    src/EditorViewport/EntityProperties.cpp
    src/EditorViewport/AssetLibrary.cpp
    src/EditorViewport/MenuBar.cpp
    src/EditorViewport/ThumbnailProcessor.cpp
)

target_include_directories(ButterflyEditor PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(ButterflyEditor PRIVATE Butterfly)
target_precompile_headers(ButterflyEditor REUSE_FROM Butterfly)

add_custom_command(TARGET ButterflyEditor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/Butterfly/lib/dxc/bin/dxcompiler.dll" "$<TARGET_FILE_DIR:ButterflyEditor>/dxcompiler.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/Butterfly/lib/dxc/bin/dxil.dll" "$<TARGET_FILE_DIR:ButterflyEditor>/dxil.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:optick>" "$<TARGET_FILE_DIR:ButterflyEditor>"

    COMMAND ${CMAKE_COMMAND} -E ${BUTTERFLY_COPY_DIRECTORY} "${CMAKE_SOURCE_DIR}/Butterfly/Assets" "$<TARGET_FILE_DIR:ButterflyEditor>/Assets/Engine/Assets"
    COMMAND ${CMAKE_COMMAND} -E ${BUTTERFLY_COPY_DIRECTORY} "${CMAKE_SOURCE_DIR}/Butterfly/Shaders" "$<TARGET_FILE_DIR:ButterflyEditor>/Shaders"
    
    COMMAND ${CMAKE_COMMAND} -E ${BUTTERFLY_COPY_DIRECTORY} "${CMAKE_CURRENT_SOURCE_DIR}/Assets" "$<TARGET_FILE_DIR:ButterflyEditor>/Assets"
    COMMAND ${CMAKE_COMMAND} -E ${BUTTERFLY_COPY_DIRECTORY} "${CMAKE_CURRENT_SOURCE_DIR}/Editor" "$<TARGET_FILE_DIR:ButterflyEditor>/Editor"
)
