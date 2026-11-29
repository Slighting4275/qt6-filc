cmake_minimum_required(VERSION 3.24)
project(filc_vulkan_loader_test LANGUAGES C)

find_package(Vulkan 1.4 REQUIRED)
add_executable(vulkan-loader-smoke main.c)
target_link_libraries(vulkan-loader-smoke PRIVATE Vulkan::Vulkan)

enable_testing()
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/empty-drivers")
add_test(NAME vulkan.loader COMMAND vulkan-loader-smoke)
set_property(TEST vulkan.loader PROPERTY ENVIRONMENT
    "VK_DRIVER_FILES=${CMAKE_CURRENT_BINARY_DIR}/empty-drivers" "VK_LOADER_LAYERS_DISABLE=~all~")
