cmake_minimum_required(VERSION 3.21)
project(EyeHealth VERSION 1.2.0 LANGUAGES CXX)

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
    src/core/DayPlan.cpp src/core/DayPlan.h
    src/core/IntervalCounter.h src/core/ReleaseVersion.h
)
target_include_directories(eyehealth_core PUBLIC src)
target_link_libraries(eyehealth_core PUBLIC Qt6::Core)

qt_add_executable(EyeHealth WIN32
    src/main.cpp
    src/platform/FullscreenDetector.h
    src/platform/win/WinFullscreenDetector.cpp src/platform/win/WinFullscreenDetector.h
    src/platform/win/WinTrayIcon.cpp src/platform/win/WinTrayIcon.h
    src/platform/win/WinMeetingDetector.cpp src/platform/win/WinMeetingDetector.h
    src/platform/win/WinUpdateChecker.cpp src/platform/win/WinUpdateChecker.h
    src/ui/AppController.cpp src/ui/AppController.h
    resources/app.rc
)
target_include_directories(EyeHealth PRIVATE src/ui)
target_link_libraries(EyeHealth PRIVATE eyehealth_core
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2
    user32 gdi32 advapi32 shell32 comdlg32 winhttp winmm dwmapi wtsapi32)
target_link_options(EyeHealth PRIVATE $<$<AND:$<CXX_COMPILER_ID:GNU>,$<CONFIG:Release>>:-s>)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(EyeHealth
    URI EyeHealth
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/HomeView.qml
        qml/BreakOverlay.qml
        qml/MiniWindow.qml
        qml/PreBreakToast.qml
        qml/ReminderToast.qml
        qml/FirstRunWizard.qml
        qml/SettingsView.qml
        qml/GuideView.qml
        qml/settings/AppearancePage.qml
        qml/settings/BreaksPage.qml
        qml/settings/SchedulePage.qml
        qml/settings/RemindersPage.qml
        qml/settings/SystemPage.qml
        qml/Theme.qml
        qml/components/AccentButton.qml
        qml/components/GhostButton.qml
        qml/components/AppSwitch.qml
        qml/components/IconButton.qml
        qml/components/SectionLabel.qml
        qml/components/SubPage.qml
        qml/components/PillSelector.qml
        qml/components/CircularTimer.qml
        qml/components/StepperRow.qml
        qml/components/WorkStepper.qml
        qml/components/BreakStepper.qml
        qml/components/FullscreenPicker.qml
        qml/components/ThemePicker.qml
        qml/components/WeekBars.qml
        qml/components/Hint.qml
        qml/components/Divider.qml
        qml/components/NavRow.qml
        qml/components/TextBox.qml
        qml/components/AccentPicker.qml
        qml/components/DayPicker.qml
        qml/components/PixelShift.qml
        qml/components/EyeExercise.qml
        qml/components/BlinkingEye.qml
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
qt_add_executable(tst_corehelpers tests/tst_corehelpers.cpp)
target_link_libraries(tst_corehelpers PRIVATE eyehealth_core Qt6::Test)
add_test(NAME corehelpers COMMAND tst_corehelpers)
qt_add_executable(tst_meetingdetector tests/tst_meetingdetector.cpp
    src/platform/win/WinMeetingDetector.cpp src/platform/win/WinMeetingDetector.h)
target_include_directories(tst_meetingdetector PRIVATE src)
target_link_libraries(tst_meetingdetector PRIVATE Qt6::Core Qt6::Test advapi32)
add_test(NAME meetingdetector COMMAND tst_meetingdetector)
