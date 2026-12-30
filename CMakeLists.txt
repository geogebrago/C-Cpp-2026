cmake_minimum_required(VERSION 3.21)
project(ccpp2026)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(p01_running_letter level1/p01_running_letter/main.cpp)
add_executable(p02_is_prime level1/p02_is_prime/main.cpp)
add_executable(p03_all_primes level1/p03_all_primes/main.cpp)
add_executable(p04_hanoi level1/p04_hanoi/main.cpp)
add_executable(p05_maze
        level1/p05_maze/main.cpp
        level1/p05_maze/main2.cpp)
add_executable(p06_push_boxes level1/p06_push_boxes/main.cpp)
configure_file(level1/p06_push_boxes/yi.txt ${CMAKE_CURRENT_BINARY_DIR}/yi.txt COPYONLY)
configure_file(level1/p06_push_boxes/er.txt ${CMAKE_CURRENT_BINARY_DIR}/er.txt COPYONLY)
configure_file(level1/p06_push_boxes/san.txt ${CMAKE_CURRENT_BINARY_DIR}/san.txt COPYONLY)
configure_file(level1/p06_push_boxes/score.txt ${CMAKE_CURRENT_BINARY_DIR}/score.txt COPYONLY)

add_executable(p07_linked_list level1/p07_linked_list/main.cpp)

add_executable(p08_warehouse level1/p08_warehouse/main.cpp)
configure_file(level1/p08_warehouse/goods.txt ${CMAKE_CURRENT_BINARY_DIR}/goods.txt COPYONLY)

add_executable(p09_safe_array_cpp  level1/p09_safe_array_cpp/main.cpp)

add_executable(p10_zoo_cpp  level1/p10_zoo_cpp/main.cpp)

add_executable(Skiplist_cpp level2/SkipList/SkipList.cpp)
add_executable(GA level2/GA/GA.cpp)
add_executable(NeuralNetwork level2/NeuralNetworks/NeturalNetwork.cpp)

configure_file(safe_input.h
        "${CMAKE_CURRENT_BINARY_DIR}/safe_input.h" COPYONLY)
set(FIVE_IN_A_ROW_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/five_in_a_row_source")
file(MAKE_DIRECTORY "${FIVE_IN_A_ROW_BUILD_DIR}")
configure_file("课程设计/Five in a Row/wuziqi.cpp"
        "${FIVE_IN_A_ROW_BUILD_DIR}/wuziqi.cpp" COPYONLY)
configure_file("课程设计/Five in a Row/test.cpp"
        "${FIVE_IN_A_ROW_BUILD_DIR}/grid4x4.cpp" COPYONLY)
foreach(FIVE_HEADER
        ai.h basic.h estimate.h minmax.h move.h opening.h vcf.h way.h win.h wuziqi.h)
    configure_file("课程设计/Five in a Row/${FIVE_HEADER}"
            "${FIVE_IN_A_ROW_BUILD_DIR}/${FIVE_HEADER}" COPYONLY)
endforeach()
add_executable(FiveInARow
        "${FIVE_IN_A_ROW_BUILD_DIR}/wuziqi.cpp"
)
if (WIN32)
    target_link_libraries(FiveInARow PRIVATE gdi32 user32)
    set_target_properties(FiveInARow PROPERTIES WIN32_EXECUTABLE TRUE)
    add_executable(Grid4x4 "${FIVE_IN_A_ROW_BUILD_DIR}/grid4x4.cpp")
    target_link_libraries(Grid4x4 PRIVATE gdi32 user32)
endif()
set_target_properties(FiveInARow PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/bin"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/bin"
)
configure_file(level2/NeuralNetworks/train.txt ${CMAKE_CURRENT_BINARY_DIR}/train.txt COPYONLY)
configure_file(level2/NeuralNetworks/test.txt ${CMAKE_CURRENT_BINARY_DIR}/test.txt COPYONLY)
configure_file(level2/NeuralNetworks/weights.txt ${CMAKE_CURRENT_BINARY_DIR}/weights.txt COPYONLY)

add_executable(pi level2/PI/pi.cpp)
if (WIN32)
    target_link_libraries(pi PRIVATE psapi)
endif()
