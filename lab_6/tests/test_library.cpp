#include "library.h"

#include <gtest/gtest.h>

#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
class LibraryTest : public ::testing::Test {
protected:
    Library library;

    void SetUp() override {
        auto& commands = library.commands();
        commands.add_book({1, "Dune", "Frank Herbert", "sci-fi", 4.8, true});
        commands.add_book({2, "The Hobbit", "J. R. R. Tolkien", "fantasy", 4.8, false});
        commands.add_book({3, "The Martian", "Andy Weir", "sci-fi", 4.2, false});
        commands.add_book({4, "Clean Code", "Robert Martin", "programming", 3.0, true});
        commands.add_user({1, "Alice", "alice@example.com"});
        commands.add_user({2, "Bob", "bob@example.com"});
        commands.add_user({3, "Carol", "carol@example.com"});
    }
};

TEST_F(LibraryTest, BookCrudAndIndependentSnapshot) {
    auto& commands = library.commands();
    const auto& queries = library.queries();
    const auto snapshot = queries.books();
    commands.add_book({5, "Solaris", "Stanislaw Lem", "sci-fi", 4.6});
    ASSERT_NE(queries.find_book(5), nullptr);
    EXPECT_EQ(queries.find_book(5)->title, "Solaris");
    commands.update_book({5, "Solaris, revised", "Stanislaw Lem", "sci-fi", 4.9, true});
    EXPECT_EQ(queries.find_book(5)->rating, 4.9);
    EXPECT_TRUE(queries.find_book(5)->premium_only);
    EXPECT_TRUE(commands.remove_book(5));
    EXPECT_EQ(queries.find_book(5), nullptr);
    EXPECT_EQ(snapshot.size(), 4U);
    EXPECT_EQ(snapshot.front().title, "Dune");
}

TEST_F(LibraryTest, UserCrudKeepsSubscriptionAssociation) {
    auto& commands = library.commands();
    commands.add_user({4, "Dave", "dave@example.com"});
    commands.add_subscription(10, 4, "free");
    commands.update_user({4, "David", "david@example.com"});
    ASSERT_NE(library.queries().find_user(4), nullptr);
    EXPECT_EQ(library.queries().find_user(4)->name, "David");
    ASSERT_NE(library.queries().subscription_for_user(4), nullptr);
    EXPECT_EQ(library.queries().subscription_for_user(4)->id(), 10);
    EXPECT_EQ(library.queries().users().size(), 4U);
    EXPECT_TRUE(commands.remove_user(4));
    EXPECT_EQ(library.queries().find_user(4), nullptr);
}

TEST_F(LibraryTest, InvalidRecordsAreRejectedWithoutChangingTables) {
    auto& commands = library.commands();
    EXPECT_THROW(commands.add_book({0, "Title", "Author", "genre", 3}), std::invalid_argument);
    EXPECT_THROW(commands.add_book({5, "  ", "Author", "genre", 3}), std::invalid_argument);
    EXPECT_THROW(commands.add_book({5, "Title", "", "genre", 3}), std::invalid_argument);
    EXPECT_THROW(commands.add_book({5, "Title", "Author", "", 3}), std::invalid_argument);
    EXPECT_THROW(commands.add_book({5, "Title", "Author", "genre", -1}), std::invalid_argument);
    EXPECT_THROW(commands.update_book({1, "Title", "Author", "genre", 5.1}), std::invalid_argument);
    EXPECT_THROW(commands.add_book({5, "Title", "Author", "genre",
        std::numeric_limits<double>::quiet_NaN()}), std::invalid_argument);
    EXPECT_THROW(commands.add_user({-1, "Dave", "mail"}), std::invalid_argument);
    EXPECT_THROW(commands.add_user({4, "\t", "mail"}), std::invalid_argument);
    EXPECT_THROW(commands.update_user({1, "Name", ""}), std::invalid_argument);
    EXPECT_EQ(library.queries().books().size(), 4U);
    EXPECT_EQ(library.queries().find_book(1)->rating, 4.8);
    EXPECT_EQ(library.queries().find_user(1)->name, "Alice");
}

TEST_F(LibraryTest, MissingIdsHaveDefinedBehavior) {
    auto& commands = library.commands();
    const auto& queries = library.queries();
    EXPECT_EQ(queries.find_book(99), nullptr);
    EXPECT_EQ(queries.find_user(99), nullptr);
    EXPECT_EQ(queries.find_subscription(99), nullptr);
    EXPECT_FALSE(commands.remove_book(99));
    EXPECT_FALSE(commands.remove_user(99));
    EXPECT_FALSE(commands.remove_subscription(99));
    EXPECT_THROW(commands.update_book({99, "Title", "Author", "genre", 3}), std::out_of_range);
    EXPECT_THROW(commands.update_user({99, "User", "mail"}), std::out_of_range);
    EXPECT_THROW(commands.update_subscription(99, 1, "free"), std::out_of_range);
    EXPECT_THROW(queries.can_access(99, 1), std::out_of_range);
    EXPECT_THROW(queries.can_access(1, 99), std::out_of_range);
    EXPECT_FALSE(queries.can_access(1, 2));
}

