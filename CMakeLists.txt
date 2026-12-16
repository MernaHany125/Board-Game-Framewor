cmake_minimum_required(VERSION 3.16)
project(BoardGames LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)   # the Smart AI is much slower without optimisation
endif()

enable_testing()

# Game rules that live in .cpp files, used by both versions
set(XO_SOURCES FourByFour.cpp Pyramid.cpp Obstacles.cpp)
set(GAME_SOURCES Four_in_row.cpp Memory.cpp Misere_Game.cpp Numerical.cpp SUS_Game.cpp ${XO_SOURCES})

# Console version
add_executable(games main.cpp Obstacles_TicTacToe.cpp Obstacles_UI.cpp ${GAME_SOURCES})
configure_file(dic.txt ${CMAKE_CURRENT_BINARY_DIR}/dic.txt COPYONLY)

add_executable(test_games tests/test_games.cpp ${XO_SOURCES})
target_include_directories(test_games PRIVATE ${CMAKE_SOURCE_DIR})
add_test(NAME test_games COMMAND test_games)

# GUI version (needs Qt 6)
find_package(Qt6 COMPONENTS Widgets Concurrent Test)
if(Qt6_FOUND)
    qt_standard_project_setup()
    set(GUI_SOURCES
        gui/GameSession.h gui/GameSession.cpp
        gui/BoardWidget.h gui/BoardWidget.cpp
        gui/MainWindow.h gui/MainWindow.cpp
        ${GAME_SOURCES})

    qt_add_executable(games_gui WIN32 gui/main.cpp ${GUI_SOURCES})
    qt_add_executable(test_gui tests/test_gui.cpp ${GUI_SOURCES})
    foreach(target games_gui test_gui)
        target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR})
        target_link_libraries(${target} PRIVATE Qt6::Widgets Qt6::Concurrent)
        qt_add_resources(${target} "${target}_dictionary" PREFIX "/" FILES dic.txt)
    endforeach()
    target_link_libraries(test_gui PRIVATE Qt6::Test)
    add_test(NAME test_gui COMMAND test_gui)
    set_tests_properties(test_gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
else()
    message(STATUS "Qt 6 not found: building the console version only")
endif()
