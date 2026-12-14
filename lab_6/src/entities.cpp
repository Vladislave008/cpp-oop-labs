#include "entities.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>

namespace {
bool blank(const std::string& value) {
    return std::all_of(value.begin(), value.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
    });
}
}

Subscription::Subscription(int id, int user_id) : _id(id), _user_id(user_id) {
    if (id <= 0 || user_id <= 0) {
        throw std::invalid_argument("Subscription and user IDs must be positive");
    }
}

int Subscription::id() const noexcept { return _id; }
int Subscription::user_id() const noexcept { return _user_id; }

std::string_view FreeSubscription::type() const noexcept { return "free"; }
int FreeSubscription::monthly_price() const noexcept { return MONTHLY_PRICE; }
int FreeSubscription::book_limit() const noexcept { return BOOK_LIMIT; }
bool FreeSubscription::can_access(const Book& book) const noexcept {
    return !book.premium_only;
}

std::string_view PremiumSubscription::type() const noexcept { return "premium"; }
int PremiumSubscription::monthly_price() const noexcept { return MONTHLY_PRICE; }
int PremiumSubscription::book_limit() const noexcept { return BOOK_LIMIT; }
bool PremiumSubscription::can_access(const Book&) const noexcept { return true; }

void validate(const Book& book) {
    if (book.id <= 0 || blank(book.title) || blank(book.author) || blank(book.genre)) {
        throw std::invalid_argument("Positive book ID, title, author and genre are required");
    }
    if (!std::isfinite(book.rating) || book.rating < 0.0 || book.rating > 5.0) {
        throw std::invalid_argument("Rating must be between 0 and 5");
    }
}

void validate(const User& user) {
    if (user.id <= 0 || blank(user.name) || blank(user.email)) {
        throw std::invalid_argument("Positive user ID, name and email are required");
    }
}
