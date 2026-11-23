cmake_minimum_required(VERSION 3.21)
project(EyeHealth VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fallback for IDE profiles that don't pass CMAKE_PREFIX_PATH (e.g. CLion's default)
if(NOT Qt6_DIR AND NOT CMAKE_PREFIX_PATH AND EXISTS "C:/Qt/6.8.3/mingw_64")
    list(APPEND CMAKE_PREFIX_PATH "C:/Qt/6.8.3/mingw_64")
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Test LinguistTools)
qt_standard_project_setup(REQUIRES 6.8)

# ---- core static lib (shared with tests) ----
qt_add_library(eyehealth_core STATIC
    src/core/AppSettings.cpp src/core/AppSettings.h
    src/core/BreakScheduler.cpp src/core/BreakScheduler.h
)
target_include_directories(eyehealth_core PUBLIC src)
target_link_libraries(eyehealth_core PUBLIC Qt6::Core)

qt_add_executable(EyeHealth WIN32
    src/main.cpp
    src/platform/FullscreenDetector.h
    src/platform/win/WinFullscreenDetector.cpp src/platform/win/WinFullscreenDetector.h
    src/platform/win/WinTrayIcon.cpp src/platform/win/WinTrayIcon.h
    src/ui/AppController.cpp src/ui/AppController.h
    resources/app.rc
)
target_include_directories(EyeHealth PRIVATE src/ui)
target_link_libraries(EyeHealth PRIVATE eyehealth_core
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
    user32 shell32 winmm dwmapi wtsapi32)
target_link_options(EyeHealth PRIVATE $<$<AND:$<CXX_COMPILER_ID:GNU>,$<CONFIG:Release>>:-s>)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(EyeHealth
    URI EyeHealth
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/HomeView.qml
        qml/BreakOverlay.qml
        qml/PreBreakToast.qml
        qml/FirstRunWizard.qml
        qml/SettingsView.qml
        qml/GuideView.qml
        qml/Theme.qml
        qml/components/AccentButton.qml
        qml/components/GhostButton.qml
        qml/components/AppSwitch.qml
        qml/components/AppRadio.qml
        qml/components/PillSelector.qml
        qml/components/CircularTimer.qml
        qml/components/DurationPicker.qml
)

qt_add_resources(EyeHealth "assets"
    PREFIX "/"
    BASE resources
    FILES resources/icons/eye.png resources/sounds/chime.wav
)

qt_add_translations(EyeHealth
    TS_FILES i18n/eyehealth_tr.ts
    RESOURCE_PREFIX "/i18n"
)

# ---- tests ----
enable_testing()
qt_add_executable(tst_appsettings tests/tst_appsettings.cpp)
target_link_libraries(tst_appsettings PRIVATE eyehealth_core Qt6::Test)
add_test(NAME appsettings COMMAND tst_appsettings)
qt_add_executable(tst_breakscheduler tests/tst_breakscheduler.cpp)
target_link_libraries(tst_breakscheduler PRIVATE eyehealth_core Qt6::Test)
add_test(NAME breakscheduler COMMAND tst_breakscheduler)