TEST_F(LibraryTest, DuplicateIdsDoNotOverwriteRecords) {
    auto& commands = library.commands();
    EXPECT_THROW(commands.add_book({1, "Other", "Author", "genre", 1}), std::invalid_argument);
    EXPECT_THROW(commands.add_user({1, "Other", "mail"}), std::invalid_argument);
    commands.add_subscription(10, 1, "free");
    EXPECT_THROW(commands.add_subscription(10, 2, "premium"), std::invalid_argument);
    EXPECT_EQ(library.queries().find_book(1)->title, "Dune");
    EXPECT_EQ(library.queries().find_user(1)->name, "Alice");
    EXPECT_EQ(library.queries().find_subscription(10)->user_id(), 1);
}

TEST_F(LibraryTest, SubscriptionTypesHaveDifferentBehavior) {
    library.commands().add_subscription(10, 1, "free");
    library.commands().add_subscription(20, 2, "premium");
    const auto& queries = library.queries();
    const auto* free = queries.find_subscription(10);
    const auto* premium = queries.find_subscription(20);
    ASSERT_NE(free, nullptr);
    ASSERT_NE(premium, nullptr);
    EXPECT_EQ(free->monthly_price(), 0);
    EXPECT_EQ(premium->monthly_price(), 499);
    EXPECT_EQ(free->book_limit(), 3);
    EXPECT_EQ(premium->book_limit(), 100);
    EXPECT_FALSE(queries.can_access(1, 1));
    EXPECT_TRUE(queries.can_access(1, 2));
    EXPECT_TRUE(queries.can_access(2, 1));
    EXPECT_TRUE(queries.can_access(2, 2));
}

TEST_F(LibraryTest, SubscriptionCanBeUpgradedReassignedAndRemoved) {
    auto& commands = library.commands();
    const auto& queries = library.queries();
    commands.add_subscription(10, 1, "free");
    commands.update_subscription(10, 1, "premium");
    EXPECT_TRUE(queries.can_access(1, 1));
    EXPECT_EQ(queries.find_subscription(10)->type(), "premium");
    commands.update_subscription(10, 2, "free");
    EXPECT_EQ(queries.subscription_for_user(1), nullptr);
    ASSERT_NE(queries.subscription_for_user(2), nullptr);
    EXPECT_EQ(queries.subscription_for_user(2)->id(), 10);
    const auto snapshot = queries.subscriptions();
    ASSERT_EQ(snapshot.size(), 1U);
    EXPECT_EQ(snapshot[0].user_id, 2);
    EXPECT_TRUE(commands.remove_subscription(10));
    EXPECT_EQ(queries.find_subscription(10), nullptr);
    EXPECT_FALSE(queries.can_access(2, 2));
    EXPECT_EQ(snapshot[0].type, "free");
}

TEST_F(LibraryTest, SubscriptionRequiresExistingOwnerAndUniqueAssociation) {
    auto& commands = library.commands();
    EXPECT_THROW(commands.add_subscription(10, 99, "free"), std::invalid_argument);
    EXPECT_THROW(commands.add_subscription(0, 1, "free"), std::invalid_argument);
    EXPECT_THROW(commands.add_subscription(10, 1, "missing"), std::invalid_argument);
    commands.add_subscription(10, 1, "free");
    commands.add_subscription(20, 2, "premium");
    EXPECT_THROW(commands.add_subscription(30, 1, "premium"), std::invalid_argument);
    EXPECT_THROW(commands.update_subscription(10, 2, "premium"), std::invalid_argument);
    EXPECT_THROW(commands.update_subscription(10, 99, "premium"), std::invalid_argument);
    EXPECT_THROW(commands.update_subscription(10, 1, "missing"), std::invalid_argument);
    EXPECT_EQ(library.queries().subscriptions().size(), 2U);
    EXPECT_EQ(library.queries().find_subscription(10)->type(), "free");
    EXPECT_EQ(library.queries().find_subscription(10)->user_id(), 1);
}

TEST_F(LibraryTest, RemovingUserCascadesOnlyTheirSubscription) {
    auto& commands = library.commands();
    commands.add_subscription(10, 1, "free");
    commands.add_subscription(20, 2, "premium");
    EXPECT_TRUE(commands.remove_user(1));
    EXPECT_EQ(library.queries().find_subscription(10), nullptr);
    EXPECT_EQ(library.queries().subscription_for_user(1), nullptr);
    EXPECT_NE(library.queries().find_subscription(20), nullptr);
    EXPECT_EQ(library.queries().books().size(), 4U);
    EXPECT_FALSE(commands.remove_user(1));
}

TEST_F(LibraryTest, GenreSearchIsExactAndDoesNotChangeData) {
    const auto criterion = library.criteria().create("genre", "sci-fi");
    const auto selected = library.queries().select_books(*criterion);
    ASSERT_EQ(selected.size(), 2U);
    EXPECT_EQ(selected[0].id, 1);
    EXPECT_EQ(selected[1].id, 3);
    EXPECT_TRUE(library.queries().select_books(GenreCriterion("SCI-FI")).empty());
    EXPECT_EQ(library.queries().books().size(), 4U);
}

