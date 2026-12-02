find_package(FFmpeg CONFIG REQUIRED COMPONENTS avformat swscale)

add_executable(ffmpeg-link main.c)
target_link_libraries(ffmpeg-link PRIVATE FFmpeg::avformat FFmpeg::swscale)
