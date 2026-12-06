// SPDX-License-Identifier: GPL-3.0-or-later
#include "login_password_adoption.h"
#include <openssl/crypto.h>
#include <algorithm>
#include <cstring>

namespace qindaqt::keyring::service {
bool splitAdoptionFrame(SecureBuffer &frame, SecureBuffer &keyringPassword, SecureBuffer &signIn) {
    const auto bytes = frame.bytes();
    if (bytes.size() < 8 || std::memcmp(bytes.data(), "QKP1", 4) != 0) return false;
    const std::size_t oldSize = (std::size_t(bytes[4]) << 8U) | bytes[5];
    const std::size_t newSize = (std::size_t(bytes[6]) << 8U) | bytes[7];
    if (oldSize == 0 || oldSize > 4096 || newSize > 4096 || bytes.size() != 8 + oldSize + newSize) return false;
    SecureBuffer first(oldSize), second(newSize);
    std::copy_n(bytes.begin() + 8, oldSize, first.bytes().begin());
    std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(8 + oldSize), newSize, second.bytes().begin());
    keyringPassword = std::move(first);
    signIn = std::move(second);
    frame.clear();
    return true;
}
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
