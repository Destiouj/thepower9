# Pure-C bzip2 1.0.8 static library for Mac OS 9 & host builds.
add_library(tpt_bzip2 STATIC
    ${CMAKE_CURRENT_LIST_DIR}/bzip2/blocksort.c
    ${CMAKE_CURRENT_LIST_DIR}/bzip2/huffman.c
    ${CMAKE_CURRENT_LIST_DIR}/bzip2/crctable.c
    ${CMAKE_CURRENT_LIST_DIR}/bzip2/randtable.c
    ${CMAKE_CURRENT_LIST_DIR}/bzip2/compress.c
    ${CMAKE_CURRENT_LIST_DIR}/bzip2/decompress.c
    ${CMAKE_CURRENT_LIST_DIR}/bzip2/bzlib.c
)
target_include_directories(tpt_bzip2 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/bzip2)
target_compile_options(tpt_bzip2 PRIVATE -O2 -w)
