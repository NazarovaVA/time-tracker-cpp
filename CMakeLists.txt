# 1. Требуемая версия CMake (не ниже 3.10) и имя проекта
cmake_minimum_required(VERSION 3.16)
project(TimeTracker LANGUAGES CXX)

# 2. Настройка компилятора C++17 (или новее)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Включаем автоматическую обработку Qt-файлов (MOC, RCC)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Test)

# 3. Подключение внешних библиотек (Qt6)
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

# 4. Объявление исполняемого файла
add_executable(TimeTracker WIN32 MACOSX_BUNDLE)

# 5. Указание списка всех исходных файлов (через target_sources)
target_sources(TimeTracker PRIVATE
    src/main.cpp
    src/mainwindow.cpp
    src/welcomepage.cpp
    src/dashboardpage.cpp
    src/statspage.cpp
    src/settingspage.cpp
    src/aboutpage.cpp
    src/toggleswitch.cpp
    src/timer.cpp
    src/storage.cpp
    src/taskdialog.cpp
    src/entryeditdialog.cpp

    include/mainwindow.h
    include/welcomepage.h
    include/dashboardpage.h
    include/statspage.h
    include/settingspage.h
    include/aboutpage.h
    include/toggleswitch.h
    include/timer.h
    include/task.h
    include/storage.h
    include/taskdialog.h
    include/timeentry.h
    include/entryeditdialog.h

    resources.qrc
    app.rc
)

# 6. Подключение заголовочных файлов через target_include_directories
target_include_directories(TimeTracker PRIVATE include)

# 7. Линковка с внешними библиотеками (Qt)
target_link_libraries(TimeTracker PRIVATE
    Qt6::Core
    Qt6::Widgets
)

#Тесты
enable_testing()

add_executable(TimeTrackerTests
    tests/test_timetracker.cpp
    src/timer.cpp
    src/storage.cpp
    include/timer.h
    include/storage.h
    include/task.h
    include/timeentry.h
)

target_include_directories(TimeTrackerTests PRIVATE include)

target_link_libraries(TimeTrackerTests PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Test
)

add_test(NAME TimeTrackerUnitTests COMMAND TimeTrackerTests)