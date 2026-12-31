cmake_minimum_required(VERSION 3.16)

project(AMP LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Charts Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Charts Network)



set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    chartsview.cpp
    chartsview.h
    gaugewidget.cpp
    gaugewidget.h
    res.qrc
)

# Настройка иконки .exe из Images/3.ico для Windows
if(WIN32)
    set(APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/Images/3.ico")
    if(EXISTS "${APP_ICON_PATH}")
        file(TO_CMAKE_PATH "${APP_ICON_PATH}" APP_ICON_CMAKE_PATH)
        set(APP_RC_FILE "${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc")
        file(WRITE "${APP_RC_FILE}" "IDI_ICON1 ICON \"${APP_ICON_CMAKE_PATH}\"\n")
        list(APPEND PROJECT_SOURCES "${APP_RC_FILE}")
    else()
        message(WARNING "Файл иконки не найден: ${APP_ICON_PATH}")
    endif()
endif()

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(${PROJECT_NAME}
        MANUAL_FINALIZATION
            WIN32
            ${PROJECT_SOURCES}
    )
else()
    add_executable(${PROJECT_NAME}
        WIN32
            ${PROJECT_SOURCES}
    )
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Charts
    Qt${QT_VERSION_MAJOR}::Network
)


# Автоматическая статическая линковка рантайма MinGW только на статическом комплекте Qt
if(WIN32 AND MINGW)
    get_target_property(QT_CORE_TYPE Qt${QT_VERSION_MAJOR}::Core TYPE)
    if(QT_CORE_TYPE STREQUAL "STATIC_LIBRARY")
        target_link_options(${PROJECT_NAME} PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
        )
    endif()
endif()

if(UNIX AND NOT ANDROID)
    install(TARGETS ${PROJECT_NAME}
        RUNTIME DESTINATION /opt/${PROJECT_NAME}/bin
    )
endif()

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(${PROJECT_NAME})
endif()
