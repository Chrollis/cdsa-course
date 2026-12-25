set(APP_SOURCES
    main.c
    app.h
    app.c
    app_ui.h
    app_ui.c
    app_util.h
    app_util.c
    app_expr.h
    app_expr.c
    app_huffman.h
    app_huffman.c
    app_map.h
    app_map.c
    term.h
    term.c
)

add_executable(cdsa_course ${APP_SOURCES})
target_link_libraries(cdsa_course PRIVATE cdsa_core)
cdsa_enable_warnings(cdsa_course)
