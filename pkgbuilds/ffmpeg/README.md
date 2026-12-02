# FFmpeg

Install the `ffmpeg` Xbox package. With the installed XBDK CMake toolchain,
import the libraries you use as targets.

```cmake
find_package(FFmpeg CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE FFmpeg::avcodec FFmpeg::swscale)
```

The package exports `FFmpeg::avcodec`, `FFmpeg::avformat`, `FFmpeg::avutil`,
`FFmpeg::swresample`, and `FFmpeg::swscale`. The targets include their
transitive library dependencies. Each library also has a `lib*` pkg-config
module for other build systems.
