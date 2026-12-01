cmake_minimum_required(VERSION 3.12)
project(GameProject_LR5 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(
    01_Core 02_Units 03_Terrain 04_NeutralObjects
    05_LR4/Legacy_LR3/Buildings 05_LR4/Legacy_LR3/Systems 05_LR4/Legacy_LR3/Commands
    05_LR4/Legacy_LR3/Facade 05_LR4/Legacy_LR3/Handlers
    05_LR4/Logging 09_LR5_Serialization/Memento 09_LR5_Serialization/Storage
    09_LR5_Serialization/Commands
)

set(COMMON_SOURCES
    01_Core/Base.cpp 01_Core/GameController.cpp 05_LR4/Logging/Logger.cpp
    02_Units/Unit.cpp 02_Units/UnitFactory.cpp
    03_Terrain/TerrainMap.cpp 03_Terrain/TerrainProxy.cpp
    04_NeutralObjects/Strategies.cpp
    05_LR4/Legacy_LR3/Buildings/Building.cpp
    05_LR4/Legacy_LR3/Systems/UnitManager.cpp 05_LR4/Legacy_LR3/Systems/ResourceSystem.cpp
    05_LR4/Legacy_LR3/Systems/CombatSystem.cpp 05_LR4/Legacy_LR3/Systems/BuildingManager.cpp
    05_LR4/Legacy_LR3/Systems/GameMediator.cpp
    05_LR4/Legacy_LR3/Commands/Command.cpp
    05_LR4/Legacy_LR3/Facade/GameFacade.cpp
    05_LR4/Legacy_LR3/Handlers/Handler.cpp
    09_LR5_Serialization/Storage/GameSnapshotAdapter.cpp
    09_LR5_Serialization/Storage/GameSaver.cpp
    09_LR5_Serialization/Storage/GameLoader.cpp
    09_LR5_Serialization/Storage/FileValidator.cpp
)

add_executable(game 06_Run/main.cpp ${COMMON_SOURCES})
# Тесты отключены по умолчанию, чтобы исходный проект собирался без папок тестов.
option(BUILD_TESTING "Собирать тесты проекта" OFF)
if(BUILD_TESTING)
    enable_testing()

    add_executable(tests_lab2 07_Tests/tests_lab2.cpp ${COMMON_SOURCES})
    add_executable(tests_lab3 07_Tests/tests_lab3.cpp ${COMMON_SOURCES})
    add_executable(tests_logging 05_LR4/Tests/tests_logging.cpp 05_LR4/Logging/Logger.cpp)
    add_executable(tests_lr5
        09_LR5_Serialization/Tests/tests_lr5.cpp
        09_LR5_Serialization/Storage/GameSaver.cpp
        09_LR5_Serialization/Storage/GameLoader.cpp
        09_LR5_Serialization/Storage/FileValidator.cpp)
    target_include_directories(tests_lr5 PRIVATE 09_LR5_Serialization/Memento 09_LR5_Serialization/Storage)
    add_executable(test_live_serialization 09_LR5_Serialization/Tests/test_live_serialization.cpp ${COMMON_SOURCES})

    add_test(NAME logging_tests COMMAND tests_logging)
    add_test(NAME serialization_tests COMMAND tests_lr5)
    add_test(NAME lab2_tests COMMAND tests_lab2)
    add_test(NAME lab3_tests COMMAND tests_lab3)
    add_test(NAME live_serialization_tests COMMAND test_live_serialization)

    add_custom_target(run_all_tests
        COMMAND tests_lab2 COMMAND tests_lab3 COMMAND tests_logging
        DEPENDS tests_lab2 tests_lab3 tests_logging)
    add_custom_target(run_all_tests_lr5
        COMMAND tests_lab2 COMMAND tests_lab3 COMMAND tests_logging COMMAND tests_lr5
        DEPENDS tests_lab2 tests_lab3 tests_logging tests_lr5)
endif()
