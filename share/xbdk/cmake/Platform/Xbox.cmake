include(Platform/Generic)

# Xbox packages provide COFF static archives with a .lib suffix.
list(PREPEND CMAKE_FIND_LIBRARY_SUFFIXES ".lib")
list(REMOVE_DUPLICATES CMAKE_FIND_LIBRARY_SUFFIXES)
