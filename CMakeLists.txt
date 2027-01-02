cmake_minimum_required(VERSION 3.20)
project(SDL3Tutorial LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED)
find_package(SDL3_ttf REQUIRED)
find_package(SDL3_mixer REQUIRED)
find_package(yaml-cpp REQUIRED)

set(BINARCHIVE_DIR "/home/raihan/CLionProjects/binarchive" CACHE PATH "Path to the binarchive repository")
add_subdirectory("${BINARCHIVE_DIR}" "${CMAKE_BINARY_DIR}/binarchive" EXCLUDE_FROM_ALL)

set(SOURCES
        src/main.cpp
        src/game.cpp

        src/engine/engine_renderer.cpp
        src/engine/engine_text.cpp

        src/entity/entity_player.cpp
        src/entity/entity_text.cpp
        src/entity/entity_button.cpp
        src/entity/entity_enemy.cpp

        src/level/level_script_parser.cpp
        src/level/level_script_loader.cpp
        src/level/level_timeline.cpp

        src/manager/manager_enemy.cpp
        src/manager/manager_input.cpp
        src/manager/manager_texture.cpp
        src/manager/manager_audio.cpp
        src/manager/manager_scene.cpp
        src/manager/manager_time.cpp
        src/manager/manager_event.cpp
        src/manager/manager_bullet.cpp
        src/manager/manager_asset.cpp

        src/scene/scene_main_menu.cpp
        src/scene/scene_level.cpp

        src/asset/asset_font.cpp
        src/asset/asset_texture.cpp
        src/asset/asset_audio.cpp
        src/asset/asset_track.cpp
        src/asset/asset_manifest.cpp

        src/factory/factory_font.cpp

        src/util/util_intersect.h
        src/util/util_logger.h
        src/util/util_popup.h
        src/type/type_circle.h
        src/type/type_color.h
        src/type/type_vector2f.h
)

SET(HEADERS
        include/interface/interface_drawable.h
        include/interface/interface_event_handlable.h
        include/interface/interface_fixed_updatable.h
        include/interface/interface_updatable.h
)

add_executable(level_compiler tools/level_compiler/main.cpp src/level/level_script_parser.cpp)
target_include_directories(level_compiler PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/level")
target_link_libraries(level_compiler PRIVATE yaml-cpp::yaml-cpp SDL3::SDL3)

set(LEVEL_SCRIPT_SOURCE_DIR "${CMAKE_SOURCE_DIR}/asset/levels")
set(LEVEL_SCRIPT_HEADER "${CMAKE_BINARY_DIR}/generated/level_scripts.generated.h")
file(GLOB LEVEL_SCRIPT_FILES CONFIGURE_DEPENDS "${LEVEL_SCRIPT_SOURCE_DIR}/*.yml")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")

add_custom_command(
        OUTPUT "${LEVEL_SCRIPT_HEADER}"
        COMMAND $<TARGET_FILE:level_compiler> "${LEVEL_SCRIPT_HEADER}" ${LEVEL_SCRIPT_FILES}
        DEPENDS level_compiler ${LEVEL_SCRIPT_FILES}
        COMMENT "Validating and embedding level scripts"
)
add_custom_target(embed_level_scripts DEPENDS "${LEVEL_SCRIPT_HEADER}")

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})
add_dependencies(${PROJECT_NAME} embed_level_scripts)

target_include_directories(${PROJECT_NAME} PRIVATE
        "${CMAKE_SOURCE_DIR}/include"
        "${CMAKE_BINARY_DIR}/generated"
)

target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
        "${SDL3_ROOT}/include"
        "${SDL3_TTF_ROOT}/include"
        "${SDL3_MIXER_ROOT}/include"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
        SDL3::SDL3
        SDL3_ttf::SDL3_ttf
        SDL3_mixer::SDL3_mixer
        yaml-cpp::yaml-cpp
        binarchive
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
        $<$<CONFIG:Debug>:_DEBUG;_CONSOLE;LEVEL_SCRIPT_DIR="${LEVEL_SCRIPT_SOURCE_DIR}">
        $<$<CONFIG:Release>:NDEBUG;_CONSOLE>
)

set(ASSET_SOURCE_DIR "${CMAKE_SOURCE_DIR}/asset")
set(ASSET_PACK_DIR "${CMAKE_BINARY_DIR}/packed_assets")
set(ASSET_MANIFEST_HEADER "${CMAKE_BINARY_DIR}/generated/asset_manifest.generated.h")
set(ASSET_PACK_STAMP "${CMAKE_BINARY_DIR}/asset_pack.stamp")
set(ASSET_SIGNING_KEY "${CMAKE_BINARY_DIR}/asset_signing_key" CACHE FILEPATH
        "Path to the 32-byte Ed25519 asset signing key (generated if missing)")

file(MAKE_DIRECTORY "${ASSET_PACK_DIR}" "${CMAKE_BINARY_DIR}/generated")
file(GLOB_RECURSE ASSET_FILES CONFIGURE_DEPENDS "${ASSET_SOURCE_DIR}/*")
set(ASSET_PACK_DEPENDS ${ASSET_FILES} binpackager)
if(EXISTS "${ASSET_SIGNING_KEY}")
    list(APPEND ASSET_PACK_DEPENDS "${ASSET_SIGNING_KEY}")
endif()

add_custom_command(
        OUTPUT "${ASSET_PACK_STAMP}"
        COMMAND $<TARGET_FILE:binpackager>
                "${ASSET_SOURCE_DIR}"
                "${ASSET_PACK_DIR}"
                --manifest "${ASSET_MANIFEST_HEADER}"
                --key "${ASSET_SIGNING_KEY}"
        COMMAND ${CMAKE_COMMAND} -E touch "${ASSET_PACK_STAMP}"
        DEPENDS ${ASSET_PACK_DEPENDS}
        COMMENT "Packing and signing game assets"
)
add_custom_target(pack_assets DEPENDS "${ASSET_PACK_STAMP}")
add_dependencies(${PROJECT_NAME} pack_assets)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${ASSET_PACK_DIR}"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
        COMMENT "Copying packed asset bins next to the executable"
)

if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3>
            $<TARGET_FILE:SDL3_ttf::SDL3_ttf>
            $<TARGET_FILE:SDL3_mixer::SDL3_mixer>
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
            COMMENT "Copying SDL3 DLLs"
    )
endif()