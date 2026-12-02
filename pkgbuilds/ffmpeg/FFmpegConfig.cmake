# The Xbox build ships these five static libraries as one package.
if(NOT TARGET FFmpeg::avutil)
    get_filename_component(_ffmpeg_prefix "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
    foreach(_ffmpeg_library IN ITEMS avutil swresample swscale avcodec avformat)
        add_library(FFmpeg::${_ffmpeg_library} STATIC IMPORTED)
        set_target_properties(FFmpeg::${_ffmpeg_library} PROPERTIES
            IMPORTED_LOCATION "${_ffmpeg_prefix}/lib/lib${_ffmpeg_library}.lib"
            INTERFACE_INCLUDE_DIRECTORIES "${_ffmpeg_prefix}/include")
    endforeach()

    # Match the public library dependencies in FFmpeg's pkg-config files.
    target_link_libraries(FFmpeg::swresample INTERFACE FFmpeg::avutil)
    target_link_libraries(FFmpeg::swscale INTERFACE FFmpeg::avutil)
    target_link_libraries(FFmpeg::avcodec INTERFACE FFmpeg::swresample FFmpeg::avutil)
    target_link_libraries(FFmpeg::avformat INTERFACE FFmpeg::avcodec FFmpeg::swresample FFmpeg::avutil)

    # NASM objects omit SafeSEH metadata. The final XBE does not use the Windows PE loader.
    target_link_options(FFmpeg::avutil INTERFACE /safeseh:no)

    unset(_ffmpeg_prefix)
    unset(_ffmpeg_library)
endif()

foreach(_ffmpeg_component IN LISTS FFmpeg_FIND_COMPONENTS)
    set(FFmpeg_${_ffmpeg_component}_FOUND FALSE)
    if(TARGET FFmpeg::${_ffmpeg_component})
        set(FFmpeg_${_ffmpeg_component}_FOUND TRUE)
    endif()
    if(FFmpeg_FIND_REQUIRED_${_ffmpeg_component} AND NOT FFmpeg_${_ffmpeg_component}_FOUND)
        set(FFmpeg_FOUND FALSE)
        set(FFmpeg_NOT_FOUND_MESSAGE "FFmpeg component '${_ffmpeg_component}' is unavailable on Xbox.")
        break()
    endif()
endforeach()

unset(_ffmpeg_component)
