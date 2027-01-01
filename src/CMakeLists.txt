
cmake_minimum_required(VERSION 3.16)

# Автоматическое чтение версии из mainwindow.h (kAppVersion)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/mainwindow.h" _MW_H_CONTENT)
string(REGEX MATCH "kAppVersion[ \t]*=[ \t]*\"([0-9]+\\.[0-9]+\\.[0-9]+)\"" _VER_MATCH "${_MW_H_CONTENT}")
if(CMAKE_MATCH_1)
    set(APP_VERSION_STR "${CMAKE_MATCH_1}")
else()
    set(APP_VERSION_STR "1.0.0")
endif()

project(AMP VERSION ${APP_VERSION_STR} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Charts Network PrintSupport)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Charts Network PrintSupport)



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
        string(REPLACE "." "," APP_VERSION_COMMAS "${APP_VERSION_STR},0")
        set(APP_RC_FILE "${CMAKE_CURRENT_BINARY_DIR}/app_icon.rc")
        file(WRITE "${APP_RC_FILE}"
            "#include <winver.h>\n"
            "IDI_ICON1 ICON \"${APP_ICON_CMAKE_PATH}\"\n\n"
            "VS_VERSION_INFO VERSIONINFO\n"
            " FILEVERSION ${APP_VERSION_COMMAS}\n"
            " PRODUCTVERSION ${APP_VERSION_COMMAS}\n"
            " FILEFLAGSMASK 0x3fL\n"
            " FILEFLAGS 0x0L\n"
            " FILEOS VOS_NT_WINDOWS32\n"
            " FILETYPE VFT_APP\n"
            " FILESUBTYPE 0x0L\n"
            "BEGIN\n"
            "    BLOCK \"StringFileInfo\"\n"
            "    BEGIN\n"
            "        BLOCK \"041904b0\"\n"
            "        BEGIN\n"
            "            VALUE \"CompanyName\", \"Корнеев А.Е.\"\n"
            "            VALUE \"FileDescription\", \"АМП — Анализатор Морфометрических Показателей пчёл\"\n"
            "            VALUE \"FileVersion\", \"${APP_VERSION_STR}\"\n"
            "            VALUE \"InternalName\", \"AMP\"\n"
            "            VALUE \"LegalCopyright\", \"Корнеев А.Е. (GNU GPL v3.0)\"\n"
            "            VALUE \"OriginalFilename\", \"AMP.exe\"\n"
            "            VALUE \"ProductName\", \"АМП\"\n"
            "            VALUE \"ProductVersion\", \"${APP_VERSION_STR}\"\n"
            "        END\n"
            "    END\n"
            "    BLOCK \"VarFileInfo\"\n"
            "    BEGIN\n"
            "        VALUE \"Translation\", 0x0419, 1200\n"
            "    END\n"
            "END\n"
        )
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
    Qt${QT_VERSION_MAJOR}::PrintSupport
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
