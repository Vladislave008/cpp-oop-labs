#pragma once

#include "criterion.h"
#include "repository.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

class LibraryCommands {
public:
    LibraryCommands(IRepository<Book>& books, IRepository<User>& users,
                    IRepository<Subscription>& subscriptions, const SubscriptionRegistry& types);

    void add_book(Book book);
    void update_book(Book book);
    bool remove_book(int id);
    std::size_t remove_books(const BookCriterion& criterion);
    void add_user(User user);
    void update_user(User user);
    bool remove_user(int id);
    void add_subscription(int id, int user_id, const std::string& type);
    void update_subscription(int id, int user_id, const std::string& type);
    bool remove_subscription(int id);

private:
    std::unique_ptr<Subscription> make_subscription(int id, int user_id,
                                                   const std::string& type, bool replacing) const;
    IRepository<Book>& _books;
    IRepository<User>& _users;
    IRepository<Subscription>& _subscriptions;
    const SubscriptionRegistry& _types;
};

struct SubscriptionInfo {
    int id;
    int user_id;
    std::string type;
    int monthly_price;
    int book_limit;
};

class LibraryQueries {
public:
    LibraryQueries(const IRepository<Book>& books, const IRepository<User>& users,
                   const IRepository<Subscription>& subscriptions);

    const Book* find_book(int id) const;
    const User* find_user(int id) const;
    const Subscription* find_subscription(int id) const;
    const Subscription* subscription_for_user(int user_id) const;
    std::vector<Book> books() const;
    std::vector<User> users() const;
    std::vector<SubscriptionInfo> subscriptions() const;
    std::vector<Book> select_books(const BookCriterion& criterion) const;
    std::size_t count_books(const BookCriterion& criterion) const;
    std::optional<double> average_rating() const;
    std::vector<Book> top_books(std::size_t count) const;
    bool can_access(int user_id, int book_id) const;

private:
    const IRepository<Book>& _books;
    const IRepository<User>& _users;
    const IRepository<Subscription>& _subscriptions;
};


class Library {
public:
    Library();
    Library(const Library&) = delete;
    Library& operator=(const Library&) = delete;
    Library(Library&&) = delete;
    Library& operator=(Library&&) = delete;

    LibraryCommands& commands() noexcept;
    const LibraryQueries& queries() const noexcept;
    SubscriptionRegistry& subscription_types() noexcept;
    CriterionRegistry& criteria() noexcept;
    const SubscriptionRegistry& subscription_types() const noexcept;
    const CriterionRegistry& criteria() const noexcept;

private:
    MapRepository<Book> _books;
    MapRepository<User> _users;
    MapRepository<Subscription> _subscriptions;
    SubscriptionRegistry _types;
    CriterionRegistry _criteria;
    LibraryCommands _commands;
    LibraryQueries _queries;
};
