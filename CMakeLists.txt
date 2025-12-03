cmake_minimum_required(VERSION 4.0)
project(boost_codotaku)

find_package(Boost REQUIRED COMPONENTS asio beast url json)
find_package(OpenSSL REQUIRED)

add_library(boost_codotaku STATIC src/https_client.cpp)
target_compile_features(boost_codotaku PUBLIC cxx_std_23)
target_include_directories(boost_codotaku PUBLIC include)
target_link_libraries(boost_codotaku PUBLIC
        Boost::asio
        Boost::beast
        Boost::url
        Boost::json
        OpenSSL::SSL
        OpenSSL::Crypto
)

if (PROJECT_IS_TOP_LEVEL)
    add_executable(tests
            tests/test_https_client.cpp
    )

    find_package(GTest REQUIRED)
    target_link_libraries(tests PRIVATE boost_codotaku GTest::gtest_main)

    include(CTest)
    include(GoogleTest)
    gtest_discover_tests(tests)
endif ()