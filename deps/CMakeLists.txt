add_library(taiga-deps STATIC)

target_link_libraries(taiga-deps
	anime-relations
	anisthesia
	anitomy
	nstd
	semaver
	taiga-config
	utf8proc
)

add_subdirectory(anime-relations)
add_subdirectory(anisthesia)
# anisthesia is an interface library, so every target that links to it, even indirectly,
# would compile its sources again. Compile them once, into taiga-deps.
get_target_property(anisthesia_sources anisthesia INTERFACE_SOURCES)
set_property(TARGET anisthesia PROPERTY INTERFACE_SOURCES)
target_sources(taiga-deps PRIVATE ${anisthesia_sources})
add_subdirectory(anitomy)
add_subdirectory(nstd)
add_subdirectory(semaver)
# Statically linked into Taiga, so there is nothing to install
set(UTF8PROC_INSTALL OFF CACHE BOOL "Enable installation of utf8proc" FORCE)
add_subdirectory(utf8proc)
