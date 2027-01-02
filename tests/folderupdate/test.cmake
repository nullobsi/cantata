# Use a dedicated test build directory. Reuse Cantata's actual models, widgets
# and resources with a Qt Test entry point instead of starting an MPD client.
cmake_minimum_required(VERSION 3.19)
macro(cantata_folder_test)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    set_source_files_properties(gui/main.cpp PROPERTIES HEADER_FILE_ONLY TRUE)
    target_sources(cantata PRIVATE tests/folderupdate/folderupdate_test.cpp)
    target_link_libraries(cantata PRIVATE Qt6::Test)
    set_target_properties(cantata PROPERTIES OUTPUT_NAME folderupdate_test WIN32_EXECUTABLE FALSE)
    enable_testing()
    add_test(NAME folderupdate COMMAND cantata)
    set_tests_properties(folderupdate PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
endmacro()
cmake_language(DEFER CALL cantata_folder_test)
