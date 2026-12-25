function(uwm_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE uwm_core Qt6::Test ${ARGN})
    target_compile_definitions(${name} PRIVATE TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/data" ASSETS="${CMAKE_SOURCE_DIR}/assets")
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1")
endfunction()

uwm_test(tst_text)
uwm_test(tst_files)
uwm_test(tst_crypto)
uwm_test(tst_system)
uwm_test(tst_math)

# Every text of the interface has its English and Ukrainian version.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_FOUND)
    add_test(NAME translations COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/i18n.py)
endif()
