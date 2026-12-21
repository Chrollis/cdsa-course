set(CORE_HEADERS
    include/utils.h
    include/heap.h
    include/huffman.h
    include/lexer.h
)

set(CORE_SOURCES
    utils.c
    heap.c
    huffman.c
    lexer.c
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
