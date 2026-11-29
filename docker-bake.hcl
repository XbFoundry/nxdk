group "default" {
  targets = ["nxdk"]
}

target "nxdk" {
  context   = "containers/nxdk"
  platforms = ["linux/amd64"]
  tags      = ["xbox-ci:nxdk"]
  secret    = ["type=env,id=github_api_auth,env=GITHUB_API_AUTH"]

  no-cache-filter = ["xemu-release"]

  labels = {
    "dev.lizardbyte.image.variant" = "nxdk"
  }
}
