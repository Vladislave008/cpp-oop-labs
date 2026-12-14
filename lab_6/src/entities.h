#pragma once

#include <string>
#include <string_view>

struct Book {
    int id;
    std::string title;
    std::string author;
    std::string genre;
    double rating;
    bool premium_only = false;
};

struct User {
    int id;
    std::string name;
    std::string email;
};

class Subscription {
public:
    Subscription(int id, int user_id);
    virtual ~Subscription() = default;

    int id() const noexcept;
    int user_id() const noexcept;
    virtual std::string_view type() const noexcept = 0;
    virtual int monthly_price() const noexcept = 0;
    virtual int book_limit() const noexcept = 0;
    virtual bool can_access(const Book& book) const noexcept = 0;

private:
    int _id;
    int _user_id;
};

class FreeSubscription final : public Subscription {
public:
    using Subscription::Subscription;
    std::string_view type() const noexcept override;
    int monthly_price() const noexcept override;
    int book_limit() const noexcept override;
    bool can_access(const Book& book) const noexcept override;

private:
    static constexpr int MONTHLY_PRICE = 0;
    static constexpr int BOOK_LIMIT = 3;
};

class PremiumSubscription final : public Subscription {
public:
    using Subscription::Subscription;
    std::string_view type() const noexcept override;
    int monthly_price() const noexcept override;
    int book_limit() const noexcept override;
    bool can_access(const Book& book) const noexcept override;

private:
    static constexpr int MONTHLY_PRICE = 499;
    static constexpr int BOOK_LIMIT = 100;
};

void validate(const Book& book);
void validate(const User& user);
