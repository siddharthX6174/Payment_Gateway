#ifndef PAYMENT_GATEWAY_HPP
#define PAYMENT_GATEWAY_HPP

#include "types.hpp"
#include "transaction.hpp"
#include "card.hpp"
#include "processor.hpp"
#include "fraud_detector.hpp"
#include <string>
#include <memory>
#include <map>

namespace payment {

// ============================================================================
// PAYMENT GATEWAY CLASS - Main entry point for payment processing
// ============================================================================

// Request structure for initiating a payment
struct PaymentRequest {
    MerchantId merchant_id;
    std::string api_key;
    CustomerId customer_id;
    
    // Card information
    std::string card_number;
    std::string card_holder_name;
    std::string expiry_date;  // MM/YY
    std::string cvv;
    
    // Transaction details
    Amount amount;
    Currency currency;
    std::string description;
    std::string order_id;  // Optional: for idempotency
    
    // Customer details
    Customer customer;
    
    // Additional metadata
    std::map<std::string, std::string> metadata;
};

struct PaymentResponse {
    bool success;
    TransactionId transaction_id;
    TransactionStatus status;
    ResponseMetadata response;
    std::string message;
};

// ============================================================================
// GATEWAY API
// ============================================================================

class PaymentGateway {
public:
    PaymentGateway();

    // Core API methods
    PaymentResponse process_payment(const PaymentRequest& request);
    PaymentResponse authorize_payment(const PaymentRequest& request);
    PaymentResponse capture_payment(const MerchantId& merchant_id,
                                    const TransactionId& transaction_id);
    PaymentResponse refund_payment(const MerchantId& merchant_id,
                                   const TransactionId& transaction_id,
                                   Amount refund_amount);

    // Transaction query
    PaymentResponse get_transaction_status(const MerchantId& merchant_id,
                                          const TransactionId& transaction_id);

    // Merchant management
    void register_merchant(const Merchant& merchant);
    bool authenticate_merchant(const MerchantId& merchant_id,
                               const std::string& api_key);

    // Configuration
    void configure_fraud_detection(std::shared_ptr<FraudDetector> detector);
    void enable_debug_mode(bool enabled);

private:
    // Components
    std::shared_ptr<PaymentProcessor> processor_;
    std::shared_ptr<FraudDetector> fraud_detector_;

    // State
    std::map<MerchantId, Merchant> merchants_;
    std::map<TransactionId, std::shared_ptr<Transaction>> transactions_;

    // Configuration
    bool debug_mode_;

    // Helper methods
    PaymentResponse handle_error(ResponseCode code, const std::string& message);
    std::shared_ptr<Card> create_card(const PaymentRequest& request);
    TransactionId generate_transaction_id();
    bool validate_request(const PaymentRequest& request);
    void log_request(const PaymentRequest& request);
    void log_response(const PaymentResponse& response);
    
    // Request counter for transaction ID generation
    uint64_t request_counter_;
};

} // namespace payment

#endif // PAYMENT_GATEWAY_HPP
