cmake_minimum_required(VERSION 3.28)
project(MyLibraries VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

file(GLOB category_dirs RELATIVE ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/*)

foreach(category ${category_dirs})
    set(category_path ${CMAKE_SOURCE_DIR}/src/${category})

    if(NOT IS_DIRECTORY ${category_path})
        continue()
    endif()

    file(GLOB module_dirs RELATIVE ${category_path} ${category_path}/*)

    foreach(module ${module_dirs})
        set(module_path ${category_path}/${module})

        if(NOT IS_DIRECTORY ${module_path})
            continue()
        endif()

        file(GLOB module_sources ${module_path}/*.cpp)

        if(NOT module_sources)
            message(STATUS "Skipping ${category}/${module} — no .cpp files found")
            continue()
        endif()

        set(lib_name "${category}_${module}")

        message(STATUS "Adding shared library: ${lib_name}")
        add_library(${lib_name} SHARED ${module_sources})

        file(GLOB_RECURSE module_headers
            ${module_path}/*.hpp
        )

        set(module_include_dirs "")
        foreach(header ${module_headers})
            get_filename_component(dir ${header} DIRECTORY)
            list(APPEND module_include_dirs ${dir})
        endforeach()
        list(REMOVE_DUPLICATES module_include_dirs)

        target_include_directories(${lib_name}
            PUBLIC
                ${CMAKE_SOURCE_DIR}/src
                ${category_path}
                $<BUILD_INTERFACE:${module_path}>
                $<INSTALL_INTERFACE:include/${category}/${module}>
                ${module_include_dirs}
            PRIVATE
                ${category_path}/include
        )

        target_compile_options(${lib_name} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            $<$<CONFIG:Debug>:-g -O0 -fsanitize=address>
            $<$<CONFIG:Release>:-O3 -DNDEBUG>
        )

        target_link_options(${lib_name} PRIVATE
            $<$<CONFIG:Debug>:-fsanitize=address>
            -Wl,--allow-shlib-undefined
        )

        set_target_properties(${lib_name} PROPERTIES
            CXX_VISIBILITY_PRESET     default
            VISIBILITY_INLINES_HIDDEN OFF
        )

        install(TARGETS ${lib_name}
            LIBRARY DESTINATION lib
            ARCHIVE DESTINATION lib
            RUNTIME DESTINATION bin
        )

        if(module_headers)
            install(FILES ${module_headers}
                DESTINATION include/${category}/${module}
            )
        endif()

    endforeach()
endforeach()

# --- Raytracer binary ---
file(GLOB_RECURSE raytracer_material_sources
    ${CMAKE_SOURCE_DIR}/src/materials/*.cpp
)
file(GLOB raytracer_root_sources
    ${CMAKE_SOURCE_DIR}/src/*.cpp
    ${CMAKE_SOURCE_DIR}/src/shapes/*.cpp
    ${CMAKE_SOURCE_DIR}/src/shaders/*.cpp
)
list(APPEND raytracer_root_sources ${raytracer_material_sources})
file(GLOB raytracer_render_sources
    ${CMAKE_SOURCE_DIR}/src/render/*.cpp
)

set(raytracer_sources
    ${raytracer_root_sources}
    ${raytracer_render_sources}
)

set(raytracer_extra_libs "")

file(GLOB raytracer_display_sources
    ${CMAKE_SOURCE_DIR}/src/display/*.cpp
)
if(raytracer_display_sources)
    list(APPEND raytracer_sources ${raytracer_display_sources})
endif()

find_package(SFML COMPONENTS Graphics Window System REQUIRED)
list(APPEND raytracer_extra_libs SFML::Graphics SFML::Window SFML::System)
message(STATUS "SFML found and linked")

if(raytracer_sources)
    message(STATUS "Adding executable: raytracer")
    add_executable(raytracer ${raytracer_sources})

    find_path(LIBCONFIGPP_INCLUDE_DIR NAMES libconfig.h++)
    find_library(LIBCONFIGPP_LIBRARY NAMES config++)

    if(LIBCONFIGPP_INCLUDE_DIR AND LIBCONFIGPP_LIBRARY)
        target_compile_definitions(raytracer PRIVATE HAVE_LIBCONFIG=1)
        target_include_directories(raytracer PRIVATE ${LIBCONFIGPP_INCLUDE_DIR})
        list(APPEND raytracer_extra_libs ${LIBCONFIGPP_LIBRARY})
        message(STATUS "libconfig++ found and enabled")
    else()
        message(WARNING "libconfig++ not found: raytracer will build without scene-file parsing support")
    endif()

    set(raytracer_includes
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/src/render
    )

    list(APPEND raytracer_includes ${CMAKE_SOURCE_DIR}/src/display)

    target_include_directories(raytracer PRIVATE ${raytracer_includes})

    target_compile_options(raytracer PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        $<$<CONFIG:Debug>:-g -O0 -fsanitize=address>
        $<$<CONFIG:Release>:-O3 -DNDEBUG>
    )

    target_link_options(raytracer PRIVATE
        $<$<CONFIG:Debug>:-fsanitize=address>
        -rdynamic
    )
    list(APPEND raytracer_extra_libs ${CMAKE_DL_LIBS})

    target_link_libraries(raytracer PRIVATE ${raytracer_extra_libs})

    install(TARGETS raytracer RUNTIME DESTINATION bin)
else()
    message(WARNING "No source files found for raytracer — skipping")
endif()
