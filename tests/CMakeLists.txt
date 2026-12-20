function(cdsa_add_test name source)
    add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    target_link_libraries(${name} PRIVATE cdsa_core)
    cdsa_enable_warnings(${name})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

cdsa_add_test(test_heap test_heap.c)
