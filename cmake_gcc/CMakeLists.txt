# Define minimal required version of CMake.
cmake_minimum_required(VERSION "3.25")

# Project definition
project(
	bgm220_le_coded_phy_light5
	VERSION 1.0
	LANGUAGES C CXX ASM
)

# Include the definition of the slc_bgm220_le_coded_phy_light5 target,
# which contains the content of the SLC project
include(bgm220_le_coded_phy_light5.cmake)

add_executable(bgm220_le_coded_phy_light5
    ../light5.c
)

target_include_directories(bgm220_le_coded_phy_light5 PUBLIC
    # Add additional include paths here
)

target_compile_definitions(bgm220_le_coded_phy_light5 PUBLIC
    # Add additional macros here
)

target_compile_options(bgm220_le_coded_phy_light5 PUBLIC
    # Set additional compiler flags here
)

target_link_options(bgm220_le_coded_phy_light5 PUBLIC
    # Set additional linker flags here
    "-u_printf_float"
)

# Link with the content defined in the SLC project
target_link_libraries(bgm220_le_coded_phy_light5 PRIVATE
    slc
)

# Include managed project content if available
include(bgm220_le_coded_phy_light5_project.cmake OPTIONAL RESULT_VARIABLE managed_project)
if(managed_project)
    message(STATUS "Using managed project content from ${managed_project}")
endif()

# Force the gcc linker command
set_target_properties(bgm220_le_coded_phy_light5 PROPERTIES LINKER_LANGUAGE C)

# Create .bin, .hex and .s37 artifacts after building the project
add_custom_command(TARGET bgm220_le_coded_phy_light5
    POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_SREC_CMD} "$<TARGET_FILE:bgm220_le_coded_phy_light5>" "$<TARGET_FILE_DIR:bgm220_le_coded_phy_light5>/$<TARGET_FILE_BASE_NAME:bgm220_le_coded_phy_light5>.s37"
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_IHEX_CMD} "$<TARGET_FILE:bgm220_le_coded_phy_light5>" "$<TARGET_FILE_DIR:bgm220_le_coded_phy_light5>/$<TARGET_FILE_BASE_NAME:bgm220_le_coded_phy_light5>.hex"
    COMMAND ${CMAKE_OBJCOPY} ${OBJCOPY_BIN_CMD}  "$<TARGET_FILE:bgm220_le_coded_phy_light5>" "$<TARGET_FILE_DIR:bgm220_le_coded_phy_light5>/$<TARGET_FILE_BASE_NAME:bgm220_le_coded_phy_light5>.bin" 
)

# Run post-build pipeline to perform additional post-processing
if(post_build_command)
add_custom_command(TARGET bgm220_le_coded_phy_light5
    POST_BUILD
    WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/..
    COMMAND ${post_build_command}
)
endif()