# Linux only: store ffmpeg/ffprobe inside the BinaryFetch executable.
target_sources(BinaryFetch PRIVATE "${OS_DIR}/core/bundled_ffmpeg.cpp")
set(FF_DIR "${DEPS}/Linux/ffmpeg")

if(EXISTS "${FF_DIR}/ffmpeg" AND EXISTS "${FF_DIR}/ffprobe")
    enable_language(ASM)
    set(asm "")
    set(ids "")
    foreach(tool ffmpeg ffprobe)
        string(APPEND asm
            ".section .rodata\n"
            ".global bf_${tool}_start\n.global bf_${tool}_end\n"
            "bf_${tool}_start:\n.incbin \"${FF_DIR}/${tool}\"\nbf_${tool}_end:\n")
        file(SHA256 "${FF_DIR}/${tool}" hash)
        string(APPEND ids "${hash}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${FF_DIR}/${tool}")
    endforeach()
    string(APPEND asm ".section .note.GNU-stack,\"\",%progbits\n")
    string(SHA256 id "${ids}")
    string(SUBSTRING "${id}" 0 12 id)

    set(asm_file "${CMAKE_CURRENT_BINARY_DIR}/generated/ffmpeg_blob.S")
    file(WRITE "${asm_file}" "${asm}")
    set_source_files_properties("${asm_file}" PROPERTIES
        OBJECT_DEPENDS "${FF_DIR}/ffmpeg;${FF_DIR}/ffprobe")
    target_sources(BinaryFetch PRIVATE "${asm_file}")
    target_compile_definitions(BinaryFetch PRIVATE
        BINARYFETCH_EMBEDDED_FFMPEG BINARYFETCH_FFMPEG_ID="${id}")
else()
    message(STATUS "FFmpeg not built; video will use ffmpeg from PATH")
endif()
