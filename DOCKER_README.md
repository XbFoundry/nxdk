# xbdk

xbdk is the XbFoundry software development kit for the original Xbox.

| Bake target  | Image                                             |
| ------------ | ------------------------------------------------- |
| `xbdk`       | Release SDK                                       |
| `xbdk-debug` | Debug SDK                                         |
| `xbox`       | xemu and the tools used by the Xbox package tests |

Build the release SDK image from a recursive xbdk checkout.

```sh
docker buildx bake --load --set xbdk.tags=xbdk:local xbdk
```

To build a Makefile-based Xbox project, run this command from its source directory.

```sh
docker run --rm --mount "type=bind,source=$PWD,target=/usr/src/app" xbdk:local make
```

The container user has UID and GID 1000. If your project directory needs a
different user to write build outputs, pass `--user UID:GID` to `docker run`.

See the [xbdk documentation](https://github.com/XbFoundry/xbdk) for SDK usage
and the [guest test instructions](https://github.com/XbFoundry/xbdk/tree/master/tests/googletest)
for running tests in xemu.
