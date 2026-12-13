cmake_minimum_required(VERSION 3.17)

project(340_Outlook VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
find_package(Qt6 REQUIRED COMPONENTS Sql)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        emailcalendar.cpp
        emailcalendar.h
        emailcomposer.cpp
        emailreadingpane.cpp
        emailreadingpane.h
        wildlifephotos.cpp
        wildlifephotos.h
        HelperFile.h
        picosha2.h
        email.h
        databasehandler.h
        databasehandler.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(340_Outlook
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        signup.h signup.cpp signup.ui
        login.h login.cpp login.ui

    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET 340_Outlook APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(340_Outlook SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(340_Outlook
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_include_directories(340_Outlook PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(340_Outlook PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
target_link_libraries(340_Outlook PRIVATE Qt6::Sql)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.340_Outlook)
endif()
set_target_properties(340_Outlook PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS 340_Outlook
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

file(GLOB WILDLIFE_PHOTOS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/wildlife/*.jpg")

qt_add_resources(340_Outlook "resources"
    BIG_RESOURCES
    PREFIX "/"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        resources/img/Cold_Camper.png
        resources/img/mail-background-acadia.jpg
        resources/wildlife/photos.json
        resources/wildlife/facts.json
        ${WILDLIFE_PHOTOS}
    OPTIONS --no-compress
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(340_Outlook)
endif()
