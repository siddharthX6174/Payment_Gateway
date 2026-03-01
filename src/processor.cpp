#include "payment/processor.hpp"
#include <iostream>
#include <algorithm>
#include <chrono>
#include <sstream>

namespace payment {

// ============================================================================
// CONSTRUCTOR
// ============================================================================

PaymentProcessor::PaymentProcessor()
    : timeout_ms_(DEFAULT_TIMEOUT_MS),
      enable_3d_secure_(false) {
    // Initialize fraud detector with default configuration
    fraud_detector_ = std::make_shared<FraudDetector>();
}

// ============================================================================
// CONFIGURATION
// ============================================================================

void PaymentProcessor::set_fraud_detector(std::shared_ptr<FraudDetector> detector) {
    fraud_detector_ = detector;
}

void PaymentProcessor::set_timeout_ms(int timeout) {
    timeout_ms_ = timeout;
}

void PaymentProcessor::enable_3d_secure(bool enabled) {
    enable_3d_secure_ = enabled;
}

// ============================================================================
// CORE PROCESSING METHODS
// ============================================================================

ResponseMetadata PaymentProcessor::process_payment(
    std::shared_ptr<Transaction>& transaction,
    const Customer& customer) {
    
    // Authorize first
    ResponseMetadata auth_response = authorize_payment(transaction, customer);
    
    if (auth_response.code == ResponseCode::SUCCESS || 
        auth_response.code == ResponseCode::AUTHORIZED) {
        // If auto-capture is enabled, capture immediately
        ResponseMetadata capture_response = capture_payment(transaction->get_transaction_id());
        return capture_response;
    }

    return auth_response;
}

ResponseMetadata PaymentProcessor::authorize_payment(
    std::shared_ptr<Transaction>& transaction,
    const Customer& customer) {
    
    // Step 1: Validate merchant
    Merchant merchant;
    if (merchants_.find(transaction->get_merchant_id()) == merchants_.end()) {
        return create_error_response(ResponseCode::INVALID_MERCHANT_KEY, 
                                    "Merchant not found");
    }
    merchant = merchants_[transaction->get_merchant_id()];

    if (!is_merchant_active(transaction->get_merchant_id())) {
        return create_error_response(ResponseCode::MERCHANT_INACTIVE,
                                    "Merchant account is inactive");
    }

    // Step 2: Basic validations
    ResponseMetadata validation_response = check_basic_validations(transaction, merchant);
    if (validation_response.code != ResponseCode::SUCCESS) {
        transaction->set_status(TransactionStatus::FAILED);
        transaction->set_response(validation_response);
        store_transaction(transaction);
        return validation_response;
    }

    // Step 3: Check daily limit
    if (!check_daily_limit(merchant, transaction->get_amount())) {
        ResponseMetadata response = create_error_response(
            ResponseCode::PROCESSING_ERROR,
            "Daily transaction limit exceeded");
        transaction->set_status(TransactionStatus::DECLINED);
        transaction->set_response(response);
        store_transaction(transaction);
        return response;
    }

    // Step 4: Fraud detection
    ResponseMetadata fraud_response = run_fraud_checks(transaction, customer);
    if (fraud_response.code != ResponseCode::SUCCESS) {
        transaction->set_status(TransactionStatus::DECLINED);
        transaction->set_response(fraud_response);
        store_transaction(transaction);
        return fraud_response;
    }

    // Step 5: Check for duplicate transactions
    if (check_duplicate_transaction(transaction)) {
        ResponseMetadata response = create_error_response(
            ResponseCode::DUPLICATE_TRANSACTION,
            "Duplicate transaction detected");
        transaction->set_status(TransactionStatus::DECLINED);
        transaction->set_response(response);
        store_transaction(transaction);
        return response;
    }

    // Step 6: Authorize with issuer
    ResponseMetadata issuer_response = authorize_with_issuer(transaction);
    if (issuer_response.code != ResponseCode::SUCCESS) {
        transaction->set_status(TransactionStatus::DECLINED);
        transaction->set_response(issuer_response);
        store_transaction(transaction);
        return issuer_response;
    }

    // Authorization successful
    transaction->set_status(TransactionStatus::AUTHORIZED);
    transaction->set_response(issuer_response);
    store_transaction(transaction);
    
    // Update merchant daily processed amount
    update_daily_processed(transaction->get_merchant_id(), transaction->get_amount());
    
    log_transaction(transaction);
    
    return issuer_response;
}

ResponseMetadata PaymentProcessor::capture_payment(const TransactionId& transaction_id) {
    if (!transaction_exists(transaction_id)) {
        return create_error_response(ResponseCode::PROCESSING_ERROR,
                                    "Transaction not found");
    }

    auto transaction = retrieve_transaction(transaction_id);
    
    if (!transaction->is_authorized()) {
        return create_error_response(ResponseCode::PROCESSING_ERROR,
                                    "Transaction is not in authorized state");
    }

    // Capture with issuer
    ResponseMetadata capture_response = capture_with_issuer(transaction_id);
    
    if (capture_response.code == ResponseCode::SUCCESS) {
        transaction->set_status(TransactionStatus::CAPTURED);
        transaction->set_response(capture_response);
        store_transaction(transaction);
    }

    return capture_response;
}

ResponseMetadata PaymentProcessor::refund_payment(const TransactionId& transaction_id,
                                                  Amount refund_amount) {
    if (!transaction_exists(transaction_id)) {
        return create_error_response(ResponseCode::PROCESSING_ERROR,
                                    "Transaction not found");
    }

    auto transaction = retrieve_transaction(transaction_id);
    
    if (!transaction->is_refundable()) {
        return create_error_response(ResponseCode::PROCESSING_ERROR,
                                    "Transaction cannot be refunded");
    }

    if (refund_amount <= 0 || refund_amount > transaction->get_remaining_amount()) {
        return create_error_response(ResponseCode::INVALID_AMOUNT,
                                    "Invalid refund amount");
    }

    // Refund with issuer
    ResponseMetadata refund_response = refund_with_issuer(transaction_id, refund_amount);
    
    if (refund_response.code == ResponseCode::SUCCESS) {
        TransactionId refund_id = "ref_" + transaction_id + "_" + 
                                 std::to_string(transaction->get_total_refunded());
        transaction->add_refund(refund_id, refund_amount);
        
        if (transaction->get_remaining_amount() == 0) {
            transaction->set_status(TransactionStatus::REFUNDED);
        }
        
        transaction->set_response(refund_response);
        store_transaction(transaction);
    }

    return refund_response;
}

// ============================================================================
// VALIDATION METHODS
// ============================================================================

bool PaymentProcessor::validate_merchant(const Merchant& merchant) {
    return !merchant.merchant_id.empty() && 
           !merchant.api_key.empty() && 
           merchant.is_active;
}

bool PaymentProcessor::validate_transaction(const std::shared_ptr<Transaction>& transaction) {
    if (!transaction) return false;
    if (transaction->get_amount() < MIN_AMOUNT || 
        transaction->get_amount() > MAX_AMOUNT) return false;
    return transaction->get_card() != nullptr;
}

bool PaymentProcessor::validate_amount(Amount amount, Currency currency) {
    return amount >= MIN_AMOUNT && amount <= MAX_AMOUNT;
}

bool PaymentProcessor::validate_customer(const Customer& customer) {
    return !customer.customer_id.empty() && 
           !customer.email.empty();
}

bool PaymentProcessor::validate_card(const std::shared_ptr<Card>& card) {
    return card != nullptr && card->is_valid();
}

// ============================================================================
// TRANSACTION STATE MANAGEMENT
// ============================================================================

void PaymentProcessor::store_transaction(std::shared_ptr<Transaction> transaction) {
    transaction_store_[transaction->get_transaction_id()] = transaction;
}

std::shared_ptr<Transaction> PaymentProcessor::retrieve_transaction(
    const TransactionId& transaction_id) {
    
    if (transaction_store_.find(transaction_id) != transaction_store_.end()) {
        return transaction_store_[transaction_id];
    }
    return nullptr;
}

bool PaymentProcessor::transaction_exists(const TransactionId& transaction_id) {
    return transaction_store_.find(transaction_id) != transaction_store_.end();
}

// ============================================================================
// MERCHANT MANAGEMENT
// ============================================================================

void PaymentProcessor::register_merchant(const Merchant& merchant) {
    merchants_[merchant.merchant_id] = merchant;
}

bool PaymentProcessor::is_merchant_active(const MerchantId& merchant_id) {
    if (merchants_.find(merchant_id) == merchants_.end()) {
        return false;
    }
    return merchants_[merchant_id].is_active;
}

bool PaymentProcessor::check_daily_limit(const Merchant& merchant, Amount amount) {
    return merchant.daily_processed + amount <= merchant.daily_limit;
}

void PaymentProcessor::update_daily_processed(const MerchantId& merchant_id, Amount amount) {
    if (merchants_.find(merchant_id) != merchants_.end()) {
        merchants_[merchant_id].daily_processed += amount;
    }
}

// ============================================================================
// PRIVATE HELPER METHODS
// ============================================================================

ResponseMetadata PaymentProcessor::check_basic_validations(
    const std::shared_ptr<Transaction>& transaction,
    const Merchant& merchant) {
    
    if (!validate_transaction(transaction)) {
        return create_error_response(ResponseCode::INVALID_REQUEST,
                                    "Invalid transaction data");
    }

    if (!validate_card(transaction->get_card())) {
        return create_error_response(ResponseCode::INVALID_CARD,
                                    "Card validation failed");
    }

    if (!validate_amount(transaction->get_amount(), transaction->get_currency())) {
        return create_error_response(ResponseCode::INVALID_AMOUNT,
                                    "Invalid transaction amount");
    }

    return create_success_response(ResponseCode::SUCCESS, "Validation passed");
}

ResponseMetadata PaymentProcessor::run_fraud_checks(
    std::shared_ptr<Transaction>& transaction,
    const Customer& customer) {
    
    if (!fraud_detector_) {
        return create_success_response(ResponseCode::SUCCESS, "Fraud detection disabled");
    }

    bool is_fraudulent = fraud_detector_->detect_fraud(transaction, customer);
    
    if (is_fraudulent) {
        return create_error_response(ResponseCode::FRAUD_DETECTED,
                                    "Transaction flagged as fraudulent");
    }

    return create_success_response(ResponseCode::SUCCESS, "Fraud checks passed");
}

ResponseMetadata PaymentProcessor::authorize_with_issuer(
    std::shared_ptr<Transaction>& transaction) {
    
    // Simulate issuer communication
    // In production, would call actual payment gateway/bank API
    
    // For now, simulated success
    return create_success_response(ResponseCode::AUTHORIZED,
                                  "Payment authorized by issuer");
}

ResponseMetadata PaymentProcessor::capture_with_issuer(const TransactionId& transaction_id) {
    // Simulate issuer capture
    return create_success_response(ResponseCode::SUCCESS, "Payment captured");
}

ResponseMetadata PaymentProcessor::refund_with_issuer(const TransactionId& transaction_id,
                                                     Amount refund_amount) {
    // Simulate issuer refund
    return create_success_response(ResponseCode::SUCCESS, "Refund processed");
}

ResponseMetadata PaymentProcessor::create_error_response(ResponseCode code,
                                                        const std::string& message) {
    ResponseMetadata response;
    response.code = code;
    response.message = message;
    response.timestamp = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    return response;
}

ResponseMetadata PaymentProcessor::create_success_response(ResponseCode code,
                                                          const std::string& message) {
    ResponseMetadata response;
    response.code = code;
    response.message = message;
    response.timestamp = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    return response;
}

bool PaymentProcessor::check_duplicate_transaction(
    const std::shared_ptr<Transaction>& transaction) {
    
    // Simple check: look for same amount from same customer in last minute
    auto now = std::chrono::system_clock::now();
    int64_t current_time = std::chrono::system_clock::to_time_t(now);

    for (const auto& pair : transaction_store_) {
        const auto& stored_tx = pair.second;
        if (stored_tx->get_customer_id() == transaction->get_customer_id() &&
            stored_tx->get_amount() == transaction->get_amount() &&
            (current_time - stored_tx->get_timestamp()) < 60) {  // Within 1 minute
            return true;
        }
    }

    return false;
}

void PaymentProcessor::log_transaction(const std::shared_ptr<Transaction>& transaction) {
    // In production, would log to persistent storage or logging service
    std::cout << "[TRANSACTION LOG] ID: " << transaction->get_transaction_id()
              << " Merchant: " << transaction->get_merchant_id()
              << " Amount: " << transaction->get_amount()
              << " Status: " << static_cast<int>(transaction->get_status())
              << std::endl;
}

} // namespace payment
