group "default" {
  targets = ["nxdk"]
}

target "nxdk" {
  context   = "containers/nxdk"
  platforms = ["linux/amd64"]
  tags      = ["xbox-ci:nxdk"]

  no-cache-filter = ["xemu-release"]

  labels = {
    "dev.lizardbyte.image.variant" = "nxdk"
  }
}
