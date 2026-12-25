set(CORE_HEADERS
    include/utils.h
    include/heap.h
    include/huffman_tree.h
    include/huffman_file.h
    include/expr_error.h
    include/expr_lexer.h
    include/expr_parser.h
    include/expr_solver.h
    include/list.h
    include/vector.h
    include/map_obj.h
    include/map_file.h
    include/map_path.h
)

set(CORE_SOURCES
    utils.c
    heap.c
    huffman_tree.c
    huffman_file.c
    expr_error.c
    expr_lexer.c
    expr_parser.c
    expr_solver.c
    list.c
    vector.c
    map_obj.c
    map_file.c
    map_path.c
)

add_library(cdsa_core STATIC
    ${CORE_HEADERS}
    ${CORE_SOURCES}
)

target_include_directories(cdsa_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if(NOT WIN32)
    target_link_libraries(cdsa_core PUBLIC m)
endif()

cdsa_enable_warnings(cdsa_core)
