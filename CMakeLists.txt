cmake_minimum_required(VERSION 3.16)
project(phonebook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(phonebook-cli
    src/main.cpp
    src/contact.cpp
    src/phonebook.cpp
    src/storage.cpp
)
