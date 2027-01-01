add_executable(core_tests foundation_test.cpp query_binding_test.cpp model_api_test.cpp
    conformance_compile.cpp history_api_test.cpp migration_encoding_test.cpp)
target_link_libraries(core_tests PRIVATE gyldan::core gyldan::testing GTest::gtest_main)
set_target_properties(core_tests PROPERTIES CXX_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(core_tests PRIVATE /W4 /WX /permissive- /Zc:__cplusplus)
else()
    target_compile_options(core_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror)
endif()
include(GoogleTest)
gtest_discover_tests(core_tests DISCOVERY_MODE PRE_TEST)
gyldan_check_sources(SourceRules ${PROJECT_SOURCE_DIR})
gyldan_check_headers(core_tests ${PROJECT_SOURCE_DIR})
if(GYLDAN_CORE_INSTALL)
    gyldan_check_consumers(${PROJECT_SOURCE_DIR} ${PROJECT_BINARY_DIR})
endif()

add_executable(core_manifest_dump manifest_dump.cpp)
target_link_libraries(core_manifest_dump PRIVATE gyldan::core)
set_target_properties(core_manifest_dump PROPERTIES CXX_EXTENSIONS OFF)
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
add_test(NAME Builtins.PortableManifest COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/check_manifest.py $<TARGET_FILE:core_manifest_dump>
    ${PROJECT_SOURCE_DIR}/fixtures/builtins.v1.json)

# Convert JSON goldens to a simple stream for the dependency-free Core tests.
set(capture_fixture "${PROJECT_SOURCE_DIR}/fixtures/capture-graph.v1.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${capture_fixture}")
file(READ "${capture_fixture}" capture_vectors)
set(capture_rows "")
foreach(group valid invalid)
    string(JSON count LENGTH "${capture_vectors}" ${group})
    math(EXPR last "${count} - 1")
    foreach(index RANGE 0 ${last})
        string(JSON name GET "${capture_vectors}" ${group} ${index} name)
        string(JSON bytes GET "${capture_vectors}" ${group} ${index} hex)
        string(APPEND capture_rows "${group} ${name} ${bytes}\n")
    endforeach()
endforeach()
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/capture-vectors.tsv" "${capture_rows}")

configure_file(numeric_fixture.h.in numeric_fixture.h @ONLY)
target_include_directories(core_tests PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
add_test(NAME CoreQuery.NumericOracle COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/generate_numeric_fixture.py --check)

add_test(NAME Records.FrozenGeneratedSources COMMAND ${Python3_EXECUTABLE}
    ${PROJECT_SOURCE_DIR}/tools/regenerate_records.py --manifest-only)

set(metadata_generator -G "${CMAKE_GENERATOR}")
if(CMAKE_GENERATOR_PLATFORM)
    list(APPEND metadata_generator -A "${CMAKE_GENERATOR_PLATFORM}")
endif()
if(CMAKE_GENERATOR_TOOLSET)
    list(APPEND metadata_generator -T "${CMAKE_GENERATOR_TOOLSET}")
endif()
add_test(NAME Records.ConstantMetadataStorage COMMAND ${CMAKE_COMMAND}
    -S ${CMAKE_CURRENT_SOURCE_DIR}/metadata -B ${CMAKE_CURRENT_BINARY_DIR}/metadata
    ${metadata_generator} "-DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
    "-DCMAKE_CXX_FLAGS=${CMAKE_CXX_FLAGS}" "-DCMAKE_OSX_ARCHITECTURES=${CMAKE_OSX_ARCHITECTURES}"
    "-DTAUT_INCLUDE=${PROJECT_SOURCE_DIR}/include/gyldan/core/generated/cpp")
target_sources(core_tests PRIVATE transaction_stream_codec_test.cpp)
