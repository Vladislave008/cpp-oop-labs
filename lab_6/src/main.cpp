#include "library.h"

#include <algorithm>
#include <exception>
#include <format>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {
struct InputClosed {};

std::string read_line(const std::string& prompt) {
    std::cout << prompt << ": ";
    std::string value;
    if (!std::getline(std::cin, value)) {
        throw InputClosed{};
    }
    return value;
}

template <typename T>
T read_number(const std::string& prompt) {
    std::istringstream input(read_line(prompt));
    T value{};
    if (!(input >> value) || !(input >> std::ws).eof()) {
        throw std::invalid_argument("Expected a number without trailing text");
    }
    return value;
}

void print(const Book& book) {
    std::cout << book.id << " | " << book.title << " | " << book.author << " | "
              << book.genre << " | rating=" << std::format("{}", book.rating)
              << " | " << (book.premium_only ? "premium" : "public") << '\n';
}

void print(const User& user) {
    std::cout << user.id << " | " << user.name << " | " << user.email << '\n';
}

void print(const SubscriptionInfo& sub) {
    std::cout << sub.id << " | user=" << sub.user_id << " | " << sub.type
              << " | RUB/month=" << sub.monthly_price << " | book limit=" << sub.book_limit << '\n';
}

void print(const Subscription& sub) {
    print(SubscriptionInfo{sub.id(), sub.user_id(), std::string(sub.type()),
                           sub.monthly_price(), sub.book_limit()});
}

template <typename T>
void print_records(const std::vector<T>& records) {
    std::cout << "Records: " << records.size() << '\n';
    std::for_each(records.begin(), records.end(), [](const auto& record) { print(record); });
}

template <typename T>
void print_found(const T* record) {
    if (record) {
        print(*record);
    } else {
        std::cout << "Record not found\n";
    }
}

Book read_book() {
    const int id = read_number<int>("Book ID");
    auto title = read_line("Title");
    auto author = read_line("Author");
    auto genre = read_line("Genre (exact match, case-sensitive)");
    const double rating = read_number<double>("Rating [0..5]");
    const int premium = read_number<int>("Premium only [0/1]");
    if (premium != 0 && premium != 1) {
        throw std::invalid_argument("Premium flag must be 0 or 1");
    }
    return {id, std::move(title), std::move(author), std::move(genre), rating, premium == 1};
}

User read_user() {
    const int id = read_number<int>("User ID");
    auto name = read_line("Name");
    auto email = read_line("Email");
    return {id, std::move(name), std::move(email)};
}

template <typename Registry>
std::string choose_registered(const Registry& registry) {
    std::for_each(registry.entries().begin(), registry.entries().end(), [](const auto& entry) {
        std::cout << "  " << entry.first << " - " << entry.second.label << '\n';
    });
    auto key = read_line("Type key");
    if (!registry.entries().contains(key)) {
        throw std::invalid_argument("Unknown registered type: " + key);
    }
    return key;
}

std::unique_ptr<BookCriterion> read_criterion(const Library& library) {
    const auto key = choose_registered(library.criteria());
    const auto value = read_line(library.criteria().entries().at(key).prompt);
    return library.criteria().create(key, value);
}

template <typename List, typename Find, typename Save, typename Remove>
void manage_table(const char* name, List list, Find find, Save save, Remove remove) {
    while (true) {
        std::cout << '\n' << name << ": 1 List | 2 Find by ID | 3 Create | 4 Update | 5 Delete | 0 Back\n";
        const int action = read_number<int>("Action");
        switch (action) {
        case 0: return;
        case 1: list(); break;
        case 2: find(read_number<int>("ID")); break;
        case 3: save(false); std::cout << "Created\n"; break;
        case 4: save(true); std::cout << "Updated\n"; break;
        case 5:
            std::cout << (remove(read_number<int>("ID")) ? "Deleted\n" : "Record not found\n");
            break;
        default: throw std::invalid_argument("Unknown menu action");
        }
    }
}

void manage_books(Library& library) {
    manage_table("Books",
        [&] { print_records(library.queries().books()); },
        [&](int id) { print_found(library.queries().find_book(id)); },
        [&](bool update) {
            auto book = read_book();
            if (update) { library.commands().update_book(std::move(book)); }
            else { library.commands().add_book(std::move(book)); }
        },
        [&](int id) { return library.commands().remove_book(id); });
}

void manage_users(Library& library) {
    manage_table("Users",
        [&] { print_records(library.queries().users()); },
        [&](int id) { print_found(library.queries().find_user(id)); },
        [&](bool update) {
            auto user = read_user();
            if (update) { library.commands().update_user(std::move(user)); }
            else { library.commands().add_user(std::move(user)); }
        },
        [&](int id) { return library.commands().remove_user(id); });
}

