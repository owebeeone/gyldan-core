cmake_minimum_required(VERSION 3.25)
project(core_metadata_contract LANGUAGES CXX)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
foreach(probe constant mutable_binding mutable_messages mutable_enums)
    try_compile(accepted SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/${probe}.cpp
        NO_CACHE CMAKE_FLAGS "-DINCLUDE_DIRECTORIES=${TAUT_INCLUDE}"
        CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
        OUTPUT_VARIABLE diagnostic)
    if(probe STREQUAL "constant")
        if(NOT accepted)
            message(FATAL_ERROR "Immutable callback metadata refused:\n${diagnostic}")
        endif()
    elseif(accepted)
        message(FATAL_ERROR "Mutable callback backing accepted: ${probe}")
    elseif(NOT diagnostic MATCHES "constant|constexpr|consteval")
        message(FATAL_ERROR "Unexpected mutable-storage diagnostic for ${probe}:\n${diagnostic}")
    endif()
endforeach()
