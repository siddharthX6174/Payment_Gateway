#include "payment/transaction.hpp"
#include <chrono>

namespace payment {

// ============================================================================
// CONSTRUCTOR
// ============================================================================

Transaction::Transaction(const TransactionId& transaction_id,
                         const MerchantId& merchant_id,
                         const CustomerId& customer_id,
                         const std::shared_ptr<Card>& card,
                         Amount amount,
                         Currency currency,
                         const std::string& description)
    : transaction_id_(transaction_id),
      merchant_id_(merchant_id),
      customer_id_(customer_id),
      card_(card),
      amount_(amount),
      currency_(currency),
      description_(description),
      status_(TransactionStatus::PENDING),
      total_refunded_(0) {
    
    // Set timestamps
    auto now = std::chrono::system_clock::now();
    created_timestamp_ = std::chrono::system_clock::to_time_t(now);
    updated_timestamp_ = created_timestamp_;
}

// ============================================================================
// GETTERS
// ============================================================================

TransactionId Transaction::get_transaction_id() const {
    return transaction_id_;
}

MerchantId Transaction::get_merchant_id() const {
    return merchant_id_;
}

CustomerId Transaction::get_customer_id() const {
    return customer_id_;
}

Amount Transaction::get_amount() const {
    return amount_;
}

Currency Transaction::get_currency() const {
    return currency_;
}

TransactionStatus Transaction::get_status() const {
    return status_;
}

std::string Transaction::get_description() const {
    return description_;
}

int64_t Transaction::get_timestamp() const {
    return created_timestamp_;
}

std::map<std::string, std::string> Transaction::get_metadata() const {
    return metadata_;
}

const std::shared_ptr<Card>& Transaction::get_card() const {
    return card_;
}

ResponseMetadata Transaction::get_response() const {
    return response_;
}

// ============================================================================
// SETTERS
// ============================================================================

void Transaction::set_status(TransactionStatus status) {
    status_ = status;
    auto now = std::chrono::system_clock::now();
    updated_timestamp_ = std::chrono::system_clock::to_time_t(now);
}

void Transaction::set_response(const ResponseMetadata& response) {
    response_ = response;
}

void Transaction::add_metadata(const std::string& key, const std::string& value) {
    metadata_[key] = value;
}

// ============================================================================
// STATUS CHECKS
// ============================================================================

bool Transaction::is_authorized() const {
    return status_ == TransactionStatus::AUTHORIZED;
}

bool Transaction::is_captured() const {
    return status_ == TransactionStatus::CAPTURED;
}

bool Transaction::is_failed() const {
    return status_ == TransactionStatus::FAILED || 
           status_ == TransactionStatus::DECLINED;
}

bool Transaction::is_refundable() const {
    return (status_ == TransactionStatus::CAPTURED || 
            status_ == TransactionStatus::AUTHORIZED) && 
           get_remaining_amount() > 0;
}

// ============================================================================
// REFUND MANAGEMENT
// ============================================================================

void Transaction::add_refund(const TransactionId& refund_id, Amount refund_amount) {
    if (refund_amount > 0 && refund_amount <= get_remaining_amount()) {
        refunds_[refund_id] = refund_amount;
        total_refunded_ += refund_amount;
    }
}

Amount Transaction::get_total_refunded() const {
    return total_refunded_;
}

Amount Transaction::get_remaining_amount() const {
    return amount_ - total_refunded_;
}

} // namespace payment
