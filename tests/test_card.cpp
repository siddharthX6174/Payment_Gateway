#include <gtest/gtest.h>
#include "payment/card.hpp"

using namespace payment;

// ============================================================================
// CARD VALIDATION TESTS
// ============================================================================

TEST(CardTest, ValidCardCreate) {
    Card card("4532015112830366", "John Doe", "12/25", "123");
    EXPECT_TRUE(card.is_valid());
}

TEST(CardTest, ExpiredCard) {
    Card card("4532015112830366", "John Doe", "01/20", "123");
    EXPECT_TRUE(card.is_expired());
}

TEST(CardTest, InvalidCVV) {
    Card card("4532015112830366", "John Doe", "12/25", "12");
    EXPECT_FALSE(card.is_valid());
}

TEST(CardTest, InvalidCardNumber) {
    Card card("1234567890123456", "John Doe", "12/25", "123");
    EXPECT_FALSE(card.is_valid());
}

TEST(CardTest, LuhnChecksum) {
    Card valid_card("4532015112830366", "John Doe", "12/25", "123");
    EXPECT_TRUE(valid_card.validate_luhn());
    
    Card invalid_card("4532015112830367", "John Doe", "12/25", "123");
    EXPECT_FALSE(invalid_card.validate_luhn());
}

TEST(CardTest, CardTypeDetection) {
    Card visa("4532015112830366", "John Doe", "12/25", "123");
    EXPECT_EQ(visa.get_card_type(), CardType::VISA);
    
    Card mastercard("5425233010103442", "John Doe", "12/25", "123");
    EXPECT_EQ(mastercard.get_card_type(), CardType::MASTERCARD);
    
    Card amex("374245455400126", "John Doe", "12/25", "1234");
    EXPECT_EQ(amex.get_card_type(), CardType::AMEX);
}

TEST(CardTest, CardMasking) {
    Card card("4532015112830366", "John Doe", "12/25", "123");
    std::string masked = card.get_masked_card();
    
    EXPECT_EQ(masked.substr(masked.length() - 4), "0366");
    EXPECT_EQ(masked[0], '*');
}

TEST(CardTest, LastFourDigits) {
    Card card("4532015112830366", "John Doe", "12/25", "123");
    EXPECT_EQ(card.get_last_four(), "0366");
}

class CardParameterizedTest : public ::testing::TestWithParam<std::string> {};

INSTANTIATE_TEST_SUITE_P(
    InvalidFormats,
    CardParameterizedTest,
    ::testing::Values(
        "123",              // Too short
        "12345678901234567890",  // Too long
        "abcd1234567890",   // Contains letters
        ""                  // Empty
    )
);

TEST_P(CardParameterizedTest, InvalidCardNumbers) {
    std::string card_number = GetParam();
    Card card(card_number, "John Doe", "12/25", "123");
    EXPECT_FALSE(card.is_valid());
}
