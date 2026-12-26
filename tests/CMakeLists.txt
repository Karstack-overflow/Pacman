find_package(Qt6 REQUIRED COMPONENTS Test)

qt_add_executable(test_regeln test_regeln.cpp)
target_link_libraries(test_regeln PRIVATE pacman_regeln Qt6::Test)
add_test(NAME regeln COMMAND test_regeln)

qt_add_executable(test_oberflaeche test_oberflaeche.cpp)
target_link_libraries(test_oberflaeche PRIVATE pacman_oberflaeche Qt6::Test)
qt_import_plugins(test_oberflaeche EXCLUDE_BY_TYPE imageformats iconengines)
add_test(NAME oberflaeche COMMAND test_oberflaeche)
