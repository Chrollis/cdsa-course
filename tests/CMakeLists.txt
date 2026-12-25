function(cdsa_add_test name source)
    add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
    target_link_libraries(${name} PRIVATE cdsa_core)
    cdsa_enable_warnings(${name})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

cdsa_add_test(test_heap test_heap.c)
cdsa_add_test(test_huffman test_huffman.c)
cdsa_add_test(test_expr_parser test_expr_parser.c)
cdsa_add_test(test_expr_solver test_expr_solver.c)
cdsa_add_test(test_expr_lexer test_expr_lexer.c)
cdsa_add_test(test_map_file test_map_file.c)
target_compile_definitions(test_map_file PRIVATE
    TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
cdsa_add_test(test_map_obj test_map_obj.c)
cdsa_add_test(test_map_path test_map_path.c)
cdsa_add_test(test_vector test_vector.c)
cdsa_add_test(test_utils test_utils.c)

cdsa_add_test(test_huffman_file test_huffman_file.c)
