// SPDX-License-Identifier: MIT

#pragma once

#include <array>
#include <string>
#include <string_view>

class BearerToken {
  public:
    // Return a screen message on failure. Keep the active verifier if saving fails.
    const char *load_or_create(std::string &issued);
    const char *regenerate(std::string &issued);
    bool configured() const { return configured_; }
    bool matches(std::string_view candidate) const;

  private:
    static constexpr size_t SALT_SIZE = 16;
    static constexpr size_t DIGEST_SIZE = 32;
    using Record = std::array<unsigned char, SALT_SIZE + DIGEST_SIZE>;

    static bool derive(std::string_view candidate, const Record &record, unsigned char *digest);
    const char *install(Record &replacement, std::string_view candidate);

    Record verifier_{};
    bool configured_ = false;
};

void discard_token(std::string &token);
