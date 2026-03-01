#ifndef PAYMENT_PROCESSOR_HPP
#define PAYMENT_PROCESSOR_HPP

#include "types.hpp"
#include "transaction.hpp"
#include "card.hpp"
#include "fraud_detector.hpp"
#include <string>
#include <memory>
#include <map>
#include <functional>

namespace payment {

// ============================================================================
// PAYMENT PROCESSOR CLASS - Core transaction processing logic
// ============================================================================

class PaymentProcessor {
public:
    PaymentProcessor();

    // Core processing methods
    ResponseMetadata process_payment(std::shared_ptr<Transaction>& transaction,
                                     const Customer& customer);
    ResponseMetadata authorize_payment(std::shared_ptr<Transaction>& transaction,
                                       const Customer& customer);
    ResponseMetadata capture_payment(const TransactionId& transaction_id);
    ResponseMetadata refund_payment(const TransactionId& transaction_id,
                                    Amount refund_amount);

    // Validation methods
    bool validate_merchant(const Merchant& merchant);
    bool validate_transaction(const std::shared_ptr<Transaction>& transaction);
    bool validate_amount(Amount amount, Currency currency);
    bool validate_customer(const Customer& customer);
    bool validate_card(const std::shared_ptr<Card>& card);

    // Transaction state management
    void store_transaction(std::shared_ptr<Transaction> transaction);
    std::shared_ptr<Transaction> retrieve_transaction(const TransactionId& transaction_id);
    bool transaction_exists(const TransactionId& transaction_id);

    // Merchant management
    void register_merchant(const Merchant& merchant);
    bool is_merchant_active(const MerchantId& merchant_id);
    bool check_daily_limit(const Merchant& merchant, Amount amount);
    void update_daily_processed(const MerchantId& merchant_id, Amount amount);

    // Configuration
    void set_fraud_detector(std::shared_ptr<FraudDetector> detector);
    void set_timeout_ms(int timeout);
    void enable_3d_secure(bool enabled);

private:
    // Processing helpers
    ResponseMetadata check_basic_validations(const std::shared_ptr<Transaction>& transaction,
                                            const Merchant& merchant);
    ResponseMetadata run_fraud_checks(std::shared_ptr<Transaction>& transaction,
                                      const Customer& customer);
    ResponseMetadata authorize_with_issuer(std::shared_ptr<Transaction>& transaction);
    ResponseMetadata capture_with_issuer(const TransactionId& transaction_id);
    ResponseMetadata refund_with_issuer(const TransactionId& transaction_id,
                                       Amount refund_amount);

    // Utility methods
    ResponseMetadata create_error_response(ResponseCode code, const std::string& message);
    ResponseMetadata create_success_response(ResponseCode code, const std::string& message);
    bool check_duplicate_transaction(const std::shared_ptr<Transaction>& transaction);
    void log_transaction(const std::shared_ptr<Transaction>& transaction);

    // State management
    std::map<TransactionId, std::shared_ptr<Transaction>> transaction_store_;
    std::map<MerchantId, Merchant> merchants_;
    
    // Fraud detection
    std::shared_ptr<FraudDetector> fraud_detector_;

    // Configuration
    int timeout_ms_;
    bool enable_3d_secure_;
    
    // Constants
    static constexpr int DEFAULT_TIMEOUT_MS = 30000;
    static constexpr Amount MIN_AMOUNT = 1;        // 1 cent/paisa
    static constexpr Amount MAX_AMOUNT = 999999999; // 9,999,999.99
};

} // namespace payment

#endif // PAYMENT_PROCESSOR_HPP