void manage_subscriptions(Library& library) {
    manage_table("Subscriptions",
        [&] { print_records(library.queries().subscriptions()); },
        [&](int id) { print_found(library.queries().find_subscription(id)); },
        [&](bool update) {
            const int id = read_number<int>("Subscription ID");
            const int user_id = read_number<int>("Owner user ID");
            const auto type = choose_registered(library.subscription_types());
            if (update) { library.commands().update_subscription(id, user_id, type); }
            else { library.commands().add_subscription(id, user_id, type); }
        },
        [&](int id) { return library.commands().remove_subscription(id); });
}

void seed(Library& library) {
    auto& commands = library.commands();
    commands.add_book({1, "The Hobbit", "J. R. R. Tolkien", "fantasy", 4.8, false});
    commands.add_book({2, "Dune", "Frank Herbert", "sci-fi", 4.9, true});
    commands.add_book({3, "The Martian", "Andy Weir", "sci-fi", 4.6, false});
    commands.add_book({4, "Clean Code", "Robert Martin", "programming", 4.3, true});
    commands.add_user({1, "Alice", "alice@example.com"});
    commands.add_user({2, "Bob", "bob@example.com"});
    commands.add_subscription(1, 1, "free");
    commands.add_subscription(2, 2, "premium");
}

void demo(Library& library) {
    print_records(library.queries().books());
    print_records(library.queries().users());
    print_records(library.queries().subscriptions());
    const auto genre = library.criteria().create("genre", "sci-fi");
    print_records(library.queries().select_books(*genre));
    const auto rating = library.criteria().create("rating", "4.8");
    std::cout << "Rating >= 4.8: " << library.queries().count_books(*rating) << '\n';
    std::cout << "Average rating: " << *library.queries().average_rating() << '\n';
    std::cout << "Top 2:\n";
    print_records(library.queries().top_books(2));
    std::cout << "Free access to Dune: " << library.queries().can_access(1, 2) << '\n';
    std::cout << "Premium access to Dune: " << library.queries().can_access(2, 2) << '\n';
    library.commands().update_subscription(1, 1, "premium");
    std::cout << "Access after upgrade: " << library.queries().can_access(1, 2) << '\n';
    std::cout << "Removed sci-fi books: " << library.commands().remove_books(*genre) << '\n';
    print_records(library.queries().books());
}

void run(Library& library) {
    while (true) {
        std::cout << "\nElectronic library\n"
                     "1 Books (CRUD)\n2 Users (CRUD)\n3 Subscriptions (CRUD)\n"
                     "4 Select books by criterion\n5 Count books by criterion\n"
                     "6 Average book rating\n7 Top-N books by rating\n"
                     "8 Delete books by criterion\n9 Check access to a book\n0 Exit\n";
        try {
            const int action = read_number<int>("Action");
            switch (action) {
            case 0: return;
            case 1: manage_books(library); break;
            case 2: manage_users(library); break;
            case 3: manage_subscriptions(library); break;
            case 4: {
                const auto criterion = read_criterion(library);
                print_records(library.queries().select_books(*criterion));
                break;
            }
            case 5: {
                const auto criterion = read_criterion(library);
                std::cout << "Count: " << library.queries().count_books(*criterion) << '\n';
                break;
            }
            case 6: {
                const auto average = library.queries().average_rating();
                if (average) { std::cout << "Average rating: " << *average << '\n'; }
                else { std::cout << "No books\n"; }
                break;
            }
            case 7: {
                const int count = read_number<int>("N (non-negative)");
                if (count < 0) { throw std::invalid_argument("N must be non-negative"); }
                print_records(library.queries().top_books(static_cast<std::size_t>(count)));
                break;
            }
            case 8: {
                const auto criterion = read_criterion(library);
                std::cout << "Deleted: " << library.commands().remove_books(*criterion) << '\n';
                break;
            }
            case 9: {
                const int user = read_number<int>("User ID");
                const int book = read_number<int>("Book ID");
                std::cout << (library.queries().can_access(user, book) ? "Access granted\n" : "Access denied\n");
                break;
            }
            default: throw std::invalid_argument("Unknown menu action");
            }
        } catch (const std::exception& error) {
            std::cout << "Error: " << error.what() << '\n';
        }
    }
}
}

int main(int argc, char* argv[]) {
    try {
        Library library;
        const std::string_view option = argc > 1 ? argv[1] : "";
        if (argc > 2 || (!option.empty() && option != "--empty" && option != "--demo")) {
            std::cerr << "Usage: lab_6 [--empty | --demo]\n";
            return 1;
        }
        std::cout << std::fixed << std::setprecision(2);
        if (option != "--empty") {
            seed(library);
        }
        if (option == "--demo") { demo(library); }
        else { run(library); }
    } catch (const InputClosed&) {
        std::cout << "\nInput closed\n";
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
