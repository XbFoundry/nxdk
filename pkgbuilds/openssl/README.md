# OpenSSL

## Configure entropy on Xbox

OpenSSL obtains entropy for its default random number generator from the SDK's
`getentropy()` function. Register a cryptographically secure source with
`nxSetEntropySource()` before using TLS, generating keys, or calling OpenSSL's
random APIs. Initial seeding and reseeding fail when the application has not
registered a source or the source reports a failure.
