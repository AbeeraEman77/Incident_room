# CMake generated Testfile for 
# Source directory: C:/Project
# Build directory: C:/Project/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[smoke_test]=] "C:/Project/build/test_smoke.exe")
set_tests_properties([=[smoke_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;132;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[flag_decoder_test]=] "C:/Project/build/test_flag_decoder.exe")
set_tests_properties([=[flag_decoder_test]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;146;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[challenge_loader_test]=] "C:/Project/build/test_challenge_loader.exe")
set_tests_properties([=[challenge_loader_test]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;157;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[database_manager_test]=] "C:/Project/build/test_database_manager.exe")
set_tests_properties([=[database_manager_test]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;168;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[game_score_test]=] "C:/Project/build/test_game_score.exe")
set_tests_properties([=[game_score_test]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;179;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[log_analyzer_test]=] "C:/Project/build/test_log_analyzer.exe")
set_tests_properties([=[log_analyzer_test]=] PROPERTIES  _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;190;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[ui_chapter1_test]=] "C:/Project/build/test_ui_chapter1.exe")
set_tests_properties([=[ui_chapter1_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;201;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[decoder_ui_test]=] "C:/Project/build/test_decoder_ui.exe")
set_tests_properties([=[decoder_ui_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;215;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[stego_hex_test]=] "C:/Project/build/test_stego_hex.exe")
set_tests_properties([=[stego_hex_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;229;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[wordlist_tester_test]=] "C:/Project/build/test_wordlist_tester.exe")
set_tests_properties([=[wordlist_tester_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;243;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[scoreboard_ch5_test]=] "C:/Project/build/test_scoreboard_ch5.exe")
set_tests_properties([=[scoreboard_ch5_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;257;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[challenge_editor_test]=] "C:/Project/build/test_challenge_editor.exe")
set_tests_properties([=[challenge_editor_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;271;add_test;C:/Project/CMakeLists.txt;0;")
add_test([=[end_to_end_test]=] "C:/Project/build/test_end_to_end.exe")
set_tests_properties([=[end_to_end_test]=] PROPERTIES  ENVIRONMENT "QT_QPA_PLATFORM=offscreen" _BACKTRACE_TRIPLES "C:/Project/CMakeLists.txt;285;add_test;C:/Project/CMakeLists.txt;0;")
