#pragma once

#include "entities.h"
#include "registry.h"

#include <string>

class BookCriterion {
public:
    virtual ~BookCriterion() = default;
    virtual bool matches(const Book& book) const = 0;
};

class GenreCriterion final : public BookCriterion {
public:
    explicit GenreCriterion(std::string genre);
    bool matches(const Book& book) const override;

private:
    std::string _genre;
};

class RatingCriterion final : public BookCriterion {
public:
    explicit RatingCriterion(double minimum);
    bool matches(const Book& book) const override;

private:
    double _minimum;
};

using CriterionRegistry = FactoryRegistry<BookCriterion, const std::string&>;
using SubscriptionRegistry = FactoryRegistry<Subscription, int, int>;

void register_defaults(SubscriptionRegistry& subscriptions, CriterionRegistry& criteria);
