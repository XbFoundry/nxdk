group "default" {
  targets = ["xbox"]
}

target "xbox" {
  context   = "containers/xbox"
  platforms = ["linux/amd64"]
  tags      = ["xbdk-ci:xbox"]
  secret    = ["type=env,id=github_api_auth,env=GITHUB_API_AUTH"]

  no-cache-filter = ["xemu-release"]

  labels = {
    "dev.lizardbyte.image.variant" = "xbox"
  }
}
