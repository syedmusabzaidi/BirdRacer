cmake_minimum_required(VERSION 3.24)
project(BirdRacerV2 VERSION 2.7.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include(FetchContent)
option(BIRD_TESTS "Build the smoke test" OFF)
option(BIRD_BUNDLED "Prefer the offline copy of raylib" ON)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(USE_AUDIO ON CACHE BOOL "" FORCE)
set(GRAPHICS GRAPHICS_API_OPENGL_33 CACHE STRING "" FORCE)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set(BIRD_RAYLIB_URL "https://github.com/raysan5/raylib/archive/refs/tags/5.0.tar.gz"
    CACHE STRING "Raylib 5.0 source archive")
if(BIRD_BUNDLED AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/raylib/CMakeLists.txt")
    set(FETCHCONTENT_SOURCE_DIR_RAYLIB "${CMAKE_CURRENT_SOURCE_DIR}/vendor/raylib")
endif()
FetchContent_Declare(raylib
    URL "${BIRD_RAYLIB_URL}"
    URL_HASH SHA256=98f049b9ea2a9c40a14e4e543eeea1a7ec3090ebdcd329c4ca2cf98bc9793482
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# Use the same mixer fixes for both copies of raylib.
get_target_property(ray_sources raylib SOURCES)
list(REMOVE_ITEM ray_sources raudio.c)
list(APPEND ray_sources "${CMAKE_CURRENT_SOURCE_DIR}/cmake/raudio.c")
set_property(TARGET raylib PROPERTY SOURCES "${ray_sources}")
target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_FLAC)

add_library(race STATIC
    src/Game.cpp src/Menu.cpp src/Bird.cpp src/Track.cpp src/Renderer.cpp
    src/Post.cpp src/UI.cpp src/Audio.cpp src/AI.cpp
)
target_include_directories(race PUBLIC src)
target_compile_definitions(race PUBLIC BIRD_VERSION="${PROJECT_VERSION}")
target_link_libraries(race PUBLIC raylib)
if(WIN32)
    target_link_libraries(race PUBLIC opengl32 gdi32 winmm)
endif()
if(MINGW)
    target_link_options(race INTERFACE -static -static-libgcc -static-libstdc++)
endif()
if(MSVC)
    target_compile_options(race PRIVATE /W4 /permissive-)
else()
    target_compile_options(race PRIVATE -Wall -Wextra)
endif()

add_executable(BirdRacerV2 src/main.cpp)
target_link_libraries(BirdRacerV2 PRIVATE race)
if(WIN32)
    set_target_properties(BirdRacerV2 PROPERTIES WIN32_EXECUTABLE "$<CONFIG:Release>")
    if(MSVC)
        target_link_options(BirdRacerV2 PRIVATE "$<$<CONFIG:Release>:/ENTRY:mainCRTStartup>")
    endif()
endif()

add_custom_target(game_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:BirdRacerV2>/assets"
    VERBATIM
)
add_dependencies(BirdRacerV2 game_assets)
install(TARGETS BirdRacerV2 RUNTIME DESTINATION . COMPONENT BirdRacerV2Runtime)
install(FILES LICENSE THIRD_PARTY_NOTICES DESTINATION . COMPONENT BirdRacerV2Runtime)
install(DIRECTORY assets DESTINATION . COMPONENT BirdRacerV2Runtime)

if(BIRD_TESTS)
    enable_testing()
    add_executable(BirdMatrix EXCLUDE_FROM_ALL Tests/Matrix.cpp)
    target_link_libraries(BirdMatrix PRIVATE race)
    add_dependencies(BirdMatrix game_assets)
    add_executable(BirdBalance Tests/Balance.cpp)
    target_link_libraries(BirdBalance PRIVATE race)
    add_test(NAME Balance COMMAND BirdBalance)
    add_executable(BirdSmoke Tests/Smoke.cpp)
    target_link_libraries(BirdSmoke PRIVATE race)
    add_dependencies(BirdSmoke game_assets)
    add_test(NAME Flight COMMAND BirdSmoke)
    add_test(NAME FlightLogic COMMAND BirdSmoke --logic)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_executable(BirdInputTest Tests/Input.cpp)
        target_link_libraries(BirdInputTest PRIVATE race)
        foreach(fn IsKeyDown IsKeyPressed IsGamepadAvailable GetGamepadAxisMovement
                   IsGamepadButtonDown IsGamepadButtonPressed)
            target_link_options(BirdInputTest PRIVATE "LINKER:--wrap=${fn}")
        endforeach()
        add_test(NAME Controls COMMAND BirdInputTest)
    endif()
endif()
