#include "criterion.h"

#include <cmath>
#include <sstream>
#include <stdexcept>
#include <utility>

GenreCriterion::GenreCriterion(std::string genre) : _genre(std::move(genre)) {
    if (_genre.find_first_not_of(" \t\n\r\f\v") == std::string::npos) {
        throw std::invalid_argument("Genre must not be empty");
    }
}

bool GenreCriterion::matches(const Book& book) const { return book.genre == _genre; }

RatingCriterion::RatingCriterion(double minimum) : _minimum(minimum) {
    if (!std::isfinite(minimum) || minimum < 0.0 || minimum > 5.0) {
        throw std::invalid_argument("Minimum rating must be between 0 and 5");
    }
}

bool RatingCriterion::matches(const Book& book) const { return book.rating >= _minimum; }

namespace {
double parse_rating(const std::string& value) {
    std::istringstream input(value);
    double rating = 0;
    if (!(input >> rating) || !(input >> std::ws).eof()) {
        throw std::invalid_argument("Expected a rating between 0 and 5");
    }
    return rating;
}
}

void register_defaults(SubscriptionRegistry& subscriptions, CriterionRegistry& criteria) {
    subscriptions.add("free", "Free", "", [](int id, int user) { return std::make_unique<FreeSubscription>(id, user); });
    subscriptions.add("premium", "Premium", "", [](int id, int user) { return std::make_unique<PremiumSubscription>(id, user); });
    criteria.add("genre", "By genre", "Genre", [](const std::string& value) { return std::make_unique<GenreCriterion>(value); });
    criteria.add("rating", "By minimum rating", "Minimum rating [0..5]", [](const std::string& value) { return std::make_unique<RatingCriterion>(parse_rating(value)); });
}
