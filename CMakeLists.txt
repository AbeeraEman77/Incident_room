cmake_minimum_required(VERSION 3.21)

project(IncidentRoom VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Concurrent Test)

function(incident_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra)
    endif()
endfunction()

add_library(incident_core STATIC
    src/core/AppInfo.h
    src/core/AppInfo.cpp
    src/core/FlagChecker.h
    src/core/FlagChecker.cpp
    src/core/Decoder.h
    src/core/Decoder.cpp
    src/core/Challenge.h
    src/core/Challenge.cpp
    src/core/ChallengeLoader.h
    src/core/ChallengeLoader.cpp
    src/core/ChallengeCreator.h
    src/core/ChallengeCreator.cpp
    src/core/DatabaseManager.h
    src/core/DatabaseManager.cpp
    src/core/ScoreManager.h
    src/core/ScoreManager.cpp
    src/core/GameManager.h
    src/core/GameManager.cpp
    src/core/LogAnalyzer.h
    src/core/LogAnalyzer.cpp
    src/core/HexInspector.h
    src/core/HexInspector.cpp
    src/core/StegoExtractor.h
    src/core/StegoExtractor.cpp
    src/core/WordlistTester.h
    src/core/WordlistTester.cpp
)
target_include_directories(incident_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(incident_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Sql
    Qt6::Concurrent
)
incident_apply_warnings(incident_core)

add_library(incident_ui STATIC
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/Tool.h
    src/ui/Tool.cpp
    src/ui/LogViewer.h
    src/ui/LogViewer.cpp
    src/ui/DecoderWidget.h
    src/ui/DecoderWidget.cpp
    src/ui/HexViewerWidget.h
    src/ui/HexViewerWidget.cpp
    src/ui/StegoExtractorWidget.h
    src/ui/StegoExtractorWidget.cpp
    src/ui/WordlistTesterWidget.h
    src/ui/WordlistTesterWidget.cpp
    src/ui/ToolboxPanel.h
    src/ui/ToolboxPanel.cpp
    src/ui/StartScreen.h
    src/ui/StartScreen.cpp
    src/ui/CaseMapScreen.h
    src/ui/CaseMapScreen.cpp
    src/ui/ChallengeScreen.h
    src/ui/ChallengeScreen.cpp
    src/ui/ScoreboardScreen.h
    src/ui/ScoreboardScreen.cpp
    src/ui/ChallengeEditorScreen.h
    src/ui/ChallengeEditorScreen.cpp
)
target_link_libraries(incident_ui PUBLIC
    incident_core
    Qt6::Widgets
)
incident_apply_warnings(incident_ui)

set(INCIDENT_ROOM_SOURCES
    src/main.cpp
    src/resources/resources.qrc
)
if(WIN32)
    list(APPEND INCIDENT_ROOM_SOURCES src/resources/incident_room.rc)
endif()

add_executable(incident_room WIN32
    ${INCIDENT_ROOM_SOURCES}
)
target_link_libraries(incident_room PRIVATE
    incident_ui
)
incident_apply_warnings(incident_room)

add_executable(asset_generator
    tools/asset_generator/main.cpp
)
target_link_libraries(asset_generator PRIVATE
    incident_core
)
incident_apply_warnings(asset_generator)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/challenges")
    add_custom_command(TARGET incident_room POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/challenges"
            "$<TARGET_FILE_DIR:incident_room>/challenges"
        COMMENT "Copying built-in challenges next to incident_room executable"
    )
endif()

enable_testing()

add_executable(test_smoke
    tests/test_smoke.cpp
)
target_link_libraries(test_smoke PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_smoke)

add_test(NAME smoke_test COMMAND test_smoke)
set_tests_properties(smoke_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(test_flag_decoder
    tests/test_flag_decoder.cpp
)
target_link_libraries(test_flag_decoder PRIVATE
    incident_core
    Qt6::Test
)
incident_apply_warnings(test_flag_decoder)

add_test(NAME flag_decoder_test COMMAND test_flag_decoder)

add_executable(test_challenge_loader
    tests/test_challenge_loader.cpp
)
target_link_libraries(test_challenge_loader PRIVATE
    incident_core
    Qt6::Test
)
incident_apply_warnings(test_challenge_loader)

add_test(NAME challenge_loader_test COMMAND test_challenge_loader)

add_executable(test_database_manager
    tests/test_database_manager.cpp
)
target_link_libraries(test_database_manager PRIVATE
    incident_core
    Qt6::Test
)
incident_apply_warnings(test_database_manager)

add_test(NAME database_manager_test COMMAND test_database_manager)

add_executable(test_game_score
    tests/test_game_score.cpp
)
target_link_libraries(test_game_score PRIVATE
    incident_core
    Qt6::Test
)
incident_apply_warnings(test_game_score)

add_test(NAME game_score_test COMMAND test_game_score)

add_executable(test_log_analyzer
    tests/test_log_analyzer.cpp
)
target_link_libraries(test_log_analyzer PRIVATE
    incident_core
    Qt6::Test
)
incident_apply_warnings(test_log_analyzer)

add_test(NAME log_analyzer_test COMMAND test_log_analyzer)

add_executable(test_ui_chapter1
    tests/test_ui_chapter1.cpp
)
target_link_libraries(test_ui_chapter1 PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_ui_chapter1)

add_test(NAME ui_chapter1_test COMMAND test_ui_chapter1)
set_tests_properties(ui_chapter1_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(test_decoder_ui
    tests/test_decoder_ui.cpp
)
target_link_libraries(test_decoder_ui PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_decoder_ui)

add_test(NAME decoder_ui_test COMMAND test_decoder_ui)
set_tests_properties(decoder_ui_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(test_stego_hex
    tests/test_stego_hex.cpp
)
target_link_libraries(test_stego_hex PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_stego_hex)

add_test(NAME stego_hex_test COMMAND test_stego_hex)
set_tests_properties(stego_hex_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(test_wordlist_tester
    tests/test_wordlist_tester.cpp
)
target_link_libraries(test_wordlist_tester PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_wordlist_tester)

add_test(NAME wordlist_tester_test COMMAND test_wordlist_tester)
set_tests_properties(wordlist_tester_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(test_scoreboard_ch5
    tests/test_scoreboard_ch5.cpp
)
target_link_libraries(test_scoreboard_ch5 PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_scoreboard_ch5)

add_test(NAME scoreboard_ch5_test COMMAND test_scoreboard_ch5)
set_tests_properties(scoreboard_ch5_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(test_challenge_editor
    tests/test_challenge_editor.cpp
)
target_link_libraries(test_challenge_editor PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_challenge_editor)

add_test(NAME challenge_editor_test COMMAND test_challenge_editor)
set_tests_properties(challenge_editor_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(test_end_to_end
    tests/test_end_to_end.cpp
)
target_link_libraries(test_end_to_end PRIVATE
    incident_ui
    Qt6::Test
)
incident_apply_warnings(test_end_to_end)

add_test(NAME end_to_end_test COMMAND test_end_to_end)
set_tests_properties(end_to_end_test PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
