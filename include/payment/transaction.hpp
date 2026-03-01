#ifndef PAYMENT_TRANSACTION_HPP
#define PAYMENT_TRANSACTION_HPP

#include "types.hpp"
#include "card.hpp"
#include <string>
#include <memory>
#include <chrono>
#include <map>

namespace payment {

// ============================================================================
// TRANSACTION CLASS - Represents a payment transaction
// ============================================================================

class Transaction {
public:
    // Constructor
    Transaction(const TransactionId& transaction_id,
                const MerchantId& merchant_id,
                const CustomerId& customer_id,
                const std::shared_ptr<Card>& card,
                Amount amount,
                Currency currency,
                const std::string& description);

    // Getters
    TransactionId get_transaction_id() const;
    MerchantId get_merchant_id() const;
    CustomerId get_customer_id() const;
    Amount get_amount() const;
    Currency get_currency() const;
    TransactionStatus get_status() const;
    std::string get_description() const;
    int64_t get_timestamp() const;
    std::map<std::string, std::string> get_metadata() const;
    const std::shared_ptr<Card>& get_card() const;
    ResponseMetadata get_response() const;

    // Setters
    void set_status(TransactionStatus status);
    void set_response(const ResponseMetadata& response);
    void add_metadata(const std::string& key, const std::string& value);

    // Transaction info
    bool is_authorized() const;
    bool is_captured() const;
    bool is_failed() const;
    bool is_refundable() const;

    // Refund management
    void add_refund(const TransactionId& refund_id, Amount refund_amount);
    Amount get_total_refunded() const;
    Amount get_remaining_amount() const;

private:
    TransactionId transaction_id_;
    MerchantId merchant_id_;
    CustomerId customer_id_;
    std::shared_ptr<Card> card_;
    Amount amount_;
    Currency currency_;
    std::string description_;
    TransactionStatus status_;
    int64_t created_timestamp_;
    int64_t updated_timestamp_;
    ResponseMetadata response_;
    std::map<std::string, std::string> metadata_;
    
    // Refund tracking
    std::map<TransactionId, Amount> refunds_;  // refund_id -> amount
    Amount total_refunded_;
};

} // namespace payment

#endif // PAYMENT_TRANSACTION_HPP
