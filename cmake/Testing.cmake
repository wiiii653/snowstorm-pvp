if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
find_package(Catch2 3.7.1 EXACT CONFIG QUIET)
if(NOT Catch2_FOUND)
    if(NOT SNOWSTORM_FETCH_CATCH2 AND NOT FETCHCONTENT_SOURCE_DIR_CATCH2)
        message(FATAL_ERROR
            "Catch2 3.7.1 not found. Install it, provide FETCHCONTENT_SOURCE_DIR_CATCH2, "
            "or explicitly enable SNOWSTORM_FETCH_CATCH2. Use BUILD_TESTING=OFF to skip tests.")
    endif()
    include(FetchContent)
    FetchContent_Declare(Catch2
        URL https://codeload.github.com/catchorg/Catch2/tar.gz/refs/tags/v3.7.1
        URL_HASH SHA256=c991b247a1a0d7bb9c39aa35faf0fe9e19764213f28ffba3109388e62ee0269c)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
endif()
