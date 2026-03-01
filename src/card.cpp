#include "payment/card.hpp"
#include <iostream>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace payment {

// ============================================================================
// CONSTRUCTOR
// ============================================================================

Card::Card(const std::string& card_number,
           const std::string& holder_name,
           const std::string& expiry_date,
           const std::string& cvv)
    : card_number_(card_number),
      holder_name_(holder_name),
      expiry_date_(expiry_date),
      cvv_(cvv) {
    // Detect card type on construction
    card_type_ = detect_card_type();
}

// ============================================================================
// GETTERS
// ============================================================================

std::string Card::get_card_number() const {
    return card_number_;
}

std::string Card::get_holder_name() const {
    return holder_name_;
}

std::string Card::get_expiry_date() const {
    return expiry_date_;
}

std::string Card::get_cvv() const {
    return cvv_;
}

CardType Card::get_card_type() const {
    return card_type_;
}

std::string Card::get_last_four() const {
    if (card_number_.length() >= 4) {
        return card_number_.substr(card_number_.length() - 4);
    }
    return card_number_;
}

std::string Card::get_masked_card() const {
    if (card_number_.length() < 4) {
        return card_number_;
    }
    std::string masked(card_number_.length(), '*');
    std::string last_four = get_last_four();
    for (size_t i = 0; i < last_four.length(); ++i) {
        masked[masked.length() - last_four.length() + i] = last_four[i];
    }
    return masked;
}

// ============================================================================
// VALIDATION METHODS
// ============================================================================

bool Card::is_valid() const {
    return is_valid_format() && 
           validate_luhn() && 
           is_valid_expiry_format() && 
           !is_expired() &&
           is_valid_cvv_format();
}

bool Card::is_expired() const {
    return !check_expiry_date();
}

bool Card::validate_luhn() const {
    return calculate_luhn_checksum(card_number_) % 10 == 0;
}

CardType Card::detect_card_type() const {
    if (card_number_.length() < 1) {
        return CardType::UNKNOWN;
    }

    // Visa: starts with 4, length 13 or 16
    if (card_number_[0] == '4' && 
        (card_number_.length() == 13 || card_number_.length() == 16)) {
        return CardType::VISA;
    }

    // Mastercard: starts with 51-55 or 2221-2720, length 16
    if (card_number_.length() >= 2) {
        int first_two = std::stoi(card_number_.substr(0, 2));
        if ((first_two >= 51 && first_two <= 55) && card_number_.length() == 16) {
            return CardType::MASTERCARD;
        }
    }

    // American Express: starts with 34 or 37, length 15
    if (card_number_.length() >= 2) {
        std::string first_two = card_number_.substr(0, 2);
        if ((first_two == "34" || first_two == "37") && card_number_.length() == 15) {
            return CardType::AMEX;
        }
    }

    // Discover: starts with 6011 or 65, length 16
    if (card_number_.length() >= 4 && card_number_.substr(0, 4) == "6011" && 
        card_number_.length() == 16) {
        return CardType::DISCOVER;
    }

    return CardType::UNKNOWN;
}

// ============================================================================
// PRIVATE HELPER METHODS
// ============================================================================

bool Card::is_valid_format() const {
    // Card number should be 13-19 digits
    if (card_number_.length() < 13 || card_number_.length() > 19) {
        return false;
    }

    // All characters should be digits
    for (char c : card_number_) {
        if (!std::isdigit(c)) {
            return false;
        }
    }

    return true;
}

bool Card::is_valid_expiry_format() const {
    // Format should be MM/YY
    if (expiry_date_.length() != 5 || expiry_date_[2] != '/') {
        return false;
    }

    try {
        int month = std::stoi(expiry_date_.substr(0, 2));
        if (month < 1 || month > 12) {
            return false;
        }

        // Check if year digits are valid
        if (!std::isdigit(expiry_date_[3]) || !std::isdigit(expiry_date_[4])) {
            return false;
        }
    } catch (...) {
        return false;
    }

    return true;
}

bool Card::is_valid_cvv_format() const {
    // CVV should be 3-4 digits
    if (cvv_.length() < 3 || cvv_.length() > 4) {
        return false;
    }

    for (char c : cvv_) {
        if (!std::isdigit(c)) {
            return false;
        }
    }

    return true;
}

int Card::calculate_luhn_checksum(const std::string& number) const {
    int sum = 0;
    bool double_next = false;

    for (int i = number.length() - 1; i >= 0; --i) {
        int digit = number[i] - '0';

        if (double_next) {
            digit *= 2;
            if (digit > 9) {
                digit -= 9;
            }
        }

        sum += digit;
        double_next = !double_next;
    }

    return sum;
}

bool Card::check_expiry_date() const {
    if (!is_valid_expiry_format()) {
        return false;
    }

    try {
        int month = std::stoi(expiry_date_.substr(0, 2));
        int year = std::stoi(expiry_date_.substr(3, 2));

        // Get current time
        time_t now = time(nullptr);
        struct tm* timeinfo = localtime(&now);

        int current_year = (timeinfo->tm_year + 1900) % 100;  // 2-digit year
        int current_month = timeinfo->tm_mon + 1;

        // If year is in the past, card is expired
        if (year < current_year) {
            return false;
        }

        // If year is current, check month
        if (year == current_year && month < current_month) {
            return false;
        }

        return true;
    } catch (...) {
        return false;
    }
}

// ============================================================================
// TOKENIZATION
// ============================================================================

std::string Card::tokenize() const {
    // Simple tokenization: create hash of card details
    // In production, this would use proper tokenization service
    std::string token_input = card_number_ + expiry_date_ + cvv_;
    
    // Generate a simple hash (in production, use cryptographic hash)
    std::hash<std::string> hasher;
    std::stringstream ss;
    ss << std::hex << hasher(token_input);
    
    return "tok_" + ss.str();
}

} // namespace payment
