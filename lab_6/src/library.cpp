#include "library.h"

#include <algorithm>
#include <iterator>
#include <numeric>
#include <stdexcept>
#include <utility>

LibraryCommands::LibraryCommands(IRepository<Book>& books, IRepository<User>& users,
                                 IRepository<Subscription>& subscriptions,
                                 const SubscriptionRegistry& types)
    : _books(books), _users(users), _subscriptions(subscriptions), _types(types) {}

void LibraryCommands::add_book(Book book) {
    validate(book);
    const int id = book.id;
    _books.insert(id, std::make_unique<Book>(std::move(book)));
}

void LibraryCommands::update_book(Book book) {
    validate(book);
    const int id = book.id;
    _books.replace(id, std::make_unique<Book>(std::move(book)));
}

bool LibraryCommands::remove_book(int id) { return _books.erase(id); }

std::size_t LibraryCommands::remove_books(const BookCriterion& criterion) {
    const auto books = _books.all();
    std::vector<int> ids;
    for (const Book* book : books) {
        if (criterion.matches(*book)) {
            ids.push_back(book->id);
        }
    }
    std::for_each(ids.begin(), ids.end(), [this](int id) { _books.erase(id); });
    return ids.size();
}

void LibraryCommands::add_user(User user) {
    validate(user);
    const int id = user.id;
    _users.insert(id, std::make_unique<User>(std::move(user)));
}

void LibraryCommands::update_user(User user) {
    validate(user);
    const int id = user.id;
    _users.replace(id, std::make_unique<User>(std::move(user)));
}

bool LibraryCommands::remove_user(int id) {
    if (!_users.find(id)) {
        return false;
    }
    const auto subscriptions = _subscriptions.all();
    for (const auto* subscription : subscriptions) {
        if (subscription->user_id() == id) {
            _subscriptions.erase(subscription->id());
        }
    }
    return _users.erase(id);
}

std::unique_ptr<Subscription> LibraryCommands::make_subscription(
    int id, int user_id, const std::string& type, bool replacing) const {
    if (!_users.find(user_id)) {
        throw std::invalid_argument("Subscription owner does not exist");
    }
    const auto records = _subscriptions.all();
    const bool duplicate = std::any_of(records.begin(), records.end(), [=](const auto* record) {
        return record->user_id() == user_id && (!replacing || record->id() != id);
    });
    if (duplicate) {
        throw std::invalid_argument("User already has a subscription");
    }
    auto subscription = _types.create(type, id, user_id);
    if (subscription->id() != id || subscription->user_id() != user_id) {
        throw std::invalid_argument("Factory returned inconsistent subscription IDs");
    }
    return subscription;
}

void LibraryCommands::add_subscription(int id, int user_id, const std::string& type) {
    _subscriptions.insert(id, make_subscription(id, user_id, type, false));
}

void LibraryCommands::update_subscription(int id, int user_id, const std::string& type) {
    if (!_subscriptions.find(id)) {
        throw std::out_of_range("Subscription not found");
    }
    _subscriptions.replace(id, make_subscription(id, user_id, type, true));
}

bool LibraryCommands::remove_subscription(int id) { return _subscriptions.erase(id); }

LibraryQueries::LibraryQueries(const IRepository<Book>& books, const IRepository<User>& users,
                               const IRepository<Subscription>& subscriptions)
    : _books(books), _users(users), _subscriptions(subscriptions) {}

const Book* LibraryQueries::find_book(int id) const { return _books.find(id); }
const User* LibraryQueries::find_user(int id) const { return _users.find(id); }
const Subscription* LibraryQueries::find_subscription(int id) const { return _subscriptions.find(id); }

const Subscription* LibraryQueries::subscription_for_user(int user_id) const {
    const auto records = _subscriptions.all();
    const auto it = std::find_if(records.begin(), records.end(), [=](const auto* record) {
        return record->user_id() == user_id;
    });
    return it == records.end() ? nullptr : *it;
}

std::vector<Book> LibraryQueries::books() const {
    const auto records = _books.all();
    std::vector<Book> result;
    std::transform(records.begin(), records.end(), std::back_inserter(result),
                   [](const auto* book) { return *book; });
    return result;
}

std::vector<User> LibraryQueries::users() const {
    const auto records = _users.all();
    std::vector<User> result;
    std::transform(records.begin(), records.end(), std::back_inserter(result),
                   [](const auto* user) { return *user; });
    return result;
}

std::vector<SubscriptionInfo> LibraryQueries::subscriptions() const {
    const auto records = _subscriptions.all();
    std::vector<SubscriptionInfo> result;
    std::transform(records.begin(), records.end(), std::back_inserter(result), [](const auto* sub) {
        return SubscriptionInfo{sub->id(), sub->user_id(), std::string(sub->type()),
                                sub->monthly_price(), sub->book_limit()};
    });
    return result;
}

std::vector<Book> LibraryQueries::select_books(const BookCriterion& criterion) const {
    const auto records = books();
    std::vector<Book> result;
    std::copy_if(records.begin(), records.end(), std::back_inserter(result),
                 [&criterion](const Book& book) { return criterion.matches(book); });
    return result;
}

std::size_t LibraryQueries::count_books(const BookCriterion& criterion) const {
    const auto records = _books.all();
    return static_cast<std::size_t>(std::count_if(records.begin(), records.end(),
        [&criterion](const Book* book) { return criterion.matches(*book); }));
}

std::optional<double> LibraryQueries::average_rating() const {
    const auto records = _books.all();
    if (records.empty()) {
        return std::nullopt;
    }
    const double sum = std::accumulate(records.begin(), records.end(), 0.0,
        [](double total, const Book* book) { return total + book->rating; });
    return sum / static_cast<double>(records.size());
}

std::vector<Book> LibraryQueries::top_books(std::size_t count) const {
    auto result = books();
    std::sort(result.begin(), result.end(), [](const Book& left, const Book& right) {
        return left.rating != right.rating ? left.rating > right.rating : left.id < right.id;
    });
    if (count < result.size()) {
        result.resize(count);
    }
    return result;
}

bool LibraryQueries::can_access(int user_id, int book_id) const {
    const auto* book = _books.find(book_id);
    if (!_users.find(user_id) || !book) {
        throw std::out_of_range("User or book not found");
    }
    const auto* subscription = subscription_for_user(user_id);
    return subscription && subscription->can_access(*book);
}

Library::Library()
    : _commands(_books, _users, _subscriptions, _types),
      _queries(_books, _users, _subscriptions) {
    register_defaults(_types, _criteria);
}

LibraryCommands& Library::commands() noexcept { return _commands; }
const LibraryQueries& Library::queries() const noexcept { return _queries; }
SubscriptionRegistry& Library::subscription_types() noexcept { return _types; }
CriterionRegistry& Library::criteria() noexcept { return _criteria; }
const SubscriptionRegistry& Library::subscription_types() const noexcept { return _types; }
const CriterionRegistry& Library::criteria() const noexcept { return _criteria; }
