group "default" {
  targets = ["xbdk", "xbdk-debug", "xemu"]
}

target "_xbdk" {
  context    = "."
  dockerfile = "containers/xbdk.dockerfile"
  platforms  = ["linux/amd64"]
}

target "xbdk" {
  inherits = ["_xbdk"]
  args = {
    buildparams = "CFLAGS=\"-O2 -flto -ffat-lto-objects\" CXXFLAGS=\"-O2 -flto -ffat-lto-objects\" ASFLAGS=\"-O2 -flto -ffat-lto-objects\""
    TEST_LTO    = "true"
  }
  labels = {
    "dev.lizardbyte.image.variant" = ""
  }
}

target "xbdk-debug" {
  inherits = ["_xbdk"]
  args = {
    buildparams = "DEBUG=y"
  }
  labels = {
    "dev.lizardbyte.image.variant" = "debug"
  }
}

target "xbox-packages" {
  inherits = ["_xbdk"]
  target   = "xbox-packages"
}

target "xemu" {
  context    = "containers"
  dockerfile = "xbox.dockerfile"
  platforms  = ["linux/amd64"]
  secret     = ["type=env,id=github_api_auth,env=GITHUB_API_AUTH"]

  no-cache-filter = ["xemu-release"]

  labels = {
    "dev.lizardbyte.image.variant" = "xbox"
  }
}

# The shared workflow sets registry names on the xemu image exporter.
target "xbox" {
  inherits = ["xemu"]
  tags     = ["xbdk-ci:xbox"]
}
