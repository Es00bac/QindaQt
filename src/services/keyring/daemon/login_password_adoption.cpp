// SPDX-License-Identifier: GPL-3.0-or-later
#include "login_password_adoption.h"
#include <openssl/crypto.h>

namespace qindaqt::keyring::service {
void LoginPasswordAdoption::retain(QString collectionId, SecureBuffer token) {
    token_.clear();
    ++generation_;
    if (token.size() == 0) { collection_.clear(); return; }
    token_ = std::move(token);
    collection_ = std::move(collectionId);
}
void LoginPasswordAdoption::wipe() noexcept {
    if (pending()) ++generation_;
    token_.clear();
    collection_.clear();
}
bool LoginPasswordAdoption::matches(std::span<const unsigned char> password) const noexcept {
    return pending() && password.size() == token_.size()
        && CRYPTO_memcmp(password.data(), token_.bytes().data(), password.size()) == 0;
}
}
