cmake_minimum_required(VERSION 3.16)
project(phonebook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(phonebook src/contact.cpp src/phonebook.cpp src/storage.cpp)
add_executable(phonebook-cli src/main.cpp)
target_link_libraries(phonebook-cli PRIVATE phonebook)

option(BUILD_GUI "Build the Qt application" ON)
if(BUILD_GUI)
    find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets Sql)
    add_executable(phonebook-gui src/gui.cpp src/window.cpp src/postgresstorage.cpp)
    target_link_libraries(phonebook-gui PRIVATE phonebook Qt5::Widgets Qt5::Sql)
endif()
