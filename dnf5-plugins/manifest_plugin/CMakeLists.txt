# set gettext domain for translations
set(GETTEXT_DOMAIN dnf5_cmd_manifest)
add_definitions(-DGETTEXT_DOMAIN=\"${GETTEXT_DOMAIN}\")

file(GLOB MANIFEST_SOURCES *.cpp)
add_library(manifest_cmd_plugin MODULE ${MANIFEST_SOURCES})

set_target_properties(manifest_cmd_plugin PROPERTIES PREFIX "")

pkg_check_modules(LIBPKGMANIFEST REQUIRED libpkgmanifest>=0.6.0)
target_link_directories(manifest_cmd_plugin PRIVATE ${LIBPKGMANIFEST_LIBRARY_DIRS})
target_link_libraries(manifest_cmd_plugin PRIVATE pkgmanifest)

target_link_libraries(manifest_cmd_plugin PRIVATE dnf5 libdnf5 libdnf5-cli)

install(TARGETS manifest_cmd_plugin LIBRARY DESTINATION ${CMAKE_INSTALL_FULL_LIBDIR}/dnf5/plugins/)

add_subdirectory(po)