TEST_F(LibraryTest, RatingSearchIncludesBoundaryAndValidatesInput) {
    const auto criterion = library.criteria().create("rating", "4.8");
    const auto selected = library.queries().select_books(*criterion);
    ASSERT_EQ(selected.size(), 2U);
    EXPECT_EQ(selected[0].id, 1);
    EXPECT_EQ(selected[1].id, 2);
    EXPECT_EQ(library.queries().count_books(RatingCriterion(0)), 4U);
    EXPECT_EQ(library.queries().count_books(RatingCriterion(5)), 0U);
    EXPECT_THROW(RatingCriterion(-0.1), std::invalid_argument);
    EXPECT_THROW(RatingCriterion(5.1), std::invalid_argument);
    EXPECT_THROW(RatingCriterion(std::numeric_limits<double>::infinity()), std::invalid_argument);
    EXPECT_THROW(library.criteria().create("rating", "4.2junk"), std::invalid_argument);
    EXPECT_THROW(library.criteria().create("rating", "nan"), std::invalid_argument);
    EXPECT_THROW(library.criteria().create("rating", ""), std::invalid_argument);
}

TEST_F(LibraryTest, CountAndAverageHandleNonemptyAndEmptyLibraries) {
    EXPECT_EQ(library.queries().count_books(GenreCriterion("sci-fi")), 2U);
    ASSERT_TRUE(library.queries().average_rating().has_value());
    EXPECT_DOUBLE_EQ(*library.queries().average_rating(), 4.2);
    Library empty;
    EXPECT_FALSE(empty.queries().average_rating().has_value());
    EXPECT_EQ(empty.queries().count_books(RatingCriterion(0)), 0U);
    EXPECT_TRUE(empty.queries().select_books(GenreCriterion("sci-fi")).empty());
    EXPECT_TRUE(empty.queries().users().empty());
    EXPECT_TRUE(empty.queries().subscriptions().empty());
}

TEST_F(LibraryTest, TopNHandlesTiesZeroOversizedAndEmptyResult) {
    const auto top = library.queries().top_books(3);
    ASSERT_EQ(top.size(), 3U);
    EXPECT_EQ(top[0].id, 1);
    EXPECT_EQ(top[1].id, 2);
    EXPECT_EQ(top[2].id, 3);
    EXPECT_TRUE(library.queries().top_books(0).empty());
    EXPECT_EQ(library.queries().top_books(100).size(), 4U);
    EXPECT_TRUE(Library().queries().top_books(2).empty());
}

TEST_F(LibraryTest, BulkDeletionUsesCriterionAndLeavesSnapshotsValid) {
    const auto snapshot = library.queries().select_books(GenreCriterion("sci-fi"));
    EXPECT_EQ(library.commands().remove_books(GenreCriterion("sci-fi")), 2U);
    EXPECT_EQ(library.commands().remove_books(GenreCriterion("sci-fi")), 0U);
    EXPECT_EQ(library.queries().find_book(1), nullptr);
    EXPECT_EQ(library.queries().find_book(3), nullptr);
    EXPECT_NE(library.queries().find_book(2), nullptr);
    EXPECT_EQ(library.queries().users().size(), 3U);
    EXPECT_EQ(snapshot[0].title, "Dune");
    EXPECT_EQ(snapshot[1].title, "The Martian");
}

class StudentSubscription final : public Subscription {
public:
    using Subscription::Subscription;
    std::string_view type() const noexcept override { return "student"; }
    int monthly_price() const noexcept override { return 99; }
    int book_limit() const noexcept override { return 10; }
    bool can_access(const Book& book) const noexcept override {
        return !book.premium_only || book.genre == "programming";
    }
};

class AuthorCriterion final : public BookCriterion {
public:
    explicit AuthorCriterion(std::string author) : _author(std::move(author)) {}
    bool matches(const Book& book) const override { return book.author == _author; }
private:
    std::string _author;
};

TEST_F(LibraryTest, NewSubscriptionAndCriterionNeedOnlyRegistration) {
    library.subscription_types().add("student", "Student", "", [](int id, int user) { return std::make_unique<StudentSubscription>(id, user); });
    library.criteria().add("author", "By author", "Author", [](const std::string& value) { return std::make_unique<AuthorCriterion>(value); });
    library.commands().add_subscription(10, 1, "student");
    EXPECT_TRUE(library.queries().can_access(1, 4));
    EXPECT_FALSE(library.queries().can_access(1, 1));
    EXPECT_EQ(library.queries().find_subscription(10)->monthly_price(), 99);
    const auto criterion = library.criteria().create("author", "Andy Weir");
    const auto selected = library.queries().select_books(*criterion);
    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected[0].id, 3);
    EXPECT_EQ(library.queries().count_books(*criterion), 1U);
    EXPECT_EQ(library.commands().remove_books(*criterion), 1U);
    EXPECT_EQ(library.subscription_types().entries().at("student").label, "Student");
    EXPECT_EQ(library.criteria().entries().at("author").prompt, "Author");
}
}
