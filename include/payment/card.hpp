#ifndef PAYMENT_CARD_HPP
#define PAYMENT_CARD_HPP

#include "types.hpp"
#include <string>
#include <regex>

namespace payment {

// ============================================================================
// CARD CLASS - Encapsulates card validation and processing
// ============================================================================

class Card {
public:
    Card(const std::string& card_number,
         const std::string& holder_name,
         const std::string& expiry_date,  // Format: MM/YY
         const std::string& cvv);

    // Getters
    std::string get_card_number() const;
    std::string get_holder_name() const;
    std::string get_expiry_date() const;
    std::string get_cvv() const;
    CardType get_card_type() const;
    std::string get_last_four() const;
    std::string get_masked_card() const;

    // Card validation
    bool is_valid() const;
    bool is_expired() const;
    bool validate_luhn() const;
    CardType detect_card_type() const;

    // Card tokenization (for PCI compliance)
    std::string tokenize() const;

private:
    std::string card_number_;
    std::string holder_name_;
    std::string expiry_date_;   // MM/YY format
    std::string cvv_;
    CardType card_type_;

    // Validation helpers
    bool is_valid_format() const;
    bool is_valid_expiry_format() const;
    bool is_valid_cvv_format() const;
    int calculate_luhn_checksum(const std::string& number) const;
    bool check_expiry_date() const;
};

} // namespace payment

#endif // PAYMENT_CARD_HPP
