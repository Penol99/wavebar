cmake_minimum_required(VERSION 3.20)
project(wavebar LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick)

add_library(wavebarplugin MODULE
  src/plugin.cpp
  src/cavasource.cpp
  src/spectrumitem.cpp
)
target_link_libraries(wavebarplugin PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)
target_compile_options(wavebarplugin PRIVATE -Wall -Wextra)

# User-local QML import dir; plasmashell gets it via QML_IMPORT_PATH (see install.sh).
set(WAVEBAR_QML_DIR "$ENV{HOME}/.local/lib/qt6/qml/Wavebar" CACHE PATH "Install dir of the Wavebar QML module")
install(TARGETS wavebarplugin LIBRARY DESTINATION "${WAVEBAR_QML_DIR}")
install(FILES src/qmldir DESTINATION "${WAVEBAR_QML_DIR}")
