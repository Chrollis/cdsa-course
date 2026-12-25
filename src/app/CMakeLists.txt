set(APP_SOURCES
    main.c
    term.h
    term.c
)

add_executable(cdsa_course ${APP_SOURCES})
target_link_libraries(cdsa_course PRIVATE cdsa_core)
cdsa_enable_warnings(cdsa_course)
