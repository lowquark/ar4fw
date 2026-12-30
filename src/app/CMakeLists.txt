add_executable(ar4fw
    ${CMAKE_CURRENT_LIST_DIR}/main.c
    ${CMAKE_CURRENT_LIST_DIR}/app.c
)

target_link_libraries(ar4fw PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,freertos_mimxrt1062>" "$<LINK_LIBRARY:WHOLE_ARCHIVE,hw_teensy41>")

target_link_options(ar4fw PRIVATE
    -Wl,-Map=$<TARGET_FILE_DIR:ar4fw>/ar4fw.map
    -Wl,--print-memory-usage
)

set_target_properties(ar4fw PROPERTIES
    SUFFIX .elf
)

add_custom_command(TARGET ar4fw POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:ar4fw> $<TARGET_FILE_DIR:ar4fw>/ar4fw.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:ar4fw>
    COMMENT "Generating ar4fw.hex"
)
