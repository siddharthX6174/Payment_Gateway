#include "payment/fraud_detector.hpp"
#include <algorithm>
#include <chrono>
#include <ctime>

namespace payment {

// ============================================================================
// CONSTRUCTOR
// ============================================================================

FraudDetector::FraudDetector()
    : velocity_limit_per_hour_(10),
      amount_threshold_(500 * 100),  // $500 in cents
      geolocation_enabled_(false),
      card_velocity_limit_(5) {
}

// ============================================================================
// CONFIGURATION
// ============================================================================

void FraudDetector::set_velocity_limit(int max_transactions_per_hour) {
    velocity_limit_per_hour_ = max_transactions_per_hour;
}

void FraudDetector::set_amount_threshold(Amount threshold) {
    amount_threshold_ = threshold;
}

void FraudDetector::set_geolocation_enabled(bool enabled) {
    geolocation_enabled_ = enabled;
}

void FraudDetector::set_card_velocity_limit(int max_cards_per_customer_per_day) {
    card_velocity_limit_ = max_cards_per_customer_per_day;
}

// ============================================================================
// MAIN FRAUD DETECTION METHODS
// ============================================================================

bool FraudDetector::detect_fraud(const std::shared_ptr<Transaction>& transaction,
                                 const Customer& customer) {
    return get_risk_score(transaction, customer) >= FRAUD_THRESHOLD;
}

double FraudDetector::get_risk_score(const std::shared_ptr<Transaction>& transaction,
                                     const Customer& customer) {
    last_checks_.clear();
    double total_risk = 0.0;
    int check_count = 0;

    // Run all fraud checks
    if (check_card_blacklist(transaction->get_card())) {
        FraudCheck check{"Card Blacklist", true, 1.0, "Card is blacklisted"};
        last_checks_.push_back(check);
        total_risk += 1.0;
        check_count++;
    }

    if (check_merchant_blacklist(transaction->get_merchant_id())) {
        FraudCheck check{"Merchant Blacklist", true, 1.0, "Merchant is blacklisted"};
        last_checks_.push_back(check);
        total_risk += 1.0;
        check_count++;
    }

    if (check_cvv_mismatch(transaction)) {
        FraudCheck check{"CVV Mismatch", true, 0.9, "CVV validation failed"};
        last_checks_.push_back(check);
        total_risk += 0.9;
        check_count++;
    }

    if (check_velocity_limit(transaction->get_customer_id())) {
        FraudCheck check{"Velocity Limit", true, 0.8, "Transaction frequency exceeded"};
        last_checks_.push_back(check);
        total_risk += 0.8;
        check_count++;
    }

    if (check_card_velocity_limit(transaction->get_customer_id())) {
        FraudCheck check{"Card Velocity", true, 0.7, "Too many cards used"};
        last_checks_.push_back(check);
        total_risk += 0.7;
        check_count++;
    }

    if (check_duplicate_transaction(transaction)) {
        FraudCheck check{"Duplicate Transaction", true, 0.85, "Possibly duplicate transaction"};
        last_checks_.push_back(check);
        total_risk += 0.85;
        check_count++;
    }

    if (check_amount_spike(transaction, customer)) {
        FraudCheck check{"Amount Spike", true, 0.6, "Unusually high transaction amount"};
        last_checks_.push_back(check);
        total_risk += 0.6;
        check_count++;
    }

    if (geolocation_enabled_ && check_geolocation_anomaly(transaction, customer)) {
        FraudCheck check{"Geolocation Anomaly", true, 0.5, "Geolocation mismatch detected"};
        last_checks_.push_back(check);
        total_risk += 0.5;
        check_count++;
    }

    if (check_suspicious_patterns(transaction)) {
        FraudCheck check{"Suspicious Pattern", true, 0.75, "Suspicious transaction pattern"};
        last_checks_.push_back(check);
        total_risk += 0.75;
        check_count++;
    }

    // Return normalized risk score
    if (check_count == 0) {
        return 0.0;
    }

    return std::min(total_risk / check_count, 1.0);
}

std::vector<FraudCheck> FraudDetector::get_fraud_checks() const {
    return last_checks_;
}

// ============================================================================
// FRAUD CHECK IMPLEMENTATIONS
// ============================================================================

bool FraudDetector::check_cvv_mismatch(const std::shared_ptr<Transaction>& transaction) {
    // In real implementation, compare with stored CVV hash
    // For now, basic validation is done at card level
    const auto& card = transaction->get_card();
    if (!card) return false;
    
    // Check if CVV format is valid
    return !card->is_valid();
}

bool FraudDetector::check_velocity_limit(const CustomerId& customer_id) {
    update_transaction_history(customer_id);

    if (transaction_history_.find(customer_id) == transaction_history_.end()) {
        return false;
    }

    return transaction_history_[customer_id].size() > velocity_limit_per_hour_;
}

bool FraudDetector::check_card_velocity_limit(const CustomerId& customer_id) {
    // Simplified: check if too many different cards used by customer
    // In production, would track card switches more carefully
    return false;
}

bool FraudDetector::check_duplicate_transaction(const std::shared_ptr<Transaction>& transaction) {
    // Check for duplicate amounts from same customer within short time window
    const auto& customer_id = transaction->get_customer_id();
    
    if (transaction_history_.find(customer_id) == transaction_history_.end()) {
        return false;
    }

    auto now = std::chrono::system_clock::now();
    int64_t current_time = std::chrono::system_clock::to_time_t(now);
    
    // Count transactions in last 5 minutes
    int duplicate_count = 0;
    for (auto timestamp : transaction_history_[customer_id]) {
        if (current_time - timestamp < 300) {  // 5 minutes
            duplicate_count++;
        }
    }

    return duplicate_count >= 2;
}

bool FraudDetector::check_amount_spike(const std::shared_ptr<Transaction>& transaction,
                                       const Customer& customer) {
    Amount transaction_amount = transaction->get_amount();
    
    // Simple check: if amount exceeds threshold
    return transaction_amount > amount_threshold_;
}

bool FraudDetector::check_geolocation_anomaly(const std::shared_ptr<Transaction>& transaction,
                                              const Customer& customer) {
    if (!geolocation_enabled_) {
        return false;
    }

    // In production, would integrate with geolocation API
    // For now, always return false
    return false;
}

bool FraudDetector::check_card_blacklist(const std::shared_ptr<Card>& card) {
    if (!card) return false;

    std::string card_token = card->tokenize();
    return std::find(blacklisted_cards_.begin(), 
                    blacklisted_cards_.end(), 
                    card_token) != blacklisted_cards_.end();
}

bool FraudDetector::check_merchant_blacklist(const MerchantId& merchant_id) {
    return std::find(blacklisted_merchants_.begin(),
                    blacklisted_merchants_.end(),
                    merchant_id) != blacklisted_merchants_.end();
}

bool FraudDetector::check_suspicious_patterns(const std::shared_ptr<Transaction>& transaction) {
    // Check for various suspicious patterns
    // Examples: round amounts, specific amounts, timing patterns, etc.
    // For now, basic implementation
    return false;
}

// ============================================================================
// HELPER METHODS
// ============================================================================

void FraudDetector::update_transaction_history(const CustomerId& customer_id) {
    auto now = std::chrono::system_clock::now();
    int64_t current_time = std::chrono::system_clock::to_time_t(now);
    int64_t cutoff_time = current_time - (TRANSACTION_HISTORY_WINDOW_HOURS * 3600);

    if (transaction_history_.find(customer_id) != transaction_history_.end()) {
        auto& history = transaction_history_[customer_id];
        // Remove old entries
        while (!history.empty() && history.front() < cutoff_time) {
            history.pop_front();
        }
    }
}

void FraudDetector::update_card_history(const std::shared_ptr<Card>& card) {
    if (!card) return;

    std::string card_token = card->tokenize();
    auto now = std::chrono::system_clock::now();
    int64_t current_time = std::chrono::system_clock::to_time_t(now);
    int64_t cutoff_time = current_time - (CARD_HISTORY_WINDOW_DAYS * 86400);

    if (card_history_.find(card_token) != card_history_.end()) {
        auto& history = card_history_[card_token];
        while (!history.empty() && history.front() < cutoff_time) {
            history.pop_front();
        }
    }
}

double FraudDetector::calculate_weighted_risk_score() {
    // Weighted calculation of risk score from individual checks
    double total_weight = 0.0;
    double weighted_score = 0.0;

    for (const auto& check : last_checks_) {
        if (check.is_violated) {
            weighted_score += check.risk_score;
            total_weight += 1.0;
        }
    }

    return total_weight > 0 ? std::min(weighted_score / total_weight, 1.0) : 0.0;
}

} // namespace payment
