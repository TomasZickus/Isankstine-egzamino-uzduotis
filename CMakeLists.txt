
cmake_minimum_required(VERSION 3.15)

project(IsankstineEgzaminoUzduotis)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Teksto analizes programa
add_executable(teksto_analize
    teksto_analize.cpp
)

# 2. Straipsnio importavimo programa
# Reikalingos papildomos bibliotekos: libcurl ir libxml2
find_package(CURL REQUIRED)
find_package(LibXml2 REQUIRED)

add_executable(straipsnio_importas
    straipsnio_importas.cpp
)

target_link_libraries(straipsnio_importas
    PRIVATE
    CURL::libcurl
    LibXml2::LibXml2
)
