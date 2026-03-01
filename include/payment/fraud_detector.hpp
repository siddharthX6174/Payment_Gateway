#ifndef PAYMENT_FRAUD_DETECTOR_HPP
#define PAYMENT_FRAUD_DETECTOR_HPP

#include "types.hpp"
#include "transaction.hpp"
#include <string>
#include <memory>
#include <vector>
#include <map>
#include <deque>
#include <ctime>

namespace payment {

// ============================================================================
// FRAUD DETECTION RULES & PATTERNS
// ============================================================================

struct FraudCheck {
    std::string check_name;
    bool is_violated;
    double risk_score;  // 0.0 to 1.0
    std::string reason;
};

// ============================================================================
// FRAUD DETECTOR CLASS - Analyzes transactions for fraudulent patterns
// ============================================================================

class FraudDetector {
public:
    FraudDetector();

    // Main fraud detection methods
    bool detect_fraud(const std::shared_ptr<Transaction>& transaction,
                      const Customer& customer);
    double get_risk_score(const std::shared_ptr<Transaction>& transaction,
                          const Customer& customer);
    std::vector<FraudCheck> get_fraud_checks() const;

    // Configuration
    void set_velocity_limit(int max_transactions_per_hour);
    void set_amount_threshold(Amount threshold);
    void set_geolocation_enabled(bool enabled);
    void set_card_velocity_limit(int max_cards_per_customer_per_day);

private:
    // Fraud detection rules
    bool check_cvv_mismatch(const std::shared_ptr<Transaction>& transaction);
    bool check_velocity_limit(const CustomerId& customer_id);
    bool check_card_velocity_limit(const CustomerId& customer_id);
    bool check_duplicate_transaction(const std::shared_ptr<Transaction>& transaction);
    bool check_amount_spike(const std::shared_ptr<Transaction>& transaction,
                           const Customer& customer);
    bool check_geolocation_anomaly(const std::shared_ptr<Transaction>& transaction,
                                   const Customer& customer);
    bool check_card_blacklist(const std::shared_ptr<Card>& card);
    bool check_merchant_blacklist(const MerchantId& merchant_id);
    bool check_suspicious_patterns(const std::shared_ptr<Transaction>& transaction);

    // Helper methods
    void update_transaction_history(const CustomerId& customer_id);
    void update_card_history(const std::shared_ptr<Card>& card);
    double calculate_weighted_risk_score();

    // Configuration parameters
    int velocity_limit_per_hour_;
    Amount amount_threshold_;
    bool geolocation_enabled_;
    int card_velocity_limit_;

    // Fraud tracking
    std::map<CustomerId, std::deque<int64_t>> transaction_history_;  // Customer -> timestamps
    std::map<std::string, std::deque<int64_t>> card_history_;        // Card token -> timestamps
    std::vector<std::string> blacklisted_cards_;
    std::vector<MerchantId> blacklisted_merchants_;
    std::vector<FraudCheck> last_checks_;

    // Thresholds
    static constexpr double FRAUD_THRESHOLD = 0.7;
    static constexpr int TRANSACTION_HISTORY_WINDOW_HOURS = 1;
    static constexpr int CARD_HISTORY_WINDOW_DAYS = 1;
};

} // namespace payment

#endif // PAYMENT_FRAUD_DETECTOR_HPP
