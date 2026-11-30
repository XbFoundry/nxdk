# SDL

## Packages and Makefile modules

Install `sdl` for SDL3. Install `sdl_image` and `sdl_ttf` for the full
stack, including SDL3, libpng, libjpeg-turbo, zlib, and FreeType.

| Package     | Makefile module |
|-------------|-----------------|
| `sdl`       | `sdl3`          |
| `sdl_image` | `SDL3_image`    |
| `sdl_ttf`   | `SDL3_ttf`      |

Pass the modules you use through `NXDK_PACKAGES`. The `NXDK_SDL=y` Makefile
option selects `sdl3`. See the [SDL3 migration guide](https://wiki.libsdl.org/SDL3/README-migration)
when updating application code from SDL2.

## Xbox video and USB input

The Xbox video driver preserves an encoder mode selected with `XVideoSetMode`
when the SDL window requests the same dimensions. After changing the mode,
call `SDL_SetWindowSize` with the new dimensions to update SDL's window state.

Applications with their own USB keyboard and mouse driver can include
`<SDL3/SDL_xbox.h>` and call `SDL_SetXboxUSBInputCallbacks` on the main thread
before initializing SDL joystick or gamepad support. The first callback registers
the driver after USB and XID startup and before device enumeration. The second
drains reports on the main thread when SDL pumps events with video initialized.
Either callback is optional. Use `NXDK_USB_ENABLE_HID=y` if the application uses
xbdk's boot HID driver from the [USB package](../libusbohci/README.md).
